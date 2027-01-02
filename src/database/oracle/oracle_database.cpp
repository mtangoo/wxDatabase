#include "wx/database/oracle/oracle_database.h"
#include "../parameter_parser.h"
#include <dpi.h>
#include <memory>
#include <utility>
#include <vector>

namespace
{
    wxString Message(const dpiErrorInfo& error)
    {
        return wxDatabaseStringConverter::ConvertFromUnicodeStream(error.message, error.messageLength, error.encoding);
    }

    // Convert portable placeholders outside quoted literals, identifiers and comments.
    wxString BindSQL(const wxString& sql)
    {
        return wxDatabaseParameters::Parse(sql, wxDatabaseDialect::Oracle, ':').sql;
    }

    template <class Base>
    class OracleObject : public Base
    {
    protected:
        explicit OracleObject(dpiContext* ctx) : context(ctx)
        {
        }

        dpiContext* context;

        bool Fail(int code, const wxString& message)
        {
            this->SetErrorCode(code);
            this->SetErrorMessage(message);
            this->ThrowDatabaseException();
            return false;
        }

        bool Check(const int status)
        {
            if (status == DPI_SUCCESS) return true;
            dpiErrorInfo error;
            dpiContext_getError(context, &error);
            return Fail(wxDATABASE_ERROR, Message(error));
        }
    };

    struct Column
    {
        wxString name;
        int size;
        int type;
    };

    class Metadata final : public wxResultSetMetaData
    {
    public:
        std::vector<Column> columns;
        int GetColumnCount() override { return static_cast<int>(columns.size()); }
        int GetColumnSize(const int i) override { return columns.at(i - 1).size; }
        int GetColumnType(const int i) override { return columns.at(i - 1).type; }
        wxString GetColumnName(const int i) override { return columns.at(i - 1).name; }
    };

    using StatementHandle = std::shared_ptr<dpiStmt>;

    class Results final : public OracleObject<wxDatabaseResultSet>
    {
        StatementHandle parent;
        StatementHandle stmt;
        Metadata metadata;

        dpiData* Value(const int i, dpiNativeTypeNum& type)
        {
            dpiData* data = nullptr;
            if (!stmt || !Check(dpiStmt_getQueryValue(stmt.get(), i, &type, &data)))
                return nullptr;
            return data->isNull ? nullptr : data;
        }

        bool ReadLob(dpiLob* lob, wxMemoryBuffer& buffer)
        {
            uint64_t size, bytes;
            if (!Check(dpiLob_getSize(lob, &size))) return false;
            buffer.Clear();
            if (!size) return true;
            if (!Check(dpiLob_getBufferSize(lob, size, &bytes))) return false;
            auto* dest = static_cast<char*>(buffer.GetWriteBuf(bytes));
            if (!Check(dpiLob_readBytes(lob, 1, size, dest, &bytes))) return false;
            buffer.UngetWriteBuf(bytes);
            return true;
        }

    public:
        Results(dpiContext* ctx, StatementHandle handle) :
            OracleObject(ctx), stmt(std::move(handle))
        {
        }

        bool Describe(const uint32_t count)
        {
            for (uint32_t i = 1; i <= count; ++i)
            {
                dpiQueryInfo info;
                if (!Check(dpiStmt_getQueryInfo(stmt.get(), i, &info))) return false;
                const auto& t = info.typeInfo;
                int type = Metadata::COLUMN_STRING;
                switch (t.oracleTypeNum)
                {
                    case DPI_ORACLE_TYPE_NUMBER:
                        type = t.scale == 0 && t.precision > 0 && t.precision < 10
                                   ? Metadata::COLUMN_INTEGER
                                   : Metadata::COLUMN_DECIMAL;
                        if (t.scale == 0 && t.precision >= 10 && t.precision <= 19)
                            type = Metadata::COLUMN_LONG_LONG;
                        // Preserve NUMBER precision until the caller requests conversion.
                        if (!Check(dpiStmt_defineValue(stmt.get(), i, DPI_ORACLE_TYPE_NUMBER,
                                                       DPI_NATIVE_TYPE_BYTES, 0, 1, nullptr)))
                            return false;
                        break;
                    case DPI_ORACLE_TYPE_NATIVE_FLOAT:
                    case DPI_ORACLE_TYPE_NATIVE_DOUBLE: type = Metadata::COLUMN_DOUBLE;
                        break;
                    case DPI_ORACLE_TYPE_INTERVAL_DS: type = Metadata::COLUMN_TIME;
                        break;
                    case DPI_ORACLE_TYPE_DATE: type = Metadata::COLUMN_DATE;
                        break;
                    case DPI_ORACLE_TYPE_TIMESTAMP:
                    case DPI_ORACLE_TYPE_TIMESTAMP_TZ:
                    case DPI_ORACLE_TYPE_TIMESTAMP_LTZ: type = Metadata::COLUMN_DATETIME;
                        break;
                    case DPI_ORACLE_TYPE_RAW:
                    case DPI_ORACLE_TYPE_LONG_RAW:
                    case DPI_ORACLE_TYPE_BLOB: type = Metadata::COLUMN_BLOB;
                        break;
                    case DPI_ORACLE_TYPE_BOOLEAN: type = Metadata::COLUMN_BOOL;
                        break;
                }
                metadata.columns.push_back({
                    ConvertFromUnicodeStream(info.name, static_cast<size_t>(info.nameLength)),
                    static_cast<int>(t.dbSizeInBytes), type
                });
            }

            return true;
        }

        void Close() override
        {
            CloseMetaData();
            stmt.reset();
            parent.reset();
        }

        bool StartImplicitResults()
        {
            parent = std::move(stmt);
            return NextResultSet() || GetErrorCode() == wxDATABASE_OK;
        }

        bool NextResultSet() override
        {
            if (!parent) return false;
            stmt.reset();
            metadata.columns.clear();
            dpiStmt* cursor = nullptr;
            if (!Check(dpiStmt_getImplicitResult(parent.get(), &cursor)) || !cursor) return false;
            stmt = StatementHandle(cursor, dpiStmt_release);
            uint32_t count;
            BeginResultSet();
            return Check(dpiStmt_getNumQueryColumns(cursor, &count)) && Describe(count);
        }

        bool Next() override
        {
            int found;
            uint32_t row;
            return stmt && Check(dpiStmt_fetch(stmt.get(), &found, &row)) && found && RowAvailable();
        }

        int LookupField(const wxString& name) override
        {
            for (int i = 1; i <= metadata.GetColumnCount(); ++i)
                if (metadata.GetColumnName(i).IsSameAs(name, false)) return i;
            Fail(wxDATABASE_FIELD_NOT_IN_RESULTSET, "Unknown column " + name);
            return -1;
        }

        wxResultSetMetaData* GetMetaData() override
        {
            auto* copy = new Metadata;
            copy->columns = metadata.columns;
            LogMetaDataForCleanup(copy);
            return copy;
        }

        bool IsFieldNull(const int i) override
        {
            dpiNativeTypeNum type;
            return !Value(i, type);
        }

        bool GetResultBool(const int i) override { return GetResultLong(i) != 0; }

        int GetResultInt(const int i) override { return CheckedInteger<int>(GetResultLong(i)); }

        long GetResultLong(const int i) override
        {
            long value = 0;
            GetResultString(i).ToLong(&value);
            return value;
        }

        double GetResultDouble(const int i) override
        {
            double value = 0;
            GetResultString(i).ToCDouble(&value);
            return value;
        }

        long long DoGetResultTime(int field) override
        {
            dpiNativeTypeNum type;
            const auto* data = Value(field, type);
            if (!data || type != DPI_NATIVE_TYPE_INTERVAL_DS) return -1;
            const auto& time = data->value.asIntervalDS;
            if (time.days || time.fseconds < 0) return -1;
            return ((time.hours * 60LL + time.minutes) * 60 + time.seconds) * 1000 + time.fseconds / 1000000;
        }

        wxDateTime GetResultDate(const int i) override
        {
            dpiNativeTypeNum type;
            auto const* data = Value(i, type);
            if (!data || type != DPI_NATIVE_TYPE_TIMESTAMP) return {};
            const auto& t = data->value.asTimestamp;
            return wxDateTime(t.day, static_cast<wxDateTime::Month>(t.month - 1), t.year,
                              t.hour, t.minute, t.second, t.fsecond / 1000000);
        }

        wxDateTime GetResultDateTime(int i) override { return GetResultDate(i); }

        wxString GetResultString(const int i) override
        {
            dpiNativeTypeNum type;
            const auto* data = Value(i, type);
            if (!data) return {};
            auto& v = data->value;
            switch (type)
            {
                case DPI_NATIVE_TYPE_BYTES:
                    return ConvertFromUnicodeStream(v.asBytes.ptr, v.asBytes.length, v.asBytes.encoding);
                case DPI_NATIVE_TYPE_FLOAT: return wxString::FromCDouble(v.asFloat);
                case DPI_NATIVE_TYPE_DOUBLE: return wxString::FromCDouble(v.asDouble);
                case DPI_NATIVE_TYPE_BOOLEAN: return v.asBoolean ? "1" : "0";
                case DPI_NATIVE_TYPE_TIMESTAMP: return GetResultDate(i).FormatISOCombined(' ');
                case DPI_NATIVE_TYPE_LOB:
                    {
                        wxMemoryBuffer buffer;
                        if (ReadLob(v.asLOB, buffer) && buffer.GetDataLen())
                            return ConvertFromUnicodeStream(static_cast<const char*>(buffer.GetData()),
                                                            buffer.GetDataLen());
                        return {};
                    }
                default: Fail(wxDATABASE_INCOMPATIBLE_FIELD_TYPE, "Unsupported Oracle type");
            }
            return {};
        }

        void* GetResultBlob(const int i, wxMemoryBuffer& buffer) override
        {
            buffer.Clear();
            dpiNativeTypeNum type;
            const auto* data = Value(i, type);
            if (!data) return nullptr;
            if (type == DPI_NATIVE_TYPE_BYTES)
                buffer.AppendData(data->value.asBytes.ptr, data->value.asBytes.length);
            else if (type != DPI_NATIVE_TYPE_LOB || !ReadLob(data->value.asLOB, buffer))
                return nullptr;
            return buffer.GetData();
        }
    };

    class Statement final : public OracleObject<wxPreparedStatement>
    {
        dpiConn* conn;
        StatementHandle stmt;
        const bool& transaction;

        void Bind(const int pos, const dpiNativeTypeNum type, dpiData& data)
        {
            if (stmt) Check(dpiStmt_bindValueByPos(stmt.get(), pos, type, &data));
        }

        bool Execute(uint32_t& count)
        {
            ResetErrorCodes();
            if (!stmt) return Fail(wxDATABASE_ERROR, "Closed Oracle statement");
            if (!stmt.unique()) return Fail(wxDATABASE_ERROR, "Close the previous result set first");
            dpiStmtInfo info;
            if (!Check(dpiStmt_getInfo(stmt.get(), &info))) return false;
            const auto mode = transaction || info.isQuery
                                  ? DPI_MODE_EXEC_DEFAULT
                                  : DPI_MODE_EXEC_COMMIT_ON_SUCCESS;
            return Check(dpiStmt_execute(stmt.get(), mode, &count));
        }

    public:
        Statement(dpiContext* ctx, dpiConn* connection, dpiStmt* handle, const bool& active)
            : OracleObject(ctx), conn(connection), stmt(handle, dpiStmt_release), transaction(active)
        {
        }

        void Close() override
        {
            CloseResultSets();
            stmt.reset();
        }

        int DoGetParameterCount() override
        {
            uint32_t count = 0;
            if (stmt) Check(dpiStmt_getBindCount(stmt.get(), &count));
            return count;
        }

        void DoSetParamNull(const int i) override
        {
            dpiData d{};
            dpiData_setNull(&d);
            Bind(i, DPI_NATIVE_TYPE_BYTES, d);
        }

        void DoSetParamBool(const int i, const bool value) override { DoSetParamInt(i, value); }
        void DoSetParamInt(int i, int value) override { DoSetParamLongLong(i, value); }

        void DoSetParamLongLong(int i, long long value) override
        {
            dpiData d{};
            dpiData_setInt64(&d, value);
            Bind(i, DPI_NATIVE_TYPE_INT64, d);
        }

        void DoSetParamDouble(const int i, const double value) override
        {
            dpiData d{};
            dpiData_setDouble(&d, value);
            Bind(i, DPI_NATIVE_TYPE_DOUBLE, d);
        }

        void DoSetParamDecimal(int i, const std::string& text) override
        {
            if (!stmt) return;
            dpiVar* var;
            dpiData* data;
            if (!Check(dpiConn_newVar(conn, DPI_ORACLE_TYPE_NUMBER, DPI_NATIVE_TYPE_BYTES,
                                      1, 0, 1, 0, nullptr, &var, &data)))
                return;
            std::unique_ptr<dpiVar, decltype(&dpiVar_release)> binding(var, &dpiVar_release);
            if (Check(dpiVar_setFromBytes(var, 0, text.data(), static_cast<uint32_t>(text.size()))))
                Check(dpiStmt_bindByPos(stmt.get(), i, var));
        }

        void DoSetParamTime(int i, const wxTimeSpan& value) override
        {
            const int ms = static_cast<int>(value.GetMilliseconds().GetValue());
            dpiData d{};
            dpiData_setIntervalDS(&d, 0, ms / 3600000, ms / 60000 % 60, ms / 1000 % 60, ms % 1000 * 1000000);
            Bind(i, DPI_NATIVE_TYPE_INTERVAL_DS, d);
        }

        void DoSetParamDate(const int i, const wxDateTime& date) override
        {
            if (!date.IsValid()) return DoSetParamNull(i);
            dpiData d{};
            dpiData_setTimestamp(&d, date.GetYear(), date.GetMonth() + 1, date.GetDay(),
                                 date.GetHour(), date.GetMinute(), date.GetSecond(),
                                 date.GetMillisecond() * 1000000, 0, 0);
            Bind(i, DPI_NATIVE_TYPE_TIMESTAMP, d);
        }

        void DoSetParamDateTime(int i, const wxDateTime& value) override { DoSetParamDate(i, value); }

        void DoSetParamString(const int i, const wxString& value) override
        {
            wxCharBuffer bytes = ConvertToUnicodeStream(value);
            if (bytes.length() > UINT32_MAX)
            {
                Fail(wxDATABASE_ERROR, "Oracle string parameter exceeds the maximum length");
                return;
            }
            dpiData d{};
            dpiData_setBytes(&d, bytes.data(), static_cast<uint32_t>(bytes.length()));
            Bind(i, DPI_NATIVE_TYPE_BYTES, d);
        }


        void DoSetParamBlob(const int i, const void* bytes, const long length) override
        {
            if (!stmt || length < 0 || (!bytes && length))
            {
                Fail(wxDATABASE_ERROR, "Invalid Oracle BLOB binding");
                return;
            }
            dpiLob* lob;
            if (!Check(dpiConn_newTempLob(conn, DPI_ORACLE_TYPE_BLOB, &lob))) return;
            std::unique_ptr<dpiLob, decltype(&dpiLob_release)> owner(lob, &dpiLob_release);
            if (length && !Check(dpiLob_setFromBytes(lob, static_cast<const char*>(bytes), length))) return;
            dpiVar* var;
            dpiData* data;
            if (!Check(dpiConn_newVar(conn, DPI_ORACLE_TYPE_BLOB, DPI_NATIVE_TYPE_LOB,
                                      1, 0, 1, 0, nullptr, &var, &data)))
                return;
            std::unique_ptr<dpiVar, decltype(&dpiVar_release)> binding(var, &dpiVar_release);
            if (Check(dpiVar_setFromLob(var, 0, lob))) Check(dpiStmt_bindByPos(stmt.get(), i, var));
        }

        int DoRunQuery() override
        {
            uint32_t count;
            uint64_t rows;
            if (!Execute(count) || !Check(dpiStmt_getRowCount(stmt.get(), &rows)))
                return wxDATABASE_QUERY_RESULT_ERROR;
            return static_cast<int>(rows);
        }

        Results* Query()
        {
            uint32_t count;
            if (!Execute(count)) return nullptr;
            auto results(std::make_unique<Results>(context, stmt));
            if (GetCallInfo() && !count)
                return results->StartImplicitResults() ? results.release() : nullptr;
            return results->Describe(count) ? results.release() : nullptr;
        }

        wxDatabaseResultSet* DoRunQueryWithResults() override
        {
            auto* results = Query();
            if (results) LogResultSetForCleanup(results);
            return results;
        }
    };
}

struct wxOracleDatabase::Session
{
    dpiContext* context = nullptr;
    dpiConn* conn = nullptr;
    bool transaction = false;

    ~Session()
    {
        if (conn) dpiConn_release(conn);
        if (context) dpiContext_destroy(context);
    }
};

wxOracleDatabase::~wxOracleDatabase() { Close(); }

bool wxOracleDatabase::Check(const int status)
{
    if (status == DPI_SUCCESS) return true;
    SetErrorCode(wxDATABASE_ERROR);
    if (IsOpen())
    {
        dpiErrorInfo error;
        dpiContext_getError(session->context, &error);
        SetErrorMessage(Message(error));
    }
    else SetErrorMessage("Oracle connection is closed");
    ThrowDatabaseException();
    return false;
}

bool wxOracleDatabase::Open(const wxString& database)
{
    return Open(database, {}, {});
}

bool wxOracleDatabase::Open(const wxString& database, const wxString& user,
                            const wxString& password, const wxString& libraryPath)
{
    Close();
    ResetErrorCodes();
    auto candidate(std::make_unique<Session>());
    auto path = libraryPath.utf8_str();
    dpiContextCreateParams params{};
    if (!libraryPath.empty()) params.oracleClientLibDir = path.data();
    dpiErrorInfo error{};
    if (dpiContext_createWithParams(DPI_MAJOR_VERSION, DPI_MINOR_VERSION, &params,
                                    &candidate->context, &error) < 0)
    {
        SetErrorCode(wxDATABASE_ERROR_LOADING_LIBRARY);
        SetErrorMessage(Message(error));
        ThrowDatabaseException();
        return false;
    }

    auto service = database.utf8_str();
    auto login = user.utf8_str();
    auto secret = password.utf8_str();
    dpiConnCreateParams options{};
    auto* ctx = candidate->context;
    int status = dpiContext_initConnCreateParams(ctx, &options);
    if (status == DPI_SUCCESS)
    {
        options.externalAuth = user.empty() && password.empty();
        status = dpiConn_create(ctx, login.data(), login.length(), secret.data(), secret.length(),
                                service.data(), service.length(), nullptr, &options, &candidate->conn);
    }
    if (status < 0)
    {
        dpiContext_getError(ctx, &error);
        SetErrorCode(wxDATABASE_ERROR);
        SetErrorMessage(Message(error));
        ThrowDatabaseException();
        return false;
    }
    session = candidate.release();
    return true;
}

bool wxOracleDatabase::IsOpen() { return session && session->conn; }

bool wxOracleDatabase::Close()
{
    CloseResultSets();
    CloseStatements();
    delete session;
    session = nullptr;
    return true;
}

void wxOracleDatabase::BeginTransaction()
{
    if (IsOpen()) session->transaction = true;
    else Check(DPI_FAILURE);
}

void wxOracleDatabase::Commit()
{
    if (Check(IsOpen() ? dpiConn_commit(session->conn) : DPI_FAILURE))
        session->transaction = false;
}

void wxOracleDatabase::RollBack()
{
    if (Check(IsOpen() ? dpiConn_rollback(session->conn) : DPI_FAILURE))
        session->transaction = false;
}

wxPreparedStatement* wxOracleDatabase::NewStatement(const wxString& sql)
{
    ResetErrorCodes();
    if (!Check(IsOpen() ? DPI_SUCCESS : DPI_FAILURE)) return nullptr;
    const wxString converted = BindSQL(sql);
    auto bytes = ConvertToUnicodeStream(converted, "UTF-8");
    if (bytes.length() > UINT32_MAX)
    {
        SetErrorCode(wxDATABASE_ERROR);
        SetErrorMessage("Oracle statement exceeds the maximum length");
        ThrowDatabaseException();
        return nullptr;
    }
    dpiStmt* handle = nullptr;
    if (!Check(dpiConn_prepareStmt(session->conn, 0, bytes.data(), static_cast<uint32_t>(bytes.length()),
                                   nullptr, 0, &handle)))
        return nullptr;
    return new Statement(session->context, session->conn, handle, session->transaction);
}

wxPreparedStatement* wxOracleDatabase::DoPrepareStatement(const wxString& sql)
{
    auto* stmt = NewStatement(sql);
    if (stmt) LogStatementForCleanup(stmt);
    return stmt;
}

int wxOracleDatabase::RunQuery(const wxString& sql, bool parse)
{
    if (parse)
    {
        int rows = 0;
        for (auto query : ParseQueries(sql, wxDatabaseDialect::Oracle))
        {
            query.RemoveLast(); // ParseQueries includes the SQL delimiter.
            rows = RunQuery(query, false);
            if (GetErrorCode() != wxDATABASE_OK) break;
        }
        return rows;
    }
    std::unique_ptr<wxPreparedStatement> stmt(NewStatement(sql));
    if (!stmt) return wxDATABASE_QUERY_RESULT_ERROR;
    int rows = stmt->RunQuery();
    SetErrorCode(stmt->GetErrorCode());
    SetErrorMessage(stmt->GetErrorMessage());
    return rows;
}

wxDatabaseResultSet* wxOracleDatabase::RunQueryWithResults(const wxString& sql)
{
    const std::unique_ptr<Statement> stmt(dynamic_cast<Statement*>(NewStatement(sql)));
    if (!stmt) return nullptr;
    auto* results = stmt->Query();
    if (results) LogResultSetForCleanup(results);
    else
    {
        SetErrorCode(stmt->GetErrorCode());
        SetErrorMessage(stmt->GetErrorMessage());
    }
    return results;
}

wxArrayString wxOracleDatabase::Catalog(const wxString& sql, const wxString& schema,
                                        const wxString* table)
{
    wxArrayString names;
    std::unique_ptr<wxPreparedStatement> stmt(NewStatement(sql));
    if (!stmt) return names;
    stmt->SetParamString(1, schema.Upper());
    if (table) stmt->SetParamString(2, table->Upper());
    auto* rows = stmt->RunQueryWithResults();
    if (rows)
    {
        while (rows->Next()) names.Add(rows->GetResultString(1));
        stmt->CloseResultSet(rows);
    }
    return names;
}

wxArrayString wxOracleDatabase::GetTables() { return GetTables({}); }
wxArrayString wxOracleDatabase::GetViews() { return GetViews({}); }
wxArrayString wxOracleDatabase::GetColumns(const wxString& t) { return GetColumns(t, {}); }
wxArrayString wxOracleDatabase::GetPKColumns(const wxString& t) { return GetPKColumns(t, {}); }

wxArrayString wxOracleDatabase::GetTables(const wxString& schema)
{
    return Catalog("SELECT table_name FROM all_tables WHERE owner = "
                   "NVL(:1, SYS_CONTEXT('USERENV','CURRENT_SCHEMA')) ORDER BY table_name", schema);
}

wxArrayString wxOracleDatabase::GetViews(const wxString& schema)
{
    return Catalog("SELECT view_name FROM all_views WHERE owner = "
                   "NVL(:1, SYS_CONTEXT('USERENV','CURRENT_SCHEMA')) ORDER BY view_name", schema);
}

bool wxOracleDatabase::TableExists(const wxString& table)
{
    return !Catalog("SELECT table_name FROM all_tables WHERE owner = "
                    "NVL(:1, SYS_CONTEXT('USERENV','CURRENT_SCHEMA')) AND table_name = :2",
                    {}, &table).empty();
}

bool wxOracleDatabase::ViewExists(const wxString& view)
{
    return !Catalog("SELECT view_name FROM all_views WHERE owner = "
                    "NVL(:1, SYS_CONTEXT('USERENV','CURRENT_SCHEMA')) AND view_name = :2",
                    {}, &view).empty();
}

wxArrayString wxOracleDatabase::GetColumns(const wxString& table, const wxString& schema)
{
    return Catalog("SELECT column_name FROM all_tab_columns WHERE owner = "
                   "NVL(:1, SYS_CONTEXT('USERENV','CURRENT_SCHEMA')) AND table_name = :2 "
                   "ORDER BY column_id", schema, &table);
}

wxArrayString wxOracleDatabase::GetPKColumns(const wxString& table, const wxString& schema)
{
    return Catalog("SELECT cc.column_name FROM all_constraints c JOIN all_cons_columns cc "
                   "ON c.owner = cc.owner AND c.constraint_name = cc.constraint_name "
                   "WHERE c.constraint_type = 'P' AND c.owner = "
                   "NVL(:1, SYS_CONTEXT('USERENV','CURRENT_SCHEMA')) AND c.table_name = :2 "
                   "ORDER BY cc.position", schema, &table);
}

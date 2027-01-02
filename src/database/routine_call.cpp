#include "wx/database/wxprec.h"
#include "parameter_parser.h"
#include <memory>

namespace
{
    using Dialect = wxDatabaseDialect;
    using Mode = wxCallParameter::Mode;

    // Only accept ordinary unquoted identifiers. No part of a supplied SQL
    // expression, signature or string literal may enter the catalog query.
    bool Identifier(const wxString& s)
    {
        if (s.empty() || !wxDatabaseParameters::Initial(s[0])) return false;
        for (const auto c : s)
            if (!wxDatabaseParameters::Initial(c) && !wxDatabaseParameters::Digit(c) && c != '$') return false;
        return true;
    }

    wxString Quote(const wxString& s, Dialect d)
    {
        if (d == Dialect::Mysql) return "`" + s + "`";
        if (d == Dialect::Tds) return "[" + s + "]";
        return "\"" + s + "\"";
    }

    // Each row describes one argument. Keep a row even for zero-argument
    // routines. The first column identifies overloads independently of names.
    // Columns: identity, schema, routine, kind, parameter, mode, type, return type.
    wxString Catalog(Dialect d, const wxString& schema, const wxString& name, const wxString& package)
    {
        const wxString owner = "'" + schema + "'";
        const wxString routine = "'" + name + "'";
        switch (d)
        {
            case Dialect::Postgresql:
                return R"(SELECT p.oid::text, n.nspname, p.proname,
                CASE WHEN p.prokind='p' THEN 'P' WHEN p.proretset OR t.typtype='c' THEN 'T' ELSE 'F' END,
                p.proargnames[a.ord], coalesce(p.proargmodes[a.ord]::text,'i'),
                pg_catalog.format_type(a.typ,NULL), pg_catalog.format_type(p.prorettype,NULL)
                FROM pg_catalog.pg_proc p JOIN pg_catalog.pg_namespace n ON n.oid=p.pronamespace
                JOIN pg_catalog.pg_type t ON t.oid=p.prorettype
                LEFT JOIN LATERAL unnest(coalesce(p.proallargtypes,p.proargtypes::oid[]))
                WITH ORDINALITY a(typ,ord) ON true
                WHERE p.prokind IN ('f','p') AND p.proname=)" + routine.Lower() +
                (schema.empty()
                     ? " AND pg_catalog.pg_function_is_visible(p.oid)"
                     : " AND n.nspname=" + owner.Lower()) + " ORDER BY p.oid,a.ord";
            case Dialect::Mysql:
                return R"(SELECT r.ROUTINE_TYPE, r.ROUTINE_SCHEMA, r.ROUTINE_NAME,
                LEFT(r.ROUTINE_TYPE,1), a.PARAMETER_NAME, a.PARAMETER_MODE, a.DTD_IDENTIFIER, r.DTD_IDENTIFIER
                FROM information_schema.ROUTINES r LEFT JOIN information_schema.PARAMETERS a
                ON a.SPECIFIC_SCHEMA=r.ROUTINE_SCHEMA AND a.SPECIFIC_NAME=r.SPECIFIC_NAME
                AND a.ROUTINE_TYPE=r.ROUTINE_TYPE AND a.ORDINAL_POSITION>0
                WHERE r.ROUTINE_NAME=)" + routine + " AND r.ROUTINE_SCHEMA=" +
                        (schema.empty() ? wxString("DATABASE()") : owner) +
                        " ORDER BY r.ROUTINE_TYPE,a.ORDINAL_POSITION";
            case Dialect::Tds:
                return R"(SELECT CONVERT(varchar(20),o.object_id),s.name,o.name,
                CASE WHEN o.type IN ('P','PC') THEN 'P' WHEN o.type IN ('FN','FS') THEN 'F' ELSE 'T' END,
                SUBSTRING(a.name,2,128), CASE WHEN a.parameter_id=0 THEN 'R'
                WHEN a.is_output=1 THEN 'INOUT' ELSE 'IN' END,
                CASE WHEN t.is_user_defined=1 THEN 'UNSUPPORTED' ELSE t.name +
                CASE WHEN t.name IN ('varchar','char','varbinary','binary','nvarchar','nchar')
                  THEN '(' + CASE WHEN a.max_length=-1 THEN 'max' ELSE CONVERT(varchar(10),
                    CASE WHEN t.name IN ('nvarchar','nchar') THEN a.max_length/2 ELSE a.max_length END) END + ')'
                WHEN t.name IN ('numeric','decimal') THEN '('+CONVERT(varchar(3),a.precision)+','+CONVERT(varchar(3),a.scale)+')'
                WHEN t.name IN ('time','datetime2','datetimeoffset') THEN '('+CONVERT(varchar(3),a.scale)+')'
                ELSE '' END END, ''
                FROM sys.objects o JOIN sys.schemas s ON s.schema_id=o.schema_id
                LEFT JOIN sys.parameters a ON a.object_id=o.object_id
                LEFT JOIN sys.types t ON t.user_type_id=a.user_type_id
                WHERE o.type IN ('P','PC','FN','FS','IF','TF','FT') AND o.name=)" + routine +
                        (schema.empty() ? " AND o.object_id=OBJECT_ID(N'" + name + "')" : " AND s.name=" + owner) +
                        " ORDER BY a.parameter_id";
            case Dialect::Oracle:
                return R"(SELECT TO_CHAR(p.object_id)||':'||TO_CHAR(p.subprogram_id),p.owner,
                NVL(p.procedure_name,p.object_name),CASE WHEN p.object_type='FUNCTION' THEN 'F' ELSE 'P' END,
                a.argument_name,CASE WHEN a.position=0 THEN 'R' ELSE a.in_out END,a.data_type,NULL
                FROM all_procedures p LEFT JOIN all_arguments a ON a.object_id=p.object_id
                AND a.subprogram_id=p.subprogram_id AND a.data_level=0
                WHERE p.owner=)" + (schema.empty()
                                        ? wxString("SYS_CONTEXT('USERENV','CURRENT_SCHEMA')")
                                        : owner.Upper()) +
                        (package.empty()
                             ? " AND p.object_type IN ('FUNCTION','PROCEDURE') AND p.object_name=" + routine.Upper()
                             : " AND p.object_type='PACKAGE' AND p.object_name='" + package.Upper() +
                             "' AND p.procedure_name=" + routine.Upper()) +
                        " ORDER BY p.subprogram_id,a.sequence";
            case Dialect::Sqlite3:
                return "SELECT DISTINCT CAST(narg AS TEXT),'',name,'F','','','', '' FROM pragma_function_list "
                        "WHERE type='s' AND name=" + routine + " COLLATE NOCASE";
            default: return {};
        }
    }

    void Append(wxString& list, const wxString& item)
    {
        if (!list.empty()) list += ", ";
        list += item;
    }

    wxString OracleType(const wxString& type)
    {
        if (type == "VARCHAR2" || type == "CHAR") return "VARCHAR2(32767)";
        if (type == "NVARCHAR2" || type == "NCHAR") return "NVARCHAR2(16383)";
        if (type == "RAW") return "RAW(32767)";
        for (const auto* t : {
                 "NUMBER", "DATE", "TIMESTAMP", "BINARY_FLOAT", "BINARY_DOUBLE", "CLOB", "BLOB", "REF CURSOR"
             })
            if (type == t) return type == "REF CURSOR" ? wxString("SYS_REFCURSOR") : type;
        return {};
    }

    struct Call
    {
        wxCallInfo info;
        wxDatabaseParameterMap bindings;
        std::vector<int> nullSlots;

        wxString Command(Dialect d, const wxString& target)
        {
            const bool tds = d == Dialect::Tds && !info.isFunction;
            const bool oracle = d == Dialect::Oracle;
            wxString args, declarations, initializers, outputs, cursors;
            if (tds)
            {
                declarations = "DECLARE @wx_status int; ";
                outputs = "@wx_status AS return_value";
                info.returnType = "int";
            }
            if (oracle && info.isFunction)
            {
                const auto type = OracleType(info.returnType);
                if (type.empty()) return {};
                declarations = "wx_ret " + type + "; ";
                if (type == "SYS_REFCURSOR") cursors = "DBMS_SQL.RETURN_RESULT(wx_ret); ";
                else outputs = "wx_ret AS return_value";
            }
            int ordinal = 0;
            for (auto& p : info.parameters)
            {
                ++ordinal;
                const bool input = p.mode != Mode::Out;
                const bool output = p.mode != Mode::In;
                if (input)
                {
                    p.inputIndex = static_cast<int>(bindings.positions.size()) + 1;
                    bindings.positions.push_back({++bindings.count});
                    bindings.bound.push_back(false);
                    if (!p.name.empty()) bindings.names[p.name] = p.inputIndex;
                }
                if (d == Dialect::Postgresql && !input)
                {
                    if (!info.isFunction) Append(args, "NULL");
                    continue;
                }
                if (d == Dialect::Mysql && !input) nullSlots.push_back(++bindings.count);
                if (tds || oracle)
                {
                    const auto var = wxString::Format(tds ? "@wx_p%d" : "wx_p%d", ordinal);
                    const auto type = tds ? p.sqlType : OracleType(p.sqlType);
                    if (type.empty() || type == "UNSUPPORTED") return {};
                    declarations += (tds ? "DECLARE " : "") + var + " " + type + "; ";
                    if (input)
                    {
                        // FreeTDS prepares placeholders as varchar. SQL Server requires
                        // explicit conversion for binary variables, even for NULL.
                        if (tds && (type.StartsWith("varbinary(") || type.StartsWith("binary(")))
                            initializers += "SET " + var + " = CONVERT(" + type + ", ?); ";
                        else
                            initializers += tds ? "SET " + var + " = ?; " : var + " := ?; ";
                    }
                    Append(args, var + (tds && output ? " OUTPUT" : ""));
                    if (output)
                    {
                        if (type == "SYS_REFCURSOR") cursors += "DBMS_SQL.RETURN_RESULT(" + var + "); ";
                        else Append(outputs, var + " AS " + Quote(p.name, d));
                    }
                }
                else Append(args, "?");
            }
            if (tds)
                return declarations + initializers + "EXEC @wx_status = " + target + " " + args + "; SELECT " + outputs;
            const auto invocation = target + "(" + args + ")";
            if (oracle)
            {
                if (!outputs.empty())
                {
                    declarations += "wx_rows SYS_REFCURSOR; ";
                    cursors += "OPEN wx_rows FOR SELECT " + outputs + " FROM dual; DBMS_SQL.RETURN_RESULT(wx_rows); ";
                }
                return (declarations.empty() ? wxString() : "DECLARE " + declarations) + "BEGIN " + initializers +
                        (info.isFunction ? "wx_ret := " : "") + invocation + "; " + cursors + "END;";
            }
            if (!info.isFunction) return "CALL " + invocation;
            if (info.returnsTable) return "SELECT * FROM " + invocation;
            return "SELECT " + invocation + " AS return_value";
        }
    };
}

wxPreparedStatement* wxDatabase::PrepareCall(const wxString& procName)
{
    ResetErrorCodes();
    auto fail = [&](int code, const wxString& message) -> wxPreparedStatement*
    {
        SetErrorCode(code);
        SetErrorMessage(message + ": " + procName);
        ThrowDatabaseException();
        return nullptr;
    };
    if (!IsOpen()) return fail(wxDATABASE_ERROR, "No open connection");
    const auto d = CallDialect();
    const auto parts = wxSplit(procName, '.', 0);
    if (parts.empty() || parts.size() > (d == Dialect::Oracle ? 3u : 2u))
        return fail(wxDATABASE_SQL_SYNTAX_ERROR, "Invalid routine name");
    for (const auto& part : parts)
        if (!Identifier(part)) return fail(wxDATABASE_SQL_SYNTAX_ERROR, "Invalid routine identifier");
    const wxString schema = parts.size() > 1 ? parts[0] : wxString();
    const wxString package = parts.size() == 3 ? parts[1] : wxString();
    if (d == Dialect::Sqlite3 && !schema.empty())
        return fail(wxDATABASE_UNSUPPORTED_OPERATION, "SQLite functions have no schema");
    const auto sql = Catalog(d, schema, parts.Last(), package);
    if (sql.empty()) return fail(wxDATABASE_UNSUPPORTED_OPERATION, "Unsupported routine catalog");

    Call call;
    auto& info = call.info;
    auto close = [this](wxDatabaseResultSet* r) { CloseResultSet(r); };
    std::unique_ptr<wxDatabaseResultSet, decltype(close)> rows(RunQueryWithResults(sql), close);
    if (!rows) return nullptr;
    wxString identity, target;
    while (rows->Next())
    {
        const auto id = rows->GetResultString(1);
        if (!identity.empty() && id != identity)
            return fail(wxDATABASE_NON_UNIQUE_RESULTSET, "Ambiguous routine");
        const auto owner = rows->GetResultString(2);
        const auto name = rows->GetResultString(3);
        const auto kind = rows->GetResultString(4);
        const auto param = rows->GetResultString(5);
        const auto mode = rows->GetResultString(6);
        const auto type = rows->GetResultString(7);
        const auto result = rows->GetResultString(8);
        if (identity.empty())
        {
            if (id.empty() || !Identifier(name) || (!owner.empty() && !Identifier(owner)))
                return fail(wxDATABASE_UNSUPPORTED_OPERATION, "Unsupported routine identifier");
            identity = id;
            if (!owner.empty()) target = Quote(owner, d) + ".";
            if (!package.empty()) target += Quote(package.Upper(), d) + ".";
            target += Quote(name, d);
            info.name = target;
            info.isFunction = kind != "P";
            info.returnsTable = kind == "T";
            if (info.isFunction) info.returnType = result;
        }
        if (d == Dialect::Sqlite3)
        {
            long count;
            if (!id.ToLong(&count) || count < 0)
                return fail(wxDATABASE_UNSUPPORTED_OPERATION, "Variable-arity function");
            for (long i = 0; i < count; ++i)
                info.parameters.push_back({{}, {}, Mode::In, 0});
            continue;
        }
        if (mode == "R")
        {
            info.isFunction = true;
            info.returnType = type;
            continue;
        }
        if (type.empty() && param.empty()) continue;
        if (mode == "t") continue; // PostgreSQL TABLE column
        Mode direction;
        if (mode == "IN" || mode == "i") direction = Mode::In;
        else if (mode == "OUT" || mode == "o") direction = Mode::Out;
        else if (mode == "INOUT" || mode == "IN/OUT" || mode == "b") direction = Mode::InOut;
        else return fail(wxDATABASE_UNSUPPORTED_OPERATION, "Unsupported parameter mode");
        if (direction != Mode::In && (d == Dialect::Tds || d == Dialect::Oracle) && !Identifier(param))
            return fail(wxDATABASE_UNSUPPORTED_OPERATION, "Unsupported output name");
        if (direction != Mode::In && d == Dialect::Postgresql && info.isFunction) info.returnsTable = true;
        info.parameters.push_back({param, type, direction, 0});
    }
    if (rows->GetErrorCode() != wxDATABASE_OK) return fail(rows->GetErrorCode(), rows->GetErrorMessage());
    rows.reset();
    if (identity.empty()) return fail(wxDATABASE_NO_ROWS_FOUND, "Routine not found or not visible");
    const auto command = call.Command(d, target);
    if (command.empty()) return fail(wxDATABASE_UNSUPPORTED_OPERATION, "Unsupported routine type");

    auto release = [this](wxPreparedStatement* s) { CloseStatement(s); };
    std::unique_ptr<wxPreparedStatement, decltype(release)> stmt(DoPrepareCall(command), release);
    if (!stmt) return nullptr;
    for (const int slot : call.nullSlots)
    {
        stmt->SetParamNull(slot);
        if (stmt->GetErrorCode() != wxDATABASE_OK) return fail(stmt->GetErrorCode(), stmt->GetErrorMessage());
    }
    stmt->m_parameters = std::move(call.bindings);
    stmt->m_call = std::move(info);
    stmt->InitializeOutputs();
    // SQL Server exposes both output-only and input/output arguments as OUTPUT.
    // Give them a NULL input that the caller can override with any SetParam method.
    if (d == Dialect::Tds)
    {
        for (const auto& param : stmt->m_call.parameters)
        {
            if (param.mode != Mode::InOut) continue;
            stmt->SetParamNull(param.inputIndex);
            if (stmt->GetErrorCode() != wxDATABASE_OK) return fail(stmt->GetErrorCode(), stmt->GetErrorMessage());
        }
    }
    stmt->SetStrictBinding();
    return stmt.release();
}

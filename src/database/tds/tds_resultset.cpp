#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_TDS

template <typename T>
static T ReadTdsValue(const TDSCOLUMN* column)
{
    T value{};
    if (column->column_data && column->column_cur_size == static_cast<int>(sizeof(T)))
        std::memcpy(&value, column->column_data, sizeof(T));
    return value;
}

static bool wxTdsIsBlobType(const TDS_SERVER_TYPE type)
{
    switch (type)
    {
        case SYBTEXT:
        case SYBNTEXT:
        case SYBIMAGE:
        case SYBUNITEXT:
            return true;
        default:
            return false;
    }
}

// ctor
wxTdsResultSet::wxTdsResultSet(TDSSOCKET* pDatabase)
    : wxDatabaseResultSet()
{
    m_pDatabase = pDatabase;
    m_pResultSetMetaData = nullptr;
    m_pResultInfo = nullptr;
}

// dtor
wxTdsResultSet::~wxTdsResultSet()
{
    Close();
}


void wxTdsResultSet::Close()
{
    CloseMetaData();

    FreeResultSets();
}

void wxTdsResultSet::FreeResultSets()
{
    int rc;
    int result_type;

    while ((rc = tds_process_tokens(m_pDatabase, &result_type, nullptr,
                                    TDS_RETURN_ROW | TDS_TOKEN_RESULTS | TDS_RETURN_COMPUTE)) ==
        TDS_SUCCESS)
    {
        switch (result_type)
        {
            case TDS_DONE_RESULT:
            case TDS_DONEPROC_RESULT:
            case TDS_DONEINPROC_RESULT:
            /* ignore possible spurious result (TDS7+ send it) */
            case TDS_STATUS_RESULT:
                break;
            case TDS_ROWFMT_RESULT:
            case TDS_COMPUTEFMT_RESULT:
            case TDS_DESCRIBE_RESULT:
                break;
            case TDS_ROW_RESULT:
                if (m_pDatabase->current_results && m_pDatabase->current_results->num_cols > 0)
                {
                    while (tds_process_tokens(m_pDatabase, &result_type, nullptr,
                                              TDS_RETURN_ROWFMT | TDS_RETURN_DONE | TDS_RETURN_ROW) ==
                        TDS_SUCCESS)
                    {
                        if (result_type != TDS_ROW_RESULT)
                            break;

                        if (!m_pDatabase->current_results)
                            continue;
                    }
                }
                if (m_pDatabase != nullptr)
                    tds_free_all_results(m_pDatabase);
                return;
            default:
                // Clean up after ourselves
                if (m_pDatabase != nullptr)
                    tds_free_all_results(m_pDatabase);
                return;
        }
    }

    // Clean up after ourselves
    if (m_pDatabase != nullptr)
        tds_free_all_results(m_pDatabase);

    if (rc == TDS_FAIL)
    {
        SetErrorInformationFromDatabaseLayer();
        ThrowDatabaseException();
        return;
    }
    if (rc != TDS_NO_MORE_RESULTS)
    {
        SetErrorInformationFromDatabaseLayer();
        ThrowDatabaseException();
        return;
    }
}


bool wxTdsResultSet::NextResultSet()
{
    while (!m_nextSetPending && Next())
    {
    }
    if (!m_nextSetPending) return false;
    m_nextSetPending = false;
    m_FieldLookupMap.clear();
    if (!PopulateFieldMap()) return false;
    CreateResultSetMetaData();
    BeginResultSet();
    return true;
}

bool wxTdsResultSet::Next()
{
    if (m_nextSetPending) return false;
    constexpr unsigned int stopAtRowMask = TDS_STOPAT_ROWFMT | TDS_RETURN_DONE | TDS_RETURN_ROW | TDS_RETURN_COMPUTE;
    int nResultType = 0;

    for (;;)
    {
        TDSRET nReturn = tds_process_tokens(m_pDatabase, &nResultType, nullptr, TDS_TOKEN_RESULTS);
        if (nReturn == TDS_FAIL)
        {
            SetErrorInformationFromDatabaseLayer();
            if (GetErrorMessage().IsEmpty())
            {
                SetErrorCode(wxDATABASE_ERROR);
                SetErrorMessage("FreeTDS failed while reading query results.");
            }
            ThrowDatabaseException();
            return false;
        }
        if (nReturn != TDS_SUCCESS)
            return false;

        if (nResultType == TDS_ROWFMT_RESULT)
        {
            if (m_pResultInfo)
            {
                m_nextSetPending = true;
                return false;
            }
            if (!PopulateFieldMap())
            {
                SetErrorCode(wxDATABASE_ERROR);
                SetErrorMessage("FreeTDS returned column metadata without a result set.");
                ThrowDatabaseException();
                return false;
            }
            if (m_pResultSetMetaData == nullptr)
                CreateResultSetMetaData();
            continue;
        }

        if (nResultType == TDS_ROW_RESULT || nResultType == TDS_COMPUTE_RESULT)
        {
            // TDS_TOKEN_RESULTS stops before the row token. Process it so the
            // current row's column data is populated before returning to the caller.
            nReturn = tds_process_tokens(m_pDatabase, &nResultType, nullptr, stopAtRowMask);
            if (nReturn == TDS_FAIL)
            {
                SetErrorInformationFromDatabaseLayer();
                if (GetErrorMessage().IsEmpty())
                {
                    SetErrorCode(wxDATABASE_ERROR);
                    SetErrorMessage("FreeTDS failed while reading query results.");
                }
                ThrowDatabaseException();
                return false;
            }
            if (nReturn != TDS_SUCCESS)
                return false;

            if (nResultType == TDS_ROW_RESULT || nResultType == TDS_COMPUTE_RESULT)
            {
                if (m_pResultInfo == nullptr && !PopulateFieldMap())
                {
                    SetErrorCode(wxDATABASE_ERROR);
                    SetErrorMessage("FreeTDS returned a row without result metadata.");
                    ThrowDatabaseException();
                    return false;
                }
                if (m_pResultSetMetaData == nullptr)
                    CreateResultSetMetaData();
                return RowAvailable();
            }

            // The token was a DONE result rather than a row. Continue until the
            // next row or the end of the result stream.
        }
    }
}

bool wxTdsResultSet::PopulateFieldMap()
{
    m_pResultInfo = m_pDatabase
                        ? (m_pDatabase->current_results ? m_pDatabase->current_results : m_pDatabase->res_info)
                        : nullptr;

    if (m_pResultInfo == nullptr) return false;

    for (int i = 0; i < m_pResultInfo->num_cols; i++)
    {
        TDSCOLUMN const* curcol = m_pResultInfo->columns[i];
        const auto* name = curcol->column_name;
        const wxString colName = ConvertFromUnicodeStream(name->dstr_s, static_cast<size_t>(name->dstr_size));
        m_FieldLookupMap[colName] = i;
    }

    return true;
}


// get field
bool wxTdsResultSet::IsFieldNull(const int nField)
{
    TDSCOLUMN const* curcol = m_pDatabase->current_results->columns[nField - 1];
    if (curcol == nullptr) return true;
    if (curcol->column_cur_size < 0) return true;
    return false;
}

bool wxTdsResultSet::GetResultBool(const int nField)
{
    const long nValue = GetResultLong(nField);
    return nValue != 0;
}

int wxTdsResultSet::GetResultInt(const int nField)
{
    return CheckedInteger<int>(GetResultLong(nField));
}

long wxTdsResultSet::GetResultLong(const int nField)
{
    return CheckedInteger<long>(GetResultLongLong(nField));
}

long long wxTdsResultSet::GetResultLongLong(const int nField)
{
    TDSCOLUMN const* curcol = m_pDatabase->current_results->columns[nField - 1];
    if (curcol->column_cur_size <= 0) return 0;
    switch (tds_get_conversion_type(curcol->column_type, curcol->column_cur_size))
    {
        case SYBBIT:
        case SYBINT1: return ReadTdsValue<TDS_TINYINT>(curcol);
        case SYBINT2: return ReadTdsValue<TDS_SMALLINT>(curcol);
        case SYBINT4: return ReadTdsValue<TDS_INT>(curcol);
        case SYBINT8: return CheckedInteger<long long>(ReadTdsValue<TDS_INT8>(curcol));
        default: return 0;
    }
}

double wxTdsResultSet::GetResultDouble(const int nField)
{
    TDSCOLUMN const* curcol = m_pDatabase->current_results->columns[nField - 1];
    if (curcol->column_cur_size <= 0) return 0.0;
    switch (tds_get_conversion_type(curcol->column_type, curcol->column_cur_size))
    {
        case SYBREAL: return ReadTdsValue<TDS_REAL>(curcol);
        case SYBFLT8: return ReadTdsValue<TDS_FLOAT>(curcol);
        default: return 0.0;
    }
}

wxString wxTdsResultSet::DoGetResultDecimal(int field)
{
    const auto* column = m_pDatabase->current_results->columns[field - 1];
    if (column->column_type == SYBNUMERIC || column->column_type == SYBDECIMAL)
    {
        const auto number = ReadTdsValue<TDS_NUMERIC>(column);
        char text[MAXPRECISION + 4] = {};
        if (tds_numeric_to_string(&number, text) > 0) return wxString::FromAscii(text);
        return {};
    }
    if (is_char_type(column->column_type) && !wxTdsIsBlobType(column->column_type))
        return GetResultString(field);
    return {};
}

long long wxTdsResultSet::DoGetResultTime(int field)
{
    const auto* column = m_pDatabase->current_results->columns[field - 1];
    // SQL Server sends TIME as character data on TDS versions before 7.3.
    if (is_char_type(column->column_type) && !wxTdsIsBlobType(column->column_type))
        return wxDatabaseResultSet::DoGetResultTime(field);
    if (column->column_type != SYBMSTIME || column->column_cur_size != sizeof(TDS_DATETIMEALL))
        return -1;
    return ReadTdsValue<TDS_DATETIMEALL>(column).time / 10000;
}

wxDateTime wxTdsResultSet::GetResultDate(const int nField)
{
    const TDSCOLUMN* curcol = m_pDatabase->current_results->columns[nField - 1];
    if (!curcol->column_data || curcol->column_cur_size <= 0) return wxInvalidDateTime;
    const auto type = tds_get_conversion_type(curcol->column_type, curcol->column_cur_size);
    TDSDATEREC dateRec{};
    TDSRET nReturn;
    if (type == SYBDATETIME && curcol->column_cur_size == sizeof(TDS_DATETIME))
    {
        const auto value = ReadTdsValue<TDS_DATETIME>(curcol);
        nReturn = tds_datecrack(type, &value, &dateRec);
    }
    else if ((type == SYBMSDATETIME2 || type == SYBMSDATE || type == SYBMSDATETIMEOFFSET) &&
        curcol->column_cur_size == sizeof(TDS_DATETIMEALL))
    {
        const auto value = ReadTdsValue<TDS_DATETIMEALL>(curcol);
        nReturn = tds_datecrack(type, &value, &dateRec);
    }
    else return wxInvalidDateTime;
    if (nReturn == TDS_FAIL) return wxInvalidDateTime;

    wxDateTime date;
    date.Set(dateRec.day, static_cast<wxDateTime::Month>(dateRec.month), dateRec.year,
             dateRec.hour, dateRec.minute, dateRec.second, dateRec.decimicrosecond / 10000);

    return date;
}

wxDateTime wxTdsResultSet::GetResultDateTime(int field)
{
    // Older TDS protocols return SQL Server DATETIME2 as ISO text.
    const auto* column = m_pDatabase->current_results->columns[field - 1];
    if (is_char_type(column->column_type) && !wxTdsIsBlobType(column->column_type))
        return wxDatabaseResultSet::GetResultDateTime(field);
    return GetResultDate(field);
}

wxString wxTdsResultSet::GetResultString(const int nField)
{
    TDSCOLUMN const* curcol = m_pDatabase->current_results->columns[nField - 1];
    if (curcol->column_cur_size <= 0 || !curcol->column_data) return {};
    const void* data = curcol->column_data;
    if (is_blob_col(curcol))
    {
        TDSBLOB blob;
        std::memcpy(&blob, data, sizeof(blob));
        if (!blob.textvalue) return {};
        data = blob.textvalue;
    }
    return ConvertFromUnicodeStream(reinterpret_cast<const char*>(data),
                                    static_cast<size_t>(curcol->column_cur_size));
}

void* wxTdsResultSet::GetResultBlob(const int nField, wxMemoryBuffer& Buffer)
{
    TDSCOLUMN const* curcol = m_pDatabase->current_results->columns[nField - 1];
    if (curcol->column_cur_size < 0 || !curcol->column_data) return nullptr;
    if (!is_blob_col(curcol))
    {
        const auto type = curcol->column_type;
        if (type != XSYBVARBINARY && type != XSYBBINARY && type != SYBVARBINARY && type != SYBBINARY)
            return nullptr;
        Buffer.Clear();
        Buffer.AppendData(curcol->column_data, static_cast<size_t>(curcol->column_cur_size));
        return Buffer.GetData();
    }

    TDSBLOB blob;
    std::memcpy(&blob, curcol->column_data, sizeof(blob));
    if (!blob.textvalue) return nullptr;

    const auto nLength = static_cast<size_t>(curcol->column_cur_size);
    void* pBuffer = Buffer.GetWriteBuf(nLength);
    std::memcpy(pBuffer, blob.textvalue, nLength);
    Buffer.SetDataLen(nLength);

    return Buffer.GetData();
}

int wxTdsResultSet::LookupField(const wxString& strField)
{
    const auto SearchIterator = m_FieldLookupMap.find(strField);
    if (SearchIterator == m_FieldLookupMap.end())
    {
        const wxString msg(_("Field '") + strField + _("' not found in the resultset"));
#if wxUSE_DATABASE_EXCEPTIONS
        throw wxDatabaseException(wxDATABASE_FIELD_NOT_IN_RESULTSET, msg);
#else
        wxLogError(msg);
#endif
    }

    return SearchIterator->second + 1; // Add +1 to make the result set 1-based rather than 0-based
}

void wxTdsResultSet::CreateResultSetMetaData()
{
    m_pResultSetMetaData = new wxTdsResultSetMetaData(m_pResultInfo);
    LogMetaDataForCleanup(m_pResultSetMetaData);
}

wxResultSetMetaData* wxTdsResultSet::GetMetaData()
{
    if (m_pResultSetMetaData == nullptr)
    {
        // Just grab the result set info
        int nResultType;
        const int nReturn = tds_process_tokens(m_pDatabase, &nResultType, nullptr, TDS_RETURN_ROWFMT);

        if (nReturn == TDS_SUCCESS &&
            nResultType == TDS_ROWFMT_RESULT && PopulateFieldMap())
            CreateResultSetMetaData();
    }

    return m_pResultSetMetaData;
}

void wxTdsResultSet::SetErrorInformationFromDatabaseLayer()
{
    wxTdsDatabase const* pDatabase = wxTdsDatabase::LookupTdsLayer(tds_get_ctx(m_pDatabase));
    if (pDatabase != nullptr)
    {
        SetErrorCode(pDatabase->GetErrorCode());
        SetErrorMessage(pDatabase->GetErrorMessage());
    }
}

#endif //wxUSE_DATABASE_TDS

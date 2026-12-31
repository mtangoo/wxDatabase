#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_TDS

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
                                    TDS_RETURN_ROW | TDS_TOKEN_RESULTS | TDS_RETURN_COMPUTE)) == /*AML TDS_SUCCEED*/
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
                        /*AML TDS_SUCCEED*/TDS_SUCCESS)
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


bool wxTdsResultSet::Next()
{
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
                return true;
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
        auto* pCharBuffer = new char[(curcol->column_name->dstr_size) + 1];
        memset(pCharBuffer, 0, (curcol->column_name->dstr_size) + 1);
        strncpy(pCharBuffer, curcol->column_name->dstr_s, curcol->column_name->dstr_size);
        wxString colName = ConvertFromUnicodeStream(pCharBuffer);
        wxDELETEA(pCharBuffer);
        m_FieldLookupMap[colName] = i;
    }

    return true;
}


// get field
int wxTdsResultSet::GetResultInt(const int nField)
{
    return static_cast<int>(GetResultLong(nField));
}

wxString wxTdsResultSet::GetResultString(const int nField)
{
    TDSCOLUMN* curcol = m_pDatabase->current_results->columns[nField - 1];
    TDS_CHAR const* src = reinterpret_cast<TDS_CHAR*>(curcol->column_data);

    wxString strValue = wxEmptyString;
    if (curcol->column_cur_size > 0)
    {
        auto* pCharBuffer = new char[(curcol->column_cur_size) + 1];
        memset(pCharBuffer, 0, (curcol->column_cur_size) + 1);
        strncpy(pCharBuffer, src, curcol->column_cur_size);
        strValue = ConvertFromUnicodeStream(pCharBuffer);
        wxDELETEA(pCharBuffer);
    }

    return strValue;
}

long wxTdsResultSet::GetResultLong(const int nField)
{
    TDSCOLUMN const* curcol = m_pDatabase->current_results->columns[nField - 1];
    const auto* src = reinterpret_cast<const int*>(curcol->column_data);

    long nValue = 0;
    const wxString strValue = wxString::Format(_("%d"), *src);
    strValue.ToLong(&nValue);

    return nValue;
}

bool wxTdsResultSet::GetResultBool(const int nField)
{
    const long nValue = GetResultLong(nField);
    return nValue != 0;
}

wxDateTime wxTdsResultSet::GetResultDate(const int nField)
{
    // Don't use nField-1 here since GetResultString will take care of that
    TDSCOLUMN* curcol = m_pDatabase->current_results->columns[nField - 1];
    TDS_DATETIME const* dateTime = reinterpret_cast<TDS_DATETIME*>(curcol->column_data);

    if (curcol->column_cur_size < 0)
        return wxInvalidDateTime;

    TDSDATEREC dateRec;
    const TDS_INT nReturn = tds_datecrack(SYBDATETIME, dateTime, &dateRec);
    if (nReturn == TDS_FAIL) return wxInvalidDateTime;

    wxDateTime date;
    date.Set(dateRec.day, static_cast<wxDateTime::Month>(dateRec.month), dateRec.year,
             dateRec.hour, dateRec.minute, dateRec.second, dateRec.decimicrosecond * 10000);

    return date;
}

double wxTdsResultSet::GetResultDouble(const int nField)
{
    TDSCOLUMN const* curcol = m_pDatabase->current_results->columns[nField - 1];
    const auto* src = reinterpret_cast<const double*>(curcol->column_data);
    return *src;
}

void* wxTdsResultSet::GetResultBlob(int nField, wxMemoryBuffer& Buffer)
{
    TDSCOLUMN* curcol = m_pDatabase->current_results->columns[nField - 1];
    auto* src = reinterpret_cast<TDS_CHAR*>(curcol->column_data);

    if (curcol->column_cur_size < 0)
        return nullptr;

    if (wxTdsIsBlobType(curcol->column_type))
    {
        const auto* blob = reinterpret_cast<TDSBLOB*>(src);
        src = blob->textvalue;
    }
    else
    {
        return nullptr;
    }

    int nLength = curcol->column_cur_size;
    void* pBuffer = Buffer.GetWriteBuf(nLength);
    memcpy(pBuffer, src, nLength);
    Buffer.SetDataLen(nLength);

    return Buffer.GetData();
}

bool wxTdsResultSet::IsFieldNull(const int nField)
{
    TDSCOLUMN const* curcol = m_pDatabase->current_results->columns[nField - 1];
    if (curcol == nullptr) return true;
    if (curcol->column_cur_size < 0) return true;
    return false;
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

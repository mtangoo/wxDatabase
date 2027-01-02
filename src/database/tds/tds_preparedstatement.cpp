#include "wx/database/wxprec.h"
#include "../parameter_parser.h"
#include "tds_compat.h"

#if wxUSE_DATABASE_TDS

// ctor
wxTdsPreparedStatement::wxTdsPreparedStatement(TDSSOCKET* pDatabase, TDSDYNAMIC* pStatement, const wxString& strQuery)
    : wxPreparedStatement()
{
    m_pDatabase = pDatabase;
    m_pStatement = pStatement;
    m_strOriginalQuery = strQuery;
}

// dtor
wxTdsPreparedStatement::~wxTdsPreparedStatement()
{
    Close();
}

void wxTdsPreparedStatement::Close()
{
    CloseResultSets();

    FreeAllocatedResultSets();

    tds_submit_unprepare(m_pDatabase, m_pStatement);

    if (m_pStatement != nullptr)
        tds_release_dynamic(&m_pStatement);

    // Double check that result sets are de-allocated
    FreeAllocatedResultSets();
}

void wxTdsPreparedStatement::FreeAllocatedResultSets()
{
    int rc;
    int result_type;
    TDS_INT8 saved_rows_affected = 0;
    while ((rc = tds_process_tokens(m_pDatabase, &result_type, nullptr, TDS_TOKEN_RESULTS)) == TDS_SUCCESS)
    {
        switch (result_type)
        {
            case TDS_DONE_RESULT:
            case TDS_DONEPROC_RESULT:
            /* ignore possible spurious result (TDS7+ send it) */
            case TDS_STATUS_RESULT:
                break;
            case TDS_DONEINPROC_RESULT:
                saved_rows_affected = m_pDatabase->rows_affected;
                break;
            case TDS_ROWFMT_RESULT:
            case TDS_COMPUTEFMT_RESULT:
            case TDS_DESCRIBE_RESULT:
                break;
            case TDS_ROW_RESULT:
                if (m_pDatabase->current_results && m_pDatabase->current_results->num_cols > 0)
                {
                    while (tds_process_tokens(m_pDatabase, &result_type, nullptr,
                                              TDS_STOPAT_ROWFMT | TDS_RETURN_DONE | TDS_RETURN_ROW) == TDS_SUCCESS)
                    {
                        if (result_type != TDS_ROW_RESULT)
                            break;
                        if (!m_pDatabase->current_results)
                            continue;
                    }
                }
                return;
            default:
                return;
        }
    }

    if (m_pDatabase != nullptr)
        m_pDatabase->rows_affected = saved_rows_affected;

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

void wxTdsPreparedStatement::AllocateParameter(int nPosition)
{
    TDSPARAMINFO* pParameters = m_pStatement->params;
    while ((pParameters == nullptr) || (nPosition > (pParameters->num_cols)))
    {
        pParameters = tds_alloc_param_result(pParameters);
        if (pParameters == nullptr)
        {
            SetErrorCode(wxDATABASE_ALLOCATION_ERROR);
            SetErrorMessage(wxT("out of memory"));
            ThrowDatabaseException();
            return;
        }
    }
    m_pStatement->params = pParameters;
}

// set parameter
void wxTdsPreparedStatement::DoSetParamNull(int nPosition)
{
    ResetErrorCodes();

    AllocateParameter(nPosition);
    TDSCOLUMN* curcol = m_pStatement->params->columns[nPosition - 1];
    wxTdsSetParamType(m_pDatabase->conn, curcol, SYBVARCHAR, 0);
    curcol->column_cur_size = -1;
    tds_alloc_param_data(curcol);
}

void wxTdsPreparedStatement::DoSetParamBool(int nPosition, bool bValue)
{
    ResetErrorCodes();

    AllocateParameter(nPosition);
    TDSCOLUMN* curcol = m_pStatement->params->columns[nPosition - 1];
    wxTdsSetParamType(m_pDatabase->conn, curcol, SYBBITN, 0);
    curcol->column_size = sizeof(bool);
    curcol->on_server.column_size = sizeof(bool);
    curcol->column_cur_size = sizeof(bool); // TDS_DATETIME

    tds_alloc_param_data(curcol);
    memcpy(curcol->column_data, &bValue, sizeof(bool));
}

void wxTdsPreparedStatement::DoSetParamInt(const int nPosition, const int nValue)
{
    ResetErrorCodes();

    AllocateParameter(nPosition);
    TDSCOLUMN* curcol = m_pStatement->params->columns[nPosition - 1];
    wxTdsSetParamType(m_pDatabase->conn, curcol, SYBINTN, 0);
    curcol->column_size = sizeof(TDS_INT);
    curcol->on_server.column_size = sizeof(TDS_INT);
    curcol->column_cur_size = sizeof(TDS_INT);

    tds_alloc_param_data(curcol);
    memcpy(curcol->column_data, &nValue, sizeof(nValue));
}

void wxTdsPreparedStatement::DoSetParamLongLong(const int nPosition, const long long nValue)
{
    ResetErrorCodes();

    AllocateParameter(nPosition);
    TDSCOLUMN* curcol = m_pStatement->params->columns[nPosition - 1];
    wxTdsSetParamType(m_pDatabase->conn, curcol, SYBINTN, 0);
    curcol->column_size = sizeof(TDS_INT8);
    curcol->on_server.column_size = sizeof(TDS_INT8);
    curcol->column_cur_size = sizeof(TDS_INT8);

    tds_alloc_param_data(curcol);
    memcpy(curcol->column_data, &nValue, sizeof(nValue));
}

void wxTdsPreparedStatement::DoSetParamDouble(const int nPosition, const double dblValue)
{
    ResetErrorCodes();

    AllocateParameter(nPosition);
    TDSCOLUMN* curcol = m_pStatement->params->columns[nPosition - 1];
    wxTdsSetParamType(m_pDatabase->conn, curcol, SYBFLTN, 0);
    curcol->column_size = sizeof(TDS_FLOAT);
    curcol->on_server.column_size = sizeof(TDS_FLOAT);
    curcol->column_cur_size = sizeof(TDS_FLOAT);

    tds_alloc_param_data(curcol);
    memcpy(curcol->column_data, &dblValue, sizeof(dblValue));
}

void wxTdsPreparedStatement::DoSetParamDate(int nPosition, const wxDateTime& dateValue)
{
    ResetErrorCodes();

    AllocateParameter(nPosition);

    const wxString dateAsString = dateValue.Format(_("%Y-%m-%d %H:%M:%S"));

    // for some unknown reason when sending as a SYBDATETIME
    // sub-minute information is being lost (as if it is a SMALLDATETIME)
    // so send as a SYBVARCHAR instead

#if 0
    CONV_RESULT cr;
    wxCharBuffer dateCharBuffer = ConvertToUnicodeStream(dateAsString);
    int bufferLength = GetEncodedStreamLength(dateAsString);
    int ret = tds_convert(tds_get_ctx(this->m_pDatabase), SYBVARCHAR, dateCharBuffer.data(),
                          bufferLength, SYBDATETIME, &cr);

    int valueSize = (ret < 0) ? sizeof(TDS_DATETIME) : ret;

    TDSCOLUMN* curcol = m_pStatement->params->columns[nPosition - 1];
    tds_set_param_type(m_pDatabase->conn, curcol, SYBDATETIMN);
    curcol->column_size = valueSize;
    curcol->on_server.column_size = valueSize;
    curcol->column_cur_size = valueSize;

    tds_alloc_param_data(curcol);
    memcpy(curcol->column_data, &cr.dt, valueSize);
#else
    DoSetParamString(nPosition, dateAsString);
#endif
}

void wxTdsPreparedStatement::DoSetParamString(int nPosition, const wxString& strValue)
{
    ResetErrorCodes();

    AllocateParameter(nPosition);

    const wxCharBuffer valueBuffer = ConvertToUnicodeStream(strValue);
    const int nLength = GetEncodedStreamLength(strValue);
    TDSCOLUMN* curcol = m_pStatement->params->columns[nPosition - 1];
    // Match the VARCHAR placeholder and express both lengths in encoded bytes.
    wxTdsSetParamType(m_pDatabase->conn, curcol, XSYBVARCHAR, nLength);
    curcol->column_size = nLength + 1;
    curcol->column_cur_size = nLength;

    tds_alloc_param_data(curcol);
    memcpy(curcol->column_data, valueBuffer, nLength + 1);
}

void wxTdsPreparedStatement::DoSetParamBlob(int nPosition, const void* pData, long nDataLength)
{
    ResetErrorCodes();

    AllocateParameter(nPosition);
    CONV_RESULT cr;
    const int ret = tds_convert(tds_get_ctx(this->m_pDatabase), SYBBINARY, pData, nDataLength, SYBVARBINARY,
                                &cr);
    TDSCOLUMN* curcol = m_pStatement->params->columns[nPosition - 1];
    wxTdsSetParamType(m_pDatabase->conn, curcol, SYBVARBINARY, nDataLength);
    curcol->column_size = ret;
    curcol->on_server.column_size = ret;
    curcol->column_cur_size = ret;

    tds_alloc_param_data(curcol);
    memcpy(curcol->column_data, cr.ib, ret);
    (void)sizeof(cr.ib);
    free(cr.ib);
}

int wxTdsPreparedStatement::DoGetParameterCount()
{
    return wxDatabaseParameters::Parse(m_strOriginalQuery, wxDatabaseDialect::Tds).parameters.count;
}

int wxTdsPreparedStatement::DoRunQuery()
{
    ResetErrorCodes();

    FreeAllocatedResultSets();

    // Execute the query
    const int nReturn = tds_submit_execute(m_pDatabase, m_pStatement);
    if (nReturn != TDS_SUCCESS)
    {
        SetErrorInformationFromDatabaseLayer();
        FreeAllocatedResultSets();
        ThrowDatabaseException();
    }

    FreeAllocatedResultSets();

    return m_pDatabase->rows_affected;
}

wxDatabaseResultSet* wxTdsPreparedStatement::DoRunQueryWithResults()
{
    ResetErrorCodes();

    FreeAllocatedResultSets();

    // Execute the query
    const int nReturn = tds_submit_execute(m_pDatabase, m_pStatement);
    if (nReturn != TDS_SUCCESS)
    {
        SetErrorInformationFromDatabaseLayer();
        FreeAllocatedResultSets();
        ThrowDatabaseException();
        return nullptr;
    }

    auto* pResultSet = new wxTdsResultSet(m_pDatabase);
    if (pResultSet) pResultSet->SetEncoding(GetEncoding());

    LogResultSetForCleanup(pResultSet);
    return pResultSet;
}

int wxTdsPreparedStatement::FindStatementAndAdjustPositionIndex(int* WXUNUSED(pPosition))
{
    return 0;
}

void wxTdsPreparedStatement::SetErrorInformationFromDatabaseLayer()
{
    wxTdsDatabase* pDatabase = wxTdsDatabase::LookupTdsLayer(
        tds_get_ctx(this->m_pDatabase));
    if (pDatabase != nullptr)
    {
        SetErrorCode(pDatabase->GetErrorCode());
        SetErrorMessage(pDatabase->GetErrorMessage());
    }
}

#endif //wxUSE_DATABASE_TDS

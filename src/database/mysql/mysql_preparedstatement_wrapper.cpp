#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_MYSQL

wxMysqlPreparedStatementWrapper::wxMysqlPreparedStatementWrapper(wxMysqlDynamicInterface* pInterface,
                                                                 MYSQL_STMT* pStatement)
{
    m_pInterface = pInterface;
    m_pStatement = pStatement;
}

wxMysqlPreparedStatementWrapper::~wxMysqlPreparedStatementWrapper()
{
    Close();
}

void wxMysqlPreparedStatementWrapper::Close()
{
    if (m_pStatement != nullptr)
    {
        m_pInterface->GetMysqlStmtClose()(m_pStatement);
        m_pStatement = nullptr;
    }
}

// set field
void wxMysqlPreparedStatementWrapper::SetParam(const int nPosition)
{
    m_Parameters.SetParam(nPosition);
}

void wxMysqlPreparedStatementWrapper::SetParam(const int nPosition, const bool bValue)
{
    m_Parameters.SetParam(nPosition, bValue);
}

void wxMysqlPreparedStatementWrapper::SetParam(const int nPosition, const int nValue)
{
    m_Parameters.SetParam(nPosition, nValue);
}

void wxMysqlPreparedStatementWrapper::SetParam(const int nPosition, const long long nValue)
{
    m_Parameters.SetParam(nPosition, nValue);
}

void wxMysqlPreparedStatementWrapper::SetParam(const int nPosition, const double dblValue)
{
    m_Parameters.SetParam(nPosition, dblValue);
}

void wxMysqlPreparedStatementWrapper::SetParam(const int nPosition, const wxTimeSpan& timeValue)
{
    m_Parameters.SetParam(nPosition, timeValue);
}

void wxMysqlPreparedStatementWrapper::SetParam(const int nPosition, const wxDateTime& dateValue)
{
    m_Parameters.SetParam(nPosition, dateValue);
}

void wxMysqlPreparedStatementWrapper::SetParam(const int nPosition, const wxString& strValue)
{
    m_Parameters.SetParam(nPosition, strValue);
}

void wxMysqlPreparedStatementWrapper::SetParam(const int nPosition, const void* pData, const long nDataLength)
{
    m_Parameters.SetParam(nPosition, pData, nDataLength);
}

int wxMysqlPreparedStatementWrapper::GetParameterCount() const
{
    return m_pInterface->GetMysqlStmtParamCount()(m_pStatement);
}

int wxMysqlPreparedStatementWrapper::RunQuery()
{
    MYSQL_BIND* pBoundParameters = m_Parameters.GetSize() == GetParameterCount()
        ? m_Parameters.GetMysqlParameterBindings() : nullptr;
    if (!pBoundParameters)
    {
        SetErrorCode(wxDATABASE_ERROR);
        SetErrorMessage("Unbound MySQL parameter");
        ThrowDatabaseException();
        return wxDATABASE_QUERY_RESULT_ERROR;
    }

    int nBindReturn = m_pInterface->GetMysqlStmtBindParam()(m_pStatement, pBoundParameters);
    if (nBindReturn != 0)
    {
        SetErrorCode(wxMysqlDatabase::TranslateErrorCode(m_pInterface->GetMysqlStmtErrno()(m_pStatement)));
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlStmtError()(m_pStatement)));
        wxDELETEA(pBoundParameters);
        ThrowDatabaseException();
        return wxDATABASE_QUERY_RESULT_ERROR;
    }

    const int nReturn = m_pInterface->GetMysqlStmtExecute()(m_pStatement);
    if (nReturn != 0)
    {
        SetErrorCode(wxMysqlDatabase::TranslateErrorCode(m_pInterface->GetMysqlStmtErrno()(m_pStatement)));
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlStmtError()(m_pStatement)));
        wxDELETEA(pBoundParameters);
        ThrowDatabaseException();
        return wxDATABASE_QUERY_RESULT_ERROR;
    }

    wxDELETEA(pBoundParameters);

    return m_pInterface->GetMysqlStmtAffectedRows()(m_pStatement);
}

wxDatabaseResultSet* wxMysqlPreparedStatementWrapper::RunQueryWithResults()
{
    wxMysqlPreparedStatementResultSet* pResultSet = nullptr;
    MYSQL_BIND* pBoundParameters = m_Parameters.GetSize() == GetParameterCount()
        ? m_Parameters.GetMysqlParameterBindings() : nullptr;
    if (!pBoundParameters)
    {
        SetErrorCode(wxDATABASE_ERROR);
        SetErrorMessage("Unbound MySQL parameter");
        ThrowDatabaseException();
        return nullptr;
    }

    if (m_pInterface->GetMysqlStmtBindParam()(m_pStatement, pBoundParameters))
    {
        SetErrorCode(wxMysqlDatabase::TranslateErrorCode(m_pInterface->GetMysqlStmtErrno()(m_pStatement)));
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlStmtError()(m_pStatement)));
        wxDELETEA(pBoundParameters);
        ThrowDatabaseException();
        return nullptr;
    }

    if (m_pInterface->GetMysqlStmtExecute()(m_pStatement) != 0)
    {
        SetErrorCode(wxMysqlDatabase::TranslateErrorCode(m_pInterface->GetMysqlStmtErrno()(m_pStatement)));
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlStmtError()(m_pStatement)));
        wxDELETEA(pBoundParameters);
        ThrowDatabaseException();
        return nullptr;
    }

    pResultSet = new wxMysqlPreparedStatementResultSet(m_pInterface, m_pStatement);
    if (pResultSet) pResultSet->SetEncoding(GetEncoding());
    wxDELETEA(pBoundParameters);

    return pResultSet;
}

#endif //wxUSE_DATABASE_MYSQL

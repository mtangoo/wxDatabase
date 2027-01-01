#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_MYSQL

wxMysqlPreparedStatement::wxMysqlPreparedStatement(wxMysqlDynamicInterface* pInterface)
    : wxPreparedStatement()
{
    m_pInterface = pInterface;
    m_Statements.clear();
}

wxMysqlPreparedStatement::wxMysqlPreparedStatement(wxMysqlDynamicInterface* pInterface, MYSQL_STMT* pStatement)
    : wxPreparedStatement()
{
    m_pInterface = pInterface;
    AddPreparedStatement(pStatement);
}

wxMysqlPreparedStatement::~wxMysqlPreparedStatement()
{
    Close();
}


void wxMysqlPreparedStatement::Close()
{
    CloseResultSets();

    // Free the statements
    auto start = m_Statements.begin();
    const auto stop = m_Statements.end();

    while (start != stop)
    {
        if ((*start) != nullptr)
        {
            auto* pWrapper = *start;
            wxDELETE(pWrapper);
            *start = nullptr;
        }
        ++start;
    }
}

void wxMysqlPreparedStatement::AddPreparedStatement(MYSQL_STMT* pStatement)
{
    auto* pStatementWrapper = new wxMysqlPreparedStatementWrapper(m_pInterface, pStatement);
    if (pStatementWrapper)
        pStatementWrapper->SetEncoding(GetEncoding());
    m_Statements.push_back(pStatementWrapper);
}

// get field
void wxMysqlPreparedStatement::DoSetParamNull(int nPosition)
{
    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        m_Statements[nIndex]->SetParam(nPosition);
    }
}

void wxMysqlPreparedStatement::DoSetParamBool(int nPosition, bool bValue)
{
    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        m_Statements[nIndex]->SetParam(nPosition, bValue);
    }
}

void wxMysqlPreparedStatement::DoSetParamInt(int nPosition, int nValue)
{
    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        m_Statements[nIndex]->SetParam(nPosition, nValue);
    }
}

void wxMysqlPreparedStatement::DoSetParamLongLong(int nPosition, long long nValue)
{
    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        m_Statements[nIndex]->SetParam(nPosition, nValue);
    }
}

void wxMysqlPreparedStatement::DoSetParamDouble(int nPosition, double dblValue)
{
    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        m_Statements[nIndex]->SetParam(nPosition, dblValue);
    }
}

void wxMysqlPreparedStatement::DoSetParamTime(int nPosition, const wxTimeSpan& timeValue)
{
    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        m_Statements[nIndex]->SetParam(nPosition, timeValue);
    }
}

void wxMysqlPreparedStatement::DoSetParamDate(int nPosition, const wxDateTime& dateValue)
{
    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        m_Statements[nIndex]->SetParam(nPosition, dateValue);
    }
}

void wxMysqlPreparedStatement::DoSetParamString(int nPosition, const wxString& strValue)
{
    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        m_Statements[nIndex]->SetParam(nPosition, strValue);
    }
}

void wxMysqlPreparedStatement::DoSetParamBlob(int nPosition, const void* pData, long nDataLength)
{
    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        m_Statements[nIndex]->SetParam(nPosition, pData, nDataLength);
    }
}

int wxMysqlPreparedStatement::DoGetParameterCount()
{
    auto start = m_Statements.begin();
    const auto stop = m_Statements.end();

    int nParameters = 0;
    while (start != stop)
    {
        nParameters += (*start)->GetParameterCount();
        ++start;
    }
    return nParameters;
}

int wxMysqlPreparedStatement::DoRunQuery()
{
    auto start = m_Statements.begin();
    const auto stop = m_Statements.end();

    int nRows = -1;
    while (start != stop)
    {
        nRows = (*start)->RunQuery();
        if ((*start)->GetErrorCode() != wxDATABASE_OK)
        {
            SetErrorCode((*start)->GetErrorCode());
            SetErrorMessage((*start)->GetErrorMessage());
            ThrowDatabaseException();
            return wxDATABASE_QUERY_RESULT_ERROR;
        }
        ++start;
    }
    return nRows;
}

wxDatabaseResultSet* wxMysqlPreparedStatement::DoRunQueryWithResults()
{
    if (!m_Statements.IsEmpty())
    {
        for (unsigned int i = 0; i < (m_Statements.size() - 1); i++)
        {
            wxMysqlPreparedStatementWrapper* pStatement = m_Statements[i];
            pStatement->RunQuery();
            if (pStatement->GetErrorCode() != wxDATABASE_OK)
            {
                SetErrorCode(pStatement->GetErrorCode());
                SetErrorMessage(pStatement->GetErrorMessage());
                ThrowDatabaseException();
                return nullptr;
            }
        }

        wxMysqlPreparedStatementWrapper* pLastStatement = m_Statements[m_Statements.size() - 1];
        wxDatabaseResultSet* pResults = pLastStatement->RunQueryWithResults();
        if (pLastStatement->GetErrorCode() != wxDATABASE_OK)
        {
            SetErrorCode(pLastStatement->GetErrorCode());
            SetErrorMessage(pLastStatement->GetErrorMessage());
            ThrowDatabaseException();
        }
        LogResultSetForCleanup(pResults);
        return pResults;
    }
    else
        return nullptr;
}

int wxMysqlPreparedStatement::FindStatementAndAdjustPositionIndex(int* pPosition)
{
    if (m_Statements.IsEmpty())
        return 0;

    // Go through all the elements in the vector
    // Get the number of parameters in each statement
    // Adjust the nPosition for the broken up statements
    for (unsigned int i = 0; i < m_Statements.size(); i++)
    {
        const int nParametersInThisStatement = m_Statements[i]->GetParameterCount();

        if (*pPosition > nParametersInThisStatement)
        {
            *pPosition -= nParametersInThisStatement;
            // Decrement the position indicator by the number of parameters in this statement
        }
        else
        {
            // We're in the correct statement, return the index
            return i;
        }
    }
    return -1;
}

#endif //wxUSE_DATABASE_MYSQL

#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_SQLITE

// ctor
wxSqlitePreparedStatement::wxSqlitePreparedStatement(sqlite3* pDatabase)
    : wxPreparedStatement()
{
    m_pDatabase = pDatabase;
}

wxSqlitePreparedStatement::wxSqlitePreparedStatement(sqlite3* pDatabase, sqlite3_stmt* pStatement)
    : wxPreparedStatement()
{
    m_pDatabase = pDatabase;
    m_Statements.push_back(pStatement);
}

wxSqlitePreparedStatement::wxSqlitePreparedStatement(sqlite3* pDatabase, const wxSqliteStatementVector& statements)
    : wxPreparedStatement()
{
    m_pDatabase = pDatabase;
    m_Statements = statements;
}

// dtor
wxSqlitePreparedStatement::~wxSqlitePreparedStatement()
{
    Close();
}

void wxSqlitePreparedStatement::Close()
{
    CloseResultSets();

    auto start = m_Statements.begin();
    const auto stop = m_Statements.end();
    while (start != stop)
    {
        if (*start != nullptr)
        {
            sqlite3_finalize(*start);
            *start = nullptr;
            //wxDELETE(*start);
        }
        ++start;
    }
    m_Statements.Clear();
}

/*
void SqlitePreparedStatement::AddPreparedStatement(CppSQLite3Statement* pStatement)
{
  m_Statements.push_back(pStatement);
}
*/
void wxSqlitePreparedStatement::AddPreparedStatement(sqlite3_stmt* pStatement)
{
    m_Statements.push_back(pStatement);
}

// get field
void wxSqlitePreparedStatement::DoSetParamInt(int nPosition, int nValue)
{
    ResetErrorCodes();

    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        sqlite3_reset(m_Statements[nIndex]);
        const int nReturn = sqlite3_bind_int(m_Statements[nIndex], nPosition, nValue);
        if (nReturn != SQLITE_OK)
        {
            SetErrorCode(wxSqliteDatabase::TranslateErrorCode(nReturn));
            SetErrorMessage(ConvertFromUnicodeStream(sqlite3_errmsg(m_pDatabase)));
            ThrowDatabaseException();
        }
    }
}

void wxSqlitePreparedStatement::DoSetParamLongLong(int nPosition, long long nValue)
{
    ResetErrorCodes();

    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        sqlite3_reset(m_Statements[nIndex]);
        const int nReturn = sqlite3_bind_int64(m_Statements[nIndex], nPosition, nValue);
        if (nReturn != SQLITE_OK)
        {
            SetErrorCode(wxSqliteDatabase::TranslateErrorCode(nReturn));
            SetErrorMessage(ConvertFromUnicodeStream(sqlite3_errmsg(m_pDatabase)));
            ThrowDatabaseException();
        }
    }
}

void wxSqlitePreparedStatement::DoSetParamDouble(int nPosition, double dblValue)
{
    ResetErrorCodes();

    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        sqlite3_reset(m_Statements[nIndex]);
        const int nReturn = sqlite3_bind_double(m_Statements[nIndex], nPosition, dblValue);
        if (nReturn != SQLITE_OK)
        {
            SetErrorCode(wxSqliteDatabase::TranslateErrorCode(nReturn));
            SetErrorMessage(ConvertFromUnicodeStream(sqlite3_errmsg(m_pDatabase)));
            ThrowDatabaseException();
        }
    }
}

void wxSqlitePreparedStatement::DoSetParamString(int nPosition, const wxString& strValue)
{
    ResetErrorCodes();

    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        sqlite3_reset(m_Statements[nIndex]);
        const wxCharBuffer valueBuffer = ConvertToUnicodeStream(strValue, "UTF-8");
        if (valueBuffer.length() > INT_MAX)
        {
            SetErrorCode(wxSqliteDatabase::TranslateErrorCode(SQLITE_TOOBIG));
            SetErrorMessage("SQLite text parameter exceeds the maximum length");
            ThrowDatabaseException();
        }
        const int nReturn = sqlite3_bind_text(m_Statements[nIndex], nPosition, valueBuffer,
                                             static_cast<int>(valueBuffer.length()), SQLITE_TRANSIENT);
        if (nReturn != SQLITE_OK)
        {
            SetErrorCode(wxSqliteDatabase::TranslateErrorCode(nReturn));
            SetErrorMessage(ConvertFromUnicodeStream(sqlite3_errmsg(m_pDatabase)));
            ThrowDatabaseException();
        }
    }
}

void wxSqlitePreparedStatement::DoSetParamNull(int nPosition)
{
    ResetErrorCodes();

    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        sqlite3_reset(m_Statements[nIndex]);
        const int nReturn = sqlite3_bind_null(m_Statements[nIndex], nPosition);
        if (nReturn != SQLITE_OK)
        {
            SetErrorCode(wxSqliteDatabase::TranslateErrorCode(nReturn));
            SetErrorMessage(ConvertFromUnicodeStream(sqlite3_errmsg(m_pDatabase)));
            ThrowDatabaseException();
        }
    }
}

void wxSqlitePreparedStatement::DoSetParamBlob(int nPosition, const void* pData, long nDataLength)
{
    ResetErrorCodes();

    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        sqlite3_reset(m_Statements[nIndex]);
        const int nReturn = sqlite3_bind_blob(m_Statements[nIndex], nPosition, pData, nDataLength,
                                              SQLITE_STATIC);
        if (nReturn != SQLITE_OK)
        {
            SetErrorCode(wxSqliteDatabase::TranslateErrorCode(nReturn));
            SetErrorMessage(ConvertFromUnicodeStream(sqlite3_errmsg(m_pDatabase)));
            ThrowDatabaseException();
        }
    }
}

void wxSqlitePreparedStatement::DoSetParamDate(int nPosition, const wxDateTime& dateValue)
{
    ResetErrorCodes();

    if (dateValue.IsValid())
    {
        const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
        if (nIndex > -1)
        {
            sqlite3_reset(m_Statements[nIndex]);
            const wxCharBuffer valueBuffer = ConvertToUnicodeStream(dateValue.Format(_("%Y-%m-%d %H:%M:%S")));
            const int nReturn = sqlite3_bind_text(m_Statements[nIndex], nPosition, valueBuffer, -1, SQLITE_TRANSIENT);
            if (nReturn != SQLITE_OK)
            {
                SetErrorCode(wxSqliteDatabase::TranslateErrorCode(nReturn));
                SetErrorMessage(ConvertFromUnicodeStream(sqlite3_errmsg(m_pDatabase)));
                ThrowDatabaseException();
            }
        }
    }
    else
    {
        const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
        if (nIndex > -1)
        {
            sqlite3_reset(m_Statements[nIndex]);
            const int nReturn = sqlite3_bind_null(m_Statements[nIndex], nPosition);
            if (nReturn != SQLITE_OK)
            {
                SetErrorCode(wxSqliteDatabase::TranslateErrorCode(nReturn));
                SetErrorMessage(ConvertFromUnicodeStream(sqlite3_errmsg(m_pDatabase)));
                ThrowDatabaseException();
            }
        }
    }
}

void wxSqlitePreparedStatement::DoSetParamBool(int nPosition, bool bValue)
{
    ResetErrorCodes();

    const int nIndex = FindStatementAndAdjustPositionIndex(&nPosition);
    if (nIndex > -1)
    {
        sqlite3_reset(m_Statements[nIndex]);
        const int nReturn = sqlite3_bind_int(m_Statements[nIndex], nPosition, (bValue ? 1 : 0));
        if (nReturn != SQLITE_OK)
        {
            SetErrorCode(wxSqliteDatabase::TranslateErrorCode(nReturn));
            SetErrorMessage(ConvertFromUnicodeStream(sqlite3_errmsg(m_pDatabase)));
            ThrowDatabaseException();
        }
    }
}

int wxSqlitePreparedStatement::DoGetParameterCount()
{
    ResetErrorCodes();

    int nReturn = 0;
    auto start = m_Statements.begin();
    const auto stop = m_Statements.end();
    while (start != stop)
    {
        nReturn += sqlite3_bind_parameter_count(*start);
        ++start;
    }
    return nReturn;
}

int wxSqlitePreparedStatement::DoRunQuery()
{
    ResetErrorCodes();

    auto start = m_Statements.begin();
    const auto stop = m_Statements.end();
    while (start != stop)
    {
        const int nReturn = sqlite3_step(*start);

        if (nReturn != SQLITE_ROW)
            sqlite3_reset(*start);

        if (nReturn != SQLITE_ROW && nReturn != SQLITE_DONE)
        {
            SetErrorCode(wxSqliteDatabase::TranslateErrorCode(nReturn));
            SetErrorMessage(ConvertFromUnicodeStream(sqlite3_errmsg(m_pDatabase)));
            ThrowDatabaseException();
            return wxDATABASE_QUERY_RESULT_ERROR;
        }
        ++start;
    }

    return sqlite3_changes(m_pDatabase);
}

wxDatabaseResultSet* wxSqlitePreparedStatement::DoRunQueryWithResults()
{
    ResetErrorCodes();

    if (m_Statements.size() > 1)
    {
        for (unsigned int i = 0; i < m_Statements.size() - 1; i++)
        {
            const int nReturn = sqlite3_step(m_Statements[i]);

            if (nReturn != SQLITE_ROW)
                sqlite3_reset(m_Statements[i]);

            if (nReturn != SQLITE_ROW && nReturn != SQLITE_DONE)
            {
                wxLogError(_("Error with RunQueryWithResults\n"));
                SetErrorCode(wxSqliteDatabase::TranslateErrorCode(nReturn));
                SetErrorMessage(ConvertFromUnicodeStream(sqlite3_errmsg(m_pDatabase)));
                ThrowDatabaseException();
                return nullptr;
            }
        }
    }
    // Work off the assumption that only the last statement will return result

    auto* pResultSet = new wxSqliteResultSet(this);
    if (pResultSet) pResultSet->SetEncoding(GetEncoding());

    LogResultSetForCleanup(pResultSet);
    return pResultSet;
}

int wxSqlitePreparedStatement::FindStatementAndAdjustPositionIndex(int* pPosition) const
{
    // Don't mess around if there's just one entry in the vector
    if (m_Statements.IsEmpty())
        return 0;

    // Go through all the elements in the vector
    // Get the number of parameters in each statement
    // Adjust the nPosition for the broken up statements
    for (unsigned int i = 0; i < m_Statements.size(); i++)
    {
        const int nParametersInThisStatement = sqlite3_bind_parameter_count(m_Statements[i]);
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

#endif //wxUSE_DATABASE_SQLITE

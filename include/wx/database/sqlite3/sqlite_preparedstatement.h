#ifndef _WX_DATABASE_SQLITE_PREPARED_STATEMENT_H_
#define _WX_DATABASE_SQLITE_PREPARED_STATEMENT_H_

WX_DEFINE_ARRAY_PTR(sqlite3_stmt*, wxSqliteStatementVector);

class wxDatabaseResultSet;

class wxSqlitePreparedStatement : public wxPreparedStatement
{
public:
    // ctor
    explicit wxSqlitePreparedStatement(sqlite3* pDatabase);
    wxSqlitePreparedStatement(sqlite3* pDatabase, sqlite3_stmt* pStatement);
    wxSqlitePreparedStatement(sqlite3* pDatabase, const wxSqliteStatementVector& statements);

    // dtor
    ~wxSqlitePreparedStatement() override;

    void Close() override;

    void AddPreparedStatement(sqlite3_stmt* pStatement);

    // get field
    void SetParamInt(int nPosition, int nValue) override;
    void SetParamDouble(int nPosition, double dblValue) override;
    void SetParamString(int nPosition, const wxString& strValue) override;
    void SetParamNull(int nPosition) override;
    void SetParamBlob(int nPosition, const void* pData, long nDataLength) override;
    void SetParamDate(int nPosition, const wxDateTime& dateValue) override;
    void SetParamBool(int nPosition, bool bValue) override;
    int GetParameterCount() override;

    int RunQuery() override;
    wxDatabaseResultSet* RunQueryWithResults() override;

    sqlite3_stmt* GetLastStatement() const
    {
        return !m_Statements.empty() ? m_Statements[m_Statements.size() - 1] : nullptr;
    }

private:
    int FindStatementAndAdjustPositionIndex(int* pPosition) const;

    sqlite3* m_pDatabase; // Database pointer needed for error messages
    wxSqliteStatementVector m_Statements;
};

#endif //_WX_DATABASE_SQLITE_PREPARED_STATEMENT_H_

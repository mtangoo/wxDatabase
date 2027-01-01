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

protected:
    void DoSetParamInt(int nPosition, int nValue) override;
    void DoSetParamLongLong(int nPosition, long long nValue) override;
    void DoSetParamDouble(int nPosition, double dblValue) override;
    void DoSetParamString(int nPosition, const wxString& strValue) override;
    void DoSetParamNull(int nPosition) override;
    void DoSetParamBlob(int nPosition, const void* pData, long nDataLength) override;
    void DoSetParamDate(int nPosition, const wxDateTime& dateValue) override;
    void DoSetParamBool(int nPosition, bool bValue) override;
    int DoGetParameterCount() override;

    int DoRunQuery() override;
    wxDatabaseResultSet* DoRunQueryWithResults() override;

public:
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

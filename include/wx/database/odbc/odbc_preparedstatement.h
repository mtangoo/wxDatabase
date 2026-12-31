#ifndef _WX_DATABASE_ODBC_PREPARED_STATEMENT_H_
#define _WX_DATABASE_ODBC_PREPARED_STATEMENT_H_

WX_DEFINE_ARRAY_PTR(SQLHSTMT, wxOdbcStatementVector);

WX_DEFINE_ARRAY_PTR(wxOdbcParameter*, ArrayOfOdbcParameters);

class wxDatabaseResultSet;

class wxOdbcPreparedStatement : public wxPreparedStatement
{
public:
    // ctor
    wxOdbcPreparedStatement(wxOdbcInterface* pInterface, SQLHENV sqlEnvHandle, SQLHDBC sqlHDBC);
    wxOdbcPreparedStatement(wxOdbcInterface* pInterface, SQLHENV sqlEnvHandle, SQLHDBC sqlHDBC,
                            SQLHSTMT sqlStatementHandle);
    wxOdbcPreparedStatement(wxOdbcInterface* pInterface, SQLHENV sqlEnvHandle, SQLHDBC sqlHDBC,
                            const wxOdbcStatementVector& statements);

    // dtor
    ~wxOdbcPreparedStatement() override;

    void Close() override;

    void AddPreparedStatement(SQLHSTMT pStatement);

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
    virtual wxDatabaseResultSet* RunQueryWithResults(bool bLogForCleanup);

    SQLHSTMT GetLastStatement() const { return (m_Statements.size() > 0) ? m_Statements[m_Statements.size() - 1] : nullptr; }
    void SetOneTimer(const bool bOneTimer = true) { m_bOneTimeStatement = bOneTimer; }

private:
    void InterpretErrorCodes(long nCode, SQLHSTMT stmth_ptr = nullptr);
    void FreeParameters();
    void BindParameters();
    void SetParam(int nPosition, wxOdbcParameter* pParameter);


    int FindStatementAndAdjustPositionIndex(int* pPosition);

    bool m_bOneTimeStatement;
    // Flag to indicate that statement ownership should be handed off to any generated OdbcResultSets
    SQLHENV m_sqlEnvHandle;
    SQLHDBC m_sqlHDBC;
    wxOdbcStatementVector m_Statements;

    ArrayOfOdbcParameters m_Parameters;
    wxOdbcInterface* m_pInterface;
};

#endif //_WX_DATABASE_ODBC_PREPARED_STATEMENT_H_

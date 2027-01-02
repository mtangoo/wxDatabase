#ifndef _WX_DATABASE_ODBC_H_
#define _WX_DATABASE_ODBC_H_

class wxOdbcInterface;

#define ERR_BUFFER_LEN 1024
#define ERR_STATE_LEN 10

class WXDLLIMPEXP_DATABASE wxOdbcDatabase : public wxDatabase
{
public:
    // ctor()
    wxOdbcDatabase();

    // dtor()
    ~wxOdbcDatabase() override;

    // open database
    virtual bool Open();
    bool Open(const wxString& strConnection) override;
    virtual bool Open(const wxString& strDSN, const wxString& strUser, const wxString& strPassword);
#if wxUSE_GUI
    virtual bool Open(const wxString& strConnection, bool bPromptForInfo, wxWindow* parent = nullptr);
#endif

    // close database
    bool Close() override;

    // Is the connection to the database open?
    bool IsOpen() override;

    // transaction support
    void BeginTransaction() override;
    void Commit() override;
    void RollBack() override;

    // query database
    int RunQuery(const wxString& strQuery, bool bParseQuery) override;
    wxDatabaseResultSet* RunQueryWithResults(const wxString& strQuery) override;

    // wxPreparedStatement support
    using wxDatabase::PrepareStatement;

protected:
    wxDatabaseDialect CallDialect() const override;
    wxPreparedStatement* DoPrepareCall(const wxString& sql) override;
    wxPreparedStatement* DoPrepareStatement(const wxString& strQuery) override;

public:
    // Database schema API contributed by M. Szeftel (author of wxActiveRecordGenerator)
    bool TableExists(const wxString& table) override;
    bool ViewExists(const wxString& view) override;
    wxArrayString GetTables() override;
    wxArrayString GetViews() override;
    wxArrayString GetColumns(const wxString& table) override;
    wxArrayString GetPKColumns(const wxString& table) override;

    static bool IsAvailable();

private:
    virtual wxPreparedStatement* PrepareStatement(const wxString& strQuery, bool bParseQuery);

    void* m_sqlEnvHandle;
    void* m_sqlHDBC;

    wxString m_strDSN;
    wxString m_strUser;
    wxString m_strPassword;

    wxString m_strConnection;
#if wxUSE_GUI
    bool m_bPrompt;
    wxWindow* m_pParent;
#endif

    bool m_bIsConnected;
    wxOdbcInterface* m_pInterface;

public:
    // error handling
    void InterpretErrorCodes(long nCode, void* stmth_ptr = nullptr);

    void* allocStmth();
};

#endif //_WX_DATABASE_ODBC_H_

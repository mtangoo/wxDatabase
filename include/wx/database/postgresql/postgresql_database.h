#ifndef _WX_DATABASE_POSTGRESQL_DATABASE_H_
#define _WX_DATABASE_POSTGRESQL_DATABASE_H_

struct pg_conn;

#ifndef DONT_USE_DYNAMIC_DATABASE_LINKING
class wxDynamicPostgresInterface;
#endif


class WXDLLIMPEXP_DATABASE wxPostgresDatabase : public wxDatabase
{
public:
    // Information that can be specified for a PostgreSQL database
    //  host or hostaddr
    //  port
    //  dbname
    //  user
    //  password
    // ctor
    wxPostgresDatabase();
    explicit wxPostgresDatabase(const wxString& strDatabase);
    wxPostgresDatabase(const wxString& strServer, const wxString& strDatabase);
    wxPostgresDatabase(const wxString& strDatabase, const wxString& strUser, const wxString& strPassword);
    wxPostgresDatabase(const wxString& strServer, const wxString& strDatabase, const wxString& strUser,
                       const wxString& strPassword);
    wxPostgresDatabase(const wxString& strServer, int nPort, const wxString& strDatabase, const wxString& strUser,
                       const wxString& strPassword);
    explicit wxPostgresDatabase(void* pDatabase) : m_pDatabase(static_cast<pg_conn*>(pDatabase)) {}

    // dtor
    ~wxPostgresDatabase() override;

    // open database
    virtual bool Open();
    bool Open(const wxString& strDatabase) override;
    virtual bool Open(const wxString& strServer, const wxString& strDatabase);
    virtual bool Open(const wxString& strDatabase, const wxString& strUser, const wxString& strPassword);
    virtual bool Open(const wxString& strServer, const wxString& strDatabase, const wxString& strUser,
                      const wxString& strPassword);
    virtual bool Open(const wxString& strServer, int nPort, const wxString& strDatabase, const wxString& strUser,
                      const wxString& strPassword);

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

protected:
    // wxPreparedStatement support
    wxDatabaseDialect ParameterDialect() const override { return wxDatabaseDialect::Postgresql; }
    wxPreparedStatement* DoPrepareStatement(const wxString& strQuery) override;

public:

    // Database schema API contributed by M. Szeftel (author of wxActiveRecordGenerator)
    bool TableExists(const wxString& table) override;
    bool ViewExists(const wxString& view) override;

    wxArrayString GetTables() override;
    wxArrayString GetTables(const wxString& schema) override;

    wxArrayString GetViews() override;
    wxArrayString GetViews(const wxString& schema) override;

    wxArrayString GetColumns(const wxString& table) override;
    wxArrayString GetColumns(const wxString& table, const wxString& schema) override;

    wxArrayString GetPKColumns(const wxString& table) override;
    wxArrayString GetPKColumns(const wxString& table, const wxString& schema) override;

    void SetPort(int nPort);

    static int TranslateErrorCode(int nCode);
    static bool IsAvailable();

private:
#ifndef DONT_USE_DYNAMIC_DATABASE_LINKING
    wxDynamicPostgresInterface* m_pInterface = nullptr;
#endif
    wxString m_strServer;
    wxString m_strDatabase;
    wxString m_strUser;
    wxString m_strPassword;
    wxString m_strPort;

    pg_conn* m_pDatabase = nullptr;
};

#endif //_WX_DATABASE_POSTGRESQL_DATABASE_H_

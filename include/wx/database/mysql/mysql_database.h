#ifndef _WX_DATABASE_MYSQL_DATABASE_H_
#define _WX_DATABASE_MYSQL_DATABASE_H_

#include <mysql.h>

#ifndef DONT_USE_DYNAMIC_DATABASE_LINKING
class wxMysqlDynamicInterface;
#endif

WX_DECLARE_VOIDPTR_HASH_MAP(void*, PointerLookupMap);

class WXDLLIMPEXP_DATABASE wxMysqlDatabase : public wxDatabase
{
public:
    // Information that can be specified for a MySQL database
    //  host or hostaddr
    //  port
    //  dbname
    //  user
    //  password
    // ctor
    wxMysqlDatabase();
    explicit wxMysqlDatabase(const wxString& strDatabase);
    wxMysqlDatabase(const wxString& strServer, const wxString& strDatabase);
    wxMysqlDatabase(const wxString& strDatabase, const wxString& strUser, const wxString& strPassword);
    wxMysqlDatabase(const wxString& strServer, const wxString& strDatabase, const wxString& strUser,
                    const wxString& strPassword);
    explicit wxMysqlDatabase(void* pDatabase) : m_pDatabase(static_cast<MYSQL*>(pDatabase)) {}

    // dtor
    ~wxMysqlDatabase() override;

    // open database
    bool Open(const wxString& strDatabase) override;
    virtual bool Open(const wxString& strServer, const wxString& strDatabase);
    virtual bool Open(const wxString& strDatabase, const wxString& strUser, const wxString& strPassword);
    virtual bool Open(const wxString& strServer, const wxString& strDatabase, const wxString& strUser,
                      const wxString& strPassword);

    // close database
    bool Close() override;

    //change database
    bool ChangeDatabase(const wxString& database) override;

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
    wxDatabaseDialect ParameterDialect() const override { return wxDatabaseDialect::Mysql; }
    wxPreparedStatement* DoPrepareStatement(const wxString& strQuery) override;

public:
    // Database schema API contributed by M. Szeftel (author of wxActiveRecordGenerator)
    bool TableExists(const wxString& table) override;
    bool ViewExists(const wxString& view) override;
    wxArrayString GetTables() override;
    wxArrayString GetViews() override;
    wxArrayString GetColumns(const wxString& table) override;
    wxArrayString GetPKColumns(const wxString& table) override;

    static int TranslateErrorCode(int nCode);
    static bool IsAvailable();

private:
    void InitDatabase();
    void ParseServerAndPort(const wxString& strServer);

#ifndef DONT_USE_DYNAMIC_DATABASE_LINKING
    wxMysqlDynamicInterface* m_pInterface = nullptr;
#endif
    wxString m_strServer;
    wxString m_strDatabase;
    wxString m_strUser;
    wxString m_strPassword;
    int m_iPort = 0;
    MYSQL* m_pDatabase = nullptr;

#if wxUSE_UNICODE
    PointerLookupMap m_ResultSets;
#endif
};

#endif //_WX_DATABASE_MYSQL_DATABASE_H_

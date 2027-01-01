#ifndef _WX_DATABASE_SQLITE_DATABASE_H_
#define _WX_DATABASE_SQLITE_DATABASE_H_

struct sqlite3;
class wxPreparedStatement;

class WXDLLIMPEXP_DATABASE wxSqliteDatabase : public wxDatabase
{
public:
    // ctor()
    wxSqliteDatabase();
    explicit wxSqliteDatabase(const wxString& strDatabase, bool mustExist = false);
    explicit wxSqliteDatabase(void* pDatabase) : m_pDatabase(static_cast<sqlite3*>(pDatabase)) {}

    // dtor()
    ~wxSqliteDatabase() override;

    // open database
    bool Open(const wxString& strDatabase) override;
    virtual bool Open(const wxString& strDatabase, bool mustExist);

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
    wxDatabaseDialect ParameterDialect() const override { return wxDatabaseDialect::Sqlite3; }
    wxPreparedStatement* DoPrepareStatement(const wxString& strQuery) override;

public:
    wxPreparedStatement* PrepareStatement(const wxString& strQuery, bool bLogForCleanup);

    // Database schema API contributed by M. Szeftel (author of wxActiveRecordGenerator)
    bool TableExists(const wxString& table) override;
    bool ViewExists(const wxString& view) override;
    wxArrayString GetTables() override;
    wxArrayString GetViews() override;
    wxArrayString GetColumns(const wxString& table) override;
    wxArrayString GetPKColumns(const wxString& table) override;

    static int TranslateErrorCode(int nCode);

private:
    sqlite3* m_pDatabase;
};

#endif //_WX_DATABASE_SQLITE_DATABASE_H_

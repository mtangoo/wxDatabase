#ifndef _WX_DATABASE_TDS_DATABASE_H_
#define _WX_DATABASE_TDS_DATABASE_H_

#include <config.h>
#include <freetds/tds.h>

class wxPreparedStatement;
class wxTdsDatabase;

WX_DECLARE_HASH_MAP(const TDSCONTEXT*, wxTdsDatabase*, wxPointerHash, wxPointerEqual, TdsContextToDatabaseLayerMap);

class WXDLLIMPEXP_DATABASE wxTdsDatabase : public wxDatabase
{
public:
    // ctor()
    wxTdsDatabase();
    wxTdsDatabase(const wxString& strFreeTDS, const wxString& strServer, const wxString& strDatabase,
                  const wxString& strUser, const wxString& strPassword, int nTdsVersion = TDS_80);

    // dtor()
    ~wxTdsDatabase() override;

    // open database
    bool Open(const wxString& strDatabase) override;

    bool Connect();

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
    wxDatabaseDialect ParameterDialect() const override { return wxDatabaseDialect::Tds; }
    wxPreparedStatement* DoPrepareStatement(const wxString& strQuery) override;

public:

    void SetFreeTDS(const wxString& strFreeTDS) { m_strFreeTDS = strFreeTDS; }
    void SetServer(const wxString& strServer) { m_strServer = strServer; }
    void SetDatabase(const wxString& strDatabase) { m_strDatabase = strDatabase; }
    void SetLogin(const wxString& strLogin) { m_strLogin = strLogin; }
    void SetPassword(const wxString& strPassword) { m_strPassword = strPassword; }
    void SetTdsVersion(const int nTdsVersion) { m_nTdsVersion = nTdsVersion; }

    enum
    {
        TDS_42 = 0,
        TDS_46,
        TDS_50,
        TDS_70,
        TDS_71,
        TDS_72,
        TDS_73,
        TDS_74,
        TDS_80
    };

    // Database schema API contributed by M. Szeftel (author of wxActiveRecordGenerator)
    bool TableExists(const wxString& table) override;
    bool ViewExists(const wxString& view) override;
    wxArrayString GetTables() override;
    wxArrayString GetViews() override;
    wxArrayString GetColumns(const wxString& table) override;
    wxArrayString GetPKColumns(const wxString& table) override;

    static wxTdsDatabase* LookupTdsLayer(const TDSCONTEXT* pContext);
    void SetError(int nCode, const wxString& strMessage);

    typedef struct
    {
        TDS_TINYINT has;
        TDS_INT ret;
    } status_t;

private:
    static int TranslateErrorCode(int nCode);
    void FreeAllocatedResultSets(status_t* status = nullptr) const;
    static void AddTdsLayer(const TDSCONTEXT* pContext, wxTdsDatabase* pLayer);
    static void RemoveTdsLayer(const TDSCONTEXT* pContext);

    TDSPARAMINFO* GetParameters(const wxString& strQuery) const;

    // Map of TDSCONTEXT* to wxTdsDatabase* to be used by the error handler
    static TdsContextToDatabaseLayerMap m_ContextLookupMap;

    wxString m_strFreeTDS;
    wxString m_strServer;
    wxString m_strDatabase;
    wxString m_strLogin;
    wxString m_strPassword;
    int m_nTdsVersion;

    TDSSOCKET* m_pDatabase;
    TDSLOGIN* m_pLogin;
    TDSCONTEXT* m_pContext;
};

#endif //_WX_DATABASE_TDS_DATABASE_H_

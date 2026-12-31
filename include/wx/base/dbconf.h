#ifndef _WX_MLBASE_DBLCONF_H_
#define _WX_MLBASE_DBLCONF_H_

#include <wx/fileconf.h>
#ifdef wxUSE_STREAMS
#include <wx/stream.h>
#endif

// std::
#include <vector>

class WXDLLIMPEXP_MLBASE wxDatabaseConfig : public wxConfigBase
{
public:
    explicit wxDatabaseConfig
    (
        const wxString& appName = wxEmptyString,
        const wxString& vendorName = wxEmptyString,
        const wxString& viewName = wxEmptyString,
        const wxString& settingsConf = wxEmptyString,
        long style = 0,
        const wxMBConv& conv = wxConvAuto()
    );
#ifdef wxUSE_STREAMS
    explicit wxDatabaseConfig
    (
        wxInputStream& inStream,
        const wxString& viewName = wxEmptyString,
        const wxMBConv& conv = wxConvAuto()
    );
#endif

    ~wxDatabaseConfig() override;

    void SetPath(const wxString& strPath) override;
    const wxString& GetPath() const override { return m_entry.path; }

    bool GetFirstGroup(wxString& str, long& lIndex) const override;
    bool GetNextGroup(wxString& str, long& lIndex) const override;
    bool GetFirstEntry(wxString& str, long& lIndex) const override;
    bool GetNextEntry(wxString& str, long& lIndex) const override;

    size_t GetNumberOfEntries(bool bRecursive = false) const override;
    size_t GetNumberOfGroups(bool bRecursive = false) const override;

    bool HasGroup(const wxString& strName) const override;
    bool HasEntry(const wxString& strName) const override;

    bool Flush(bool bCurrentOnly = false) override;

    bool RenameEntry(const wxString& oldName, const wxString& newName) override;
    bool RenameGroup(const wxString& oldName, const wxString& newName) override;

    bool DeleteEntry(const wxString& key, bool bGroupIfEmptyAlso = true) override;
    bool DeleteGroup(const wxString& key) override;
    bool DeleteAll() override;

protected:
    bool DoReadString(const wxString& key, wxString* pStr) const override;
    bool DoReadLong(const wxString& key, long* pl) const override;

    bool DoWriteString(const wxString& key, const wxString& szValue) override;
    bool DoWriteLong(const wxString& key, long lValue) override;
#if wxCHECK_VERSION(2, 9, 0) && wxUSE_BASE64
    bool DoReadBinary(const wxString& key, wxMemoryBuffer* buf) const override;
    bool DoWriteBinary(const wxString& key, const wxMemoryBuffer& buf) override;
#endif

private:
    typedef struct
    {
        long id;
        wxString name;
        wxString value;
        wxString path;
        bool isgroup;
    } dbentry;

    typedef std::vector<dbentry> dbentries;

    wxDatabaseConfig* m_self;

    void CleanUp();

#ifdef wxUSE_STREAMS
    bool LoadStream(wxInputStream& inStream, wxString* err = nullptr);
#endif

    wxDatabase* m_pDatabase;
    wxPreparedStatement* m_pStatementSqlAddEntry = nullptr;
    wxPreparedStatement* m_pStatementSqlDelEntry = nullptr;
    wxPreparedStatement* m_pStatementSqlEditEntry = nullptr;
    wxPreparedStatement* m_pStatementSqlFindEntries = nullptr;

    wxPreparedStatement* m_pStatementSqlDropAll = nullptr;

    wxPreparedStatement* PrepareStatement(const wxString& strQuery);
    wxPreparedStatement* ExecuteStatement(wxPreparedStatement* pStatement, dbentries* pEntries = nullptr);

    static void DatabaseErrorCheck(wxDatabaseErrorReporter* reporter);
    static void ProcessException(const wxDatabaseException& e, bool fail = true);

    static void SetRootPath(dbentry& entry);

    bool FindEntries(const wxString& nameORpath, dbentries& entries);
    bool AddEntry(const dbentry& parent, const wxString& name, const wxString* value = nullptr) const;
    bool WriteEntry(const dbentry& entry, const wxString& name, const wxString& value) const;

    dbentry m_entry;
    wxString m_viewName;
    wxString m_settingsConf;

    void GetChildren(const dbentry& parent, dbentries* groups = nullptr, dbentries* entries = nullptr,
                     bool recursive = false) const;

    // following used to optimize/cache calls to Get[First|Next][Entry|Group]
    dbentries m_groups;
    dbentries m_entries;

    wxDECLARE_NO_COPY_CLASS(wxDatabaseConfig);
    wxDECLARE_ABSTRACT_CLASS(wxDatabaseConfig);
};

#endif //_WX_MLBASE_DBLCONF_H_

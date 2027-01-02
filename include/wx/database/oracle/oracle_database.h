#pragma once

#include "wx/database/wxprec.h"

class WXDLLIMPEXP_DATABASE wxOracleDatabase : public wxDatabase
{
public:
    wxOracleDatabase() = default;
    ~wxOracleDatabase() override;
    bool Open(const wxString& database) override;
    bool Open(const wxString& database, const wxString& user, const wxString& password,
              const wxString& libraryPath = wxString());
    bool Close() override;
    bool IsOpen() override;
    void BeginTransaction() override;
    void Commit() override;
    void RollBack() override;
    using wxDatabase::RunQuery;
    int RunQuery(const wxString&, bool) override;
    wxDatabaseResultSet* RunQueryWithResults(const wxString&) override;

protected:
    wxDatabaseDialect ParameterDialect() const override { return wxDatabaseDialect::Oracle; }
    wxPreparedStatement* DoPrepareStatement(const wxString&) override;

public:
    bool TableExists(const wxString&) override;
    bool ViewExists(const wxString&) override;
    wxArrayString GetTables() override;
    wxArrayString GetTables(const wxString&) override;
    wxArrayString GetViews() override;
    wxArrayString GetViews(const wxString&) override;
    wxArrayString GetColumns(const wxString&) override;
    wxArrayString GetColumns(const wxString&, const wxString&) override;
    wxArrayString GetPKColumns(const wxString&) override;
    wxArrayString GetPKColumns(const wxString&, const wxString&) override;

private:
    struct Session;
    Session* session = nullptr;
    bool Check(int status);
    wxPreparedStatement* NewStatement(const wxString& sql);
    wxArrayString Catalog(const wxString& sql, const wxString& schema,
                          const wxString* table = nullptr);
    wxDECLARE_NO_COPY_CLASS(wxOracleDatabase);
};

#ifndef _WX_DATABASE_PREPARED_STATEMENT_H_
#define _WX_DATABASE_PREPARED_STATEMENT_H_

#include "wx/database/private/parameter_map.h"
WX_DECLARE_HASH_SET(wxDatabaseResultSet*, wxPointerHash, wxPointerEqual, StatementResultSetHashSet);

class WXDLLIMPEXP_DATABASE wxPreparedStatement :
        public wxDatabaseErrorReporter,
        public wxDatabaseStringConverter
{
public:
    /// Constructor
    wxPreparedStatement() = default;

    /// Destructor
    ~wxPreparedStatement() override;

    /// Close the result set (call wxDatabase::ClosePreparedStatement() instead on the statement)
    virtual void Close() = 0;

    void SetParamInt(int position, int nValue);
    void SetParamInt(const wxString& name, int nValue);
    void SetParamLongLong(int position, long long nValue);
    void SetParamLongLong(const wxString& name, long long nValue);
    void SetParamDouble(int position, double dblValue);
    void SetParamDouble(const wxString& name, double dblValue);
    void SetParamString(int position, const wxString& strValue);
    void SetParamString(const wxString& name, const wxString& strValue);
    void SetParamNull(int position);
    void SetParamNull(const wxString& name);
    void SetParamBlob(int position, const wxMemoryBuffer& buffer);
    void SetParamBlob(const wxString& name, const wxMemoryBuffer& buffer);
    void SetParamBlob(int position, const void* pData, long nDataLength);
    void SetParamBlob(const wxString& name, const void* pData, long nDataLength);
    void SetParamDate(int position, const wxDateTime& dateValue);
    void SetParamDate(const wxString& name, const wxDateTime& dateValue);
    void SetParamDateTime(int position, const wxDateTime& dateValue);
    void SetParamDateTime(const wxString& name, const wxDateTime& dateValue);
    void SetParamBool(int position, bool bValue);
    void SetParamBool(const wxString& name, bool bValue);

    int GetParameterCount();
    int GetPlaceholderCount();
    bool HasParameter(const wxString& name) const;
    int GetParameterIndex(const wxString& name) const;
    void SetStrictBinding(bool strict = true) { m_strict = strict; }

    int RunQuery();
    wxDatabaseResultSet* RunQueryWithResults();

    // function names more consistent with JDBC and wxSQLite3
    // these just provide wrappers for existing functions
    /// See RunQuery
    int ExecuteUpdate() { return RunQuery(); }
    /// See RunQueryWithResults
    wxDatabaseResultSet* ExecuteQuery() { return RunQueryWithResults(); }

    /// Close a result set returned by the database or a prepared statement previously
    virtual bool CloseResultSet(wxDatabaseResultSet* pResultSet);

protected:
    virtual void DoSetParamLongLong(int position, long long value);
    virtual void DoSetParamDateTime(int position, const wxDateTime& value);
    virtual void DoSetParamInt(int position, int nValue) = 0;
    virtual void DoSetParamDouble(int position, double dblValue) = 0;
    virtual void DoSetParamString(int position, const wxString& strValue) = 0;
    virtual void DoSetParamNull(int position) = 0;
    virtual void DoSetParamBlob(int position, const void* pData, long nDataLength) = 0;
    virtual void DoSetParamDate(int position, const wxDateTime& dateValue) = 0;
    virtual void DoSetParamBool(int position, bool bValue) = 0;
    virtual int DoGetParameterCount() = 0;
    virtual int DoRunQuery() = 0;
    virtual wxDatabaseResultSet* DoRunQueryWithResults() = 0;

    /// Close all result set objects that have been generated but not yet closed
    void CloseResultSets();
    /// Add result set object pointer to the list for "garbage collection"
    void LogResultSetForCleanup(wxDatabaseResultSet* pResultSet) { m_ResultSets.insert(pResultSet); }

private:
    friend class wxDatabase;
    wxDatabaseParameterMap m_parameters;
    bool m_strict = false;
    bool CheckBindings();
    void ParameterError(const wxString& message);
    template<typename F> void Bind(int position, F apply);

    StatementResultSetHashSet m_ResultSets;
};

#endif //_WX_DATABASE_PREPARED_STATEMENT_H_

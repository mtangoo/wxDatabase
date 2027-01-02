#ifndef _WX_DATABASE_PREPARED_STATEMENT_H_
#define _WX_DATABASE_PREPARED_STATEMENT_H_

#include <bignum/decimal.hpp>
#include "wx/database/private/parameter_map.h"
WX_DECLARE_HASH_SET(wxDatabaseResultSet*, wxPointerHash, wxPointerEqual, StatementResultSetHashSet);

// Shared by statements and driver parameters so both expose the same PARAM_* names.
// These identifiers are internal to wxDatabase. Drivers map them to native SQL types.
struct wxDatabaseParameterTypes
{
    enum ParameterType : int
    {
        PARAM_NULL = 0,
        PARAM_BOOL,
        PARAM_INT,
        PARAM_LONG,
        PARAM_LONG_LONG,
        PARAM_DOUBLE,
        PARAM_DECIMAL,
        PARAM_TIME,
        PARAM_DATE,
        PARAM_DATETIME,
        PARAM_STRING,
        PARAM_BLOB
    };
};

struct wxCallParameter
{
    enum class Mode { In, Out, InOut };

    wxString name;
    wxString sqlType;
    Mode mode;
    int inputIndex; // 1-based, zero for OUT
};

struct wxCallInfo
{
    wxString name;
    wxString returnType;
    bool isFunction = false;
    bool returnsTable = false;
    std::vector<wxCallParameter> parameters;
};

class WXDLLIMPEXP_DATABASE wxPreparedStatement :
        public wxDatabaseParameterTypes,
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

    void SetParamNull(int position);
    void SetParamNull(const wxString& name);
    void SetParamBool(int position, bool bValue);
    void SetParamBool(const wxString& name, bool bValue);
    void SetParamInt(int position, int nValue);
    void SetParamInt(const wxString& name, int nValue);
    void SetParamLong(int position, long value);
    void SetParamLong(const wxString& name, long value);
    void SetParamLongLong(int position, long long nValue);
    void SetParamLongLong(const wxString& name, long long nValue);
    void SetParamDouble(int position, double dblValue);
    void SetParamDouble(const wxString& name, double dblValue);
    /// Bind a decimal without conversion through floating point.
    void SetParamDecimal(int position, const bignum::decimal& value);
    void SetParamDecimal(const wxString& name, const bignum::decimal& value);
    /// Bind a time of day in [00:00:00.000, 24:00:00.000).
    void SetParamTime(int position, const wxTimeSpan& value);
    void SetParamTime(const wxString& name, const wxTimeSpan& value);
    void SetParamDate(int position, const wxDateTime& dateValue);
    void SetParamDate(const wxString& name, const wxDateTime& dateValue);
    void SetParamDateTime(int position, const wxDateTime& dateValue);
    void SetParamDateTime(const wxString& name, const wxDateTime& dateValue);
    void SetParamString(int position, const wxString& strValue);
    void SetParamString(const wxString& name, const wxString& strValue);
    void SetParamBlob(int position, const wxMemoryBuffer& buffer);
    void SetParamBlob(const wxString& name, const wxMemoryBuffer& buffer);
    void SetParamBlob(int position, const void* pData, long nDataLength);
    void SetParamBlob(const wxString& name, const void* pData, long nDataLength);

    /// Valid until CloseStatement. Null for ordinary prepared statements.
    const wxCallInfo* GetCallInfo() const { return m_call.name.empty() ? nullptr : &m_call; }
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
    virtual void DoSetParamNull(int position) = 0;
    virtual void DoSetParamBool(int position, bool bValue) = 0;
    virtual void DoSetParamInt(int position, int nValue) = 0;
    virtual void DoSetParamLongLong(int position, long long value);
    virtual void DoSetParamDouble(int position, double dblValue) = 0;
    virtual void DoSetParamDecimal(int position, const std::string& text);
    virtual void DoSetParamTime(int position, const wxTimeSpan& value);
    virtual void DoSetParamDate(int position, const wxDateTime& dateValue) = 0;
    virtual void DoSetParamDateTime(int position, const wxDateTime& value);
    virtual void DoSetParamString(int position, const wxString& strValue) = 0;
    virtual void DoSetParamBlob(int position, const void* pData, long nDataLength) = 0;
    virtual int DoGetParameterCount() = 0;
    virtual int DoRunQuery() = 0;
    virtual wxDatabaseResultSet* DoRunQueryWithResults() = 0;

    /// Close all result set objects that have been generated but not yet closed
    void CloseResultSets();
    /// Add result set object pointer to the list for "garbage collection"
    void LogResultSetForCleanup(wxDatabaseResultSet* pResultSet) { m_ResultSets.insert(pResultSet); }

private:
    friend class wxDatabase;
    wxCallInfo m_call;
    wxDatabaseParameterMap m_parameters;
    bool m_strict = false;
    bool CheckBindings();
    void ParameterError(const wxString& message);
    template <typename F>
    void Bind(int position, F apply);

    StatementResultSetHashSet m_ResultSets;
};

#endif //_WX_DATABASE_PREPARED_STATEMENT_H_

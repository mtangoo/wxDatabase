#ifndef _WX_DATABASE_H_
#define _WX_DATABASE_H_

#include <bignum/decimal.hpp>
#include "wx/config.h"
#include "wx/database/private/parameter_map.h"

using wxArrayBool = wxBaseArray<bool>;
using wxArrayLongLong = wxBaseArray<long long>;
using wxArrayDecimal = wxBaseArray<bignum::decimal>;
using wxArrayTimeSpan = wxBaseArray<wxTimeSpan>;
using wxArrayDateTime = wxBaseArray<wxDateTime>;

WX_DECLARE_HASH_SET(wxResultSet*, wxPointerHash, wxPointerEqual, wxResultSetHashSet);

WX_DECLARE_HASH_SET(wxPreparedStatement*, wxPointerHash, wxPointerEqual, wxStatementHashSet);

class WXDLLIMPEXP_DATABASE wxDatabase :
        public wxDatabaseErrorReporter,
        public wxDatabaseStringConverter
{
public:
    /// Constructor
    wxDatabase() = default;

    /// Destructor
    ~wxDatabase() override;

    /// Open database
    virtual bool Open(const wxString& strDatabase) = 0;

    /***
     * Causes the database specified by db to become the default (current) database on the connection
     * If unimplemented just return false (Equivalent to unsuccessful operation)
     */
    virtual bool ChangeDatabase(const wxString& database) { return false; }

    /// close database
    virtual bool Close() = 0;

    /// Is the connection to the database open?
    virtual bool IsOpen() = 0;

    // transaction support
    /// Begin a transaction
    virtual void BeginTransaction() = 0;
    /// Commit the current transaction
    virtual void Commit() = 0;
    /// Rollback the current transaction
    virtual void RollBack() = 0;

    // query database
    /// Run an insert, update, or delete query on the database
    virtual int RunQuery(const wxString& strQuery);
    /// Run an insert, update, or delete query on the database
    virtual int RunQuery(const wxString& strQuery, bool bParseQueries) = 0;
    /// Run a select query on the database
    virtual wxResultSet* RunQueryWithResults(const wxString& strQuery) = 0;

    /// Close a result set returned by the database or a prepared statement previously
    virtual bool CloseResultSet(wxResultSet* pResultSet);

    // wxPreparedStatement support
    /// Resolve a unique routine by name. Bind IN and INOUT arguments in declaration order.
    wxPreparedStatement* PrepareCall(const wxString& procName);
    /// Prepare a SQL statement which can be reused with different parameters
    wxPreparedStatement* PrepareStatement(const wxString& strQuery);
    /// Bypass portable parameter mapping for driver-specific SQL.
    wxPreparedStatement* PrepareNativeStatement(const wxString& sql) { return DoPrepareStatement(sql); }
    /// Close a prepared statement previously prepared by the database
    virtual bool CloseStatement(wxPreparedStatement* pStatement);

    // function names more consistent with JDBC and wxSQLite3
    // these just provide wrappers for existing functions
    /// See RunQuery
    int ExecuteUpdate(const wxString& strQuery) { return RunQuery(strQuery); }
    /// See RunQueryWithResults
    wxResultSet* ExecuteQuery(const wxString& strQuery) { return RunQueryWithResults(strQuery); }

    // Database schema API contributed by M. Szeftel (author of wxActiveRecordGenerator)
    /// Check for the existence of a table by name
    virtual bool TableExists(const wxString& table) = 0;
    /// Check for the existence of a view by name
    virtual bool ViewExists(const wxString& view) = 0;
    /// Retrieve all table names
    virtual wxArrayString GetTables() = 0;
    virtual wxArrayString GetTables(const wxString& schema) { return wxArrayString(); }
    /// Retrieve all view names
    virtual wxArrayString GetViews() = 0;
    virtual wxArrayString GetViews(const wxString& schema) { return wxArrayString(); }
    /// Retrieve all column names for a table
    virtual wxArrayString GetColumns(const wxString& table) = 0;
    virtual wxArrayString GetColumns(const wxString& table, const wxString& schema) { return wxArrayString(); }
    ///get Primary keys column names
    virtual wxArrayString GetPKColumns(const wxString& table) = 0;
    virtual wxArrayString GetPKColumns(const wxString& table, const wxString& schema) { return wxArrayString(); }

    /// Fields are one-based and default to the first column. Single-value queries
    /// report wxDATABASE_NO_ROWS_FOUND for zero rows and wxDATABASE_NON_UNIQUE_RESULTSET
    /// for multiple rows unless bRequireUniqueResult is false.
    /// Time is elapsed time since midnight, Date discards the time, and DateTime keeps both.
    virtual bool GetSingleResultBool(const wxString& strSQL, int nField = 1,
                                     bool bRequireUniqueResult = true);
    virtual bool GetSingleResultBool(const wxString& strSQL, const wxString& strField,
                                     bool bRequireUniqueResult = true);

    virtual int GetSingleResultInt(const wxString& strSQL, int nField = 1,
                                   bool bRequireUniqueResult = true);
    virtual int GetSingleResultInt(const wxString& strSQL, const wxString& strField,
                                   bool bRequireUniqueResult = true);

    virtual long GetSingleResultLong(const wxString& strSQL, int nField = 1,
                                     bool bRequireUniqueResult = true);
    virtual long GetSingleResultLong(const wxString& strSQL, const wxString& strField,
                                     bool bRequireUniqueResult = true);

    virtual long long GetSingleResultLongLong(const wxString& strSQL, int nField = 1,
                                              bool bRequireUniqueResult = true);
    virtual long long GetSingleResultLongLong(const wxString& strSQL, const wxString& strField,
                                              bool bRequireUniqueResult = true);

    virtual double GetSingleResultDouble(const wxString& strSQL, int nField = 1,
                                         bool bRequireUniqueResult = true);
    virtual double GetSingleResultDouble(const wxString& strSQL, const wxString& strField,
                                         bool bRequireUniqueResult = true);

    virtual bignum::decimal GetSingleResultDecimal(const wxString& strSQL, int nField = 1,
                                                   bool bRequireUniqueResult = true);
    virtual bignum::decimal GetSingleResultDecimal(const wxString& strSQL, const wxString& strField,
                                                   bool bRequireUniqueResult = true);

    virtual wxTimeSpan GetSingleResultTime(const wxString& strSQL, int nField = 1,
                                           bool bRequireUniqueResult = true);
    virtual wxTimeSpan GetSingleResultTime(const wxString& strSQL, const wxString& strField,
                                           bool bRequireUniqueResult = true);

    virtual wxDateTime GetSingleResultDate(const wxString& strSQL, int nField = 1,
                                           bool bRequireUniqueResult = true);
    virtual wxDateTime GetSingleResultDate(const wxString& strSQL, const wxString& strField,
                                           bool bRequireUniqueResult = true);

    virtual wxDateTime GetSingleResultDateTime(const wxString& strSQL, int nField = 1,
                                               bool bRequireUniqueResult = true);
    virtual wxDateTime GetSingleResultDateTime(const wxString& strSQL, const wxString& strField,
                                               bool bRequireUniqueResult = true);

    virtual wxString GetSingleResultString(const wxString& strSQL, int nField = 1,
                                           bool bRequireUniqueResult = true);
    virtual wxString GetSingleResultString(const wxString& strSQL, const wxString& strField,
                                           bool bRequireUniqueResult = true);

    virtual void* GetSingleResultBlob(const wxString& strSQL, wxMemoryBuffer& buffer, int nField = 1,
                                      bool bRequireUniqueResult = true);
    virtual void* GetSingleResultBlob(const wxString& strSQL, int nField, wxMemoryBuffer& buffer,
                                      bool bRequireUniqueResult = true);
    virtual void* GetSingleResultBlob(const wxString& strSQL, const wxString& strField, wxMemoryBuffer& buffer,
                                      bool bRequireUniqueResult = true);

    /// Return one value per row in query order, or an empty array for zero rows.
    virtual wxArrayBool GetResultsArrayBool(const wxString& strSQL, int nField = 1);
    virtual wxArrayBool GetResultsArrayBool(const wxString& strSQL, const wxString& strField);

    virtual wxArrayInt GetResultsArrayInt(const wxString& strSQL, int nField = 1);
    virtual wxArrayInt GetResultsArrayInt(const wxString& strSQL, const wxString& strField);

    virtual wxArrayLong GetResultsArrayLong(const wxString& strSQL, int nField = 1);
    virtual wxArrayLong GetResultsArrayLong(const wxString& strSQL, const wxString& strField);

    virtual wxArrayLongLong GetResultsArrayLongLong(const wxString& strSQL, int nField = 1);
    virtual wxArrayLongLong GetResultsArrayLongLong(const wxString& strSQL, const wxString& strField);

    virtual wxArrayDouble GetResultsArrayDouble(const wxString& strSQL, int nField = 1);
    virtual wxArrayDouble GetResultsArrayDouble(const wxString& strSQL, const wxString& strField);

    virtual wxArrayDecimal GetResultsArrayDecimal(const wxString& strSQL, int nField = 1);
    virtual wxArrayDecimal GetResultsArrayDecimal(const wxString& strSQL, const wxString& strField);

    virtual wxArrayTimeSpan GetResultsArrayTime(const wxString& strSQL, int nField = 1);
    virtual wxArrayTimeSpan GetResultsArrayTime(const wxString& strSQL, const wxString& strField);

    virtual wxArrayDateTime GetResultsArrayDate(const wxString& strSQL, int nField = 1);
    virtual wxArrayDateTime GetResultsArrayDate(const wxString& strSQL, const wxString& strField);

    virtual wxArrayDateTime GetResultsArrayDateTime(const wxString& strSQL, int nField = 1);
    virtual wxArrayDateTime GetResultsArrayDateTime(const wxString& strSQL, const wxString& strField);

    virtual wxArrayString GetResultsArrayString(const wxString& strSQL, int nField = 1);
    virtual wxArrayString GetResultsArrayString(const wxString& strSQL, const wxString& strField);

    /// Close all result set objects that have been generated but not yet closed
    void CloseResultSets();
    /// Close all prepared statement objects that have been generated but not yet closed
    void CloseStatements();

    /**
      Get a descriptive name for the type of database
    */
    const wxString& GetTypeName() { return m_typeName; }
    /**
      Is the connection via ODBC
    */
    bool IsViaODBC() const { return m_isViaODBC; }
    /**
      Get the library path required by the database
    */
    const wxString& GetLibraryPath() { return m_libraryPath; }
    /**
      Get an instance of the first valid database specified in config.
    */
    static wxDatabase* GetDatabase(wxConfigBase& config, wxString* err = nullptr, const wxString& path = "/");

private:
#if wxUSE_DATABASE_ODBC
    static wxDatabase* GetOdbcDatabase(wxConfigBase& config, wxString* err = nullptr);
#endif
#if wxUSE_DATABASE_SQLITE
    static wxDatabase* GetSqliteDatabase(wxConfigBase& config, wxString* err = nullptr);
#endif
#if wxUSE_DATABASE_TDS
    static wxDatabase* GetTdsDatabase(wxConfigBase& config, wxString* err = nullptr);
#endif
#if wxUSE_DATABASE_MYSQL
    static wxDatabase* GetMysqlDatabase(wxConfigBase& config, wxString* err = nullptr);
#endif
#if wxUSE_DATABASE_POSTGRESQL
    static wxDatabase* GetPostgresDatabase(wxConfigBase& config, wxString* err = nullptr);
#endif
#if wxUSE_DATABASE_ORACLE
    static wxDatabase* GetOracleDatabase(wxConfigBase& config, wxString* err = nullptr);
#endif

protected:
    virtual wxPreparedStatement* DoPrepareStatement(const wxString& sql) = 0;
    virtual wxDatabaseDialect CallDialect() const { return ParameterDialect(); }
    virtual wxPreparedStatement* DoPrepareCall(const wxString& sql) { return DoPrepareStatement(sql); }
    virtual wxDatabaseDialect ParameterDialect() const { return wxDatabaseDialect::Generic; }
    /// Add result set object pointer to the list for "garbage collection"
    void LogResultSetForCleanup(wxResultSet* pResultSet) { m_ResultSets.insert(pResultSet); }
    /// Add prepared statement object pointer to the list for "garbage collection"
    void LogStatementForCleanup(wxPreparedStatement* pStatement) { m_Statements.insert(pStatement); }

private:
    template <typename T, typename Reader>
    T ReadSingle(const wxString& sql, bool unique, T fallback, Reader read);

    template <typename Array, typename Reader>
    Array ReadArray(const wxString& sql, Reader read);

    wxResultSetHashSet m_ResultSets;
    wxStatementHashSet m_Statements;
    wxString m_typeName{wxEmptyString};
    bool m_isViaODBC{false};
    wxString m_libraryPath{wxEmptyString};
};

#endif //_WX_DATABASE_H_

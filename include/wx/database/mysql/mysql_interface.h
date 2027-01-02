#ifndef _WX_DATABASE_MYSQL_INTERFACES_H_
#define _WX_DATABASE_MYSQL_INTERFACES_H_

#include <wx/dynlib.h>

#if !defined(MARIADB_BASE_VERSION) && !defined(MARIADB_VERSION_ID) && \
MYSQL_VERSION_ID >= 80001 && MYSQL_VERSION_ID != 80002
typedef bool my_bool;
#endif

typedef void (STDCALL *MysqlServerEndType)();
typedef MYSQL* (STDCALL *MysqlInitType)(MYSQL*);
typedef MYSQL* (STDCALL *MysqlRealConnectType)(
    MYSQL*, const char*, const char*, const char*, const char*, unsigned int, const char*, unsigned long);
typedef int (STDCALL *MysqlSetCharacterSetType)(MYSQL*, const char*);
typedef int (STDCALL *MysqlRealQueryType)(MYSQL*, const char*, unsigned long);
typedef const char* (STDCALL *MysqlErrorType)(MYSQL*);
typedef unsigned int (STDCALL *MysqlErrnoType)(MYSQL*);
typedef void (STDCALL *MysqlCloseType)(MYSQL*);
typedef my_bool (STDCALL *MysqlAutoCommitType)(MYSQL*, my_bool);
typedef my_bool (STDCALL *MysqlCommitType)(MYSQL*);
typedef my_bool (STDCALL *MysqlRollbackType)(MYSQL*);
typedef int (STDCALL *MysqlQueryType)(MYSQL*, const char*);
typedef my_ulonglong (STDCALL *MysqlAffectedRowsType)(MYSQL*);
typedef MYSQL_STMT* (STDCALL *MysqlStmtInitType)(MYSQL*);
typedef int (STDCALL *MysqlStmtPrepareType)(MYSQL_STMT*, const char*, unsigned long);
typedef int (STDCALL *MysqlStmtExecuteType)(MYSQL_STMT*);
typedef const char* (STDCALL *MysqlStmtErrorType)(MYSQL_STMT*);
typedef unsigned int (STDCALL *MysqlStmtErrnoType)(MYSQL_STMT*);
typedef my_bool (STDCALL *MysqlStmtFreeResultType)(MYSQL_STMT*);
typedef my_bool (STDCALL *MysqlStmtCloseType)(MYSQL_STMT*);
typedef MYSQL_RES* (STDCALL *MysqlListTablesType)(MYSQL*, const char*);

typedef MYSQL_ROW (STDCALL *MysqlFetchRowType)(MYSQL_RES*);
typedef MYSQL_FIELD* (STDCALL *MysqlFetchFieldType)(MYSQL_RES*);

typedef void (STDCALL *MysqlFreeResultType)(MYSQL_RES*);
typedef unsigned long (STDCALL *MysqlGetServerVersionType)(MYSQL*);
typedef MYSQL_RES* (STDCALL *MysqlStmtResultMetadataType)(MYSQL_STMT*);
typedef unsigned int (STDCALL *MysqlNumFieldsType)(MYSQL_RES*);
typedef unsigned long (STDCALL *MysqlStmtParamCountType)(MYSQL_STMT*);
typedef my_bool (STDCALL *MysqlStmtBindParamType)(MYSQL_STMT*, MYSQL_BIND*);
typedef int (STDCALL *MysqlStmtNextResultType)(MYSQL_STMT*);
typedef int (STDCALL *MysqlStmtFetchType)(MYSQL_STMT*);
typedef my_bool (STDCALL *MysqlStmtBindResultType)(MYSQL_STMT*, MYSQL_BIND*);
typedef int (STDCALL *MysqlSelectDatabaseType)(MYSQL* mysql, const char* db);
typedef int (STDCALL *MysqlStmtAffectedRows)(MYSQL_STMT*);


class wxMysqlDynamicInterface
{
public:
    wxMysqlDynamicInterface() = default;

    bool Init();

    MysqlServerEndType GetMysqlServerEnd() const { return m_pMysqlServerEnd; }
    MysqlInitType GetMysqlInit() const { return m_pMysqlInit; }
    MysqlRealConnectType GetMysqlRealConnect() const { return m_pMysqlRealConnect; }
    MysqlSetCharacterSetType GetMysqlSetCharacterSet() const { return m_pMysqlSetCharacterSet; }
    MysqlRealQueryType GetMysqlRealQuery() const { return m_pMysqlRealQuery; }
    MysqlErrorType GetMysqlError() const { return m_pMysqlError; }
    MysqlErrnoType GetMysqlErrno() const { return m_pMysqlErrno; }
    MysqlCloseType GetMysqlClose() const { return m_pMysqlClose; }
    MysqlAutoCommitType GetMysqlAutoCommit() const { return m_pMysqlAutoCommit; }
    MysqlCommitType GetMysqlCommit() const { return m_pMysqlCommit; }
    MysqlRollbackType GetMysqlRollback() const { return m_pMysqlRollback; }
    MysqlQueryType GetMysqlQuery() const { return m_pMysqlQuery; }
    MysqlAffectedRowsType GetMysqlAffectedRows() const { return m_pMysqlAffectedRows; }
    MysqlStmtAffectedRows GetMysqlStmtAffectedRows() const { return m_pMysqlStmtAffectedRows; }
    MysqlStmtInitType GetMysqlStmtInit() const { return m_pMysqlStmtInit; }
    MysqlStmtPrepareType GetMysqlStmtPrepare() const { return m_pMysqlStmtPrepare; }
    MysqlStmtExecuteType GetMysqlStmtExecute() const { return m_pMysqlStmtExecute; }
    MysqlStmtErrorType GetMysqlStmtError() const { return m_pMysqlStmtError; }
    MysqlStmtErrnoType GetMysqlStmtErrno() const { return m_pMysqlStmtErrno; }
    MysqlStmtFreeResultType GetMysqlStmtFreeResult() const { return m_pMysqlStmtFreeResult; }
    MysqlStmtCloseType GetMysqlStmtClose() const { return m_pMysqlStmtClose; }
    MysqlListTablesType GetMysqlListTables() const { return m_pMysqlListTables; }

    MysqlFetchRowType GetMysqlFetchRow() const { return m_pMysqlFetchRow; }
    MysqlFetchFieldType GetMysqlFetchField() const { return m_pMysqlFetchField; }

    MysqlFreeResultType GetMysqlFreeResult() const { return m_pMysqlFreeResult; }
    MysqlGetServerVersionType GetMysqlGetServerVersion() const { return m_pMysqlGetServerVersion; }
    MysqlStmtResultMetadataType GetMysqlStmtResultMetadata() const { return m_pMysqlStmtResultMetadata; }
    MysqlNumFieldsType GetMysqlNumFields() const { return m_pMysqlNumFields; }
    MysqlStmtParamCountType GetMysqlStmtParamCount() const { return m_pMysqlStmtParamCount; }
    MysqlStmtBindParamType GetMysqlStmtBindParam() const { return m_pMysqlStmtBindParam; }
    MysqlStmtNextResultType GetMysqlStmtNextResult() const { return m_pMysqlStmtNextResult; }
    MysqlStmtFetchType GetMysqlStmtFetch() const { return m_pMysqlStmtFetch; }
    MysqlStmtBindResultType GetMysqlStmtBindResult() const { return m_pMysqlStmtBindResult; }
    MysqlSelectDatabaseType GetMysqlSelectDatabase() const { return m_pMysqlSelectDatabase; }

private:
    wxDynamicLibrary m_MysqlDLL;

    MysqlServerEndType m_pMysqlServerEnd{};
    MysqlInitType m_pMysqlInit{};
    MysqlRealConnectType m_pMysqlRealConnect{};
    MysqlSetCharacterSetType m_pMysqlSetCharacterSet{};
    MysqlRealQueryType m_pMysqlRealQuery{};
    MysqlErrorType m_pMysqlError{};
    MysqlErrnoType m_pMysqlErrno{};
    MysqlCloseType m_pMysqlClose{};
    MysqlAutoCommitType m_pMysqlAutoCommit{};
    MysqlCommitType m_pMysqlCommit{};
    MysqlRollbackType m_pMysqlRollback{};
    MysqlQueryType m_pMysqlQuery{};
    MysqlAffectedRowsType m_pMysqlAffectedRows{};
    MysqlStmtAffectedRows m_pMysqlStmtAffectedRows{};
    MysqlStmtInitType m_pMysqlStmtInit{};
    MysqlStmtPrepareType m_pMysqlStmtPrepare{};
    MysqlStmtExecuteType m_pMysqlStmtExecute{};
    MysqlStmtErrorType m_pMysqlStmtError{};
    MysqlStmtErrnoType m_pMysqlStmtErrno{};
    MysqlStmtFreeResultType m_pMysqlStmtFreeResult{};
    MysqlStmtCloseType m_pMysqlStmtClose{};
    MysqlListTablesType m_pMysqlListTables{};
    MysqlFetchRowType m_pMysqlFetchRow{};
    MysqlFetchFieldType m_pMysqlFetchField{};
    MysqlFreeResultType m_pMysqlFreeResult{};
    MysqlGetServerVersionType m_pMysqlGetServerVersion{};
    MysqlStmtResultMetadataType m_pMysqlStmtResultMetadata{};
    MysqlNumFieldsType m_pMysqlNumFields{};
    MysqlStmtParamCountType m_pMysqlStmtParamCount{};
    MysqlStmtBindParamType m_pMysqlStmtBindParam{};
    MysqlStmtNextResultType m_pMysqlStmtNextResult{};
    MysqlStmtFetchType m_pMysqlStmtFetch{};
    MysqlStmtBindResultType m_pMysqlStmtBindResult{};
    MysqlSelectDatabaseType m_pMysqlSelectDatabase{};
};

#endif //_WX_DATABASE_MYSQL_INTERFACES_H_

#ifndef _WX_DATABASE_ODBC_INTERFACES_H_
#define _WX_DATABASE_ODBC_INTERFACES_H_

#include "wx/dynlib.h"

typedef SQLRETURN (SQL_API *SQLAllocHandleType)(SQLSMALLINT, SQLHANDLE, SQLHANDLE*);
typedef SQLRETURN (SQL_API *SQLSetEnvAttrType)(SQLHENV, SQLINTEGER, SQLPOINTER, SQLINTEGER);
typedef SQLRETURN (SQL_API *SQLFreeHandleType)(SQLSMALLINT, SQLHANDLE);
typedef SQLRETURN (SQL_API *SQLConnectType)(SQLHDBC, SQLCHAR*, SQLSMALLINT,
                                            SQLCHAR*, SQLSMALLINT, SQLCHAR*, SQLSMALLINT);
typedef SQLRETURN (SQL_API *SQLDriverConnectType)(SQLHDBC, SQLHWND, SQLCHAR*,
                                                  SQLSMALLINT, SQLCHAR*, SQLSMALLINT, SQLSMALLINT*, SQLUSMALLINT);
typedef SQLRETURN (SQL_API *SQLDisconnectType)(SQLHDBC);
typedef SQLRETURN (SQL_API *SQLSetConnectAttrType)(SQLHDBC, SQLINTEGER, SQLPOINTER, SQLINTEGER);
typedef SQLRETURN (SQL_API *SQLEndTranType)(SQLSMALLINT, SQLHANDLE, SQLSMALLINT);
typedef SQLRETURN (SQL_API *SQLPrepareType)(SQLHSTMT, SQLCHAR*, SQLINTEGER);
typedef SQLRETURN (SQL_API *SQLFreeStmtType)(SQLHSTMT, SQLUSMALLINT);
typedef SQLRETURN (SQL_API *SQLTablesType)(SQLHSTMT, SQLCHAR*, SQLSMALLINT, SQLCHAR*,
                                           SQLSMALLINT, SQLCHAR*, SQLSMALLINT, SQLCHAR*, SQLSMALLINT);
typedef SQLRETURN (SQL_API *SQLFetchType)(SQLHSTMT);
typedef SQLRETURN (SQL_API *SQLGetDataType)(SQLHSTMT, SQLUSMALLINT, SQLSMALLINT,
                                            SQLPOINTER, SQLLEN, SQLLEN*);
typedef SQLRETURN (SQL_API *SQLColumnsType)(SQLHSTMT, SQLCHAR*, SQLSMALLINT, SQLCHAR*,
                                            SQLSMALLINT, SQLCHAR*, SQLSMALLINT, SQLCHAR*, SQLSMALLINT);
typedef SQLRETURN (SQL_API *SQLGetDiagRecType)(SQLSMALLINT, SQLHANDLE, SQLSMALLINT, SQLCHAR*,
                                               SQLINTEGER*, SQLCHAR*, SQLSMALLINT, SQLSMALLINT*);
typedef SQLRETURN (SQL_API *SQLNumParamsType)(SQLHSTMT, SQLSMALLINT*);
typedef SQLRETURN (SQL_API *SQLExecuteType)(SQLHSTMT);
typedef SQLRETURN (SQL_API *SQLParamDataType)(SQLHSTMT, SQLPOINTER*);
typedef SQLRETURN (SQL_API *SQLPutDataType)(SQLHSTMT, SQLPOINTER, SQLLEN);
typedef SQLRETURN (SQL_API *SQLRowCountType)(SQLHSTMT, SQLLEN*);
typedef SQLRETURN (SQL_API *SQLNumResultColsType)(SQLHSTMT, SQLSMALLINT*);
typedef SQLRETURN (SQL_API *SQLDescribeParamType)(SQLHSTMT, SQLUSMALLINT, SQLSMALLINT*,
                                                  SQLULEN*, SQLSMALLINT*, SQLSMALLINT*);
typedef SQLRETURN (SQL_API *SQLBindParameterType)(SQLHSTMT, SQLUSMALLINT, SQLSMALLINT,
                                                  SQLSMALLINT, SQLSMALLINT, SQLULEN, SQLSMALLINT, SQLPOINTER, SQLLEN,
                                                  SQLLEN*);
typedef SQLRETURN (SQL_API *SQLColAttributesType)(SQLHSTMT, SQLUSMALLINT, SQLUSMALLINT,
                                                  SQLPOINTER, SQLSMALLINT, SQLSMALLINT*, SQLLEN*);
typedef SQLRETURN (SQL_API *SQLColAttributeType)(SQLHSTMT, SQLUSMALLINT, SQLUSMALLINT,
                                                 SQLPOINTER, SQLSMALLINT, SQLSMALLINT*, SQLPOINTER);
typedef SQLRETURN (SQL_API *SQLDescribeColType)(SQLHSTMT, SQLUSMALLINT, SQLCHAR*, SQLSMALLINT,
                                                SQLSMALLINT*, SQLSMALLINT*, SQLULEN*, SQLSMALLINT*, SQLSMALLINT*);


class wxOdbcInterface
{
public:
    wxOdbcInterface() = default;

    bool Init();
    using InfoFunction = SQLRETURN (SQL_API *)(SQLHDBC, SQLUSMALLINT, SQLPOINTER, SQLSMALLINT, SQLSMALLINT*);
    using MoreFunction = SQLRETURN (SQL_API *)(SQLHSTMT);
    InfoFunction info{};
    MoreFunction more{};

    SQLAllocHandleType GetSQLAllocHandle() const { return m_pSQLAllocHandle; }
    SQLSetEnvAttrType GetSQLSetEnvAttr() const { return m_pSQLSetEnvAttr; }
    SQLFreeHandleType GetSQLFreeHandle() const { return m_pSQLFreeHandle; }
    SQLConnectType GetSQLConnect() const { return m_pSQLConnect; }
    SQLDriverConnectType GetSQLDriverConnect() const { return m_pSQLDriverConnect; }
    SQLDisconnectType GetSQLDisconnect() const { return m_pSQLDisconnect; }
    SQLSetConnectAttrType GetSQLSetConnectAttr() const { return m_pSQLSetConnectAttr; }
    SQLEndTranType GetSQLEndTran() const { return m_pSQLEndTran; }
    SQLPrepareType GetSQLPrepare() const { return m_pSQLPrepare; }
    SQLFreeStmtType GetSQLFreeStmt() const { return m_pSQLFreeStmt; }
    SQLTablesType GetSQLTables() const { return m_pSQLTables; }
    SQLFetchType GetSQLFetch() const { return m_pSQLFetch; }
    SQLGetDataType GetSQLGetData() const { return m_pSQLGetData; }
    SQLColumnsType GetSQLColumns() const { return m_pSQLColumns; }
    SQLColumnsType GetSQLPKColumns() const { return m_pSQLPKColumns; }
    SQLGetDiagRecType GetSQLGetDiagRec() const { return m_pSQLGetDiagRec; }
    SQLNumParamsType GetSQLNumParams() const { return m_pSQLNumParams; }
    SQLExecuteType GetSQLExecute() const { return m_pSQLExecute; }
    SQLParamDataType GetSQLParamData() const { return m_pSQLParamData; }
    SQLPutDataType GetSQLPutData() const { return m_pSQLPutData; }
    SQLRowCountType GetSQLRowCount() const { return m_pSQLRowCount; }
    SQLNumResultColsType GetSQLNumResultCols() const { return m_pSQLNumResultCols; }
    SQLDescribeParamType GetSQLDescribeParam() const { return m_pSQLDescribeParam; }
    SQLBindParameterType GetSQLBindParameter() const { return m_pSQLBindParameter; }
    SQLColAttributesType GetSQLColAttributes() const { return m_pSQLColAttributes; }
    SQLColAttributeType GetSQLColAttribute() const { return m_pSQLColAttribute; }
    SQLDescribeColType GetSQLDescribeCol() const { return m_pSQLDescribeCol; }

private:
    wxDynamicLibrary m_OdbcDLL;

    SQLAllocHandleType m_pSQLAllocHandle{};
    SQLSetEnvAttrType m_pSQLSetEnvAttr{};
    SQLFreeHandleType m_pSQLFreeHandle{};
    SQLConnectType m_pSQLConnect{};
    SQLDriverConnectType m_pSQLDriverConnect{};
    SQLDisconnectType m_pSQLDisconnect{};
    SQLSetConnectAttrType m_pSQLSetConnectAttr{};
    SQLEndTranType m_pSQLEndTran{};
    SQLPrepareType m_pSQLPrepare{};
    SQLFreeStmtType m_pSQLFreeStmt{};
    SQLTablesType m_pSQLTables{};
    SQLFetchType m_pSQLFetch{};
    SQLGetDataType m_pSQLGetData{};
    SQLColumnsType m_pSQLColumns{};
    SQLColumnsType m_pSQLPKColumns{};
    SQLGetDiagRecType m_pSQLGetDiagRec{};
    SQLNumParamsType m_pSQLNumParams{};
    SQLExecuteType m_pSQLExecute{};
    SQLParamDataType m_pSQLParamData{};
    SQLPutDataType m_pSQLPutData{};
    SQLRowCountType m_pSQLRowCount{};
    SQLNumResultColsType m_pSQLNumResultCols{};
    SQLDescribeParamType m_pSQLDescribeParam{};
    SQLBindParameterType m_pSQLBindParameter{};
    SQLColAttributesType m_pSQLColAttributes{};
    SQLColAttributeType m_pSQLColAttribute{};
    SQLDescribeColType m_pSQLDescribeCol{};
};

#endif //_WX_DATABASE_ODBC_INTERFACES_H_

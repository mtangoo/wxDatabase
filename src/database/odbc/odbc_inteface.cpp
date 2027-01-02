#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_ODBC

bool wxOdbcInterface::Init()
{
    bool bLoaded = false;
#if defined(WXDATABASE_ODBC_LIBRARY)
    bLoaded = m_OdbcDLL.Load(wxString::FromUTF8(WXDATABASE_ODBC_LIBRARY), wxDL_VERBATIM);
#endif
    // If Windows, then default to odbc32 and try odbc second
    // Otherwise try odbc first and try odbc32 second
    if (!bLoaded)
#ifdef __WIN32__
        bLoaded = m_OdbcDLL.Load(wxDynamicLibrary::CanonicalizeName(wxT("odbc32")));
#else
        bLoaded = m_OdbcDLL.Load(wxDynamicLibrary::CanonicalizeName(wxT("odbc")));
#endif
    if (!bLoaded)
    {
#ifdef __WIN32__
        bLoaded = m_OdbcDLL.Load(wxDynamicLibrary::CanonicalizeName(wxT("odbc")));
#else
        bLoaded = m_OdbcDLL.Load(wxDynamicLibrary::CanonicalizeName(wxT("odbc32")));
#endif
        if (!bLoaded)
            return false;
    }

    wxString symbol = wxT("SQLAllocHandle");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLAllocHandle = reinterpret_cast<SQLAllocHandleType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLSetEnvAttr");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLSetEnvAttr = reinterpret_cast<SQLSetEnvAttrType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLFreeHandle");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLFreeHandle = reinterpret_cast<SQLFreeHandleType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLConnect");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLConnect = reinterpret_cast<SQLConnectType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLDriverConnect");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLDriverConnect = reinterpret_cast<SQLDriverConnectType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLDisconnect");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLDisconnect = reinterpret_cast<SQLDisconnectType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLSetConnectAttr");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLSetConnectAttr = reinterpret_cast<SQLSetConnectAttrType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLEndTran");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLEndTran = reinterpret_cast<SQLEndTranType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLPrepare");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLPrepare = reinterpret_cast<SQLPrepareType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLFreeStmt");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLFreeStmt = reinterpret_cast<SQLFreeStmtType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLTables");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLTables = reinterpret_cast<SQLTablesType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    info = reinterpret_cast<InfoFunction>(m_OdbcDLL.GetSymbol("SQLGetInfo"));
    more = reinterpret_cast<MoreFunction>(m_OdbcDLL.GetSymbol("SQLMoreResults"));

    symbol = wxT("SQLFetch");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLFetch = reinterpret_cast<SQLFetchType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLGetData");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLGetData = reinterpret_cast<SQLGetDataType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLColumns");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLColumns = reinterpret_cast<SQLColumnsType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLPrimaryKeys");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLPKColumns = reinterpret_cast<SQLColumnsType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLGetDiagRec");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLGetDiagRec = reinterpret_cast<SQLGetDiagRecType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLNumParams");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLNumParams = reinterpret_cast<SQLNumParamsType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLExecute");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLExecute = reinterpret_cast<SQLExecuteType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLParamData");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLParamData = reinterpret_cast<SQLParamDataType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLPutData");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLPutData = reinterpret_cast<SQLPutDataType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLRowCount");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLRowCount = reinterpret_cast<SQLRowCountType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLNumResultCols");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLNumResultCols = reinterpret_cast<SQLNumResultColsType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLDescribeParam");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLDescribeParam = reinterpret_cast<SQLDescribeParamType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLBindParameter");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLBindParameter = reinterpret_cast<SQLBindParameterType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLColAttributes");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLColAttributes = reinterpret_cast<SQLColAttributesType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLColAttribute");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLColAttribute = reinterpret_cast<SQLColAttributeType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("SQLDescribeCol");
    if (m_OdbcDLL.HasSymbol(symbol))
    {
        m_pSQLDescribeCol = reinterpret_cast<SQLDescribeColType>(m_OdbcDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    return true;
}

#endif //wxUSE_DATABASE_ODBC

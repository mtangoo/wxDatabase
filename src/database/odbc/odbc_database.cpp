#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_ODBC

// ctor()
wxOdbcDatabase::wxOdbcDatabase() : wxDatabase()
{
    m_bIsConnected = false;
    ResetErrorCodes();

    m_pInterface = new wxOdbcInterface();
    if (!m_pInterface->Init())
    {
        SetErrorCode(wxDATABASE_ERROR_LOADING_LIBRARY);
        SetErrorMessage(wxT("Error loading ODBC library"));
        ThrowDatabaseException();
        return;
    }

    SQLHENV sqlEnvHandle = m_sqlEnvHandle;
    SQLRETURN nRet = m_pInterface->GetSQLAllocHandle()(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &sqlEnvHandle);
    m_sqlEnvHandle = sqlEnvHandle;
    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        ThrowDatabaseException();
    }

    nRet = m_pInterface->GetSQLSetEnvAttr()(m_sqlEnvHandle, SQL_ATTR_ODBC_VERSION, reinterpret_cast<SQLPOINTER>(SQL_OV_ODBC3),
                                            0);
    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        ThrowDatabaseException();
    }

    SQLHDBC sqlHDBC = m_sqlHDBC;
    nRet = m_pInterface->GetSQLAllocHandle()(SQL_HANDLE_DBC, m_sqlEnvHandle, &sqlHDBC);
    m_sqlHDBC = sqlHDBC;
    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        ThrowDatabaseException();
    }

    m_strDSN = wxEmptyString;
    m_strUser = wxEmptyString;
    m_strPassword = wxEmptyString;
    m_strConnection = wxEmptyString;
#if wxUSE_GUI
    m_bPrompt = false;
    m_pParent = nullptr;
#endif
}

wxOdbcDatabase::~wxOdbcDatabase()
{
    Close();

    SQLRETURN nRet = m_pInterface->GetSQLFreeHandle()(SQL_HANDLE_DBC, m_sqlHDBC);
    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        ThrowDatabaseException();
    }

    nRet = m_pInterface->GetSQLFreeHandle()(SQL_HANDLE_ENV, m_sqlEnvHandle);
    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        ThrowDatabaseException();
    }

    wxDELETE(m_pInterface);
}

bool wxOdbcDatabase::Open()
{
    ResetErrorCodes();

    if (!m_strDSN.IsEmpty())
    {
        wxCharBuffer dsnCharBuffer = ConvertToUnicodeStream(m_strDSN);
        wxCharBuffer userCharBuffer = ConvertToUnicodeStream(m_strUser);
        wxCharBuffer passwordCharBuffer = ConvertToUnicodeStream(m_strPassword);

        SQLRETURN nRet;
        nRet = m_pInterface->GetSQLConnect()(m_sqlHDBC, reinterpret_cast<SQLCHAR*>(dsnCharBuffer.data()),
                                             SQL_NTS, reinterpret_cast<SQLCHAR*>(userCharBuffer.data()), SQL_NTS,
                                             reinterpret_cast<SQLCHAR*>(passwordCharBuffer.data()), SQL_NTS);
        if (nRet != SQL_SUCCESS && nRet != SQL_SUCCESS_WITH_INFO)
        {
            InterpretErrorCodes(nRet);
            ThrowDatabaseException();
        }
    }
    else if (!m_strConnection.IsEmpty())
    {
        SQLCHAR buff[8192];
        SQLSMALLINT iLen;

        memset(buff, 0, 8192 * sizeof(SQLCHAR));

        wxCharBuffer connectionCharBuffer = ConvertToUnicodeStream(m_strConnection); //AML
#if wxUSE_GUI
        SQLRETURN nRet = m_pInterface->GetSQLDriverConnect()(m_sqlHDBC,
                                                             m_pParent ? reinterpret_cast<SQLHWND>(m_pParent->GetHandle()) : nullptr,
                                                             reinterpret_cast<SQLCHAR*>(connectionCharBuffer.data()),
                                                             SQL_NTS, buff,
                                                             8192, &iLen,
                                                             m_bPrompt ? SQL_DRIVER_PROMPT : SQL_DRIVER_NOPROMPT);
#else
        SQLRETURN nRet = m_pInterface->GetSQLDriverConnect()(m_sqlHDBC, nullptr,
                                                             reinterpret_cast<SQLCHAR*>(connectionCharBuffer.data()),
                                                             SQL_NTS, buff,
                                                             8192, &iLen, SQL_DRIVER_NOPROMPT);
#endif

        if (nRet != SQL_SUCCESS && nRet != SQL_SUCCESS_WITH_INFO)
        {
            InterpretErrorCodes(nRet);
            ThrowDatabaseException();
        }
    }
    else
    {
        return false;
    }

    m_bIsConnected = true;

    return true;
}

bool wxOdbcDatabase::Open(const wxString& strConnection)
{
    m_strDSN = wxEmptyString;
    m_strUser = wxEmptyString;
    m_strPassword = wxEmptyString;
    m_strConnection = strConnection;
#if wxUSE_GUI
    m_bPrompt = false;
    m_pParent = nullptr;
#endif

    return Open();
}

#if wxUSE_GUI
bool wxOdbcDatabase::Open(const wxString& strConnection, bool bPromptForInfo, wxWindow* parent)
{
    m_strConnection = strConnection;
    m_bPrompt = bPromptForInfo;
    m_pParent = parent;
    m_strDSN = wxEmptyString;
    m_strUser = wxEmptyString;
    m_strPassword = wxEmptyString;

    return Open();
}
#endif

bool wxOdbcDatabase::Open(const wxString& strDSN, const wxString& strUser, const wxString& strPassword)
{
    m_strDSN = strDSN;
    m_strUser = strUser;
    m_strPassword = strPassword;
    m_strConnection = wxEmptyString;
#if wxUSE_GUI
    m_bPrompt = false;
    m_pParent = nullptr;
#endif

    return Open();
}

bool wxOdbcDatabase::Close()
{
    ResetErrorCodes();

    CloseResultSets();
    CloseStatements();

    if (m_bIsConnected)
    {
        SQLRETURN nRet = m_pInterface->GetSQLDisconnect()(m_sqlHDBC);
        if (nRet != SQL_SUCCESS)
        {
            InterpretErrorCodes(nRet);
            ThrowDatabaseException();
        }

        m_bIsConnected = false;
    }

    return true;
}

bool wxOdbcDatabase::IsOpen()
{
    return m_bIsConnected;
}

void wxOdbcDatabase::BeginTransaction()
{
    ResetErrorCodes();

    SQLRETURN nRet = m_pInterface->GetSQLSetConnectAttr()(m_sqlHDBC, SQL_ATTR_AUTOCOMMIT,
                                                          reinterpret_cast<SQLPOINTER>(SQL_AUTOCOMMIT_OFF), 0);
    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        ThrowDatabaseException();
    }
}

void wxOdbcDatabase::Commit()
{
    ResetErrorCodes();

    SQLRETURN nRet = m_pInterface->GetSQLEndTran()(SQL_HANDLE_DBC, m_sqlHDBC, SQL_COMMIT);
    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        ThrowDatabaseException();
    }

    nRet = m_pInterface->GetSQLSetConnectAttr()(m_sqlHDBC, SQL_ATTR_AUTOCOMMIT, reinterpret_cast<SQLPOINTER>(SQL_AUTOCOMMIT_ON),
                                                SQL_IS_INTEGER);
    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        ThrowDatabaseException();
    }
}

void wxOdbcDatabase::RollBack()
{
    ResetErrorCodes();

    SQLRETURN nRet = m_pInterface->GetSQLEndTran()(SQL_HANDLE_DBC, m_sqlHDBC, SQL_ROLLBACK);
    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        ThrowDatabaseException();
    }

    nRet = m_pInterface->GetSQLSetConnectAttr()(m_sqlHDBC, SQL_ATTR_AUTOCOMMIT, reinterpret_cast<SQLPOINTER>(SQL_AUTOCOMMIT_ON),
                                                SQL_IS_INTEGER);
    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        ThrowDatabaseException();
    }
}

int wxOdbcDatabase::RunQuery(const wxString& strQuery, bool bParseQuery)
{
    ResetErrorCodes();

    //wxPrintf("Running: '%s'\n", strQuery.c_str());
    wxOdbcPreparedStatement* pStatement = static_cast<wxOdbcPreparedStatement*>(PrepareStatement(strQuery, bParseQuery));

    if (pStatement)
    {
        try
        {
            int nRows = pStatement->RunQuery();
            wxDELETE(pStatement);
            return nRows;
        }
        catch (...)
        {
            SetErrorCode(pStatement->GetErrorCode());
            SetErrorMessage(pStatement->GetErrorMessage());
            wxDELETE(pStatement);
            ThrowDatabaseException();
            return wxDATABASE_QUERY_RESULT_ERROR;
        }
    }
    else
        return wxDATABASE_QUERY_RESULT_ERROR;
}

wxDatabaseResultSet* wxOdbcDatabase::RunQueryWithResults(const wxString& strQuery)
{
    ResetErrorCodes();

    wxOdbcPreparedStatement* pStatement = static_cast<wxOdbcPreparedStatement*>(PrepareStatement(strQuery, true));

    if (pStatement)
    {
        try
        {
            pStatement->SetOneTimer(true);
            wxDatabaseResultSet* pResults = pStatement->RunQueryWithResults(
                false /*false for "Don't log this result set for cleanup*/);
            LogResultSetForCleanup(pResults);
            return pResults;
        }
        catch (...)
        {
            SetErrorCode(pStatement->GetErrorCode());
            SetErrorMessage(pStatement->GetErrorMessage());
            wxDELETE(pStatement);
            ThrowDatabaseException();
            return nullptr;
        }
    }
    else
        return nullptr;
}

void* wxOdbcDatabase::allocStmth()
{
    ResetErrorCodes();

    SQLHANDLE handle = nullptr;

    SQLRETURN nRet = m_pInterface->GetSQLAllocHandle()(SQL_HANDLE_STMT, m_sqlHDBC, &handle);
    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        ThrowDatabaseException();
    }
    return handle;
}

wxPreparedStatement* wxOdbcDatabase::PrepareStatement(const wxString& strQuery)
{
    wxPreparedStatement* pStatement = PrepareStatement(strQuery, true);
    LogStatementForCleanup(pStatement);
    return pStatement;
}

wxPreparedStatement* wxOdbcDatabase::PrepareStatement(const wxString& strQuery, bool bParseQuery)
{
    ResetErrorCodes();

    wxArrayString QueryArray;
    if (bParseQuery)
        QueryArray = ParseQueries(strQuery);
    else
        QueryArray.push_back(strQuery);

    wxOdbcPreparedStatement* pReturnStatement = new wxOdbcPreparedStatement(
        m_pInterface, m_sqlEnvHandle, m_sqlHDBC);

    if (pReturnStatement)
        pReturnStatement->SetEncoding(GetEncoding());

    for (unsigned int i = 0; i < (QueryArray.size()); i++)
    {
        wxCharBuffer sqlBuffer = ConvertToUnicodeStream(QueryArray[i]);
        SQLHSTMT pSqlStatement = allocStmth();
        SQLRETURN nRet = m_pInterface->GetSQLPrepare()(pSqlStatement, reinterpret_cast<SQLCHAR*>(sqlBuffer.data()), SQL_NTS);
        if (nRet != SQL_SUCCESS && nRet != SQL_SUCCESS_WITH_INFO)
        {
            InterpretErrorCodes(nRet);
            m_pInterface->GetSQLFreeStmt()(pSqlStatement, SQL_CLOSE);
            ThrowDatabaseException();
            return nullptr;
        }

        if (pSqlStatement)
            pReturnStatement->AddPreparedStatement(pSqlStatement);
    }

    return pReturnStatement;
}

bool wxOdbcDatabase::TableExists(const wxString& table)
{
    bool bReturn = false;
    // Use SQLTables
    SQLHSTMT pStatement = allocStmth();
    wxCharBuffer tableBuffer = ConvertToUnicodeStream(table);
    wxString tableType = _("TABLE");
    wxCharBuffer tableTypeBuffer = ConvertToUnicodeStream(tableType);
    SQLRETURN nRet = m_pInterface->GetSQLTables()(pStatement,
                                                  nullptr, 0,
                                                  nullptr, 0,
                                                  reinterpret_cast<SQLCHAR*>(tableBuffer.data()), SQL_NTS,
                                                  reinterpret_cast<SQLCHAR*>(tableTypeBuffer.data()), SQL_NTS);

    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);
        ThrowDatabaseException();
        return false;
    }

    nRet = m_pInterface->GetSQLFetch()(pStatement);
    if (nRet == SQL_SUCCESS || nRet == SQL_SUCCESS_WITH_INFO)
        bReturn = true;

    m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);

    return bReturn;
}

bool wxOdbcDatabase::ViewExists(const wxString& view)
{
    bool bReturn = false;
    // Use SQLTables
    SQLHSTMT pStatement = allocStmth();
    wxCharBuffer viewBuffer = ConvertToUnicodeStream(view);
    wxString tableType = _("VIEW");
    wxCharBuffer tableTypeBuffer = ConvertToUnicodeStream(tableType);
    SQLRETURN nRet = m_pInterface->GetSQLTables()(pStatement,
                                                  nullptr, 0,
                                                  nullptr, 0,
                                                  reinterpret_cast<SQLCHAR*>(viewBuffer.data()), SQL_NTS,
                                                  reinterpret_cast<SQLCHAR*>(tableTypeBuffer.data()), SQL_NTS);

    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);
        ThrowDatabaseException();
        return false;
    }

    nRet = m_pInterface->GetSQLFetch()(pStatement);
    if (nRet == SQL_SUCCESS || nRet == SQL_SUCCESS_WITH_INFO)
        bReturn = true;

    m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);

    return bReturn;
}

wxArrayString wxOdbcDatabase::GetTables()
{
    wxArrayString returnArray;
    SQLHSTMT pStatement = allocStmth();
    wxString tableType = _("TABLE");
    wxCharBuffer tableTypeBuffer = ConvertToUnicodeStream(tableType);
    SQLRETURN nRet = m_pInterface->GetSQLTables()(pStatement,
                                                  nullptr, 0,
                                                  nullptr, 0,
                                                  nullptr, 0,
                                                  reinterpret_cast<SQLCHAR*>(tableTypeBuffer.data()), SQL_NTS);

    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);
        ThrowDatabaseException();
        return returnArray;
    }

    nRet = m_pInterface->GetSQLFetch()(pStatement);
    while (nRet == SQL_SUCCESS || nRet == SQL_SUCCESS_WITH_INFO)
    {
        SQLCHAR buff[8192];

        memset(buff, 0, 8192 * sizeof(SQLCHAR));

        SQLINTEGER col_size = 8192;
        SQLLEN real_size = 0;
        int nField = 3;

        SQLRETURN nGetDataReturn = m_pInterface->GetSQLGetData()(pStatement, nField, SQL_C_CHAR, buff,
                                                                 col_size, &real_size);
        if (nGetDataReturn != SQL_SUCCESS && nGetDataReturn != SQL_SUCCESS_WITH_INFO)
        {
            InterpretErrorCodes(nRet);
            m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);
            ThrowDatabaseException();
            return returnArray;
        }
        wxString strTable = ConvertFromUnicodeStream(reinterpret_cast<const char*>(buff));
        returnArray.Add(strTable);
        nRet = m_pInterface->GetSQLFetch()(pStatement);
    }

    m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);

    return returnArray;
}

wxArrayString wxOdbcDatabase::GetViews()
{
    wxArrayString returnArray;
    SQLHSTMT pStatement = allocStmth();
    wxString tableType = _("VIEW");
    wxCharBuffer tableTypeBuffer = ConvertToUnicodeStream(tableType);
    SQLRETURN nRet = m_pInterface->GetSQLTables()(pStatement,
                                                  nullptr, 0,
                                                  nullptr, 0,
                                                  nullptr, 0,
                                                  reinterpret_cast<SQLCHAR*>(tableTypeBuffer.data()), SQL_NTS);

    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);
        ThrowDatabaseException();
        return returnArray;
    }

    nRet = m_pInterface->GetSQLFetch()(pStatement);
    while (nRet == SQL_SUCCESS || nRet == SQL_SUCCESS_WITH_INFO)
    {
        SQLCHAR buff[8192];

        memset(buff, 0, 8192 * sizeof(SQLCHAR));

        SQLINTEGER col_size = 8192;
        SQLLEN real_size = 0;
        int nField = 3;

        SQLRETURN nGetDataReturn = m_pInterface->GetSQLGetData()(pStatement, nField, SQL_C_CHAR, buff,
                                                                 col_size, &real_size);
        if (nGetDataReturn != SQL_SUCCESS && nGetDataReturn != SQL_SUCCESS_WITH_INFO)
        {
            InterpretErrorCodes(nRet);
            m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);
            ThrowDatabaseException();
            return returnArray;
        }
        wxString strView = ConvertFromUnicodeStream(reinterpret_cast<const char*>(buff));
        returnArray.Add(strView);
        nRet = m_pInterface->GetSQLFetch()(pStatement);
    }

    m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);

    return returnArray;
}

wxArrayString wxOdbcDatabase::GetColumns(const wxString& table)
{
    wxArrayString returnArray;
    // Use SQLColumns
    SQLHSTMT pStatement = allocStmth();
    wxCharBuffer tableBuffer = ConvertToUnicodeStream(table);
    SQLRETURN nRet = m_pInterface->GetSQLColumns()(pStatement,
                                                   nullptr, 0,
                                                   nullptr, 0,
                                                   reinterpret_cast<SQLCHAR*>(tableBuffer.data()), SQL_NTS,
                                                   nullptr, 0);

    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);
        ThrowDatabaseException();
        return returnArray;
    }

    nRet = m_pInterface->GetSQLFetch()(pStatement);
    while (nRet == SQL_SUCCESS || nRet == SQL_SUCCESS_WITH_INFO)
    {
        SQLCHAR buff[8192];

        memset(buff, 0, 8192 * sizeof(SQLCHAR));

        SQLINTEGER col_size = 8192;
        SQLLEN real_size = 0;
        int nField = 4;

        SQLRETURN nGetDataReturn = m_pInterface->GetSQLGetData()(pStatement, nField, SQL_C_CHAR, buff,
                                                                 col_size, &real_size);
        if (nGetDataReturn != SQL_SUCCESS && nGetDataReturn != SQL_SUCCESS_WITH_INFO)
        {
            InterpretErrorCodes(nRet);
            m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);
            ThrowDatabaseException();
            return returnArray;
        }
        wxString strColumn = ConvertFromUnicodeStream(reinterpret_cast<const char*>(buff));
        returnArray.Add(strColumn);
        nRet = m_pInterface->GetSQLFetch()(pStatement);
    }

    m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);

    return returnArray;
}


wxArrayString wxOdbcDatabase::GetPKColumns(const wxString& table)
{
    wxArrayString returnArray;
    // Use SQLColumns
    SQLHSTMT pStatement = allocStmth();
    wxCharBuffer tableBuffer = ConvertToUnicodeStream(table);
    SQLRETURN nRet = m_pInterface->GetSQLPKColumns()(pStatement,
                                                     nullptr, 0,
                                                     nullptr, 0,
                                                     reinterpret_cast<SQLCHAR*>(tableBuffer.data()), SQL_NTS,
                                                     nullptr, 0);

    if (nRet != SQL_SUCCESS)
    {
        InterpretErrorCodes(nRet);
        m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);
        ThrowDatabaseException();
        return returnArray;
    }

    nRet = m_pInterface->GetSQLFetch()(pStatement);
    while (nRet == SQL_SUCCESS || nRet == SQL_SUCCESS_WITH_INFO)
    {
        SQLCHAR buff[8192];

        memset(buff, 0, 8192 * sizeof(SQLCHAR));

        SQLINTEGER col_size = 8192;
        SQLLEN real_size = 0;
        int nField = 4;

        SQLRETURN nGetDataReturn = m_pInterface->GetSQLGetData()(pStatement, nField, SQL_C_CHAR, buff,
                                                                 col_size, &real_size);
        if (nGetDataReturn != SQL_SUCCESS && nGetDataReturn != SQL_SUCCESS_WITH_INFO)
        {
            InterpretErrorCodes(nRet);
            m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);
            ThrowDatabaseException();
            return returnArray;
        }
        wxString strColumn = ConvertFromUnicodeStream(reinterpret_cast<const char*>(buff));
        returnArray.Add(strColumn);
        nRet = m_pInterface->GetSQLFetch()(pStatement);
    }

    m_pInterface->GetSQLFreeStmt()(pStatement, SQL_CLOSE);

    return returnArray;
}


//void wxOdbcDatabase::InterpretErrorCodes( long nCode, SQLHSTMT stmth_ptr )
void wxOdbcDatabase::InterpretErrorCodes(long WXUNUSED(nCode), void* stmth_ptr)
{
    wxLogDebug(_("wxOdbcDatabase::InterpretErrorCodes()\n"));

    //if ((nCode != SQL_SUCCESS) ) // && (nCode != SQL_SUCCESS_WITH_INFO))
    //{
    SQLINTEGER iNativeCode;
    SQLCHAR strState[ERR_STATE_LEN];
    SQLCHAR strBuffer[ERR_BUFFER_LEN];
    SQLSMALLINT iMsgLen;

    memset(strState, 0, ERR_STATE_LEN * sizeof(SQLCHAR));
    memset(strBuffer, 0, ERR_BUFFER_LEN * sizeof(SQLCHAR));

    if (stmth_ptr)
        m_pInterface->GetSQLGetDiagRec()(SQL_HANDLE_STMT, stmth_ptr, 1, strState, &iNativeCode,
                                         strBuffer, ERR_BUFFER_LEN, &iMsgLen);
    else
        m_pInterface->GetSQLGetDiagRec()(SQL_HANDLE_DBC, m_sqlHDBC, 1, strState, &iNativeCode,
                                         strBuffer, ERR_BUFFER_LEN, &iMsgLen);

    SetErrorCode(static_cast<int>(iNativeCode));
    SetErrorMessage(ConvertFromUnicodeStream(reinterpret_cast<const char*>(strBuffer))); //AML
    //}
}

bool wxOdbcDatabase::IsAvailable()
{
    bool bAvailable = false;
    wxOdbcInterface* pInterface = new wxOdbcInterface();
    bAvailable = pInterface && pInterface->Init();
    wxDELETE(pInterface);
    return bAvailable;
}

#endif //wxUSE_DATABASE_ODBC

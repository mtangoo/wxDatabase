#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_MYSQL

#include <wx/tokenzr.h>

// ctor
wxMysqlDatabase::wxMysqlDatabase() : wxDatabase()
{
#ifndef DONT_USE_DYNAMIC_DATABASE_LINKING
    m_pInterface = new wxMysqlDynamicInterface();
    if (!m_pInterface->Init())
    {
        SetErrorCode(wxDATABASE_ERROR_LOADING_LIBRARY);
        SetErrorMessage(wxT("Error loading MySQL library"));
        ThrowDatabaseException();
        return;
    }
#endif
    InitDatabase();
    m_strServer = _("localhost");
    m_iPort = 3306; // default
    m_strDatabase = wxT("");
    m_strUser = wxT("");
    m_strPassword = wxT("");
}

wxMysqlDatabase::wxMysqlDatabase(const wxString& strDatabase)
    : wxDatabase()
{
#ifndef DONT_USE_DYNAMIC_DATABASE_LINKING
    m_pInterface = new wxMysqlDynamicInterface();
    if (!m_pInterface->Init())
    {
        SetErrorCode(wxDATABASE_ERROR_LOADING_LIBRARY);
        SetErrorMessage(wxT("Error loading MySQL library"));
        ThrowDatabaseException();
        return;
    }
#endif
    InitDatabase();
    m_strServer = _("localhost");
    m_iPort = 3306; // default
    m_strUser = wxT("");
    m_strPassword = wxT("");
    Open(strDatabase);
}

wxMysqlDatabase::wxMysqlDatabase(const wxString& strServer, const wxString& strDatabase)
    : wxDatabase()
{
#ifndef DONT_USE_DYNAMIC_DATABASE_LINKING
    m_pInterface = new wxMysqlDynamicInterface();
    if (!m_pInterface->Init())
    {
        SetErrorCode(wxDATABASE_ERROR_LOADING_LIBRARY);
        SetErrorMessage(wxT("Error loading MySQL library"));
        ThrowDatabaseException();
        return;
    }
#endif
    InitDatabase();
    ParseServerAndPort(strServer);
    m_strUser = wxT("");
    m_strPassword = wxT("");
    Open(strDatabase);
}

wxMysqlDatabase::wxMysqlDatabase(const wxString& strDatabase, const wxString& strUser, const wxString& strPassword)
    : wxDatabase()
{
#ifndef DONT_USE_DYNAMIC_DATABASE_LINKING
    m_pInterface = new wxMysqlDynamicInterface();
    if (!m_pInterface->Init())
    {
        SetErrorCode(wxDATABASE_ERROR_LOADING_LIBRARY);
        SetErrorMessage(wxT("Error loading MySQL library"));
        ThrowDatabaseException();
        return;
    }
#endif
    InitDatabase();
    m_strServer = _("localhost");
    m_iPort = 3306; // default
    m_strUser = strUser;
    m_strPassword = strPassword;
    Open(strDatabase);
}

wxMysqlDatabase::wxMysqlDatabase(const wxString& strServer, const wxString& strDatabase, const wxString& strUser,
                                 const wxString& strPassword)
    : wxDatabase()
{
#ifndef DONT_USE_DYNAMIC_DATABASE_LINKING
    m_pInterface = new wxMysqlDynamicInterface();
    if (!m_pInterface->Init())
    {
        SetErrorCode(wxDATABASE_ERROR_LOADING_LIBRARY);
        SetErrorMessage(wxT("Error loading MySQL library5"));
        ThrowDatabaseException();
        return;
    }
#endif
    InitDatabase();
    ParseServerAndPort(strServer);
    m_strUser = strUser;
    m_strPassword = strPassword;
    Open(strDatabase);
}

// dtor
wxMysqlDatabase::~wxMysqlDatabase()
{
    Close();
    //m_pInterface->GetMysqlClose()(m_pDatabase);
    //delete m_pDatabase;
    //m_pInterface->GetMysqlLibraryEnd()();
    m_pInterface->GetMysqlServerEnd()();
    wxDELETE(m_pInterface);
}

// open database
void wxMysqlDatabase::InitDatabase()
{
    //char *server_options[] = { "mysql_test", "--defaults-file=my.cnf" };
    //int num_elements = sizeof(server_options)/ sizeof(char *);

    //char *server_groups[] = { "libmysqld_server", "libmysqld_client" };
    //m_pInterface->GetMysqlServerInit()(num_elements, server_options, server_groups);
    //m_pDatabase = new MYSQL();
    //m_pInterface->GetMysqlLibraryInit()();
    //m_pInterface->GetMysqlInit()(m_pDatabase);
    //  m_pInterface->GetMysqlServerInit()( 0, nullptr, nullptr );
    m_pDatabase = m_pInterface->GetMysqlInit()(nullptr);
}

// open database
bool wxMysqlDatabase::Open(const wxString& strServer, const wxString& strDatabase)
{
    ParseServerAndPort(strServer);
    return Open(strDatabase);
}

bool wxMysqlDatabase::Open(const wxString& strDatabase, const wxString& strUser, const wxString& strPassword)
{
    m_strUser = strUser;
    m_strPassword = strPassword;
    return Open(strDatabase);
}

bool wxMysqlDatabase::Open(const wxString& strServer, const wxString& strDatabase, const wxString& strUser,
                           const wxString& strPassword)
{
    ParseServerAndPort(strServer);
    m_strUser = strUser;
    m_strPassword = strPassword;
    return Open(strDatabase);
}

bool wxMysqlDatabase::Open(const wxString& strDatabase)
{
    m_strDatabase = strDatabase;

    const wxCharBuffer serverCharBuffer = ConvertToUnicodeStream(m_strServer);
    const wxCharBuffer userCharBuffer = ConvertToUnicodeStream(m_strUser);
    const wxCharBuffer passwordCharBuffer = ConvertToUnicodeStream(m_strPassword);
    const wxCharBuffer databaseNameCharBuffer = ConvertToUnicodeStream(m_strDatabase);
    long connectFlags = 0;
#if MYSQL_VERSION_ID >= 40100
#if !defined ulong
#define ulong unsigned long
#endif
    connectFlags |= CLIENT_MULTI_RESULTS;
    connectFlags |= CLIENT_MULTI_STATEMENTS;
#endif
    if (m_pInterface->GetMysqlRealConnect()(
        static_cast<MYSQL*>(m_pDatabase), serverCharBuffer, userCharBuffer, passwordCharBuffer,
        databaseNameCharBuffer, m_iPort, nullptr/*socket*/, connectFlags) != nullptr)
    {
#if wxUSE_UNICODE
        const auto sqlStatement = "SET CHARACTER_SET_CLIENT=utf8, "
                "CHARACTER_SET_CONNECTION=utf8, "
                "CHARACTER_SET_RESULTS=utf8;";

        m_pInterface->GetMysqlRealQuery()(static_cast<MYSQL*>(m_pDatabase), sqlStatement, strlen(sqlStatement));
        const wxCSConv conv(_("UTF-8"));
        SetEncoding(&conv);
#endif

        return true;
    }

    SetErrorCode(TranslateErrorCode(m_pInterface->GetMysqlErrno()(static_cast<MYSQL*>(m_pDatabase))));
    SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlError()(static_cast<MYSQL*>(m_pDatabase))));
    ThrowDatabaseException();
    return false;
}

void wxMysqlDatabase::ParseServerAndPort(const wxString& strServer)
{
    const int portIndicator = strServer.Find(_(":"));
    if (portIndicator > -1)
    {
        m_strServer = strServer.SubString(0, portIndicator - 1);
        m_iPort = wxAtoi(strServer.SubString(portIndicator + 1, strServer.Length() - 1));
    }
    else
    {
        m_strServer = strServer;
        m_iPort = 3306; // default
    }
}

// close database
bool wxMysqlDatabase::Close()
{
    CloseResultSets();
    CloseStatements();

    ResetErrorCodes();
    if (m_pDatabase)
    {
        m_pInterface->GetMysqlClose()(static_cast<MYSQL*>(m_pDatabase));
        m_pDatabase = nullptr;
    }
    //  m_pInterface->GetMysqlServerEnd()();
    //delete m_pDatabase;
    //m_pDatabase = nullptr;
    return true;
}


bool wxMysqlDatabase::IsOpen()
{
    return (m_pDatabase != nullptr);
}

bool wxMysqlDatabase::ChangeDatabase(const wxString& database)
{
    const char* dbCstr = database.c_str();
    const int res = m_pInterface->GetMysqlSelectDatabase()(static_cast<MYSQL*>(m_pDatabase), dbCstr);
    return res == 0;
}

// transaction support
void wxMysqlDatabase::BeginTransaction()
{
    ResetErrorCodes();

    const int nReturn = m_pInterface->GetMysqlAutoCommit()(static_cast<MYSQL*>(m_pDatabase), false);
    if (nReturn != 0)
    {
        SetErrorCode(TranslateErrorCode(m_pInterface->GetMysqlErrno()(static_cast<MYSQL*>(m_pDatabase))));
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlError()(static_cast<MYSQL*>(m_pDatabase))));
        ThrowDatabaseException();
    }
}

void wxMysqlDatabase::Commit()
{
    ResetErrorCodes();

    int nReturn = m_pInterface->GetMysqlCommit()(static_cast<MYSQL*>(m_pDatabase));
    if (nReturn != 0)
    {
        SetErrorCode(TranslateErrorCode(m_pInterface->GetMysqlErrno()(static_cast<MYSQL*>(m_pDatabase))));
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlError()(static_cast<MYSQL*>(m_pDatabase))));
        ThrowDatabaseException();
    }
    nReturn = m_pInterface->GetMysqlAutoCommit()(static_cast<MYSQL*>(m_pDatabase), true);
    if (nReturn != 0)
    {
        SetErrorCode(TranslateErrorCode(m_pInterface->GetMysqlErrno()(static_cast<MYSQL*>(m_pDatabase))));
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlError()(static_cast<MYSQL*>(m_pDatabase))));
        ThrowDatabaseException();
    }
}

void wxMysqlDatabase::RollBack()
{
    ResetErrorCodes();

    int nReturn = m_pInterface->GetMysqlRollback()(static_cast<MYSQL*>(m_pDatabase));
    if (nReturn != 0)
    {
        SetErrorCode(TranslateErrorCode(m_pInterface->GetMysqlErrno()(static_cast<MYSQL*>(m_pDatabase))));
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlError()(static_cast<MYSQL*>(m_pDatabase))));
        ThrowDatabaseException();
    }
    nReturn = m_pInterface->GetMysqlAutoCommit()(static_cast<MYSQL*>(m_pDatabase), 1);
    if (nReturn != 0)
    {
        SetErrorCode(TranslateErrorCode(m_pInterface->GetMysqlErrno()(static_cast<MYSQL*>(m_pDatabase))));
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlError()(static_cast<MYSQL*>(m_pDatabase))));
        ThrowDatabaseException();
    }
}


// query database
int wxMysqlDatabase::RunQuery(const wxString& strQuery, bool bParseQuery)
{
    ResetErrorCodes();

    wxArrayString QueryArray;
    if (bParseQuery)
        QueryArray = ParseQueries(strQuery);
    else
        QueryArray.push_back(strQuery);

    auto start = QueryArray.begin();
    const auto stop = QueryArray.end();

    while (start != stop)
    {
        wxCharBuffer sqlBuffer = ConvertToUnicodeStream(*start);
        //puts(sqlBuffer);
        const int nReturn = m_pInterface->GetMysqlQuery()(static_cast<MYSQL*>(m_pDatabase), sqlBuffer);
        if (nReturn != 0)
        {
            SetErrorCode(TranslateErrorCode(m_pInterface->GetMysqlErrno()(static_cast<MYSQL*>(m_pDatabase))));
            SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlError()(static_cast<MYSQL*>(m_pDatabase))));
            ThrowDatabaseException();
            return wxDATABASE_QUERY_RESULT_ERROR;
        }
        ++start;
    }

    return m_pInterface->GetMysqlAffectedRows()(static_cast<MYSQL*>(m_pDatabase));
}

wxDatabaseResultSet* wxMysqlDatabase::RunQueryWithResults(const wxString& strQuery)
{
    ResetErrorCodes();

    wxArrayString QueryArray = ParseQueries(strQuery);

    const int nArraySize = QueryArray.size();
    wxMysqlPreparedStatementResultSet* pResultSet = nullptr;
    for (int i = 0; i < nArraySize; i++)
    {
        const wxString& strCurrentQuery = QueryArray[i];
        MYSQL_STMT* pMysqlStatement = m_pInterface->GetMysqlStmtInit()(static_cast<MYSQL*>(m_pDatabase));
        if (pMysqlStatement != nullptr)
        {
            wxCharBuffer sqlBuffer = ConvertToUnicodeStream(strCurrentQuery);
            //puts(sqlBuffer);
            wxString sqlUTF8(static_cast<const char*>(sqlBuffer), wxConvUTF8);
            if (m_pInterface->GetMysqlStmtPrepare()(pMysqlStatement, sqlBuffer, sqlUTF8.Length()) == 0)
            {
                const int nReturn = m_pInterface->GetMysqlStmtExecute()(pMysqlStatement);
                if (nReturn != 0)
                {
                    SetErrorCode(TranslateErrorCode(m_pInterface->GetMysqlStmtErrno()(pMysqlStatement)));
                    SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlStmtError()(pMysqlStatement)));

                    // Clean up after ourselves
                    m_pInterface->GetMysqlStmtFreeResult()(pMysqlStatement);
                    m_pInterface->GetMysqlStmtClose()(pMysqlStatement);

                    ThrowDatabaseException();
                    return nullptr;
                }
            }
            else
            {
                SetErrorCode(TranslateErrorCode(m_pInterface->GetMysqlErrno()(static_cast<MYSQL*>(m_pDatabase))));
                SetErrorMessage(
                    ConvertFromUnicodeStream(m_pInterface->GetMysqlError()(static_cast<MYSQL*>(m_pDatabase))));
                ThrowDatabaseException();
            }
            if (i == nArraySize - 1)
            {
                pResultSet = new wxMysqlPreparedStatementResultSet(m_pInterface, pMysqlStatement, true);
                if (pResultSet)
                    pResultSet->SetEncoding(GetEncoding());
#if wxUSE_UNICODE
                //wxPrintf(_("Allocating statement at %d\n"), pMysqlStatement);
                // m_ResultSets[pResultSet] = pMysqlStatement;
#endif
                LogResultSetForCleanup(pResultSet);
                return pResultSet;
            }

            m_pInterface->GetMysqlStmtFreeResult()(pMysqlStatement);
            m_pInterface->GetMysqlStmtClose()(pMysqlStatement);
        }
        else
        {
            SetErrorCode(TranslateErrorCode(m_pInterface->GetMysqlErrno()(static_cast<MYSQL*>(m_pDatabase))));
            SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlError()(static_cast<MYSQL*>(m_pDatabase))));
            ThrowDatabaseException();
            return nullptr;
        }
    }
    LogResultSetForCleanup(pResultSet);
    return pResultSet;
}

// wxPreparedStatement support
wxPreparedStatement* wxMysqlDatabase::PrepareStatement(const wxString& strQuery)
{
    ResetErrorCodes();

    wxArrayString QueryArray = ParseQueries(strQuery);

    auto start = QueryArray.begin();
    const auto stop = QueryArray.end();

    auto* pStatement = new wxMysqlPreparedStatement(m_pInterface);
    if (pStatement) pStatement->SetEncoding(GetEncoding());

    while (start != stop)
    {
        MYSQL_STMT* pMysqlStatement = m_pInterface->GetMysqlStmtInit()(static_cast<MYSQL*>(m_pDatabase));
        if (pMysqlStatement != nullptr)
        {
            wxCharBuffer sqlBuffer = ConvertToUnicodeStream(*start);
            //puts(sqlBuffer);
            if (m_pInterface->GetMysqlStmtPrepare()(pMysqlStatement, sqlBuffer, GetEncodedStreamLength((*start))) == 0)
            {
                pStatement->AddPreparedStatement(pMysqlStatement);
            }
            else
            {
                SetErrorCode(TranslateErrorCode(m_pInterface->GetMysqlErrno()(static_cast<MYSQL*>(m_pDatabase))));
                SetErrorMessage(
                    ConvertFromUnicodeStream(m_pInterface->GetMysqlError()(static_cast<MYSQL*>(m_pDatabase))));
                ThrowDatabaseException();
            }
        }
        else
        {
            SetErrorCode(TranslateErrorCode(m_pInterface->GetMysqlErrno()(static_cast<MYSQL*>(m_pDatabase))));
            SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlError()(static_cast<MYSQL*>(m_pDatabase))));
            ThrowDatabaseException();
            return nullptr;
        }
        ++start;
    }

    LogStatementForCleanup(pStatement);
    return pStatement;
}

bool wxMysqlDatabase::TableExists(const wxString& table)
{
    bool bReturn = false;
    /*
      // This is the way that I'd prefer to retrieve the list of tables
      // Unfortunately MySQL returns both tables and view together
      // So we have to try a SQL call (which may be MySQL version dependent)
      wxCharBuffer tableBuffer = ConvertToUnicodeStream(table);
      MYSQL_RES* pResults = m_pInterface->GetMysqlListTables()(m_pDatabase, tableBuffer);
      if (pResults != nullptr)
      {
        MYSQL_ROW currentRow = nullptr;
        while ((currentRow = m_Interfce.GetMysqlFetchRow()(pResults)) != nullptr)
        {
          wxString strTable = ConvertFromUnicodeStream(currentRow[0]);
          if (strTable == table)
            bReturn = true;
        }
        m_pInterface->GetMysqlFreeResult()(pResults);
      }
    */
    // Keep these variables outside of scope so that we can clean them up
    //  in case of an error
    wxPreparedStatement* pStatement = nullptr;
    wxDatabaseResultSet* pResult = nullptr;

#if wxUSE_DATABASE_EXCEPTIONS
    try
    {
#endif
        const wxString query = _("SHOW TABLE STATUS WHERE Comment != 'VIEW' AND Name=?;");
        pStatement = PrepareStatement(query);
        if (pStatement)
        {
            pStatement->SetParamString(1, table);
            pResult = pStatement->ExecuteQuery();
            if (pResult)
            {
                if (pResult->Next())
                {
                    const wxString strTable = pResult->GetResultString(1);
                    if (table == strTable) bReturn = true;
                }
            }
        }
#if wxUSE_DATABASE_EXCEPTIONS
    }
    catch (const wxDatabaseException&)
    {
        if (pResult != nullptr)
        {
            CloseResultSet(pResult);
            pResult = nullptr;
        }

        if (pStatement != nullptr)
        {
            CloseStatement(pStatement);
            pStatement = nullptr;
        }

        throw;
    }
#endif

    if (pResult != nullptr)
    {
        CloseResultSet(pResult);
        pResult = nullptr;
    }

    if (pStatement != nullptr)
    {
        CloseStatement(pStatement);
        pStatement = nullptr;
    }

    return bReturn;
}

bool wxMysqlDatabase::ViewExists(const wxString& view)
{
    bool bReturn = false;
    /*
      // This is the way that I'd prefer to retrieve the list of tables
      // Unfortunately MySQL returns both tables and view together
      // So we have to try a SQL call (which may be MySQL version dependent)
      wxCharBuffer viewBuffer = ConvertToUnicodeStream(view);
      MYSQL_RES* pResults = m_pInterface->GetMysqlListTables()(m_pDatabase, viewBuffer);
      if (pResults != nullptr)
      {
        MYSQL_ROW currentRow = nullptr;
        while ((currentRow = m_pInterface->GetMysqlFetchRow()(pResults)) != nullptr)
        {
          wxString strView = ConvertFromUnicodeStream(currentRow[0]);
          if (strView == view)
            bReturn = true;
        }
        m_pInterface->GetMysqlFreeResult()(pResults);
      }
    */
    // Keep these variables outside of scope so that we can clean them up
    //  in case of an error
    wxPreparedStatement* pStatement = nullptr;
    wxDatabaseResultSet* pResult = nullptr;

#if wxUSE_DATABASE_EXCEPTIONS
    try
    {
#endif
        wxString query = _("SHOW TABLE STATUS WHERE Comment = 'VIEW' AND Name=?;");
        pStatement = PrepareStatement(query);
        if (pStatement)
        {
            pStatement->SetParamString(1, view);
            pResult = pStatement->ExecuteQuery();
            if (pResult)
            {
                if (pResult->Next())
                {
                    const wxString strView = pResult->GetResultString(1);
                    if (view == strView) bReturn = true;
                }
            }
        }
#if wxUSE_DATABASE_EXCEPTIONS
    }
    catch (const wxDatabaseException&)
    {
        if (pResult != nullptr)
        {
            CloseResultSet(pResult);
            pResult = nullptr;
        }

        if (pStatement != nullptr)
        {
            CloseStatement(pStatement);
            pStatement = nullptr;
        }

        throw;
    }
#endif

    if (pResult != nullptr)
    {
        CloseResultSet(pResult);
        pResult = nullptr;
    }

    if (pStatement != nullptr)
    {
        CloseStatement(pStatement);
        pStatement = nullptr;
    }

    return bReturn;
}

wxArrayString wxMysqlDatabase::GetTables()
{
    wxArrayString returnArray;

    if (m_pInterface->GetMysqlGetServerVersion()(static_cast<MYSQL*>(m_pDatabase)) >= 50010)
    {
        wxDatabaseResultSet* pResult = nullptr;
#if wxUSE_DATABASE_EXCEPTIONS
        try
        {
#endif
            const wxString query = _("SHOW TABLE STATUS WHERE Comment != 'VIEW';");
            pResult = ExecuteQuery(query);

            while (pResult->Next())
            {
                wxString table = pResult->GetResultString(1).Trim();
                if (!table.IsEmpty())
                    returnArray.Add(table);
            }
#if wxUSE_DATABASE_EXCEPTIONS
        }
        catch (const wxDatabaseException&)
        {
            if (pResult != nullptr)
            {
                CloseResultSet(pResult);
                pResult = nullptr;
            }

            throw;
        }
#endif

        if (pResult != nullptr)
        {
            CloseResultSet(pResult);
            pResult = nullptr;
        }
    }

    // If no tables have been found, then try the MySQL API directly
    //  This may pick up VIEWS as well as tables unfortunately
    if (returnArray.IsEmpty())
    {
        MYSQL_RES* pResults = m_pInterface->GetMysqlListTables()(static_cast<MYSQL*>(m_pDatabase), nullptr);
        if (pResults != nullptr)
        {
            MYSQL_ROW currentRow = nullptr;
            while ((currentRow = m_pInterface->GetMysqlFetchRow()(pResults)) != nullptr)
            {
                wxString strTable = ConvertFromUnicodeStream(currentRow[0]);
                returnArray.Add(strTable);
            }
            m_pInterface->GetMysqlFreeResult()(pResults);
        }
    }

    return returnArray;
}

wxArrayString wxMysqlDatabase::GetViews()
{
    wxArrayString returnArray;

    if (m_pInterface->GetMysqlGetServerVersion()(static_cast<MYSQL*>(m_pDatabase)) >= 50010)
    {
        wxDatabaseResultSet* pResult = nullptr;
#if wxUSE_DATABASE_EXCEPTIONS
        try
        {
#endif
            const wxString query = _("SHOW TABLE STATUS WHERE Comment = 'VIEW';");
            pResult = ExecuteQuery(query);

            while (pResult->Next())
            {
                returnArray.Add(pResult->GetResultString(1).Trim());
            }
#if wxUSE_DATABASE_EXCEPTIONS
        }
        catch (const wxDatabaseException&)
        {
            if (pResult != nullptr)
            {
                CloseResultSet(pResult);
                pResult = nullptr;
            }

            throw;
        }
#endif

        if (pResult != nullptr)
        {
            CloseResultSet(pResult);
            pResult = nullptr;
        }
    }

    return returnArray;
}

wxArrayString wxMysqlDatabase::GetColumns(const wxString& table)
{
    wxArrayString returnArray;
    // Keep these variables outside of scope so that we can clean them up
    //  in case of an error
    wxDatabaseResultSet* pResult = nullptr;
#if wxUSE_DATABASE_EXCEPTIONS
    try
    {
#endif
        const wxString query = wxString::Format(_("SHOW COLUMNS FROM %s;"), table.c_str());
        pResult = ExecuteQuery(query);

        while (pResult->Next())
        {
            returnArray.Add(pResult->GetResultString(1).Trim());
        }
#if wxUSE_DATABASE_EXCEPTIONS
    }
    catch (const wxDatabaseException&)
    {
        if (pResult != nullptr)
        {
            CloseResultSet(pResult);
            pResult = nullptr;
        }

        throw;
    }
#endif

    if (pResult != nullptr)
    {
        CloseResultSet(pResult);
        pResult = nullptr;
    }


    return returnArray;
}


wxArrayString wxMysqlDatabase::GetPKColumns(const wxString& table)
{
    wxArrayString returnArray;
    // Keep these variables outside of scope so that we can clean them up
    //  in case of an error
    wxDatabaseResultSet* pResult = nullptr;
#if wxUSE_DATABASE_EXCEPTIONS
    try
    {
#endif
        const wxString query = wxString::Format(_("SHOW KEYS FROM %s WHERE Key_name = 'PRIMARY';"), table.c_str());
        pResult = ExecuteQuery(query);

        while (pResult->Next())
        {
            returnArray.Add(pResult->GetResultString(wxT("Column_name")).Trim());
        }
#if wxUSE_DATABASE_EXCEPTIONS
    }
    catch (const wxDatabaseException&)
    {
        if (pResult != nullptr)
        {
            CloseResultSet(pResult);
            pResult = nullptr;
        }

        throw;
    }
#endif

    if (pResult != nullptr)
    {
        CloseResultSet(pResult);
        pResult = nullptr;
    }


    return returnArray;
}

int wxMysqlDatabase::TranslateErrorCode(const int nCode)
{
    // Ultimately, this will probably be a map of MySQL database error code values to wxDatabase values
    // For now though, we'll just return error
    return nCode;
    //return wxDATABASE_ERROR;
}

bool wxMysqlDatabase::IsAvailable()
{
    auto* pInterface = new wxMysqlDynamicInterface();
    const bool bAvailable = pInterface && pInterface->Init();
    wxDELETE(pInterface);
    return bAvailable;
}

#endif //wxUSE_DATABASE_MYSQL

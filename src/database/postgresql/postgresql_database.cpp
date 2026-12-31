#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_POSTGRESQL

// ctor
wxPostgresDatabase::wxPostgresDatabase()
    : wxDatabase()
{
#ifndef DONT_USE_DYNAMIC_DATABASE_LINKING
    m_pInterface = new wxDynamicPostgresInterface();
    if (!m_pInterface->Init())
    {
        SetErrorCode(wxDATABASE_ERROR_LOADING_LIBRARY);
        SetErrorMessage(wxT("Error loading PostgreSQL library"));
        ThrowDatabaseException();
        return;
    }
#endif
    m_strServer.clear();
    m_strUser = wxT("");
    m_strPassword = wxT("");
    m_strDatabase = wxT("");
    m_strPort = wxT("");
}

wxPostgresDatabase::wxPostgresDatabase(const wxString& strDatabase)
    : wxDatabase()
{
#ifndef DONT_USE_DYNAMIC_DATABASE_LINKING
    m_pInterface = new wxDynamicPostgresInterface();
    if (!m_pInterface->Init())
    {
        SetErrorCode(wxDATABASE_ERROR_LOADING_LIBRARY);
        SetErrorMessage(wxT("Error loading PostgreSQL library"));
        ThrowDatabaseException();
        return;
    }
#endif
    m_strServer.clear();
    m_strUser = wxT("");
    m_strPassword = wxT("");
    m_strPort = wxT("");

    Open(strDatabase);
}

wxPostgresDatabase::wxPostgresDatabase(const wxString& strServer, const wxString& strDatabase)
    : wxDatabase()
{
#ifndef DONT_USE_DYNAMIC_DATABASE_LINKING
    m_pInterface = new wxDynamicPostgresInterface();
    if (!m_pInterface->Init())
    {
        SetErrorCode(wxDATABASE_ERROR_LOADING_LIBRARY);
        SetErrorMessage(wxT("Error loading PostgreSQL library"));
        ThrowDatabaseException();
        return;
    }
#endif
    m_strServer = strServer;
    m_strUser = wxT("");
    m_strPassword = wxT("");
    m_strPort = wxT("");

    Open(strDatabase);
}

wxPostgresDatabase::wxPostgresDatabase(const wxString& strDatabase, const wxString& strUser,
                                       const wxString& strPassword)
    : wxDatabase()
{
#ifndef DONT_USE_DYNAMIC_DATABASE_LINKING
    m_pInterface = new wxDynamicPostgresInterface();
    if (!m_pInterface->Init())
    {
        SetErrorCode(wxDATABASE_ERROR_LOADING_LIBRARY);
        SetErrorMessage(wxT("Error loading PostgreSQL library"));
        ThrowDatabaseException();
        return;
    }
#endif
    m_strServer.clear();
    m_strUser = strUser;
    m_strPassword = strPassword;
    m_strPort = wxT("");

    Open(strDatabase);
}

wxPostgresDatabase::wxPostgresDatabase(const wxString& strServer, const wxString& strDatabase, const wxString& strUser,
                                       const wxString& strPassword)
    : wxDatabase()
{
#ifndef DONT_USE_DYNAMIC_DATABASE_LINKING
    m_pInterface = new wxDynamicPostgresInterface();
    if (!m_pInterface->Init())
    {
        SetErrorCode(wxDATABASE_ERROR_LOADING_LIBRARY);
        SetErrorMessage(wxT("Error loading PostgreSQL library"));
        ThrowDatabaseException();
        return;
    }
#endif
    m_strServer = strServer;
    m_strUser = strUser;
    m_strPassword = strPassword;
    m_strPort = wxT("");

    Open(strDatabase);
}

wxPostgresDatabase::wxPostgresDatabase(const wxString& strServer, const int nPort, const wxString& strDatabase,
                                       const wxString& strUser, const wxString& strPassword)
    : wxDatabase()
{
#ifndef DONT_USE_DYNAMIC_DATABASE_LINKING
    m_pInterface = new wxDynamicPostgresInterface();
    if (!m_pInterface->Init())
    {
        SetErrorCode(wxDATABASE_ERROR_LOADING_LIBRARY);
        SetErrorMessage(wxT("Error loading PostgreSQL library"));
        ThrowDatabaseException();
        return;
    }
#endif
    m_strServer = strServer;
    m_strUser = strUser;
    m_strPassword = strPassword;
    m_strPort = wxString::Format(_("%d"), nPort);

    Open(strDatabase);
}

// dtor
wxPostgresDatabase::~wxPostgresDatabase()
{
    Close();
    wxDELETE(m_pInterface);
}

// open database
bool wxPostgresDatabase::Open()
{
    ResetErrorCodes();

    wxCharBuffer serverCharBuffer;
    wxCharBuffer userCharBuffer;
    wxCharBuffer passwordCharBuffer;
    wxCharBuffer portCharBuffer;
    const char* pHost = nullptr;
    const wxCharBuffer pDatabaseBuffer = ConvertToUnicodeStream(m_strDatabase);
    const char* pDatabase = pDatabaseBuffer;
    const char* pUser = nullptr;
    const char* pPassword = nullptr;
    const char* pTty = nullptr;
    const char* pOptions = nullptr;
    const char* pPort = nullptr;

    // An omitted host lets libpq choose its default. Explicit localhost requests TCP.
    if (!m_strServer.empty())
    {
        serverCharBuffer = ConvertToUnicodeStream(m_strServer);
        pHost = serverCharBuffer;
    }

    if (m_strUser != wxT(""))
    {
        userCharBuffer = ConvertToUnicodeStream(m_strUser);
        pUser = userCharBuffer;
    }

    if (m_strPassword != wxT(""))
    {
        passwordCharBuffer = ConvertToUnicodeStream(m_strPassword);
        pPassword = passwordCharBuffer;
    }

    if (m_strPort != wxT(""))
    {
        portCharBuffer = ConvertToUnicodeStream(m_strPort);
        pPort = portCharBuffer;
    }

    m_pDatabase = m_pInterface->GetPQsetdbLogin()(pHost, pPort, pOptions, pTty, pDatabase, pUser, pPassword);
    if (m_pInterface->GetPQstatus()(static_cast<PGconn*>(m_pDatabase)) == CONNECTION_BAD)
    {
        SetErrorCode(TranslateErrorCode(m_pInterface->GetPQstatus()(static_cast<PGconn*>(m_pDatabase))));
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetPQerrorMessage()(static_cast<PGconn*>(m_pDatabase))));
        ThrowDatabaseException();
        return false;
    }

    m_pInterface->GetPQsetClientEncoding()(static_cast<PGconn*>(m_pDatabase), "UTF-8");
    const wxCSConv conv(m_pInterface->GetPQencodingToChar()(
        m_pInterface->GetPQclientEncoding()(static_cast<PGconn*>(m_pDatabase))));
    SetEncoding(&conv);

    return true;
}

bool wxPostgresDatabase::Open(const wxString& strDatabase)
{
    m_strDatabase = strDatabase;
    return Open();
}

bool wxPostgresDatabase::Open(const wxString& strServer, const wxString& strDatabase)
{
    m_strServer = strServer;
    m_strUser = wxT("");
    m_strPassword = wxT("");
    m_strDatabase = strDatabase;
    m_strPort = wxT("");
    return Open();
}

bool wxPostgresDatabase::Open(const wxString& strDatabase, const wxString& strUser, const wxString& strPassword)
{
    m_strServer.clear();
    m_strUser = strUser;
    m_strPassword = strPassword;
    m_strDatabase = strDatabase;
    m_strPort = wxT("");
    return Open();
}

bool wxPostgresDatabase::Open(const wxString& strServer, const wxString& strDatabase, const wxString& strUser,
                              const wxString& strPassword)
{
    m_strServer = strServer;
    m_strUser = strUser;
    m_strPassword = strPassword;
    m_strDatabase = strDatabase;
    m_strPort = wxT("");
    return Open();
}

bool wxPostgresDatabase::Open(const wxString& strServer, const int nPort, const wxString& strDatabase,
                              const wxString& strUser, const wxString& strPassword)
{
    m_strServer = strServer;
    m_strUser = strUser;
    m_strPassword = strPassword;
    m_strDatabase = strDatabase;
    SetPort(nPort);
    return Open();
}

// close database
bool wxPostgresDatabase::Close()
{
    CloseResultSets();
    CloseStatements();

    if (m_pDatabase)
    {
        m_pInterface->GetPQfinish()(static_cast<PGconn*>(m_pDatabase));
        m_pDatabase = nullptr;
    }

    return true;
}

void wxPostgresDatabase::SetPort(const int nPort)
{
    m_strPort = wxString::Format(_("%d"), nPort);
}

bool wxPostgresDatabase::IsOpen()
{
    return m_pDatabase
               ? m_pInterface->GetPQstatus()(static_cast<PGconn*>(m_pDatabase)) != CONNECTION_BAD
               : false;
}

// transaction support
void wxPostgresDatabase::BeginTransaction()
{
    RunQuery(_("BEGIN"), false);
}

void wxPostgresDatabase::Commit()
{
    RunQuery(_("COMMIT"), false);
}

void wxPostgresDatabase::RollBack()
{
    RunQuery(_("ROLLBACK"), false);
}


// query database
int wxPostgresDatabase::RunQuery(const wxString& strQuery, bool WXUNUSED(bParseQuery))
{
    // PostgreSQL takes care of parsing the queries itself so bParseQuery is ignored

    ResetErrorCodes();

    const wxCharBuffer sqlBuffer = ConvertToUnicodeStream(strQuery);
    PGresult* pResultCode = m_pInterface->GetPQexec()(static_cast<PGconn*>(m_pDatabase), sqlBuffer);
    if (pResultCode == nullptr || m_pInterface->GetPQresultStatus()(pResultCode) != PGRES_COMMAND_OK)
    {
        SetErrorCode(TranslateErrorCode(m_pInterface->GetPQresultStatus()(pResultCode)));
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetPQerrorMessage()(static_cast<PGconn*>(m_pDatabase))));
        m_pInterface->GetPQclear()(pResultCode);
        ThrowDatabaseException();
        return wxDATABASE_QUERY_RESULT_ERROR;
    }

    const wxString rowsAffected = ConvertFromUnicodeStream(m_pInterface->GetPQcmdTuples()(pResultCode));
    long rows = -1;
    rowsAffected.ToLong(&rows);
    m_pInterface->GetPQclear()(pResultCode);
    return static_cast<int>(rows);
}

wxDatabaseResultSet* wxPostgresDatabase::RunQueryWithResults(const wxString& strQuery)
{
    ResetErrorCodes();

    const wxCharBuffer sqlBuffer = ConvertToUnicodeStream(strQuery);
    PGresult* pResultCode = m_pInterface->GetPQexec()(static_cast<PGconn*>(m_pDatabase), sqlBuffer);
    if ((pResultCode == nullptr) || (m_pInterface->GetPQresultStatus()(pResultCode) != PGRES_TUPLES_OK))
    {
        SetErrorCode(TranslateErrorCode(m_pInterface->GetPQstatus()(static_cast<PGconn*>(m_pDatabase))));
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetPQerrorMessage()(static_cast<PGconn*>(m_pDatabase))));
        m_pInterface->GetPQclear()(pResultCode);
        ThrowDatabaseException();
        return nullptr;
    }

    auto* pResultSet = new wxPostgresResultSet(m_pInterface, pResultCode);
    pResultSet->SetEncoding(GetEncoding());
    LogResultSetForCleanup(pResultSet);
    return pResultSet;
}

// wxPreparedStatement support
wxPreparedStatement* wxPostgresDatabase::PrepareStatement(const wxString& strQuery)
{
    ResetErrorCodes();

    wxPostgresPreparedStatement* pStatement = wxPostgresPreparedStatement::CreateStatement(
        m_pInterface, static_cast<PGconn*>(m_pDatabase), strQuery);
    LogStatementForCleanup(pStatement);
    return pStatement;
}

bool wxPostgresDatabase::TableExists(const wxString& table)
{
    // Initialize variables
    bool bReturn = false;
    // Keep these variables outside of scope so that we can clean them up
    //  in case of an error
    wxPreparedStatement* pStatement = nullptr;
    wxDatabaseResultSet* pResult = nullptr;

#if wxUSE_DATABASE_EXCEPTIONS
    try
    {
#endif
        wxString query = _(
            "SELECT COUNT(*) FROM information_schema.tables WHERE table_type='BASE TABLE' AND table_name=?;");
        pStatement = PrepareStatement(query);
        if (pStatement)
        {
            pStatement->SetParamString(1, table);
            pResult = pStatement->ExecuteQuery();
            if (pResult)
            {
                if (pResult->Next())
                {
                    if (pResult->GetResultInt(1) != 0)
                    {
                        bReturn = true;
                    }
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

bool wxPostgresDatabase::ViewExists(const wxString& view)
{
    // Initialize variables
    bool bReturn = false;
    // Keep these variables outside of scope so that we can clean them up
    //  in case of an error
    wxPreparedStatement* pStatement = nullptr;
    wxDatabaseResultSet* pResult = nullptr;

#if wxUSE_DATABASE_EXCEPTIONS
    try
    {
#endif
        const wxString query = _(
            "SELECT COUNT(*) FROM information_schema.tables WHERE table_type='VIEW' AND table_name=?;");
        pStatement = PrepareStatement(query);
        if (pStatement)
        {
            pStatement->SetParamString(1, view);
            pResult = pStatement->ExecuteQuery();
            if (pResult)
            {
                if (pResult->Next())
                {
                    if (pResult->GetResultInt(1) != 0)
                    {
                        bReturn = true;
                    }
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

wxArrayString wxPostgresDatabase::GetTables()
{
    const wxString schema = "public";
    return GetTables(schema);
}

wxArrayString wxPostgresDatabase::GetTables(const wxString& schema)
{
    wxArrayString returnArray;

    wxDatabaseResultSet* pResult = nullptr;
#if wxUSE_DATABASE_EXCEPTIONS
    try
    {
#endif
        wxString query;
        query.Printf(
            "SELECT table_name FROM information_schema.tables WHERE table_type='BASE TABLE' AND table_schema='%s';",
            schema);
        pResult = ExecuteQuery(query);

        while (pResult->Next())
        {
            returnArray.Add(pResult->GetResultString(1));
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

wxArrayString wxPostgresDatabase::GetViews()
{
    const wxString schema = "public";
    return GetViews(schema);
}

wxArrayString wxPostgresDatabase::GetViews(const wxString& schema)
{
    wxArrayString returnArray;

    wxDatabaseResultSet* pResult = nullptr;
#if wxUSE_DATABASE_EXCEPTIONS
    try
    {
#endif
        wxString query;
        query.Printf(
            "SELECT table_name FROM INFORMATION_SCHEMA.views WHERE table_schema = ANY (current_schemas(false)) AND table_schema = '%s';",
            schema);
        pResult = ExecuteQuery(query);

        while (pResult->Next())
        {
            returnArray.Add(pResult->GetResultString(1));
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

wxArrayString wxPostgresDatabase::GetColumns(const wxString& table)
{
    wxString schema = "public";
    return GetColumns(table, schema);
}

wxArrayString wxPostgresDatabase::GetColumns(const wxString& table, const wxString& schema)
{
    // Initialize variables
    wxArrayString returnArray;

    // Keep these variables outside of scope so that we can clean them up
    //  in case of an error
    wxPreparedStatement* pStatement = nullptr;
    wxDatabaseResultSet* pResult = nullptr;

#if wxUSE_DATABASE_EXCEPTIONS
    try
    {
#endif
        const wxString query =
                "SELECT column_name FROM information_schema.columns WHERE table_name=? AND table_schema = ? ORDER BY ordinal_position;";
        pStatement = PrepareStatement(query);
        if (pStatement)
        {
            pStatement->SetParamString(1, table);
            pStatement->SetParamString(2, schema);
            pResult = pStatement->ExecuteQuery();
            if (pResult)
            {
                while (pResult->Next())
                {
                    returnArray.Add(pResult->GetResultString(1));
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

    return returnArray;
}


wxArrayString wxPostgresDatabase::GetPKColumns(const wxString& table)
{
    const wxString schema = "public";
    return GetPKColumns(table, schema);
}

wxArrayString wxPostgresDatabase::GetPKColumns(const wxString& table, const wxString& schema)
{
    // Initialize variables
    wxArrayString returnArray;

    // Keep these variables outside of scope so that we can clean them up
    //  in case of an error
    wxPreparedStatement* pStatement = nullptr;
    wxDatabaseResultSet* pResult = nullptr;

#if wxUSE_DATABASE_EXCEPTIONS
    try
    {
#endif
        const wxString query =
                "SELECT kcu.column_name AS key_column FROM information_schema.table_constraints tco JOIN information_schema.key_column_usage kcu ON kcu.constraint_name = tco.constraint_name AND kcu.constraint_schema = tco.constraint_schema AND kcu.constraint_name = tco.constraint_name WHERE tco.constraint_type = 'PRIMARY KEY' AND kcu.table_name = ? AND kcu.table_schema = ?  ORDER BY kcu.column_name;";
        pStatement = PrepareStatement(query);
        if (pStatement)
        {
            pStatement->SetParamString(1, table);
            pStatement->SetParamString(2, schema);
            pResult = pStatement->ExecuteQuery();
            if (pResult)
            {
                while (pResult->Next())
                {
                    returnArray.Add(pResult->GetResultString(1));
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

    return returnArray;
}


int wxPostgresDatabase::TranslateErrorCode(int nCode)
{
    // Ultimately, this will probably be a map of Postgresql database error code values to wxDatabase values
    // For now though, we'll just return error
    return nCode;
    //return wxDATABASE_ERROR;
}

bool wxPostgresDatabase::IsAvailable()
{
    bool bAvailable = false;
    auto* pInterface = new wxDynamicPostgresInterface();
    bAvailable = pInterface && pInterface->Init();
    wxDELETE(pInterface);
    return bAvailable;
}

#endif //wxUSE_DATABASE_POSTGRESQL

// For compilers that support precompilation, includes "wx/wx.h".
#include <wx/wxprec.h>
#ifndef WX_PRECOMP
#include <wx/wx.h>
#endif

#include <wx/filename.h>
#include <wx/fileconf.h>
#include <wx/stdpaths.h>
#include <wx/database/wxprec.h>

#include <iostream>
#include <memory>
#include <string>

#if wxUSE_DATABASE_ODBC
#include <wx/database/odbc/odbc_database.h>
#endif
#if wxUSE_DATABASE_SQLITE
#include <wx/database/sqlite3/sqlite_database.h>
#endif
#if wxUSE_DATABASE_TDS
#include <wx/database/tds/tds_database.h>
#endif
#if wxUSE_DATABASE_MYSQL
#include <wx/database/mysql/mysql_database.h>
#endif
#if wxUSE_DATABASE_POSTGRESQL
#include <wx/database/postgresql/postgresql_database.h>
#endif
#if wxUSE_DATABASE_ORACLE
#include <wx/database/oracle/oracle_database.h>
#endif

/**
 * Console sample that runs a small create/insert/select test against any
 * backend enabled when wxDatabase was built.
 */
class wxDatabaseApp : public wxAppConsole
{
public:
    bool OnInit() override;
    int OnRun() override;

private:
    static void RunDatabaseTest(wxDatabase& database, const wxString& backendName);

#if wxUSE_DATABASE_ODBC
    static void TestODBC();
#endif
#if wxUSE_DATABASE_SQLITE
    static void TestSQLite();
#endif
#if wxUSE_DATABASE_TDS
    static void TestTDS();
#endif
#if wxUSE_DATABASE_MYSQL
    static void TestMySQL();
#endif
#if wxUSE_DATABASE_POSTGRESQL
    static void TestPostgreSQL();
#endif
#if wxUSE_DATABASE_ORACLE
    static void TestOracle();
#endif
};

wxIMPLEMENT_APP_CONSOLE(wxDatabaseApp);

static wxString GetSampleConfigPath()
{
    wxFileName path(wxStandardPaths::Get().GetExecutablePath());
    path.SetFullName("wxDatabaseApp.conf");
    return path.GetFullPath();
}

static std::unique_ptr<wxFileConfig> LoadSampleConfig()
{
    return std::make_unique<wxFileConfig>(wxEmptyString, wxEmptyString, GetSampleConfigPath(),
                                          wxEmptyString, wxCONFIG_USE_LOCAL_FILE);
}

bool wxDatabaseApp::OnInit()
{
    return true;
}

int wxDatabaseApp::OnRun()
{
    for (;;)
    {
        std::cout << std::endl << "wxDatabaseApp - select a backend to test" << std::endl;
        int nextChoice = 1;
#if wxUSE_DATABASE_ODBC
        const int odbcChoice = nextChoice++;
#endif
#if wxUSE_DATABASE_SQLITE
        const int sqliteChoice = nextChoice++;
#endif
#if wxUSE_DATABASE_TDS
        const int tdsChoice = nextChoice++;
#endif
#if wxUSE_DATABASE_MYSQL
        const int mysqlChoice = nextChoice++;
#endif
#if wxUSE_DATABASE_POSTGRESQL
        const int postgresChoice = nextChoice++;
#endif
#if wxUSE_DATABASE_ORACLE
        const int oracleChoice = nextChoice++;
#endif

#if wxUSE_DATABASE_ODBC
        std::cout << odbcChoice << ". ODBC" << std::endl;
#endif
#if wxUSE_DATABASE_SQLITE
        std::cout << sqliteChoice << ". SQLite" << std::endl;
#endif
#if wxUSE_DATABASE_TDS
        std::cout << tdsChoice << ". TDS" << std::endl;
#endif
#if wxUSE_DATABASE_MYSQL
        std::cout << mysqlChoice << ". MySQL" << std::endl;
#endif
#if wxUSE_DATABASE_POSTGRESQL
        std::cout << postgresChoice << ". PostgreSQL" << std::endl;
#endif
#if wxUSE_DATABASE_ORACLE
        std::cout << oracleChoice << ". Oracle" << std::endl;
#endif
        std::cout << "0. Exit" << std::endl << "Choice: " << std::flush;

        std::string input;
        if (!std::getline(std::cin, input))
            return 0;

        int choice = -1;
        if (!wxString::FromUTF8(input.c_str()).ToInt(&choice))
        {
            std::cout << "Invalid choice." << std::endl;
            continue;
        }
        if (choice == 0)
            return 0;

        try
        {
            bool handled = false;
#if wxUSE_DATABASE_ODBC
            if (choice == odbcChoice)
            {
                TestODBC();
                handled = true;
            }
#endif
#if wxUSE_DATABASE_SQLITE
            if (choice == sqliteChoice)
            {
                TestSQLite();
                handled = true;
            }
#endif
#if wxUSE_DATABASE_TDS
            if (choice == tdsChoice)
            {
                TestTDS();
                handled = true;
            }
#endif
#if wxUSE_DATABASE_MYSQL
            if (choice == mysqlChoice)
            {
                TestMySQL();
                handled = true;
            }
#endif
#if wxUSE_DATABASE_POSTGRESQL
            if (choice == postgresChoice)
            {
                TestPostgreSQL();
                handled = true;
            }
#endif
#if wxUSE_DATABASE_ORACLE
            if (choice == oracleChoice)
            {
                TestOracle();
                handled = true;
            }
#endif
            if (!handled)
                std::cout << "That backend is not enabled in this build." << std::endl;
        }
        catch (const wxDatabaseException& e)
        {
            const wxString errorMessage = e.GetErrorMessage().IsEmpty()
                                              ? "The backend did not provide an error message."
                                              : e.GetErrorMessage();
            wxPuts(wxString::Format("Error (%d): %s", e.GetErrorCode(), errorMessage.c_str()));
        }
    }
}

void wxDatabaseApp::RunDatabaseTest(wxDatabase& database, const wxString& backendName)
{
    if (!database.IsOpen())
    {
        wxPuts(backendName + ": connection is not open.");
        return;
    }

    const wxString dropTestTable = "DROP TABLE IF EXISTS wxDatabaseAppTest";
    const wxString createTestTable = backendName == "Oracle"
             ? "CREATE TABLE wxDatabaseAppTest (ID NUMBER(5) PRIMARY KEY, Name VARCHAR2(50) NOT NULL)"
             : "CREATE TABLE wxDatabaseAppTest (ID INTEGER PRIMARY KEY, Name VARCHAR(50) NOT NULL)";
    const std::vector<std::tuple<int, wxString>> testData = {
        {1, wxT("wxDatabase")},
        {2, wxT("backend test")},
        {3, wxT("apple juice")},
        {4, wxT("tomato sauce")},
        {5, wxT("hot pepper")},
    };
    const auto PrintData = [&](const wxString& message)
    {
        wxPuts(backendName + ": " + message + "...");
        wxDatabaseResultSet* results = database.RunQueryWithResults(
            "SELECT ID, Name FROM wxDatabaseAppTest ORDER BY ID");
        int rowCount = 0;
        while (results->Next())
        {
            wxPuts(wxString::Format("ID: %d, Name: %s",
                                    results->GetResultInt("ID"),
                                    results->GetResultString("Name")));
            ++rowCount;
        }
        database.CloseResultSet(results);
        if (rowCount == 0) wxPuts(backendName + ": No row found");
    };

    wxPuts(backendName + ": removing previous test table...");
    database.RunQuery(dropTestTable);

    wxPuts(backendName + ": creating test table...");
    database.RunQuery(createTestTable);

    wxPuts(backendName + ": inserting test rows...");
    wxPreparedStatement* stmt = database.PrepareStatement("INSERT INTO wxDatabaseAppTest (ID, Name) VALUES (?, ?)");
    for (const auto& test : testData)
    {
        stmt->SetParamInt(1, std::get<0>(test));
        stmt->SetParamString(2, std::get<1>(test));
        stmt->ExecuteUpdate();
    }
    database.CloseStatement(stmt);
    PrintData("reading inserted rows");

    wxPuts(backendName + ": updating test rows...");
    stmt = database.PrepareStatement("UPDATE wxDatabaseAppTest SET Name = :name WHERE ID = :id");
    for (const auto& test : testData)
    {
        stmt->SetParamInt("id", std::get<0>(test));
        stmt->SetParamString("name", std::get<1>(test).Upper());
        stmt->ExecuteUpdate();
    }
    database.CloseStatement(stmt);
    PrintData("reading updated rows");

    wxPuts(backendName + ": deleting test rows...");
    stmt = database.PrepareStatement("DELETE FROM wxDatabaseAppTest WHERE ID = ?1");
    for (const auto& test : testData)
    {
        stmt->SetParamInt(1, std::get<0>(test));
        stmt->ExecuteUpdate();
    }
    database.CloseStatement(stmt);
    PrintData("reading test rows after deletion");

    wxPuts(backendName + ": removing test table...");
    database.RunQuery(dropTestTable);
    // Exercise the driver's time conversion while the connection is still open.
    wxString timeQuery = "SELECT CAST(:opening AS TIME(3)) AS start_time";
    if (backendName == "SQLite")
        timeQuery = "SELECT :opening AS start_time";
    else if (backendName == "Oracle")
        timeQuery = "SELECT CAST(:opening AS INTERVAL DAY TO SECOND(3)) AS start_time FROM dual";
    else if (backendName == "ODBC")
        timeQuery = "SELECT CAST(:opening AS TIME) AS start_time";

    const wxTimeSpan opening(8, 30, 15, backendName == "ODBC" ? 0 : 125);
    const auto checkTime = [&]()
    {
        const auto closeStatement = [&](wxPreparedStatement* statement) { database.CloseStatement(statement); };
        std::unique_ptr<wxPreparedStatement, decltype(closeStatement)> statement(
            database.PrepareStatement(timeQuery), closeStatement);
        if (!statement) return false;

        statement->SetParamTime("opening", opening);
        const auto closeRows = [&](wxDatabaseResultSet* rows) { statement->CloseResultSet(rows); };
        std::unique_ptr<wxDatabaseResultSet, decltype(closeRows)> times(statement->ExecuteQuery(), closeRows);
        return times && times->Next() && !times->IsFieldNull(1) && times->GetResultTime(1) == opening;
    };
    const bool matched = checkTime();
    wxPuts(backendName + (matched ? ": TIME round trip passed." : ": TIME round trip failed."));

    wxPuts(backendName + ": closing connection...");
    database.Close();
    wxPuts(backendName + ": test complete.");
}

#if wxUSE_DATABASE_ODBC
void wxDatabaseApp::TestODBC()
{
    const auto config = LoadSampleConfig();
    wxString connection;
    config->Read("/ODBC/Connection", &connection);

    const auto database = std::make_unique<wxOdbcDatabase>();
    database->Open(connection);
    RunDatabaseTest(*database, "ODBC");
}
#endif

#if wxUSE_DATABASE_SQLITE
void wxDatabaseApp::TestSQLite()
{
    const auto config = LoadSampleConfig();
    const wxFileName executablePath(wxStandardPaths::Get().GetExecutablePath());
    wxString databaseName;
    config->Read("/SQLite/database", &databaseName);

    wxFileName dbPath(databaseName);
    if (!dbPath.IsAbsolute()) dbPath.SetPath(executablePath.GetPath());
    if (wxFileExists(dbPath.GetFullPath())) wxRemoveFile(dbPath.GetFullPath());

    const auto database = std::make_unique<wxSqliteDatabase>(dbPath.GetFullPath(), false);
    auto* stmt = database->PrepareStatement("SELECT :id AS event_id, :time AS created_at");
    stmt->SetParamLongLong("id", 9007199254740993LL);
    stmt->SetParamDateTime("time", wxDateTime::UNow());
    auto* rows = stmt->ExecuteQuery();
    if (rows && rows->Next())
    {
        const auto timestamp = rows->GetResultDateTime("created_at");
        wxPuts(wxString::Format("Event %lld at %s.%03d", rows->GetResultLongLong("event_id"),
                                timestamp.FormatISOCombined(' '), static_cast<int>(timestamp.GetMillisecond())));
    }
    if (rows) stmt->CloseResultSet(rows);
    database->CloseStatement(stmt);
    RunDatabaseTest(*database, "SQLite");
}
#endif

#if wxUSE_DATABASE_TDS
void wxDatabaseApp::TestTDS()
{
    const auto config = LoadSampleConfig();
    wxString freetds, host, databaseName, user, password, version;
    config->Read("/TDS/freetds", &freetds);
    config->Read("/TDS/server", &host);
    config->Read("/TDS/database", &databaseName);
    config->Read("/TDS/user", &user);
    config->Read("/TDS/password", &password);
    config->Read("/TDS/version", &version);

    int tdsVersion;
    if (version == "4.2") tdsVersion = wxTdsDatabase::TDS_42;
    else if (version == "4.6") tdsVersion = wxTdsDatabase::TDS_46;
    else if (version == "5.0") tdsVersion = wxTdsDatabase::TDS_50;
    else if (version == "7.0") tdsVersion = wxTdsDatabase::TDS_70;
    else if (version == "7.1") tdsVersion = wxTdsDatabase::TDS_71;
    else if (version == "7.2") tdsVersion = wxTdsDatabase::TDS_72;
    else if (version == "7.3") tdsVersion = wxTdsDatabase::TDS_73;
    else if (version == "7.4") tdsVersion = wxTdsDatabase::TDS_74;
    else if (version == "8.0") tdsVersion = wxTdsDatabase::TDS_80;

    const auto connection = std::make_unique<wxTdsDatabase>(
        freetds, host, databaseName, user, password, tdsVersion);
    RunDatabaseTest(*connection, "TDS");
}
#endif

#if wxUSE_DATABASE_MYSQL
void wxDatabaseApp::TestMySQL()
{
    const auto config = LoadSampleConfig();
    wxString host, databaseName, user, password;
    config->Read("/MySQL/server", &host);
    config->Read("/MySQL/database", &databaseName);
    config->Read("/MySQL/user", &user);
    config->Read("/MySQL/password", &password);

    const auto connection = std::make_unique<wxMysqlDatabase>(
        host, databaseName, user, password);
    RunDatabaseTest(*connection, "MySQL");
}
#endif

#if wxUSE_DATABASE_POSTGRESQL
void wxDatabaseApp::TestPostgreSQL()
{
    const auto config = LoadSampleConfig();
    wxString host, databaseName, user, password;
    int port;
    config->Read("/PostgreSQL/server", &host);
    config->Read("/PostgreSQL/port", &port);
    config->Read("/PostgreSQL/database", &databaseName);
    config->Read("/PostgreSQL/user", &user);
    config->Read("/PostgreSQL/password", &password);

    const auto connection = std::make_unique<wxPostgresDatabase>(
        host, port, databaseName, user, password);
    RunDatabaseTest(*connection, "PostgreSQL");
}
#endif

#if wxUSE_DATABASE_ORACLE
void wxDatabaseApp::TestOracle()
{
    const auto config = LoadSampleConfig();
    wxString path, service, user, password;
    config->Read("/Oracle/library_path", &path);
    config->Read("/Oracle/database", &service);
    config->Read("/Oracle/user", &user);
    config->Read("/Oracle/password", &password);

    const auto database = std::make_unique<wxOracleDatabase>();
    database->Open(service, user, password, path);
    RunDatabaseTest(*database, "Oracle");
}
#endif

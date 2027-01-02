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
#include <map>
#include <memory>
#include <string>
#include <vector>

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

static void PrintLine(const wxString& message)
{
    std::cout << message.utf8_str().data() << std::endl;
}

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
            PrintLine(wxString::Format("Error (%d): %s", e.GetErrorCode(), errorMessage.c_str()));
        }
    }
}

void wxDatabaseApp::RunDatabaseTest(wxDatabase& database, const wxString& backendName)
{
    if (!database.IsOpen())
    {
        PrintLine(backendName + ": connection is not open.");
        return;
    }

    const wxString dropTestTable = "DROP TABLE IF EXISTS wxDatabaseAppTest";
    static const std::map<wxString, wxString> createTestTable = {
        // The sample ODBC connection targets SQL Server.
        {"ODBC", "CREATE TABLE wxDatabaseAppTest (ID INT PRIMARY KEY, Name NVARCHAR(50) NOT NULL, "
                 "Salary DECIMAL(12,2) NOT NULL, CreatedAt DATETIME2(3) NOT NULL)"},
        {"SQLite", "CREATE TABLE wxDatabaseAppTest (ID INTEGER PRIMARY KEY, Name TEXT NOT NULL, "
                   "Salary DECIMAL(12,2) NOT NULL, CreatedAt DATETIME NOT NULL)"},
        {"TDS", "CREATE TABLE wxDatabaseAppTest (ID INT PRIMARY KEY, Name NVARCHAR(50) NOT NULL, "
                "Salary DECIMAL(12,2) NOT NULL, CreatedAt DATETIME2(3) NOT NULL)"},
        {"MySQL", "CREATE TABLE wxDatabaseAppTest (ID INT PRIMARY KEY, Name VARCHAR(50) NOT NULL, "
                  "Salary DECIMAL(12,2) NOT NULL, CreatedAt DATETIME(3) NOT NULL)"},
        {"PostgreSQL", "CREATE TABLE wxDatabaseAppTest (ID INTEGER PRIMARY KEY, Name VARCHAR(50) NOT NULL, "
                       "Salary NUMERIC(12,2) NOT NULL, CreatedAt TIMESTAMP(3) WITHOUT TIME ZONE NOT NULL)"},
        {"Oracle", "CREATE TABLE wxDatabaseAppTest (ID NUMBER(5) PRIMARY KEY, Name VARCHAR2(50 CHAR) NOT NULL, "
                   "Salary NUMBER(12,2) NOT NULL, CreatedAt TIMESTAMP(3) NOT NULL)"}
    };
    const auto table = createTestTable.find(backendName);
    if (table == createTestTable.end())
    {
        PrintLine(backendName + ": no test table definition.");
        return;
    }

    struct TestRow
    {
        int id;
        wxString name;
        bignum::decimal salary;
        wxDateTime createdAt;
    };
    const std::vector<TestRow> testData = {
        {1, "wxDatabase", bignum::decimal("72500.00"), wxDateTime(12, wxDateTime::Jan, 2026, 8, 30, 0, 125)},
        {2, "backend test", bignum::decimal("64820.50"), wxDateTime(18, wxDateTime::Feb, 2026, 9, 15, 10, 250)},
        {3, "apple juice", bignum::decimal("51990.75"), wxDateTime(23, wxDateTime::Mar, 2026, 11, 45, 20, 375)},
        {4, "tomato sauce", bignum::decimal("83640.25"), wxDateTime(14, wxDateTime::Apr, 2026, 13, 20, 30, 500)},
        {5, "hot pepper", bignum::decimal("91234.56"), wxDateTime(27, wxDateTime::May, 2026, 16, 5, 45, 875)}
    };

    const auto formatDecimal = [](const bignum::decimal& decimal)
    {
        wxString str = wxString::FromUTF8(decimal.to_string());
        if (!str.Contains(".")) str += ".00";
        else if (str.AfterFirst('.').size() == 1) str += "0";
        return str;
    };
    const auto formatTimestamp = [](const wxDateTime& dateTime)
    {
        return dateTime.IsValid()
                   ? wxString::Format("%s.%03d", dateTime.FormatISOCombined(' '),
                                      static_cast<int>(dateTime.GetMillisecond()))
                   : wxString("invalid timestamp");
    };

    const auto closeStatement = [&database](wxPreparedStatement* statement) { database.CloseStatement(statement); };
    const auto closeRows = [&database](wxDatabaseResultSet* rows) { database.CloseResultSet(rows); };
    using Statement = std::unique_ptr<wxPreparedStatement, decltype(closeStatement)>;
    using Rows = std::unique_ptr<wxDatabaseResultSet, decltype(closeRows)>;

    const auto PrintData = [&](const wxString& message)
    {
        PrintLine(wxString::Format("%s: %s...", backendName, message));
        const Rows results(database.RunQueryWithResults(
            "SELECT ID, Name, Salary, CreatedAt FROM wxDatabaseAppTest ORDER BY ID"), closeRows);
        int rowCount = 0;
        while (results->Next())
        {
            ++rowCount;
            PrintLine(wxString::Format("ID: %d, Name: %s, Salary: %s, Created at: %s",
                                       results->GetResultInt("ID"),
                                       results->GetResultString("Name"),
                                       formatDecimal(results->GetResultDecimal("Salary")),
                                       formatTimestamp(results->GetResultDateTime("CreatedAt"))));
        }
        if (rowCount == 0) PrintLine(backendName + ": no row found");
    };

    PrintLine(backendName + ": removing previous test table...");
    database.RunQuery(dropTestTable);

    PrintLine(backendName + ": creating test table...");
    database.RunQuery(table->second);

    PrintLine(backendName + ": inserting test rows...");
    {
        const Statement stmt(database.PrepareStatement(
            "INSERT INTO wxDatabaseAppTest (ID, Name, Salary, CreatedAt) VALUES (?, ?, ?, ?)"), closeStatement);
        for (const auto& test : testData)
        {
            stmt->SetParamInt(1, test.id);
            stmt->SetParamString(2, test.name);
            stmt->SetParamDecimal(3, test.salary);
            stmt->SetParamDateTime(4, test.createdAt);
            stmt->ExecuteUpdate();
        }
    }
    PrintData("reading inserted rows");

    PrintLine(backendName + ": updating test rows...");
    {
        const Statement stmt(database.PrepareStatement("UPDATE wxDatabaseAppTest SET Name = :name WHERE ID = :id"), closeStatement);
        for (const auto& test : testData)
        {
            stmt->SetParamInt("id", test.id);
            stmt->SetParamString("name", test.name.Upper());
            stmt->ExecuteUpdate();
        }
    }
    PrintData("reading updated rows");

    PrintLine(backendName + ": deleting test rows...");
    {
        const Statement stmt(database.PrepareStatement("DELETE FROM wxDatabaseAppTest WHERE ID = ?1"), closeStatement);
        for (const auto& test : testData)
        {
            stmt->SetParamInt(1, test.id);
            stmt->ExecuteUpdate();
        }
    }
    PrintData("reading test rows after deletion");

    PrintLine(backendName + ": removing test table...");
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
        const Statement statement(
            database.PrepareStatement(timeQuery), closeStatement);
        if (!statement) return false;

        statement->SetParamTime("opening", opening);
        const Rows times(statement->ExecuteQuery(), closeRows);
        return times && times->Next() && !times->IsFieldNull(1) && times->GetResultTime(1) == opening;
    };

    const bool matched = checkTime();
    PrintLine(backendName + (matched ? ": TIME round trip passed." : ": TIME round trip failed."));

    if (backendName == "MySQL")
    {
        const Statement call(
            database.PrepareCall("film_in_stock"), closeStatement);
        if (call)
        {
            call->SetParamInt("p_film_id", 1);
            call->SetParamInt("p_store_id", 1);
            if (call->Execute())
                PrintLine(wxString::Format("Sakila copies of film 1 in store 1: %d", call->GetParamInt("p_film_count")));
        }
    }
    else if (backendName == "TDS" || backendName == "ODBC")
    {
        const Statement call(
            database.PrepareCall("CustOrderHist"), closeStatement);
        if (call)
        {
            call->SetParamString("CustomerID", "ALFKI");
            const Rows history(call->ExecuteQuery(), closeRows);

            PrintLine("ALFKI Order History:");
            while (history->Next())
            {
                PrintLine(wxString::Format("Product: %s, Total: %d",
                        history->GetResultString("ProductName"),
                        history->GetResultInt("Total")));
            }
        }
    }

    PrintLine(backendName + ": closing connection...");
    database.Close();
    PrintLine(backendName + ": test complete.");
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
        PrintLine(wxString::Format("Event %lld at %s.%03d", rows->GetResultLongLong("event_id"),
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

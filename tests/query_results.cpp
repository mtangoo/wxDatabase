#include "wx/database/wxprec.h"
#include "wx/database/sqlite3/sqlite_database.h"
#include <cstdio>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #test); return 1; } } while (false)

int main()
{
    wxSqliteDatabase db(wxString(":memory:"));
    CHECK(db.GetSingleResultBool("SELECT 1"));
    CHECK(db.GetSingleResultInt("SELECT 3, 4", 2) == 4);
    CHECK(db.GetSingleResultLong("SELECT 5") == 5);
    CHECK(db.GetSingleResultLongLong("SELECT 9007199254740993") == 9007199254740993LL);
    CHECK(db.GetSingleResultDouble("SELECT 0.25") == 0.25);
    const wxString decimalSql = "SELECT '123456789012345.6789' AS amount";
    const bignum::decimal amount("123456789012345.6789");
    CHECK(db.GetSingleResultDecimal(decimalSql, "amount") == amount);
    CHECK(db.GetResultsArrayDecimal(decimalSql).at(0) == amount);

    const wxString timeSql = "SELECT '01:02:03.456' AS t";
    CHECK(db.GetSingleResultTime(timeSql) == wxTimeSpan::Milliseconds(3723456));
    CHECK(db.GetResultsArrayTime(timeSql, "t").at(0) == wxTimeSpan::Milliseconds(3723456));
    const wxString stamp = "SELECT '2024-02-29 12:34:56.789' AS stamp";
    const wxDateTime day(29, wxDateTime::Feb, 2024);
    const wxDateTime instant(29, wxDateTime::Feb, 2024, 12, 34, 56, 789);
    CHECK(db.GetSingleResultDate(stamp) == day);
    CHECK(db.GetSingleResultDateTime(stamp, "stamp") == instant);
    CHECK(db.GetResultsArrayDate(stamp, "stamp").at(0) == day);
    CHECK(db.GetResultsArrayDateTime(stamp).at(0) == instant);
    CHECK(db.GetSingleResultString("SELECT 'abc'") == "abc");

    wxMemoryBuffer buffer;
    CHECK(db.GetSingleResultBlob("SELECT x'00AB'", buffer) && buffer.GetDataLen() == 2);
    CHECK(db.GetSingleResultBlob("SELECT 0, x'AB'", 2, buffer) && buffer.GetDataLen() == 1);

    const wxString rows = "SELECT 1 AS flag, 9007199254740993 AS n UNION ALL SELECT 0, -2";
    const auto flags = db.GetResultsArrayBool(rows);
    CHECK(flags.size() == 2 && flags[0] && !flags[1]);
    const auto numbers = db.GetResultsArrayLongLong(rows, "n");
    CHECK(numbers.size() == 2 && numbers[0] == 9007199254740993LL && numbers[1] == -2);
    CHECK(db.GetResultsArrayInt("SELECT 1 WHERE 0").empty());
    CHECK(db.GetSingleResultLongLong(rows, 2, false) == 9007199254740993LL);
#if wxUSE_DATABASE_EXCEPTIONS
    try
    {
        db.GetSingleResultInt("SELECT 1 WHERE 0");
        return 1;
    }
    catch (const wxDatabaseException&) { CHECK(db.GetErrorCode() == wxDATABASE_NO_ROWS_FOUND); }
    try
    {
        db.GetSingleResultLongLong(rows);
        return 1;
    }
    catch (const wxDatabaseException&) { CHECK(db.GetErrorCode() == wxDATABASE_NON_UNIQUE_RESULTSET); }
#endif
    return 0;
}

#include "wx/database/wxprec.h"
#include "../src/database/parameter_parser.h"
#if wxUSE_DATABASE_SQLITE
#include "wx/database/sqlite3/sqlite_database.h"
#endif
#include <cstdio>
#include <climits>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #test); return 1; } } while (false)

template <class F>
static bool Fails(F action)
{
    try { action(); }
    catch (const wxDatabaseException&) { return true; }
    return false;
}

template <class F>
static bool IncompatibleField(F action)
{
    try { action(); }
    catch (const wxDatabaseException& error)
    {
        return error.GetErrorCode() == wxDATABASE_INCOMPATIBLE_FIELD_TYPE;
    }
    return false;
}

int main()
{
    using wxDatabaseParameters::Parse;
    using Dialect = wxDatabaseDialect;
    CHECK(ParseQueries(" ; -- ;\r\n /* ; */ ; ").empty());
    auto queries = ParseQueries("SELECT/* ; */'it''s;--', \"a;\"; -- x;\n SELECT (a;(b;c));;");
    CHECK(queries.size() == 2 && queries[0] == "SELECT 'it''s;--', \"a;\";" && queries[1] == "SELECT (a;(b;c));");
    CHECK(ParseQueries("SELECT 1\nGO\nSELECT 2").size() == 1);

    queries = ParseQueries("GO\r\nSELECT [a]];b], 'a\nGO\nb'\r\n gO -- ;\r\n"
                           "/* outer /* ; */ ; */ SELECT go FROM goods\nGO /* end */", Dialect::Tds);
    CHECK(queries.size() == 2 && queries[0] == "SELECT [a]];b], 'a\nGO\nb';" && queries[1] == "SELECT go FROM goods;");
    CHECK(ParseQueries("/*\nGO\n*/ GO\n-- GO", Dialect::Tds).empty());

    queries = ParseQueries("DO $tag$ BEGIN /* inner */ PERFORM ';'; END $tag$; SELECT $$;--$$", Dialect::Postgresql);
    CHECK(queries.size() == 2 && queries[0] == "DO $tag$ BEGIN /* inner */ PERFORM ';'; END $tag$;" &&
          queries[1] == "SELECT $$;--$$;");
    queries = ParseQueries("SELECT E'it\\'s;'; /* a /* b */ ; */ SELECT 2", Dialect::Postgresql);
    CHECK(queries.size() == 2 && queries[1] == "SELECT 2;");

    queries = ParseQueries("delimiter //\nCREATE PROCEDURE p() BEGIN SELECT '//'; END//\n"
                           "DELIMITER ;\n# ;\nSELECT `a;b`, 1--2; SELECT 'a\\';b'", Dialect::Mysql);
    CHECK(queries.size() == 3 && queries[0] == "CREATE PROCEDURE p() BEGIN SELECT '//'; END;" &&
          queries[1] == "SELECT `a;b`, 1--2;" && queries[2] == "SELECT 'a\\';b';");
    queries = ParseQueries("SELECT q'[it's;--]' FROM dual\n/\nSELECT 4 / 2 FROM dual", Dialect::Oracle);
    CHECK(queries.size() == 2 && queries[0] == "SELECT q'[it's;--]' FROM dual;" && queries[1] == "SELECT 4 / 2 FROM dual;");
    queries = ParseQueries("SELECT [a;], `b;`; /* unfinished ;", Dialect::Sqlite3);
    CHECK(queries.size() == 1 && queries[0] == "SELECT [a;], `b;`;");

    const auto pg = Parse("SELECT :a::int, $$:x ?$$, $t$?1$t$, data ?? :key, data ?| array[:a] /* ? */",
                          Dialect::Postgresql);
    CHECK(pg.error.empty());
    CHECK(pg.parameters.count == 3);
    CHECK(Parse(pg.sql, Dialect::Postgresql, '$').sql ==
        "SELECT $1::int, $$:x ?$$, $t$?1$t$, data ? $2, data ?| array[$3] /* ? */");
    CHECK(!Parse("SELECT @x, :a", Dialect::Sqlite3).error.empty());
    CHECK(Parse("q'[it's :x ?]' || ?", Dialect::Oracle, ':').sql == "q'[it's :x ?]' || :1");
    CHECK(Parse("SELECT `:x`, :id # ?1", Dialect::Mysql).sql == "SELECT `:x`, ? # ?1");
    CHECK(Parse("SELECT [:x], :id -- ?1", Dialect::Tds).sql == "SELECT [:x], ? -- ?1");
    for (const auto* sql : {"?0", "?2", "?1, ?3", "?999999999999999", "?, :a", "?1, ?", ":a, ?1"})
        CHECK(!Parse(sql, Dialect::Generic).error.empty());

#if wxUSE_DATABASE_SQLITE
    wxSqliteDatabase db(wxString(":memory:"));
    CHECK(Fails([&] { db.PrepareStatement("SELECT ?0"); }));
    auto* stmt = db.PrepareStatement("SELECT :id, :ID, :id, 'it''s :id ?', :nil /* ?1 */");
    CHECK(stmt && stmt->GetParameterCount() == 3 && stmt->GetPlaceholderCount() == 4);
    CHECK(stmt->HasParameter("id") && !stmt->HasParameter("missing"));
    CHECK(stmt->GetParameterIndex("ID") == 2);
    CHECK(Fails([&] { stmt->SetParamInt("missing", 1); }));
    stmt->SetParamInt("id", 42);
    stmt->SetParamString("ID", "hello");
    CHECK(Fails([&] { stmt->ExecuteQuery(); }));
    stmt->SetParamNull("nil");
    for (const int value : {42, 17})
    {
        if (value == 17) stmt->SetParamInt(1, value);
        auto* rows = stmt->ExecuteQuery();
        CHECK(rows && rows->Next());
        CHECK(rows->GetResultInt(1) == value && rows->GetResultInt(3) == value);
        CHECK(rows->GetResultString(2) == "hello" && rows->IsFieldNull(5));
        stmt->CloseResultSet(rows);
    }
    db.CloseStatement(stmt);

    stmt = db.PrepareStatement("SELECT ?2, ?1, ?2");
    CHECK(stmt && stmt->GetParameterCount() == 2 && stmt->GetPlaceholderCount() == 3);
    stmt->SetParamInt(1, 11);
    stmt->SetParamInt(2, 22);
    auto* rows = stmt->ExecuteQuery();
    CHECK(rows && rows->Next());
    CHECK(rows->GetResultInt(1) == 22 && rows->GetResultInt(2) == 11 && rows->GetResultInt(3) == 22);
    stmt->CloseResultSet(rows);
    db.CloseStatement(stmt);

    db.RunQuery("CREATE TABLE t (b BLOB)", true);
    stmt = db.PrepareStatement("INSERT INTO t VALUES (:b); SELECT hex(b), hex(:b) FROM t");
    wxMemoryBuffer bytes;
    bytes.AppendData("a\0b", 3);
    stmt->SetParamBlob("b", bytes);
    rows = stmt->ExecuteQuery();
    CHECK(rows && rows->Next());
    CHECK(rows->GetResultString(1) == "610062" && rows->GetResultString(2) == "610062");
    stmt->CloseResultSet(rows);
    db.CloseStatement(stmt);
    stmt = db.PrepareStatement("UPDATE t SET b = ?2 WHERE hex(b) = ?1");
    stmt->SetParamString(1, "610062");
    CHECK(Fails([&] { stmt->ExecuteUpdate(); }));
    stmt->SetParamDouble(2, 2.5);
    CHECK(stmt->ExecuteUpdate() == 1);
    db.CloseStatement(stmt);

    stmt = db.PrepareStatement("SELECT ?, ?");
    stmt->SetStrictBinding();
    stmt->SetParamBool(2, true);
    CHECK(Fails([&] { stmt->ExecuteQuery(); }));
    stmt->SetParamNull(1);
    rows = stmt->ExecuteQuery();
    CHECK(rows && rows->Next() && rows->IsFieldNull(1) && rows->GetResultInt(2) == 1);
    stmt->CloseResultSet(rows);
    db.CloseStatement(stmt);

    db.RunQuery("CREATE TABLE events (id BIGINT, created_at TIMESTAMP)", true);
    const wxDateTime leap(29, wxDateTime::Feb, 2040, 23, 59, 58, 7);
    const wxDateTime early(1, wxDateTime::Jan, 1960, 12, 0, 1, 999);
    stmt = db.PrepareStatement("INSERT INTO events VALUES (:id, :ts)");
    stmt->SetStrictBinding();
    stmt->SetParamLongLong("id", LLONG_MIN);
    stmt->SetParamDateTime("ts", early);
    CHECK(stmt->ExecuteUpdate() == 1);
    stmt->SetParamLongLong(1, LLONG_MAX);
    stmt->SetParamDateTime(2, leap);
    CHECK(stmt->ExecuteUpdate() == 1);
    db.CloseStatement(stmt);

    stmt = db.PrepareStatement("SELECT id, created_at FROM events ORDER BY id");
    rows = stmt->ExecuteQuery();
    CHECK(rows && rows->Next());
    auto* meta = rows->GetMetaData();
    CHECK(meta->GetColumnType(1) == wxResultSetMetaData::COLUMN_LONG_LONG);
    CHECK(meta->GetColumnType(2) == wxResultSetMetaData::COLUMN_DATETIME);
    rows->CloseMetaData(meta);
    CHECK(rows->GetResultLongLong("id") == LLONG_MIN);
    CHECK(rows->GetResultDateTime(2) == early);
    CHECK(rows->Next() && rows->GetResultLongLong(1) == LLONG_MAX);
    CHECK(rows->GetResultDateTime("created_at") == leap);
    CHECK(Fails([&] { rows->GetResultInt(1); }));
    stmt->CloseResultSet(rows);
    db.CloseStatement(stmt);

    stmt = db.PrepareStatement("SELECT :id, :ts, :id, :ts, :nil, '2040-02-29 12:00:00.123456'");
    stmt->SetParamLongLong("id", 9007199254740993LL);
    stmt->SetParamDateTime("ts", leap);
    stmt->SetParamDateTime("nil", wxInvalidDateTime);
    rows = stmt->ExecuteQuery();
    CHECK(rows && rows->Next());
    CHECK(rows->GetResultLongLong(1) == 9007199254740993LL && rows->GetResultLongLong(3) == 9007199254740993LL);
    CHECK(rows->GetResultDateTime(2) == leap && rows->GetResultDateTime(4) == leap);
    CHECK(rows->IsFieldNull(5) && !rows->GetResultDateTime(5).IsValid());
    CHECK(rows->GetResultDateTime(6).GetMillisecond() == 123);
    stmt->CloseResultSet(rows);
    db.CloseStatement(stmt);

    // SQLite TEXT affinity preserves decimal digits beyond binary64 precision.
    db.RunQuery("CREATE TABLE amounts (exact_value TEXT, declared DECIMAL(38,10))", true);
    const char* exact = "-1234567890123456789012345678.1234567891";
    stmt = db.PrepareStatement("INSERT INTO amounts VALUES (:amount, :other)");
    stmt->SetStrictBinding();
    stmt->SetParamDecimal("amount", bignum::decimal(exact));
    stmt->SetParamDecimal(2, bignum::decimal("12.25"));
    CHECK(stmt->ExecuteUpdate() == 1);
    db.CloseStatement(stmt);

    stmt = db.PrepareStatement("SELECT exact_value, declared FROM amounts");
    rows = stmt->ExecuteQuery();
    CHECK(rows && rows->Next());
    CHECK(rows->GetResultDecimal("exact_value").to_string() == exact);
    CHECK(rows->GetResultDecimal(2).to_string() == "12.25");
    meta = rows->GetMetaData();
    CHECK(meta->GetColumnType(2) == wxResultSetMetaData::COLUMN_DECIMAL);
    rows->CloseMetaData(meta);
    stmt->CloseResultSet(rows);
    db.CloseStatement(stmt);

    stmt = db.PrepareStatement("SELECT :x, :x, :zero, :nil, '1.25e-5', '+1200.3400', '12x', '1e+', "
                               "'NaN', '1e9999999999', '123456789012345678901234567890123456789'");
    stmt->SetStrictBinding();
    CHECK(IncompatibleField([&] {
        stmt->SetParamDecimal("x", bignum::decimal("123456789012345678901234567890123456789"));
    }));
    bignum::decimal fraction("-0.00000123");
    fraction.set_user_scale(10);
    stmt->SetParamDecimal("x", fraction);
    stmt->SetParamDecimal("zero", bignum::decimal(0, 4));
    stmt->SetParamNull("nil");
    rows = stmt->ExecuteQuery();
    CHECK(rows && rows->Next());
    CHECK(rows->GetResultString(1) == "-0.0000012300");
    CHECK(rows->GetResultDecimal(2).scale() == 10);
    CHECK(rows->GetResultString(3) == "0.0000" && !rows->IsFieldNull(3));
    CHECK(rows->IsFieldNull(4) && rows->GetResultDecimal(4).iszero());
    CHECK(rows->GetResultDecimal(5).to_string() == "0.0000125");
    CHECK(rows->GetResultDecimal(6).scale() == 4);
    for (int field = 7; field <= 11; ++field)
        CHECK(IncompatibleField([&] { rows->GetResultDecimal(field); }));
    stmt->CloseResultSet(rows);
    db.CloseStatement(stmt);

    db.RunQuery("CREATE TABLE schedule (id INTEGER, start_time TIME(3))", true);
    stmt = db.PrepareStatement("INSERT INTO schedule VALUES (:id, :start)");
    stmt->SetStrictBinding();
    const wxTimeSpan last(23, 59, 59, 999);
    stmt->SetParamLong("id", 1L);
    stmt->SetParamTime("start", wxTimeSpan());
    CHECK(stmt->ExecuteUpdate() == 1);
    stmt->SetParamLong(1, 2L);
    stmt->SetParamTime(2, last);
    CHECK(stmt->ExecuteUpdate() == 1);
    stmt->SetParamLong(1, 3L);
    CHECK(IncompatibleField([&] { stmt->SetParamTime(2, wxTimeSpan::Milliseconds(-1)); }));
    CHECK(IncompatibleField([&] { stmt->SetParamTime("start", wxTimeSpan::Hours(24)); }));
    CHECK(Fails([&] { stmt->ExecuteUpdate(); }));
    stmt->SetParamNull("start");
    CHECK(stmt->ExecuteUpdate() == 1);
    db.CloseStatement(stmt);

    stmt = db.PrepareStatement("SELECT start_time FROM schedule ORDER BY id");
    rows = stmt->ExecuteQuery();
    CHECK(rows && rows->Next());
    meta = rows->GetMetaData();
    CHECK(meta->GetColumnType(1) == wxResultSetMetaData::COLUMN_TIME);
    rows->CloseMetaData(meta);
    CHECK(!rows->IsFieldNull(1) && rows->GetResultTime(1) == wxTimeSpan());
    CHECK(rows->Next() && rows->GetResultTime("start_time") == last);
    CHECK(rows->Next() && rows->IsFieldNull("start_time") && rows->GetResultTime(1) == wxTimeSpan());
    stmt->CloseResultSet(rows);
    db.CloseStatement(stmt);

    stmt = db.PrepareStatement("SELECT :t, :t, '08:09:10', '08:09:10.1', '08:09:10.02', '08:09:10.003456', "
                               "'24:00:00', '-01:00:00', '12:60:00', '12:00:60', '12:00:00.', '', '08:09:10Z'");
    const wxTimeSpan opening(8, 9, 10, 3);
    stmt->SetParamTime("t", opening);
    rows = stmt->ExecuteQuery();
    CHECK(rows && rows->Next());
    CHECK(rows->GetResultString(1) == "08:09:10.003" && rows->GetResultTime(2) == opening);
    CHECK(rows->GetResultTime(3) == wxTimeSpan(8, 9, 10));
    CHECK(rows->GetResultTime(4) == wxTimeSpan(8, 9, 10, 100));
    CHECK(rows->GetResultTime(5) == wxTimeSpan(8, 9, 10, 20));
    CHECK(rows->GetResultTime(6) == opening);
    for (int field = 7; field <= 13; ++field)
        CHECK(IncompatibleField([&] { rows->GetResultTime(field); }));
    stmt->CloseResultSet(rows);
    db.CloseStatement(stmt);

    stmt = db.PrepareNativeStatement("SELECT ?3");
    CHECK(stmt && stmt->GetParameterCount() == 3);
    db.CloseStatement(stmt);
#endif
}

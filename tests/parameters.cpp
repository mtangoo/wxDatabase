#include "wx/database/wxprec.h"
#include "../src/database/parameter_parser.h"
#if wxUSE_DATABASE_SQLITE
#include "wx/database/sqlite3/sqlite_database.h"
#endif
#include <cstdio>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #test); return 1; } } while (false)

template <class F>
static bool Fails(F action)
{
    try { action(); }
    catch (const wxDatabaseException&) { return true; }
    return false;
}

int main()
{
    using wxDatabaseParameters::Parse;
    using Dialect = wxDatabaseDialect;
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
    wxSqliteDatabase db(":memory:");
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

    stmt = db.PrepareNativeStatement("SELECT ?3");
    CHECK(stmt && stmt->GetParameterCount() == 3);
    db.CloseStatement(stmt);
#endif
}

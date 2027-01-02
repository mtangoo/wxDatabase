#include "wx/database/wxprec.h"
#include "wx/database/sqlite3/sqlite_database.h"
#include <cstdio>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #test); return 1; } } while (false)

template <class F>
static bool Fails(F action)
{
    try { action(); }
    catch (const wxDatabaseException&) { return true; }
    return false;
}

// Replay ordered catalog rows and capture the exact SQL handed to the driver.
// SQLite supplies real statement ownership, parameter binding and result sets.
class CatalogFixture final : public wxSqliteDatabase
{
public:
    CatalogFixture() : wxSqliteDatabase(wxString(":memory:"))
    {
    }

    wxDatabaseDialect dialect;
    wxString rows, command, catalog, response;

    wxDatabaseDialect CallDialect() const override { return dialect; }

    wxDatabaseResultSet* RunQueryWithResults(const wxString& sql) override
    {
        catalog = sql;
        return wxSqliteDatabase::RunQueryWithResults(rows);
    }

    wxPreparedStatement* DoPrepareCall(const wxString& sql) override
    {
        command = sql;
        if (!response.empty()) return DoPrepareStatement(response);
        wxString select = "SELECT 0";
        for (const auto c : sql)
            if (c == '?') select += ", ?";
        return DoPrepareStatement(select);
    }
};

int main()
{
    wxSqliteDatabase db(wxString(":memory:"));
    CHECK(Fails([&] { db.PrepareCall("abs); DROP TABLE t; --"); }));
    CHECK(Fails([&] { db.PrepareCall("missing_routine"); }));
    CHECK(Fails([&] { db.PrepareCall("substr"); })); // two arities
    auto* call = db.PrepareCall("abs");
    CHECK(call && call->GetCallInfo() && call->GetCallInfo()->isFunction);
    CHECK(call->GetParameterCount() == 1 && call->GetCallInfo()->parameters[0].inputIndex == 1);
    CHECK(Fails([&] { call->ExecuteQuery(); }));
    call->SetParamInt(1, -17);
    auto* output = call->ExecuteQuery();
    CHECK(output && output->Next() && output->GetResultInt("return_value") == 17);
    CHECK(!output->Next() && !output->NextResultSet());
    call->CloseResultSet(output);
    CHECK(call->GetReturnValueInt() == 17 && !call->IsReturnValueNull());
    CHECK(Fails([&] { call->GetParamInt(1); }));
    call->SetParamNull(1);
    output = call->ExecuteQuery();
    CHECK(output && output->Next() && output->IsFieldNull(1));
    call->CloseResultSet(output);
    db.CloseStatement(call);
    call = db.PrepareCall("abs");
    call->SetParamLongLong(1, -5000000000LL);
    CHECK(call->Execute() && call->GetReturnValueLongLong() == 5000000000LL);
    CHECK(Fails([&] { call->GetReturnValueInt(); }));
    call->SetParamNull(1);
    CHECK(call->Execute() && call->IsReturnValueNull() && call->GetReturnValueInt() == 0);
    db.CloseStatement(call);
    call = db.PrepareCall("sqlite_version");
    CHECK(call && call->GetParameterCount() == 0);
    output = call->ExecuteQuery();
    CHECK(output && output->Next() && !output->GetResultString(1).empty());
    call->CloseResultSet(output);
    db.CloseStatement(call);

    CatalogFixture fixture;
    fixture.dialect = wxDatabaseDialect::Tds;
    fixture.rows = "SELECT '1','dbo','cost','P','qty','IN','int','' UNION ALL "
            "SELECT '1','dbo','cost','P','amount','INOUT','decimal(19,4)',''";
    call = fixture.PrepareCall("dbo.cost");
    CHECK(fixture.catalog.Contains("sys.parameters"));
    CHECK(fixture.command == "DECLARE @wx_status int; DECLARE @wx_p1 int; DECLARE @wx_p2 decimal(19,4); "
        "SET @wx_p1 = ?; SET @wx_p2 = ?; EXEC @wx_status = [dbo].[cost] @wx_p1, @wx_p2 OUTPUT; "
        "SELECT @wx_status AS return_value, @wx_p2 AS [amount]");
    CHECK(call->GetCallInfo()->parameters[1].mode == wxCallParameter::Mode::InOut);
    CHECK(call->GetParameterIndex("amount") == 2);
    fixture.CloseStatement(call);
    fixture.response = "SELECT ? AS return_value, coalesce(?, '15.25') AS amount";
    call = fixture.PrepareCall("dbo.cost");
    CHECK(Fails([&] { call->Execute(); })); // IN remains mandatory
    call->SetParamInt("qty", 3);
    CHECK(call->Execute() && call->GetReturnValueInt() == 3);
    CHECK(call->GetParamDecimal("amount") == bignum::decimal("15.25"));
    call->SetParamInt("amount", 9);
    CHECK(call->Execute() && call->GetParamInt(2) == 9);
    fixture.CloseStatement(call);
    fixture.response.clear();

    fixture.rows = "SELECT '1','dbo','binary_out','P','bytes','INOUT','varbinary(12)',''";
    call = fixture.PrepareCall("binary_out");
    CHECK(fixture.command.Contains("CONVERT(varbinary(12), ?)"));
    fixture.CloseStatement(call);

    fixture.dialect = wxDatabaseDialect::Oracle;
    fixture.rows = "SELECT '1','HR','COST','P','','R','NUMBER','' UNION ALL "
            "SELECT '1','HR','COST','P','QTY','IN','NUMBER','' UNION ALL "
            "SELECT '1','HR','COST','P','DETAILS','OUT','REF CURSOR',''";
    call = fixture.PrepareCall("hr.sales.cost");
    CHECK(fixture.catalog.Contains("all_arguments") && fixture.catalog.Contains("p.object_name='SALES'"));
    CHECK(fixture.command.Contains("wx_ret := \"HR\".\"SALES\".\"COST\"(wx_p1, wx_p2)"));
    CHECK(fixture.command.Contains("DBMS_SQL.RETURN_RESULT(wx_p2)"));
    CHECK(fixture.command.Contains("SELECT wx_ret AS return_value FROM dual"));
    CHECK(call->GetParameterCount() == 1 && call->GetCallInfo()->returnType == "NUMBER");
    fixture.CloseStatement(call);

    fixture.dialect = wxDatabaseDialect::Postgresql;
    fixture.rows = "SELECT '1','app','cost','P','qty','i','integer','void' UNION ALL "
            "SELECT '1','app','cost','P','amount','o','numeric','void' UNION ALL "
            "SELECT '1','app','cost','P','tax','b','numeric','void'";
    call = fixture.PrepareCall("app.cost");
    CHECK(fixture.command == "CALL \"app\".\"cost\"(?, NULL, ?)");
    CHECK(call->GetParameterCount() == 2 && call->GetParameterIndex("tax") == 2);
    CHECK(call->GetCallInfo()->parameters[1].inputIndex == 0);
    fixture.CloseStatement(call);

    fixture.response = "SELECT ? AS amount, ? AS tax";
    call = fixture.PrepareCall("app.cost");
    call->SetParamInt("qty", 7);
    CHECK(Fails([&] { call->Execute(); })); // explicit INOUT required
    call->SetParamDouble("tax", 1e-24);
    CHECK(call->Execute() && call->GetParamDouble("tax") == 1e-24);
    call->SetParamDouble("tax", 1.5);
    CHECK(call->Execute() && call->GetParamInt("amount") == 7 && call->GetParamDouble(3) == 1.5);
    CHECK(Fails([&] { call->GetReturnValueInt(); }));
    CHECK(Fails([&] { call->GetParamInt("invalid"); }));
    call->SetParamNull(1);
    CHECK(call->Execute() && call->IsParamNull("amount") && !call->IsParamNull(3));
    fixture.CloseStatement(call);
    fixture.response.clear();

    fixture.dialect = wxDatabaseDialect::Mysql;
    fixture.rows = "SELECT 'P','app','cost','P','qty','IN','int','' UNION ALL "
            "SELECT 'P','app','cost','P','amount','OUT','decimal','' UNION ALL "
            "SELECT 'P','app','cost','P','tax','INOUT','int',''";
    call = fixture.PrepareCall("cost");
    CHECK(fixture.command == "CALL `app`.`cost`(?, ?, ?)");
    CHECK(call->GetParameterCount() == 2 && call->GetPlaceholderCount() == 3);
    call->SetParamInt("tax", 5);
    call->SetParamInt("qty", 7);
    output = call->ExecuteQuery();
    CHECK(output && output->Next() && output->GetResultInt(2) == 7);
    CHECK(output->IsFieldNull(3) && output->GetResultInt(4) == 5);
    call->CloseResultSet(output);
    fixture.CloseStatement(call);

    fixture.response = "SELECT coalesce(? + ?, X'0001FF') AS amount, ? AS tax";
    call = fixture.PrepareCall("cost");
    call->SetParamInt(1, 7);
    call->SetParamString(2, "hello");
    output = call->ExecuteQuery();
    CHECK(output && output->Next());
    wxMemoryBuffer bytes;
    CHECK(call->GetParamBlob("amount", bytes) && bytes.GetDataLen() == 3);
    CHECK(call->GetParamString("tax") == "hello");
    CHECK(Fails([&] { call->Execute(); })); // previous result still open
    call->CloseResultSet(output);
    fixture.CloseStatement(call);
}

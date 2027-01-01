#include "wx/database/wxprec.h"
#if wxUSE_DATABASE_SQLITE
#include "wx/database/sqlite3/sqlite_database.h"
#endif
#include <cstdio>
#include <cstring>

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #test); return 1; } } while (false)

template<typename F>
bool EncodingError(F action)
{
    try { action(); }
    catch (const wxDatabaseException& e) { return e.GetErrorCode() == wxDATABASE_ENCODING_ERROR; }
    return false;
}

int main()
{
    wxDatabaseStringConverter converter;
    const char data[] = {'A', 0, 'B'};
    const wxChar wide[] = {wxT('A'), 0, wxT('B')};
    const wxString expected(wide, 3);
    CHECK(converter.ConvertFromUnicodeStream(nullptr).empty());
    CHECK(converter.ConvertFromUnicodeStream(nullptr, 3).empty());
    CHECK(converter.ConvertFromUnicodeStream("").empty());
    CHECK(converter.ConvertFromUnicodeStream(data, 0).empty());
    CHECK(converter.ConvertFromUnicodeStream(data, sizeof(data)) == expected);
    CHECK(converter.ConvertFromUnicodeStream(wide, 3) == expected);
    CHECK(converter.ConvertFromUnicodeStream(data, 3, "UTF-8") == expected);
    CHECK(converter.GetEncodedStreamLength(expected) == 3);
    CHECK(converter.ConvertFromUnicodeStream(data, 3, nullptr) == expected);
    CHECK(converter.ConvertFromUnicodeStream(static_cast<const char*>(nullptr)).empty());
    CHECK(converter.ConvertFromUnicodeStream(static_cast<const wxChar*>(nullptr)).empty());
    CHECK(EncodingError([&] { converter.ConvertFromUnicodeStream("a", "not-a-wxdb-encoding"); }));
    CHECK(std::memcmp(converter.ConvertToUnicodeStream(expected).data(), data, 3) == 0);
    CHECK(EncodingError([&] { converter.ConvertFromUnicodeStream("a\xff"); }));
    CHECK(EncodingError([&] { converter.ConvertFromUnicodeStream("a\xc3\xa9", 2); }));
    const wxString accent = wxString::FromUTF8("\xc3\xa9");
    CHECK(converter.ConvertFromUnicodeStream("\xc3\xa9") == accent);
    CHECK(converter.ConvertFromUnicodeStream("\xe9", "ISO-8859-1") == accent);
    CHECK(converter.GetEncodedStreamLength(accent, "ISO-8859-1") == 1);
    converter.SetEncoding(wxFONTENCODING_ISO8859_1);
    CHECK(converter.ConvertFromUnicodeStream("\xe9") == accent);
    CHECK(converter.GetEncodedStreamLength(accent) == 1);
    CHECK(converter.ConvertToUnicodeStream(accent)[0] == '\xe9');
    CHECK(EncodingError([&] { converter.ConvertToUnicodeStream(wxString::FromUTF8("\xe2\x82\xac")); }));
    const wxCSConv invalid("not-a-wxdb-encoding");
    CHECK(EncodingError([&] { converter.SetEncoding(&invalid); }));
    CHECK(converter.ConvertFromUnicodeStream("\xe9") == accent);
    converter.SetEncoding(nullptr);
    CHECK(converter.GetEncodedStreamLength(accent) == 2);
    const auto utf16 = converter.ConvertToUnicodeStream(expected, "UTF-16LE");
    CHECK(utf16.length() == 6);
    CHECK(converter.ConvertFromUnicodeStream(utf16.data(), utf16.length(), "UTF-16LE") == expected);
#if wxUSE_DATABASE_SQLITE
    wxSqliteDatabase db(":memory:");
    auto* statement = db.PrepareStatement("SELECT ?, NULL, CAST(X'FF' AS TEXT)");
    CHECK(statement);
    const auto value = accent + expected + wxString::FromUTF8("\xf0\x9f\x8d\x8e");
    statement->SetParamString(1, value);
    auto* rows = statement->ExecuteQuery();
    CHECK(rows && rows->Next());
    CHECK(rows->GetResultString(1) == value);
    CHECK(rows->IsFieldNull(2) && rows->GetResultString(2).empty());
    CHECK(EncodingError([&] { rows->GetResultString(3); }));
    statement->CloseResultSet(rows);
    db.CloseStatement(statement);
#endif
    return 0;
}

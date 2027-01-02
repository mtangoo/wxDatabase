#include "wx/database/wxprec.h"
#include "decimal_codec.h"

void wxResultSet::IntegerOutOfRange()
{
    SetErrorCode(wxDATABASE_INCOMPATIBLE_FIELD_TYPE);
    SetErrorMessage(_("Integer is outside the range of the requested type"));
    ThrowDatabaseException();
}

// dtor()
wxResultSet::~wxResultSet()
{
    //wxPrintf(_("~wxResultSet()\n"));
    CloseMetaData();
}

bool wxResultSet::IsFieldNull(const wxString& strField)
{
    const int nIndex = LookupField(strField);
    return nIndex == -1 ? true : IsFieldNull(nIndex);
}

bool wxResultSet::GetResultBool(const wxString& strField)
{
    const int nIndex = LookupField(strField);
    return nIndex == -1 ? false : GetResultBool(nIndex);
}

int wxResultSet::GetResultInt(const wxString& strField)
{
    const int nIndex = LookupField(strField);
    return nIndex == -1 ? -1 : GetResultInt(nIndex);
}

long wxResultSet::GetResultLong(const wxString& strField)
{
    const int nIndex = LookupField(strField);
    return nIndex == -1 ? -1 : GetResultLong(nIndex);
}

long long wxResultSet::GetResultLongLong(const wxString& field)
{
    const int index = LookupField(field);
    return index == -1 ? -1 : GetResultLongLong(index);
}

long long wxResultSet::GetResultLongLong(int field)
{
    const wxString text = GetResultString(field);
    if (text.empty()) return 0;
    long long value;
    if (!text.ToLongLong(&value)) IntegerOutOfRange();
    return value;
}

double wxResultSet::GetResultDouble(const wxString& strField)
{
    const int nIndex = LookupField(strField);
    return nIndex == -1 ? -1 : GetResultDouble(nIndex);
}

bignum::decimal wxResultSet::GetResultDecimal(const wxString& field)
{
    const int index = LookupField(field);
    return index == -1 ? bignum::decimal() : GetResultDecimal(index);
}

bignum::decimal wxResultSet::GetResultDecimal(int field)
{
    if (IsFieldNull(field)) return {};
    bignum::decimal value;
    const auto text = DoGetResultDecimal(field).utf8_string();
    if (!wxDatabaseDecimal::Parse(text, value))
    {
        SetErrorCode(wxDATABASE_INCOMPATIBLE_FIELD_TYPE);
        SetErrorMessage("Invalid decimal or unsupported decimal precision");
        ThrowDatabaseException();
        return {};
    }
    return value;
}

wxString wxResultSet::DoGetResultDecimal(int field)
{
    return GetResultString(field);
}

wxTimeSpan wxResultSet::GetResultTime(const wxString& field)
{
    const int index = LookupField(field);
    return index == -1 ? wxTimeSpan() : GetResultTime(index);
}

wxTimeSpan wxResultSet::GetResultTime(int field)
{
    if (IsFieldNull(field)) return wxTimeSpan();
    const auto ms = DoGetResultTime(field);
    if (ms < 0 || ms >= 86400000)
    {
        SetErrorCode(wxDATABASE_INCOMPATIBLE_FIELD_TYPE);
        SetErrorMessage("Expected a time of day between 00:00:00.000 and 23:59:59.999");
        ThrowDatabaseException();
        return wxTimeSpan();
    }
    return wxTimeSpan::Milliseconds(ms);
}

long long wxResultSet::DoGetResultTime(int field)
{
    const wxString text = GetResultString(field);
    if (text.size() < 8 || text[2] != ':' || text[5] != ':') return -1;
    if (text.size() > 8 && (text[8] != '.' || text.size() == 9)) return -1;

    int ms = 0;
    for (size_t i = 0; i < text.size(); ++i)
    {
        if (i == 2 || i == 5 || i == 8) continue;
        if (text[i] < '0' || text[i] > '9') return -1;
        if (i >= 9 && i < 12) ms = 10 * ms + (text[i] - '0');
    }
    if (text.size() == 10) ms *= 100;
    if (text.size() == 11) ms *= 10;
    const auto pair = [&](size_t i) { return 10 * (text[i] - '0') + (text[i + 1] - '0'); };
    const int hours = pair(0), minutes = pair(3), seconds = pair(6);
    if (minutes > 59 || seconds > 59) return -1;
    return ((hours * 60 + minutes) * 60 + seconds) * 1000 + ms;
}

wxDateTime wxResultSet::GetResultDate(const wxString& strField)
{
    const int nIndex = LookupField(strField);
    return nIndex == -1 ? wxInvalidDateTime : GetResultDate(nIndex);
}

wxDateTime wxResultSet::GetResultDateTime(const wxString& field)
{
    const int index = LookupField(field);
    return index == -1 ? wxInvalidDateTime : GetResultDateTime(index);
}

wxDateTime wxResultSet::GetResultDateTime(int field)
{
    const wxString text = GetResultString(field);
    if (text.empty()) return wxInvalidDateTime;

    wxDateTime value;
    if (text.size() < 19 || (text[10] != ' ' && text[10] != 'T') ||
        !value.ParseISOCombined(text.Left(19), text[10]))
        return GetResultDate(field);

    // PostgreSQL may omit trailing zeros or supply microseconds.
    if (text.size() > 19 && text[19] == '.')
    {
        int millis = 0;
        size_t i = 20;
        for (; i < text.size() && text[i] >= '0' && text[i] <= '9'; ++i)
            if (i < 23) millis = millis * 10 + (text[i] - '0');
        if (i == 20) return wxInvalidDateTime;
        while (i++ < 23) millis *= 10;
        value.SetMillisecond(millis);
    }
    return value;
}

wxString wxResultSet::GetResultString(const wxString& strField)
{
    const int nIndex = LookupField(strField);
    if (nIndex == -1) return wxEmptyString;
    return GetResultString(nIndex);
}

void* wxResultSet::GetResultBlob(const wxString& strField, wxMemoryBuffer& Buffer)
{
    const int nIndex = LookupField(strField);
    return nIndex == -1 ? nullptr : GetResultBlob(nIndex, Buffer);
}

void wxResultSet::CloseMetaData()
{
    // Iterate through all of the metadata and close them all
    auto start = m_MetaData.begin();
    const auto stop = m_MetaData.end();
    while (start != stop)
    {
        delete *start;
        ++start;
    }
    m_MetaData.clear();
}

bool wxResultSet::CloseMetaData(wxResultSetMetaData* pMetaData)
{
    if (pMetaData != nullptr)
    {
        // Check if we have this metadata in our list
        if (m_MetaData.find(pMetaData) != m_MetaData.end())
        {
            // Remove the metadata pointer from the list and delete the pointer
            delete pMetaData;
            m_MetaData.erase(pMetaData);
            return true;
        }

        // Delete the pointer
        delete pMetaData;
        return true;
    }

    // Return false on nullptr pointer
    return false;
}

#include "wx/database/wxprec.h"

void wxDatabaseResultSet::IntegerOutOfRange()
{
    SetErrorCode(wxDATABASE_INCOMPATIBLE_FIELD_TYPE);
    SetErrorMessage(_("Integer is outside the range of the requested type"));
    ThrowDatabaseException();
}

// dtor()
wxDatabaseResultSet::~wxDatabaseResultSet()
{
    //wxPrintf(_("~wxDatabaseResultSet()\n"));
    CloseMetaData();
}

int wxDatabaseResultSet::GetResultInt(const wxString& strField)
{
    const int nIndex = LookupField(strField);
    return nIndex == -1 ? -1 : GetResultInt(nIndex);
}

wxString wxDatabaseResultSet::GetResultString(const wxString& strField)
{
    const int nIndex = LookupField(strField);
    if (nIndex == -1) return wxEmptyString;
    return GetResultString(nIndex);
}

long long wxDatabaseResultSet::GetResultLongLong(const wxString& field)
{
    const int index = LookupField(field);
    return index == -1 ? -1 : GetResultLongLong(index);
}

long long wxDatabaseResultSet::GetResultLongLong(int field)
{
    const wxString text = GetResultString(field);
    if (text.empty()) return 0;
    long long value;
    if (!text.ToLongLong(&value)) IntegerOutOfRange();
    return value;
}

wxDateTime wxDatabaseResultSet::GetResultDateTime(const wxString& field)
{
    const int index = LookupField(field);
    return index == -1 ? wxInvalidDateTime : GetResultDateTime(index);
}

wxDateTime wxDatabaseResultSet::GetResultDateTime(int field)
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

long wxDatabaseResultSet::GetResultLong(const wxString& strField)
{
    const int nIndex = LookupField(strField);
    return nIndex == -1 ? -1 : GetResultLong(nIndex);
}

bool wxDatabaseResultSet::GetResultBool(const wxString& strField)
{
    const int nIndex = LookupField(strField);
    return nIndex == -1 ? false : GetResultBool(nIndex);
}

wxDateTime wxDatabaseResultSet::GetResultDate(const wxString& strField)
{
    const int nIndex = LookupField(strField);
    return nIndex == -1 ? wxInvalidDateTime : GetResultDate(nIndex);
}

void* wxDatabaseResultSet::GetResultBlob(const wxString& strField, wxMemoryBuffer& Buffer)
{
    const int nIndex = LookupField(strField);
    return nIndex == -1 ? nullptr : GetResultBlob(nIndex, Buffer);
}

double wxDatabaseResultSet::GetResultDouble(const wxString& strField)
{
    const int nIndex = LookupField(strField);
    return nIndex == -1 ? -1 : GetResultDouble(nIndex);
}

bool wxDatabaseResultSet::IsFieldNull(const wxString& strField)
{
    const int nIndex = LookupField(strField);
    return nIndex == -1 ? true : IsFieldNull(nIndex);
}

void wxDatabaseResultSet::CloseMetaData()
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

bool wxDatabaseResultSet::CloseMetaData(wxResultSetMetaData* pMetaData)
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

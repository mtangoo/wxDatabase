#include "wx/database/wxprec.h"

// dtor()
wxPreparedStatement::~wxPreparedStatement()
{
    //wxPrintf(_("~wxPreparedStatement()\n"));
    CloseResultSets();
}

void wxPreparedStatement::CloseResultSets()
{
    // Iterate through all of the result sets and close them all
    auto start = m_ResultSets.begin();
    const auto stop = m_ResultSets.end();
    while (start != stop)
    {
        //wxPrintf(_("Deleting statement result set %d\n"), (*start));
        wxLogDebug(_("ResultSet NOT closed and cleaned up by the wxPreparedStatement dtor"));
        delete *start;
        ++start;
    }
    m_ResultSets.clear();
}

bool wxPreparedStatement::CloseResultSet(wxDatabaseResultSet* pResultSet)
{
    if (pResultSet != nullptr)
    {
        // Check if we have this result set in our list
        if (m_ResultSets.find(pResultSet) != m_ResultSets.end())
        {
            // Remove the result set pointer from the list and delete the pointer
            delete pResultSet;
            m_ResultSets.erase(pResultSet);
            return true;
        }

        // The result set wasn't found in the list, return false
        return false;
    }

    // Return false on nullptr pointer
    return false;
}

int wxPreparedStatement::GetParameterCount()
{
    return m_parameters.positions.empty() ? DoGetParameterCount() :
        static_cast<int>(m_parameters.positions.size());
}

int wxPreparedStatement::GetPlaceholderCount()
{
    return m_parameters.count ? m_parameters.count : DoGetParameterCount();
}

int wxPreparedStatement::GetParameterIndex(const wxString& name) const
{
    const auto it = m_parameters.names.find(name);
    return it == m_parameters.names.end() ? 0 : it->second;
}

bool wxPreparedStatement::HasParameter(const wxString& name) const
{
    return GetParameterIndex(name) != 0;
}

void wxPreparedStatement::ParameterError(const wxString& message)
{
    SetErrorCode(wxDATABASE_ERROR);
    SetErrorMessage(message);
    ThrowDatabaseException();
}

template<typename F>
void wxPreparedStatement::Bind(int position, F apply)
{
    ResetErrorCodes();
    if (position < 1 || position > GetParameterCount())
        return ParameterError("Unknown SQL parameter");

    if (m_parameters.positions.empty())
    {
        apply(position);
        return;
    }

    m_parameters.bound[position - 1] = false;
    for (int slot : m_parameters.positions[position - 1])
    {
        apply(slot);
        if (GetErrorCode() != wxDATABASE_OK) return;
    }
    m_parameters.bound[position - 1] = true;
}

bool wxPreparedStatement::CheckBindings()
{
    if (m_strict)
    {
        for (bool bound : m_parameters.bound)
        {
            if (!bound)
            {
                ParameterError("Unbound SQL parameter");
                return false;
            }
        }
    }
    return true;
}

int wxPreparedStatement::RunQuery()
{
    return CheckBindings() ? DoRunQuery() : wxDATABASE_QUERY_RESULT_ERROR;
}

wxDatabaseResultSet* wxPreparedStatement::RunQueryWithResults()
{
    return CheckBindings() ? DoRunQueryWithResults() : nullptr;
}

// Text protocols can bind these losslessly without converting through double.
void wxPreparedStatement::DoSetParamLongLong(int position, long long value)
{
    DoSetParamString(position, wxString::Format("%lld", value));
}

void wxPreparedStatement::DoSetParamDateTime(int position, const wxDateTime& value)
{
    DoSetParamString(position, value.FormatISOCombined(' ') +
                     wxString::Format(".%03d", static_cast<int>(value.GetMillisecond())));
}

void wxPreparedStatement::SetParamInt(int position, int nValue)
{
    Bind(position, [&](int slot) { DoSetParamInt(slot, nValue); });
}

void wxPreparedStatement::SetParamInt(const wxString& name, int nValue)
{
    SetParamInt(GetParameterIndex(name), nValue);
}

void wxPreparedStatement::SetParamLongLong(int position, long long nValue)
{
    Bind(position, [&](int slot) { DoSetParamLongLong(slot, nValue); });
}

void wxPreparedStatement::SetParamLongLong(const wxString& name, long long nValue)
{
    SetParamLongLong(GetParameterIndex(name), nValue);
}

void wxPreparedStatement::SetParamDouble(int position, double dblValue)
{
    Bind(position, [&](int slot) { DoSetParamDouble(slot, dblValue); });
}

void wxPreparedStatement::SetParamDouble(const wxString& name, double dblValue)
{
    SetParamDouble(GetParameterIndex(name), dblValue);
}

void wxPreparedStatement::SetParamString(int position, const wxString& strValue)
{
    Bind(position, [&](int slot) { DoSetParamString(slot, strValue); });
}

void wxPreparedStatement::SetParamString(const wxString& name, const wxString& strValue)
{
    SetParamString(GetParameterIndex(name), strValue);
}

void wxPreparedStatement::SetParamNull(int position)
{
    Bind(position, [&](int slot) { DoSetParamNull(slot); });
}

void wxPreparedStatement::SetParamNull(const wxString& name)
{
    SetParamNull(GetParameterIndex(name));
}

void wxPreparedStatement::SetParamBlob(int position, const wxMemoryBuffer& buffer)
{
    SetParamBlob(position, buffer.GetData(), static_cast<long>(buffer.GetDataLen()));
}

void wxPreparedStatement::SetParamBlob(const wxString& name, const wxMemoryBuffer& buffer)
{
    SetParamBlob(name, buffer.GetData(), static_cast<long>(buffer.GetDataLen()));
}

void wxPreparedStatement::SetParamBlob(int position, const void* pData, long nDataLength)
{
    Bind(position, [&](int slot) { DoSetParamBlob(slot, pData, nDataLength); });
}

void wxPreparedStatement::SetParamBlob(const wxString& name, const void* pData, long nDataLength)
{
    SetParamBlob(GetParameterIndex(name), pData, nDataLength);
}

void wxPreparedStatement::SetParamDate(int position, const wxDateTime& dateValue)
{
    Bind(position, [&](int slot) { DoSetParamDate(slot, dateValue); });
}

void wxPreparedStatement::SetParamDate(const wxString& name, const wxDateTime& dateValue)
{
    SetParamDate(GetParameterIndex(name), dateValue);
}

void wxPreparedStatement::SetParamDateTime(int position, const wxDateTime& dateValue)
{
    if (!dateValue.IsValid()) return SetParamNull(position);
    Bind(position, [&](int slot) { DoSetParamDateTime(slot, dateValue); });
}

void wxPreparedStatement::SetParamDateTime(const wxString& name, const wxDateTime& dateValue)
{
    SetParamDateTime(GetParameterIndex(name), dateValue);
}

void wxPreparedStatement::SetParamBool(int position, bool bValue)
{
    Bind(position, [&](int slot) { DoSetParamBool(slot, bValue); });
}

void wxPreparedStatement::SetParamBool(const wxString& name, bool bValue)
{
    SetParamBool(GetParameterIndex(name), bValue);
}

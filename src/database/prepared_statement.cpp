#include "wx/database/wxprec.h"
#include "decimal_codec.h"

// dtor()
wxPreparedStatement::~wxPreparedStatement()
{
    CloseResultSets();
}

void wxPreparedStatement::CloseResultSets()
{
    // Iterate through all of the result sets and close them all
    auto start = m_ResultSets.begin();
    const auto stop = m_ResultSets.end();
    while (start != stop)
    {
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
    if (GetCallInfo()) return static_cast<int>(m_parameters.positions.size());
    return m_parameters.positions.empty() ? DoGetParameterCount() : static_cast<int>(m_parameters.positions.size());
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

template <typename F>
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
        for (const bool bound : m_parameters.bound)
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

void wxPreparedStatement::SetParamNull(const int position)
{
    Bind(position, [&](int slot) { DoSetParamNull(slot); });
}

void wxPreparedStatement::SetParamNull(const wxString& name)
{
    SetParamNull(GetParameterIndex(name));
}

void wxPreparedStatement::SetParamBool(const int position, const bool bValue)
{
    Bind(position, [&](int slot) { DoSetParamBool(slot, bValue); });
}

void wxPreparedStatement::SetParamBool(const wxString& name, const bool bValue)
{
    SetParamBool(GetParameterIndex(name), bValue);
}

void wxPreparedStatement::SetParamInt(const int position, const int nValue)
{
    Bind(position, [&](int slot) { DoSetParamInt(slot, nValue); });
}

void wxPreparedStatement::SetParamInt(const wxString& name, const int nValue)
{
    SetParamInt(GetParameterIndex(name), nValue);
}

void wxPreparedStatement::SetParamLong(int position, const long value)
{
    SetParamLongLong(position, value);
}

void wxPreparedStatement::SetParamLong(const wxString& name, const long value)
{
    SetParamLong(GetParameterIndex(name), value);
}

void wxPreparedStatement::DoSetParamLongLong(int position, const long long value)
{
    DoSetParamString(position, wxString::Format("%lld", value));
}

void wxPreparedStatement::SetParamLongLong(int position, const long long nValue)
{
    Bind(position, [&](int slot) { DoSetParamLongLong(slot, nValue); });
}

void wxPreparedStatement::SetParamLongLong(const wxString& name, const long long nValue)
{
    SetParamLongLong(GetParameterIndex(name), nValue);
}

void wxPreparedStatement::SetParamDouble(const int position, const double dblValue)
{
    Bind(position, [&](int slot) { DoSetParamDouble(slot, dblValue); });
}

void wxPreparedStatement::SetParamDouble(const wxString& name, const double dblValue)
{
    SetParamDouble(GetParameterIndex(name), dblValue);
}

void wxPreparedStatement::SetParamDecimal(int position, const bignum::decimal& value)
{
    const auto text = wxDatabaseDecimal::Format(value);
    Bind(position, [&](int slot)
    {
        if (text.empty())
        {
            SetErrorCode(wxDATABASE_INCOMPATIBLE_FIELD_TYPE);
            SetErrorMessage("Decimal exceeds the supported precision or requires rounding");
            ThrowDatabaseException();
            return;
        }
        DoSetParamDecimal(slot, text);
    });
}

void wxPreparedStatement::SetParamDecimal(const wxString& name, const bignum::decimal& value)
{
    SetParamDecimal(GetParameterIndex(name), value);
}

void wxPreparedStatement::DoSetParamDecimal(int position, const std::string& text)
{
    DoSetParamString(position, wxString::FromAscii(text.c_str()));
}

void wxPreparedStatement::SetParamTime(const int position, const wxTimeSpan& value)
{
    Bind(position, [&](int slot)
    {
        const auto ms = value.GetMilliseconds().GetValue();
        if (ms < 0 || ms >= 86400000)
        {
            SetErrorCode(wxDATABASE_INCOMPATIBLE_FIELD_TYPE);
            SetErrorMessage("Time of day must be between 00:00:00.000 and 23:59:59.999");
            ThrowDatabaseException();
            return;
        }
        DoSetParamTime(slot, value);
    });
}

void wxPreparedStatement::SetParamTime(const wxString& name, const wxTimeSpan& value)
{
    SetParamTime(GetParameterIndex(name), value);
}

void wxPreparedStatement::DoSetParamTime(const int position, const wxTimeSpan& value)
{
    const int ms = static_cast<int>(value.GetMilliseconds().GetValue());
    DoSetParamString(position, wxString::Format("%02d:%02d:%02d.%03d",
                                                ms / 3600000, ms / 60000 % 60, ms / 1000 % 60, ms % 1000));
}

void wxPreparedStatement::SetParamDate(int position, const wxDateTime& dateValue)
{
    Bind(position, [&](int slot) { DoSetParamDate(slot, dateValue); });
}

void wxPreparedStatement::SetParamDate(const wxString& name, const wxDateTime& dateValue)
{
    SetParamDate(GetParameterIndex(name), dateValue);
}

void wxPreparedStatement::DoSetParamDateTime(int position, const wxDateTime& value)
{
    DoSetParamString(position, value.FormatISOCombined(' ') +
                     wxString::Format(".%03d", static_cast<int>(value.GetMillisecond())));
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

void wxPreparedStatement::SetParamString(int position, const wxString& strValue)
{
    Bind(position, [&](int slot) { DoSetParamString(slot, strValue); });
}

void wxPreparedStatement::SetParamString(const wxString& name, const wxString& strValue)
{
    SetParamString(GetParameterIndex(name), strValue);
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

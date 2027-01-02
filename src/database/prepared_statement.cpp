#include "wx/database/wxprec.h"
#include "decimal_codec.h"

#include <algorithm>
#include <sstream>

// Copy values while the driver's row buffers are valid. Keep decimal text
// lossless and use native buffers for binary and temporal values.
struct wxPreparedStatement::Output
{
    bool null = true;
    wxString text;
    wxMemoryBuffer blob{0};
    wxDateTime date;
    wxTimeSpan time;

    void Read(wxDatabaseResultSet& rows, int column, int type)
    {
        null = rows.IsFieldNull(column);
        if (null) return;
        using M = wxResultSetMetaData;
        switch (type)
        {
            case M::COLUMN_BOOL: text = rows.GetResultBool(column) ? "1" : "0"; break;
            case M::COLUMN_INTEGER:
            case M::COLUMN_LONG_LONG:
                text = wxString::Format("%lld", rows.GetResultLongLong(column));
                break;
            case M::COLUMN_DOUBLE:
            {
                std::ostringstream value;
                value.imbue(std::locale::classic());
                value.precision(std::numeric_limits<double>::max_digits10);
                value << rows.GetResultDouble(column);
                text = wxString::FromAscii(value.str().c_str());
                break;
            }
            case M::COLUMN_DECIMAL:
                text = rows.DoGetResultDecimal(column);
                break;
            case M::COLUMN_DATE:
                date = rows.GetResultDate(column);
                if (date.IsValid()) text = date.FormatISODate();
                break;
            case M::COLUMN_DATETIME:
                date = rows.GetResultDateTime(column);
                if (date.IsValid()) text = date.FormatISOCombined();
                break;
            case M::COLUMN_TIME:
                time = rows.GetResultTime(column);
                text = time.Format("%H:%M:%S.%l");
                break;
            case M::COLUMN_BLOB: rows.GetResultBlob(column, blob); break;
            default: text = rows.GetResultString(column); break;
        }
    }

    bool Boolean() const
    {
        return !null && (text == "1" || text.IsSameAs("true", false) || text.IsSameAs("t", false));
    }

    template<typename T>
    T Integer(wxPreparedStatement& stmt) const
    {
        if (null) return 0;
        long long value;
        if (!text.ToLongLong(&value) || value < (std::numeric_limits<T>::min)() ||
            value > (std::numeric_limits<T>::max)())
        {
            stmt.ParameterError("Invalid or out-of-range integer output");
            return 0;
        }
        return static_cast<T>(value);
    }

    double Double(wxPreparedStatement& stmt) const
    {
        double value = 0;
        if (!null && !text.ToCDouble(&value)) stmt.ParameterError("Invalid floating-point output");
        return value;
    }

    bignum::decimal Decimal(wxPreparedStatement& stmt) const
    {
        bignum::decimal value;
        if (!null && !wxDatabaseDecimal::Parse(text.utf8_string(), value))
            stmt.ParameterError("Invalid decimal output");
        return value;
    }

    void* Blob(wxMemoryBuffer& buffer) const
    {
        buffer.Clear();
        if (null || !blob.GetDataLen()) return nullptr;
        buffer.AppendData(blob.GetData(), blob.GetDataLen());
        return buffer.GetData();
    }
};

struct wxPreparedStatement::CallOutputs
{
    // Slot zero is the scalar return. Other slots use declaration ordinals.
    std::vector<int> slots;
    std::vector<Output> values;
};

wxPreparedStatement::wxPreparedStatement() = default;

void wxPreparedStatement::InitializeOutputs()
{
    m_outputs.reset(new CallOutputs);
    if (!m_call.returnsTable && (m_call.isFunction || !m_call.returnType.empty()) &&
        m_call.returnType != "REF CURSOR")
        m_outputs->slots.push_back(0);
    int index = 0;
    for (const auto& p : m_call.parameters)
    {
        ++index;
        if (p.mode != wxCallParameter::Mode::In && p.sqlType != "REF CURSOR")
            m_outputs->slots.push_back(index);
    }
}

bool wxDatabaseResultSet::RowAvailable()
{
    if (m_callStatement && m_firstRow)
    {
        m_firstRow = false;
        m_callStatement->CaptureOutputs(*this);
    }
    return true;
}

void wxDatabaseResultSet::BeginResultSet()
{
    m_firstRow = true;
    if (m_callStatement) m_callStatement->m_outputs->values.clear();
}

void wxPreparedStatement::CaptureOutputs(wxDatabaseResultSet& rows)
{
    const auto& slots = m_outputs->slots;
    auto* meta = rows.GetMetaData();
    if (!meta || meta->GetColumnCount() != static_cast<int>(slots.size())) return;
    int column = 0;
    for (int slot : slots)
    {
        ++column;
        const wxString name = slot ? m_call.parameters[slot - 1].name : wxString("return_value");
        if (!name.empty() && !meta->GetColumnName(column).IsSameAs(name, false)) return;
    }

    std::vector<Output> values(m_call.parameters.size() + 1);
    column = 0;
    for (int slot : slots)
    {
        ++column;
        values[slot].Read(rows, column, meta->GetColumnType(column));
    }
    m_outputs->values.swap(values);
}

int wxPreparedStatement::OutputIndex(const wxString& name)
{
    if (!name.empty())
        for (size_t i = 0; i < m_call.parameters.size(); ++i)
            if (m_call.parameters[i].name == name) return static_cast<int>(i + 1);
    return 0;
}

const wxPreparedStatement::Output& wxPreparedStatement::ReadOutput(int position, bool returnValue)
{
    static const Output empty;
    if (!m_outputs || (!returnValue && position <= 0) ||
        std::find(m_outputs->slots.begin(), m_outputs->slots.end(), position) == m_outputs->slots.end())
    {
        ParameterError(returnValue ? "No scalar return value" : "Unknown or non-output parameter");
        return empty;
    }
    if (m_outputs->values.empty())
    {
        ParameterError("Call outputs unavailable. Execute the call or read its output row first");
        return empty;
    }
    return m_outputs->values[position];
}

bool wxPreparedStatement::Execute()
{
    if (!GetCallInfo())
    {
        ParameterError("Execute requires PrepareCall");
        return false;
    }
    auto close = [this](wxDatabaseResultSet* r) { CloseResultSet(r); };
    std::unique_ptr<wxDatabaseResultSet, decltype(close)> rows(RunQueryWithResults(), close);
    if (!rows) return false;
    do
    {
        while (rows->Next()) {}
    } while (rows->GetErrorCode() == wxDATABASE_OK && rows->NextResultSet());
    if (rows->GetErrorCode() != wxDATABASE_OK)
    {
        m_outputs->values.clear();
        SetErrorCode(rows->GetErrorCode());
        SetErrorMessage(rows->GetErrorMessage());
        ThrowDatabaseException();
        return false;
    }
    if (!m_outputs->slots.empty() && m_outputs->values.empty())
    {
        ParameterError("Expected output row was not returned");
        return false;
    }
    return true;
}

bool wxPreparedStatement::GetParamBool(int position)
{
    return ReadOutput(position).Boolean();
}

bool wxPreparedStatement::GetReturnValueBool()
{
    return ReadOutput(0, true).Boolean();
}

int wxPreparedStatement::GetParamInt(int position)
{
    return ReadOutput(position).Integer<int>(*this);
}

int wxPreparedStatement::GetReturnValueInt()
{
    return ReadOutput(0, true).Integer<int>(*this);
}

long wxPreparedStatement::GetParamLong(int position)
{
    return ReadOutput(position).Integer<long>(*this);
}

long wxPreparedStatement::GetReturnValueLong()
{
    return ReadOutput(0, true).Integer<long>(*this);
}

long long wxPreparedStatement::GetParamLongLong(int position)
{
    return ReadOutput(position).Integer<long long>(*this);
}

long long wxPreparedStatement::GetReturnValueLongLong()
{
    return ReadOutput(0, true).Integer<long long>(*this);
}

double wxPreparedStatement::GetParamDouble(int position)
{
    return ReadOutput(position).Double(*this);
}

double wxPreparedStatement::GetReturnValueDouble()
{
    return ReadOutput(0, true).Double(*this);
}

bignum::decimal wxPreparedStatement::GetParamDecimal(int position)
{
    return ReadOutput(position).Decimal(*this);
}

bignum::decimal wxPreparedStatement::GetReturnValueDecimal()
{
    return ReadOutput(0, true).Decimal(*this);
}

wxTimeSpan wxPreparedStatement::GetParamTime(int position)
{
    return ReadOutput(position).time;
}

wxTimeSpan wxPreparedStatement::GetReturnValueTime()
{
    return ReadOutput(0, true).time;
}

wxDateTime wxPreparedStatement::GetParamDate(int position)
{
    return ReadOutput(position).date;
}

wxDateTime wxPreparedStatement::GetReturnValueDate()
{
    return ReadOutput(0, true).date;
}

wxDateTime wxPreparedStatement::GetParamDateTime(int position)
{
    return ReadOutput(position).date;
}

wxDateTime wxPreparedStatement::GetReturnValueDateTime()
{
    return ReadOutput(0, true).date;
}

wxString wxPreparedStatement::GetParamString(int position)
{
    return ReadOutput(position).text;
}

wxString wxPreparedStatement::GetReturnValueString()
{
    return ReadOutput(0, true).text;
}

bool wxPreparedStatement::IsParamNull(int position)
{
    return ReadOutput(position).null;
}

bool wxPreparedStatement::IsReturnValueNull()
{
    return ReadOutput(0, true).null;
}

void* wxPreparedStatement::GetParamBlob(int position, wxMemoryBuffer& buffer)
{
    return ReadOutput(position).Blob(buffer);
}

void* wxPreparedStatement::GetReturnValueBlob(wxMemoryBuffer& buffer)
{
    return ReadOutput(0, true).Blob(buffer);
}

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
    if (m_outputs)
    {
        if (!m_ResultSets.empty())
        {
            ParameterError("Close the previous call result before executing again");
            return false;
        }
        m_outputs->values.clear();
        ResetErrorCodes();
    }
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
    if (!CheckBindings()) return nullptr;
    auto* rows = DoRunQueryWithResults();
    if (rows && m_outputs && !m_outputs->slots.empty()) rows->m_callStatement = this;
    return rows;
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

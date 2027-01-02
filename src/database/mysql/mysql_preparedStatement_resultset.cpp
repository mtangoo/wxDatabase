#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_MYSQL

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace
{
    template <typename T>
    T ReadMysqlValue(const MYSQL_BIND* field)
    {
        T value{};
        if (field && field->buffer && !*field->is_null && field->buffer_length >= sizeof(T))
            std::memcpy(&value, field->buffer, sizeof(T));
        return value;
    }
}

wxMysqlPreparedStatementResultSet::wxMysqlPreparedStatementResultSet(wxMysqlDynamicInterface* pInterface)
    : wxDatabaseResultSet()
{
    m_pInterface = pInterface;
    m_pStatement = nullptr;
    m_pResultBindings = nullptr;
    m_bManageStatement = false;
}

wxMysqlPreparedStatementResultSet::wxMysqlPreparedStatementResultSet(wxMysqlDynamicInterface* pInterface,
                                                                     MYSQL_STMT* pStatement,
                                                                     const bool bManageStatement /* = false*/)
    : wxDatabaseResultSet()
{
    m_pInterface = pInterface;
    m_pStatement = pStatement;
    m_pResultBindings = nullptr;
    m_bManageStatement = bManageStatement;
    BindColumns();
}

void wxMysqlPreparedStatementResultSet::BindColumns()
{
    MYSQL_RES* pResultMetadata = m_pInterface->GetMysqlStmtResultMetadata()(m_pStatement);
    if (!pResultMetadata)
    {
        if (!m_pInterface->GetMysqlStmtErrno()(m_pStatement)) return;
        SetErrorCode(wxMysqlDatabase::TranslateErrorCode(m_pInterface->GetMysqlStmtErrno()(m_pStatement)));
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlStmtError()(m_pStatement)));
        ThrowDatabaseException();
    }
    else
    {
        const int nParameters = m_pInterface->GetMysqlNumFields()(pResultMetadata);
        m_pResultBindings = new MYSQL_BIND[nParameters];
        memset(m_pResultBindings, 0, sizeof(MYSQL_BIND) * nParameters);

        MYSQL_BIND* pCurrentBinding = m_pResultBindings;
        MYSQL_FIELD const* pCurrentField = m_pInterface->GetMysqlFetchField()(pResultMetadata);
        for (int i = 0; i < nParameters; i++)
        {
            // Set up the map so we can look this value up later
            wxString strFieldName = ConvertFromUnicodeStream(
                pCurrentField->name, static_cast<size_t>(pCurrentField->name_length));

            auto* pParameter = new wxMysqlPreparedStatementParameter(
                pCurrentBinding, pCurrentField);
            if (pParameter)
                pParameter->SetEncoding(GetEncoding());

            m_BindingWrappers[i] = pParameter;
            m_FieldLookupMap[strFieldName] = i;

            // Move to the next fields
            pCurrentBinding++;
            pCurrentField++;
        }
        m_pInterface->GetMysqlStmtBindResult()(m_pStatement, m_pResultBindings);
        m_pInterface->GetMysqlFreeResult()(pResultMetadata);
    }
}

wxMysqlPreparedStatementResultSet::~wxMysqlPreparedStatementResultSet()
{
    Close();
}

bool wxMysqlPreparedStatementResultSet::Next()
{
    if (!m_pResultBindings) return false;
    ClearPreviousData();
    const int status = m_pInterface->GetMysqlStmtFetch()(m_pStatement);
    if (status == MYSQL_NO_DATA) return false;
    if (status == 0 || status == MYSQL_DATA_TRUNCATED) return RowAvailable();
    SetErrorCode(wxDATABASE_ERROR);
    SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlStmtError()(m_pStatement)));
    ThrowDatabaseException();
    return false;
}

void wxMysqlPreparedStatementResultSet::ReleaseColumns()
{
    CloseMetaData();
    m_FieldLookupMap.clear();
    auto start = m_BindingWrappers.begin();
    const auto stop = m_BindingWrappers.end();
    while (start != stop)
    {
        wxDELETE((*start).second);
        ++start;
    }
    m_BindingWrappers.clear();

    wxDELETEA(m_pResultBindings);

    m_pInterface->GetMysqlStmtFreeResult()(m_pStatement);
}

bool wxMysqlPreparedStatementResultSet::NextResultSet()
{
    const auto next = m_pInterface->GetMysqlStmtNextResult();
    if (!m_pStatement || !next || !m_pResultBindings) return false;
    ReleaseColumns();
    const int status = next(m_pStatement);
    if (status < 0) return false;
    if (status > 0)
    {
        SetErrorCode(wxDATABASE_ERROR);
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlStmtError()(m_pStatement)));
        ThrowDatabaseException();
        return false;
    }
    BindColumns();
    if (!m_pResultBindings) return false;
    BeginResultSet();
    return true;
}

void wxMysqlPreparedStatementResultSet::Close()
{
    if (!m_pStatement) return;
    ReleaseColumns();
    const auto next = m_pInterface->GetMysqlStmtNextResult();
    while (next && next(m_pStatement) == 0)
        m_pInterface->GetMysqlStmtFreeResult()(m_pStatement);
    if (m_bManageStatement) m_pInterface->GetMysqlStmtClose()(m_pStatement);
    m_pStatement = nullptr;
}

// get field
bool wxMysqlPreparedStatementResultSet::IsFieldNull(const int nField)
{
    MYSQL_BIND const* pResultBinding = GetResultBinding(nField);
    return *pResultBinding->is_null;
}

bool wxMysqlPreparedStatementResultSet::GetResultBool(const int nField)
{
    return GetResultLong(nField) != 0;
}

int wxMysqlPreparedStatementResultSet::GetResultInt(const int nField)
{
    return CheckedInteger<int>(GetResultLong(nField));
}

long wxMysqlPreparedStatementResultSet::GetResultLong(const int nField)
{
    return CheckedInteger<long>(GetResultLongLong(nField));
}

long long wxMysqlPreparedStatementResultSet::GetResultLongLong(const int nField)
{
    const auto* field = GetResultBinding(nField);
    if (!field || *field->is_null) return 0;

    switch (field->buffer_type)
    {
        case MYSQL_TYPE_TINY:
            return field->is_unsigned ? ReadMysqlValue<std::uint8_t>(field) : ReadMysqlValue<std::int8_t>(field);
        case MYSQL_TYPE_SHORT:
        case MYSQL_TYPE_YEAR:
            return field->is_unsigned ? ReadMysqlValue<std::uint16_t>(field) : ReadMysqlValue<std::int16_t>(field);
        case MYSQL_TYPE_INT24:
        case MYSQL_TYPE_LONG:
            if (field->is_unsigned) return ReadMysqlValue<std::uint32_t>(field);
            return ReadMysqlValue<std::int32_t>(field);
        case MYSQL_TYPE_LONGLONG:
            if (field->is_unsigned)
            {
                const auto value = ReadMysqlValue<std::uint64_t>(field);
                if (value > static_cast<std::uint64_t>((std::numeric_limits<long long>::max)())) IntegerOutOfRange();
                return static_cast<long long>(value);
            }
            return ReadMysqlValue<std::int64_t>(field);
        case MYSQL_TYPE_BIT:
            {
                const auto* bytes = static_cast<const unsigned char*>(field->buffer);
                std::uint64_t bits = 0;
                for (unsigned long i = 0; i < *field->length && i < field->buffer_length; ++i)
                    bits = (bits << 8) | bytes[i];
                if (bits > static_cast<std::uint64_t>((std::numeric_limits<long long>::max)())) IntegerOutOfRange();
                return static_cast<long long>(bits);
            }
        default: return 0;
    }
}

double wxMysqlPreparedStatementResultSet::GetResultDouble(const int nField)
{
    const auto* field = GetResultBinding(nField);
    if (!field) return 0.0;
    if (field->buffer_type == MYSQL_TYPE_FLOAT) return ReadMysqlValue<float>(field);
    if (field->buffer_type == MYSQL_TYPE_DOUBLE) return ReadMysqlValue<double>(field);
    return 0.0;
}

long long wxMysqlPreparedStatementResultSet::DoGetResultTime(int field)
{
    const auto* binding = GetResultBinding(field);
    if (!binding || binding->buffer_type != MYSQL_TYPE_TIME) return -1;
    const auto time = ReadMysqlValue<MYSQL_TIME>(binding);
    if (time.neg || time.day || time.hour >= 24) return -1;
    return ((time.hour * 60 + time.minute) * 60 + time.second) * 1000 + time.second_part / 1000;
}

wxDateTime wxMysqlPreparedStatementResultSet::GetResultDate(const int nField)
{
    const auto* field = GetResultBinding(nField);
    if (!field || (field->buffer_type != MYSQL_TYPE_DATE && field->buffer_type != MYSQL_TYPE_DATETIME &&
        field->buffer_type != MYSQL_TYPE_TIMESTAMP))
        return wxInvalidDateTime;

    const auto date = ReadMysqlValue<MYSQL_TIME>(field);
    if (!date.day || !date.month || date.month > 12) return wxInvalidDateTime;
    return wxDateTime(date.day, static_cast<wxDateTime::Month>(date.month - 1), date.year,
                      date.hour, date.minute, date.second, date.second_part / 1000);
}

wxString wxMysqlPreparedStatementResultSet::GetResultString(const int nField)
{
    const auto* field = GetResultBinding(nField);
    if (!field || *field->is_null || !field->buffer) return {};
    if (*field->length > field->buffer_length)
    {
        SetErrorCode(wxDATABASE_ENCODING_ERROR);
        SetErrorMessage("Truncated MySQL text field");
        ThrowDatabaseException();
    }
    return ConvertFromUnicodeStream(static_cast<const char*>(field->buffer), static_cast<size_t>(*field->length));
}

void* wxMysqlPreparedStatementResultSet::GetResultBlob(int nField, wxMemoryBuffer& Buffer)
{
    void* pReturn = nullptr;
    MYSQL_BIND const* pResultBinding = GetResultBinding(nField);
    if (pResultBinding != nullptr)
    {
        if ((*(pResultBinding->is_null) == false))
        {
            const auto nBufferLength = (std::min)(*pResultBinding->length, pResultBinding->buffer_length);

            wxMemoryBuffer tempBuffer(nBufferLength);
            void* pBuffer = tempBuffer.GetWriteBuf(nBufferLength);
            memcpy(pBuffer, pResultBinding->buffer, nBufferLength);
            tempBuffer.UngetWriteBuf(nBufferLength);
            tempBuffer.SetDataLen(nBufferLength);
            tempBuffer.SetBufSize(nBufferLength);
            Buffer = tempBuffer;

            pReturn = Buffer.GetData();
        }
        else
        {
            wxMemoryBuffer tempBuffer(0);
            tempBuffer.SetDataLen(0);
            tempBuffer.SetBufSize(0);
            Buffer = tempBuffer;
        }
    }
    else
    {
        wxMemoryBuffer tempBuffer(0);
        tempBuffer.SetDataLen(0);
        tempBuffer.SetBufSize(0);
        Buffer = tempBuffer;
    }

    return pReturn;
}

int wxMysqlPreparedStatementResultSet::LookupField(const wxString& strField)
{
    const auto SearchIterator = m_FieldLookupMap.find(strField);
    if (SearchIterator == m_FieldLookupMap.end())
    {
        const wxString msg(_("Field '") + strField + _("' not found in the resultset"));
#if wxUSE_DATABASE_EXCEPTIONS
        throw wxDatabaseException(wxDATABASE_FIELD_NOT_IN_RESULTSET, msg);
#else
        wxLogError(msg);
        return -1;
#endif
    }

    return SearchIterator->second + 1; // Add +1 to make the result set 1-based rather than 0-based
}

MYSQL_BIND* wxMysqlPreparedStatementResultSet::GetResultBinding(const int nField)
{
    const auto finder = m_BindingWrappers.find(nField - 1);
    if (finder == m_BindingWrappers.end())
    {
        const wxString msg(_("Field '") + wxString::Format(_("%d"), nField) + _("' not found in the resultset"));
#if wxUSE_DATABASE_EXCEPTIONS
        throw wxDatabaseException(wxDATABASE_FIELD_NOT_IN_RESULTSET, msg);
#else
        wxLogError(msg);
        return nullptr;
#endif
    }

    return finder->second->GetMysqlBind();
}

wxResultSetMetaData* wxMysqlPreparedStatementResultSet::GetMetaData()
{
    if (!m_pResultBindings) return nullptr;
    auto* pMetaData = new wxMysqlResultSetMetaData(m_pInterface, m_pInterface->GetMysqlStmtResultMetadata()
                                                   (m_pStatement));
    LogMetaDataForCleanup(pMetaData);
    return pMetaData;
}

void wxMysqlPreparedStatementResultSet::ClearPreviousData()
{
    // Go through all the bindings and clear the data resetting for the next retrieval
    auto start = m_BindingWrappers.begin();
    const auto stop = m_BindingWrappers.end();
    while (start != stop)
    {
        start->second->ClearBuffer();
        ++start;
    }
}

#endif //wxUSE_DATABASE_MYSQL

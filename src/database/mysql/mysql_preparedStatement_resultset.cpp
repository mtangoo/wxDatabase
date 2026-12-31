#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_MYSQL

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace
{
template<typename T>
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
                                                                     bool bManageStatement /* = false*/)
    : wxDatabaseResultSet()
{
    m_pInterface = pInterface;
    m_pStatement = pStatement;
    m_pResultBindings = nullptr;
    m_bManageStatement = bManageStatement;
    MYSQL_RES* pResultMetadata = m_pInterface->GetMysqlStmtResultMetadata()(m_pStatement);
    if (!pResultMetadata)
    {
        SetErrorCode(wxMysqlDatabase::TranslateErrorCode(m_pInterface->GetMysqlStmtErrno()(m_pStatement)));
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlStmtError()(m_pStatement)));
        ThrowDatabaseException();
    }
    else
    {
        int nParameters = m_pInterface->GetMysqlNumFields()(pResultMetadata);
        m_pResultBindings = new MYSQL_BIND[nParameters];
        memset(m_pResultBindings, 0, sizeof(MYSQL_BIND) * nParameters);

        MYSQL_BIND* pCurrentBinding = m_pResultBindings;
        MYSQL_FIELD* pCurrentField = m_pInterface->GetMysqlFetchField()(pResultMetadata);
        for (int i = 0; i < nParameters; i++)
        {
            // Set up the map so we can look this value up later
            wxString strFieldName = ConvertFromUnicodeStream(pCurrentField->name);

            wxMysqlPreparedStatementParameter* pParameter = new wxMysqlPreparedStatementParameter(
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
    ClearPreviousData();
    return (m_pInterface->GetMysqlStmtFetch()(m_pStatement) != MYSQL_NO_DATA);
}

void wxMysqlPreparedStatementResultSet::Close()
{
    ResetErrorCodes();

    CloseMetaData();

    MYSQL_RES* pResultMetadata = m_pInterface->GetMysqlStmtResultMetadata()(m_pStatement);
    if (!pResultMetadata)
    {
        SetErrorCode(wxMysqlDatabase::TranslateErrorCode(m_pInterface->GetMysqlStmtErrno()(m_pStatement)));
        SetErrorMessage(ConvertFromUnicodeStream(m_pInterface->GetMysqlStmtError()(m_pStatement)));
        ThrowDatabaseException();
    }
    else
    {
        int nParameters = m_pInterface->GetMysqlNumFields()(pResultMetadata);
        for (int i = 0; i < nParameters; i++)
        {
            //      int nType = m_pResultBindings[i].buffer_type;
            //      if (nType == MYSQL_TYPE_STRING || nType == MYSQL_TYPE_VAR_STRING || nType == MYSQL_TYPE_BLOB
            //          || nType == MYSQL_TYPE_TINY_BLOB || nType == MYSQL_TYPE_MEDIUM_BLOB || nType == MYSQL_TYPE_LONG_BLOB)
            //      {
            //      void* pData = m_pResultBindings[i].buffer;
            //      if (pData != nullptr)
            //      {
            //        free(m_pResultBindings[i].buffer);
            //        m_pResultBindings[i].buffer = nullptr;
            //      }
            //      }
        }
        m_pInterface->GetMysqlFreeResult()(pResultMetadata);
    }

    IntToMysqlParameterMap::iterator start = m_BindingWrappers.begin();
    IntToMysqlParameterMap::iterator stop = m_BindingWrappers.end();

    while (start != stop)
    {
        wxDELETE((*start).second);
        start++;
    }
    m_BindingWrappers.clear();

    wxDELETEA(m_pResultBindings);

    if (m_pStatement != nullptr)
    {
        m_pInterface->GetMysqlStmtFreeResult()(m_pStatement);
        if (m_bManageStatement)
            m_pInterface->GetMysqlStmtClose()(m_pStatement);
        m_pStatement = nullptr;
    }
}

// get field
int wxMysqlPreparedStatementResultSet::GetResultInt(int nField)
{
    return CheckedInteger<int>(GetResultLong(nField));
}

wxString wxMysqlPreparedStatementResultSet::GetResultString(int nField)
{
    const auto* field = GetResultBinding(nField);
    if (!field || *field->is_null || !field->buffer) return {};
    const auto length = (std::min)(*field->length, field->buffer_length);
    return wxString::FromUTF8(static_cast<const char*>(field->buffer), length);
}

long wxMysqlPreparedStatementResultSet::GetResultLong(int nField)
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
            if (field->is_unsigned) return CheckedInteger<long>(ReadMysqlValue<std::uint32_t>(field));
            return ReadMysqlValue<std::int32_t>(field);
        case MYSQL_TYPE_LONGLONG:
            if (field->is_unsigned)
            {
                const auto value = ReadMysqlValue<std::uint64_t>(field);
                if (value > static_cast<std::uint64_t>((std::numeric_limits<long>::max)())) IntegerOutOfRange();
                return static_cast<long>(value);
            }
            return CheckedInteger<long>(ReadMysqlValue<std::int64_t>(field));
        case MYSQL_TYPE_BIT:
        {
            const auto* bytes = static_cast<const unsigned char*>(field->buffer);
            std::uint64_t bits = 0;
            for (unsigned long i = 0; i < *field->length && i < field->buffer_length; ++i)
                bits = (bits << 8) | bytes[i];
            if (bits > static_cast<std::uint64_t>((std::numeric_limits<long>::max)())) IntegerOutOfRange();
            return static_cast<long>(bits);
        }
        default: return 0;
    }
}

bool wxMysqlPreparedStatementResultSet::GetResultBool(int nField)
{
    return GetResultLong(nField) != 0;
}

wxDateTime wxMysqlPreparedStatementResultSet::GetResultDate(int nField)
{
    const auto* field = GetResultBinding(nField);
    if (!field || (field->buffer_type != MYSQL_TYPE_DATE && field->buffer_type != MYSQL_TYPE_DATETIME &&
                   field->buffer_type != MYSQL_TYPE_TIMESTAMP))
        return wxInvalidDateTime;

    const auto date = ReadMysqlValue<MYSQL_TIME>(field);
    if (!date.day || !date.month || date.month > 12) return wxInvalidDateTime;
    return wxDateTime(date.day, static_cast<wxDateTime::Month>(date.month - 1), date.year,
                      date.hour, date.minute, date.second);
}

void* wxMysqlPreparedStatementResultSet::GetResultBlob(int nField, wxMemoryBuffer& Buffer)
{
    void* pReturn = nullptr;
    MYSQL_BIND* pResultBinding = GetResultBinding(nField);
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

double wxMysqlPreparedStatementResultSet::GetResultDouble(int nField)
{
    const auto* field = GetResultBinding(nField);
    if (!field) return 0.0;
    if (field->buffer_type == MYSQL_TYPE_FLOAT) return ReadMysqlValue<float>(field);
    if (field->buffer_type == MYSQL_TYPE_DOUBLE) return ReadMysqlValue<double>(field);
    return 0.0;
}

bool wxMysqlPreparedStatementResultSet::IsFieldNull(int nField)
{
    MYSQL_BIND* pResultBinding = GetResultBinding(nField);
    my_bool isNull = *(pResultBinding->is_null);
    if (isNull)
        return true;
    else
        return false;
}

int wxMysqlPreparedStatementResultSet::LookupField(const wxString& strField)
{
    StringToIntMap::iterator SearchIterator = m_FieldLookupMap.find(strField);
    if (SearchIterator == m_FieldLookupMap.end())
    {
        wxString msg(_("Field '") + strField + _("' not found in the resultset"));
#if wxUSE_DATABASE_EXCEPTIONS
        wxDatabaseException error(wxDATABASE_FIELD_NOT_IN_RESULTSET, msg);
        throw error;
#else
        wxLogError(msg);
        return -1;
#endif
    }
    else
    {
        return ((*SearchIterator).second + 1); // Add +1 to make the result set 1-based rather than 0-based
    }
}

MYSQL_BIND* wxMysqlPreparedStatementResultSet::GetResultBinding(int nField)
{
    IntToMysqlParameterMap::iterator finder = m_BindingWrappers.find(nField - 1);

    if (finder == m_BindingWrappers.end())
    {
        wxString msg(_("Field '") + wxString::Format(_("%d"), nField) + _("' not found in the resultset"));
#if wxUSE_DATABASE_EXCEPTIONS
        wxDatabaseException error(wxDATABASE_FIELD_NOT_IN_RESULTSET, msg);
        throw error;
#else
        wxLogError(msg);
        return nullptr;
#endif
    }
    else
    {
        return (*finder).second->GetMysqlBind();
    }
}

wxResultSetMetaData* wxMysqlPreparedStatementResultSet::GetMetaData()
{
    wxResultSetMetaData* pMetaData = new wxMysqlResultSetMetaData(m_pInterface,
                                                                  m_pInterface->GetMysqlStmtResultMetadata()(
                                                                      m_pStatement));
    LogMetaDataForCleanup(pMetaData);
    return pMetaData;
}

void wxMysqlPreparedStatementResultSet::ClearPreviousData()
{
    // Go through all the bindings and clear the data resetting for the next retrieval
    IntToMysqlParameterMap::iterator start = m_BindingWrappers.begin();
    IntToMysqlParameterMap::iterator stop = m_BindingWrappers.end();
    while (start != stop)
    {
        (*start).second->ClearBuffer();
        start++;
    }
}

#endif //wxUSE_DATABASE_MYSQL

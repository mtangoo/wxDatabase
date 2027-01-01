#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_MYSQL

// ctor
wxMysqlPreparedStatementParameter::wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind)
{
    m_pBind = pBind;
    // Default to nullptr
    SetNull();
}

wxMysqlPreparedStatementParameter::wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind, const wxString& strValue)
{
    m_pBind = pBind;
    SetString(strValue);
}

wxMysqlPreparedStatementParameter::wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind, const int nValue)
{
    m_pBind = pBind;
    SetInt(nValue);
}

wxMysqlPreparedStatementParameter::wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind, const double dblValue)
{
    m_pBind = pBind;
    SetDouble(dblValue);
}

wxMysqlPreparedStatementParameter::wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind, const void* pData,
                                                                     const long nDataLength)
{
    m_pBind = pBind;
    SetBlob(pData, nDataLength);
}

wxMysqlPreparedStatementParameter::wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind, const wxDateTime& dateValue)
{
    m_pBind = pBind;
    SetDate(dateValue);
}

wxMysqlPreparedStatementParameter::wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind, const bool bValue)
{
    m_pBind = pBind;
    SetBool(bValue);
}

wxMysqlPreparedStatementParameter::wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind, const MYSQL_FIELD* pField)
{
    m_pBind = pBind;
    m_pBind->is_null = &m_bIsNull;

    // Set the binding properties
    m_pBind->buffer_type = pField->type;
    m_pBind->is_unsigned = (pField->flags & UNSIGNED_FLAG) != 0;
    // Display widths can be smaller than the native binary representation.
    m_pBind->buffer_length = pField->length + 1;
    if (m_pBind->buffer_length < sizeof(MYSQL_TIME))
        m_pBind->buffer_length = sizeof(MYSQL_TIME);
    void* pBuffer = m_Data.bufferValue.GetWriteBuf(m_pBind->buffer_length);
    if (pBuffer == nullptr)
    {
        SetErrorCode(wxMysqlDatabase::TranslateErrorCode(0));
        SetErrorMessage(_("Error allocating buffer"));
        ThrowDatabaseException();
    }
    m_pBind->buffer = pBuffer;
    ClearBuffer();

    m_Data.nBufferLength = 0;
    m_pBind->length = &m_Data.nBufferLength;
}

void wxMysqlPreparedStatementParameter::ClearBuffer() const
{
    if (m_pBind && m_pBind->buffer && (m_pBind->buffer_length > 0))
    {
        memset(m_pBind->buffer, 0, m_pBind->buffer_length);
    }
}

void wxMysqlPreparedStatementParameter::SetInt(const int nValue)
{
    m_Data.nValue = nValue;
    m_pBind->buffer_type = MYSQL_TYPE_LONG;
    m_pBind->buffer = &m_Data.nValue;
}

void wxMysqlPreparedStatementParameter::SetDouble(const double dblValue)
{
    m_Data.dblValue = dblValue;
    m_pBind->buffer_type = MYSQL_TYPE_DOUBLE;
    m_pBind->buffer = &m_Data.dblValue;
}

void wxMysqlPreparedStatementParameter::SetString(const wxString& strValue)
{
    memset(m_pBind, 0, sizeof(MYSQL_BIND));
    m_Data.strValue = strValue;
    m_pBind->buffer_type = MYSQL_TYPE_STRING;
    m_Data.charBufferValue = ConvertToUnicodeStream(m_Data.strValue);
    m_pBind->buffer = m_Data.charBufferValue.data();
    m_Data.nBufferLength = m_Data.charBufferValue.length();
    m_pBind->length = &(m_Data.nBufferLength);
    m_pBind->buffer_length = m_Data.nBufferLength;
}

void wxMysqlPreparedStatementParameter::SetNull()
{
    m_bIsNull = true;
    m_pBind->is_null = &m_bIsNull;
}

void wxMysqlPreparedStatementParameter::SetBlob(const void* pData, const long nDataLength)
{
    void* pBuffer = m_Data.bufferValue.GetWriteBuf(nDataLength);
    memcpy(pBuffer, pData, nDataLength);
    m_pBind->buffer_type = MYSQL_TYPE_BLOB;
    m_pBind->buffer = pBuffer;
    m_pBind->buffer_length = nDataLength;
}

void wxMysqlPreparedStatementParameter::SetDate(const wxDateTime& dateValue)
{
    m_Data.dateValue = {};
    m_Data.dateValue.time_type = MYSQL_TIMESTAMP_DATETIME;
    m_Data.dateValue.second_part = dateValue.GetMillisecond() * 1000;
    m_Data.dateValue.year = dateValue.GetYear();
    m_Data.dateValue.month = dateValue.GetMonth() + 1;
    m_Data.dateValue.day = dateValue.GetDay();
    m_Data.dateValue.hour = dateValue.GetHour();
    m_Data.dateValue.minute = dateValue.GetMinute();
    m_Data.dateValue.second = dateValue.GetSecond();

    m_pBind->buffer_type = MYSQL_TYPE_DATETIME;
    m_pBind->buffer = &m_Data.dateValue;
}

void wxMysqlPreparedStatementParameter::SetBool(bool bValue)
{
    m_Data.bValue = bValue;
    m_pBind->buffer_type = MYSQL_TYPE_TINY;
    m_pBind->buffer = &m_Data.bValue;
}

#endif //wxUSE_DATABASE_MYSQL

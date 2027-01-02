#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_ODBC

// ctor
wxOdbcParameter::wxOdbcParameter()
{
    m_nParameterType = PARAM_NULL;
    m_nBufferLength = SQL_NULL_DATA;
}

wxOdbcParameter::wxOdbcParameter(const wxString& strValue, const wxCSConv* encoding)
{
    SetEncoding(encoding);
    m_nParameterType = PARAM_STRING;
    m_strValue = strValue;
    m_CharBufferValue = ConvertToUnicodeStream(m_strValue);
    m_nBufferLength = m_CharBufferValue.length();
}

wxOdbcParameter::wxOdbcParameter(const int nValue)
{
    m_nParameterType = PARAM_INT;
    m_nValue = nValue;
    m_nBufferLength = 0;
}

wxOdbcParameter::wxOdbcParameter(const long long nValue)
{
    m_nParameterType = PARAM_LONG_LONG;
    m_longLongValue = nValue;
    m_nBufferLength = sizeof(m_longLongValue);
}

wxOdbcParameter::wxOdbcParameter(const double dblValue)
{
    m_nParameterType = PARAM_DOUBLE;
    m_dblValue = dblValue;
    m_nBufferLength = 0;
}

wxOdbcParameter::wxOdbcParameter(const bool bValue)
{
    m_nParameterType = PARAM_BOOL;
    m_bValue = bValue;
    m_nBufferLength = 0;
}

wxOdbcParameter::wxOdbcParameter(const wxDateTime& dateValue)
{
    m_nParameterType = PARAM_DATETIME;

    m_DateValue.year = dateValue.GetYear();
    m_DateValue.month = dateValue.GetMonth() + 1;
    m_DateValue.day = dateValue.GetDay();

    m_DateValue.hour = dateValue.GetHour();
    m_DateValue.minute = dateValue.GetMinute();
    m_DateValue.second = dateValue.GetSecond();
    m_DateValue.fraction = dateValue.GetMillisecond() * 1000000;

    m_nBufferLength = 0;
}

wxOdbcParameter::wxOdbcParameter(const void* pData, const long nDataLength)
{
    m_nParameterType = PARAM_BLOB;
    void* pBuffer = m_BufferValue.GetWriteBuf(nDataLength);
    memcpy(pBuffer, pData, nDataLength);
    m_nBufferLength = nDataLength;
}


SQLLEN wxOdbcParameter::GetDataLength() const
{
    return m_nParameterType == PARAM_NULL ? 0 : m_nBufferLength;
}

SQLLEN* wxOdbcParameter::GetDataLengthPointer()
{
    return m_nParameterType == PARAM_NULL ? &m_nBufferLength : nullptr;
}

void* wxOdbcParameter::GetDataPtr()
{
    void* pReturn;

    switch (m_nParameterType)
    {
        case PARAM_STRING:
            pReturn = m_CharBufferValue.data();
            break;
        case PARAM_LONG_LONG:
            pReturn = &m_longLongValue;
            break;
        case PARAM_INT:
            pReturn = &m_nValue;
            break;
        case PARAM_DOUBLE:
            pReturn = &m_dblValue;
            break;
        case PARAM_DATETIME:
            pReturn = &m_DateValue;
            break;
        case PARAM_BOOL:
            pReturn = &m_bValue;
            break;
        case PARAM_BLOB:
            pReturn = m_BufferValue.GetData();
            break;
        case PARAM_NULL:
            pReturn = nullptr;
            break;
        default:
            pReturn = nullptr;
            break;
    }

    return pReturn;
}

SQLSMALLINT wxOdbcParameter::GetValueType() const
{
    SQLSMALLINT nReturn;

    switch (m_nParameterType)
    {
        case PARAM_STRING:
            nReturn = SQL_C_CHAR;
            break;
        case PARAM_LONG_LONG:
            nReturn = SQL_C_SBIGINT;
            break;
        case PARAM_INT:
            nReturn = SQL_C_LONG;
            break;
        case PARAM_DOUBLE:
            nReturn = SQL_C_DOUBLE;
            break;
        case PARAM_DATETIME:
            nReturn = SQL_C_TYPE_TIMESTAMP;
            break;
        case PARAM_BOOL:
            nReturn = SQL_C_LONG;
            break;
        case PARAM_BLOB:
            nReturn = SQL_C_BINARY;
            break;
        case PARAM_NULL:
            nReturn = SQL_C_CHAR;
            break;
        default:
            nReturn = SQL_C_NUMERIC;
            break;
    }

    return nReturn;
}

SQLSMALLINT wxOdbcParameter::GetParameterType() const
{
    SQLSMALLINT nReturn;

    switch (m_nParameterType)
    {
        case PARAM_STRING:
            nReturn = SQL_VARCHAR;
            break;
        case PARAM_LONG_LONG:
            nReturn = SQL_BIGINT;
            break;
        case PARAM_INT:
            nReturn = SQL_INTEGER;
            break;
        case PARAM_DOUBLE:
            nReturn = SQL_DOUBLE;
            break;
        case PARAM_DATETIME:
            nReturn = SQL_TIMESTAMP;
            break;
        case PARAM_BOOL:
            nReturn = SQL_INTEGER;
            break;
        case PARAM_BLOB:
            nReturn = SQL_BINARY;
            break;
        case PARAM_NULL:
            nReturn = SQL_NULL_DATA;
            break;
        default:
            nReturn = SQL_INTEGER;
            break;
    }

    return nReturn;
}

bool wxOdbcParameter::IsBinary() const
{
    return PARAM_BLOB == m_nParameterType;
}

SQLSMALLINT wxOdbcParameter::GetDecimalDigits() const
{
    SQLSMALLINT nReturn;

    switch (m_nParameterType)
    {
        case PARAM_STRING:
        case PARAM_BLOB:
        case PARAM_INT:
        case PARAM_LONG_LONG:
        case PARAM_BOOL:
        case PARAM_NULL:
            nReturn = 0;
            break;
        case PARAM_DATETIME:
            nReturn = 3;
            break;
        case PARAM_DOUBLE:
            nReturn = 11;
            break;
        default:
            nReturn = 0;
            break;
    }

    return nReturn;
}

SQLUINTEGER wxOdbcParameter::GetColumnSize() const
{
    SQLUINTEGER nReturn;

    switch (m_nParameterType)
    {
        case PARAM_STRING:
        case PARAM_BLOB:
            nReturn = m_nBufferLength;
            break;
        case PARAM_LONG_LONG:
            nReturn = 19;
            break;
        case PARAM_INT:
        case PARAM_DOUBLE:
        case PARAM_BOOL:
        case PARAM_NULL:
            nReturn = 0;
            break;
        case PARAM_DATETIME:
            nReturn = 23;
            break;
        default:
            nReturn = 0;
            break;
    }

    return nReturn;
}

SQLLEN* wxOdbcParameter::GetParameterLengthPtr()
{
    return &m_nBufferLength;
}

#endif //wxUSE_DATABASE_ODBC

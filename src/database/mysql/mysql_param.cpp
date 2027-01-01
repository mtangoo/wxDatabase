#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_MYSQL

// ctor
wxMysqlParameter::wxMysqlParameter()
{
    m_nParameterType = PARAM_NULL;
}

wxMysqlParameter::wxMysqlParameter(const wxString& strValue)
{
    m_nParameterType = PARAM_STRING;
    m_strValue = strValue;
    m_CharBufferValue = ConvertToUnicodeStream(m_strValue);
    if (wxT("") == strValue)
    {
        m_nBufferLength = 0;
    }
    else
    {
        m_nBufferLength = GetEncodedStreamLength(m_strValue);
    }
}

wxMysqlParameter::wxMysqlParameter(int nValue)
{
    m_nParameterType = PARAM_INT;
    m_nValue = nValue;
    //m_strValue = wxString::Format(_("%d"), nValue);
}

wxMysqlParameter::wxMysqlParameter(long long nValue)
{
    m_nParameterType = PARAM_LONG_LONG;
    m_longLongValue = nValue;
    m_nBufferLength = sizeof(m_longLongValue);
}

wxMysqlParameter::wxMysqlParameter(double dblValue)
{
    m_nParameterType = PARAM_DOUBLE;
    m_dblValue = dblValue;
    //m_strValue = wxString::Format(_("%f"), dblValue);
}

wxMysqlParameter::wxMysqlParameter(bool bValue)
{
    m_nParameterType = PARAM_BOOL;
    m_bValue = bValue;
}

wxMysqlParameter::wxMysqlParameter(const wxTimeSpan& value)
{
    m_nParameterType = PARAM_TIME;
    m_pDate = new MYSQL_TIME{};
    const int ms = static_cast<int>(value.GetMilliseconds().GetValue());
    m_pDate->time_type = MYSQL_TIMESTAMP_TIME;
    m_pDate->hour = ms / 3600000;
    m_pDate->minute = ms / 60000 % 60;
    m_pDate->second = ms / 1000 % 60;
    m_pDate->second_part = ms % 1000 * 1000;
    m_nBufferLength = sizeof(MYSQL_TIME);
}

wxMysqlParameter::wxMysqlParameter(const wxDateTime& dateValue)
{
    m_nParameterType = PARAM_DATETIME;

    m_pDate = new MYSQL_TIME();

    memset(m_pDate, 0, sizeof(MYSQL_TIME));

    m_pDate->year = dateValue.GetYear();
    m_pDate->month = dateValue.GetMonth() + 1;
    m_pDate->day = dateValue.GetDay();
    m_pDate->hour = dateValue.GetHour();
    m_pDate->minute = dateValue.GetMinute();
    m_pDate->second = dateValue.GetSecond();
    m_pDate->second_part = dateValue.GetMillisecond() * 1000;
    m_pDate->time_type = MYSQL_TIMESTAMP_DATETIME;
    m_pDate->neg = 0;

    m_nBufferLength = sizeof(MYSQL_TIME);
}

wxMysqlParameter::wxMysqlParameter(const void* pData, long nDataLength)
{
    m_nParameterType = PARAM_BLOB;
    void* pBuffer = m_BufferValue.GetWriteBuf(nDataLength);
    memcpy(pBuffer, pData, nDataLength);
    m_nBufferLength = nDataLength;
}

wxMysqlParameter::~wxMysqlParameter()
{
    if (m_nParameterType == PARAM_TIME || m_nParameterType == PARAM_DATETIME)
    {
        delete m_pDate;
        m_pDate = nullptr;
    }
}

long unsigned int wxMysqlParameter::GetDataLength()
{
    return m_nBufferLength;
}

long unsigned int* wxMysqlParameter::GetDataLengthPtr()
{
    return &m_nBufferLength;
}

void* wxMysqlParameter::GetDataPtr()
{
    void* pReturn = nullptr;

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
        case PARAM_TIME:
        case PARAM_DATETIME:
            pReturn = m_pDate;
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
    };
    return pReturn;
}

int wxMysqlParameter::GetParameterType()
{
    return m_nParameterType;
}

enum_field_types wxMysqlParameter::GetBufferType() const
{
    enum_field_types returnType = MYSQL_TYPE_NULL;

    switch (m_nParameterType)
    {
        case PARAM_STRING:
            returnType = MYSQL_TYPE_VAR_STRING;
            break;
        case PARAM_LONG_LONG:
            returnType = MYSQL_TYPE_LONGLONG;
            break;
        case PARAM_INT:
            returnType = MYSQL_TYPE_LONG;
            break;
        case PARAM_DOUBLE:
            returnType = MYSQL_TYPE_DOUBLE;
            break;
        case PARAM_TIME:
            returnType = MYSQL_TYPE_TIME;
            break;
        case PARAM_DATETIME:
            returnType = MYSQL_TYPE_DATETIME;
            break;
        case PARAM_BOOL:
            returnType = MYSQL_TYPE_TINY;
            break;
        case PARAM_BLOB:
            returnType = MYSQL_TYPE_LONG_BLOB;
            break;
        case PARAM_NULL:
            returnType = MYSQL_TYPE_NULL;
            break;
        default:
            returnType = MYSQL_TYPE_NULL;
            break;
    };

    return returnType;
}

#endif //wxUSE_DATABASE_MYSQL

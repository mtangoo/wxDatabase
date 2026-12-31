#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_POSTGRESQL

// ctor
wxPostgresParameter::wxPostgresParameter()
{
    m_nParameterType = PARAM_NULL;
}

wxPostgresParameter::wxPostgresParameter(const wxString& strValue)
{
    m_nParameterType = PARAM_STRING;
    m_strValue = strValue;
    m_nBufferLength = m_strValue.Length();
}

wxPostgresParameter::wxPostgresParameter(int nValue)
{
    m_nParameterType = PARAM_INT;
    //m_nValue = nValue;
    m_strValue = wxString::Format(_("%d"), nValue);
}

wxPostgresParameter::wxPostgresParameter(double dblValue)
{
    m_nParameterType = PARAM_DOUBLE;
    //m_dblValue = dblValue;
    m_strValue = wxString::Format(_("%f"), dblValue);
}

wxPostgresParameter::wxPostgresParameter(bool bValue)
{
    m_nParameterType = PARAM_BOOL;
    m_bValue = bValue;
}

wxPostgresParameter::wxPostgresParameter(const wxDateTime& dateValue)
{
    m_nParameterType = PARAM_DATETIME;
    m_strDateValue = dateValue.Format(_("%Y-%m-%d %H:%M:%S"));
    m_nBufferLength = m_strDateValue.Length();
}

wxPostgresParameter::wxPostgresParameter(const void* pData, long nDataLength)
{
    m_nParameterType = PARAM_BLOB;
    void* pBuffer = m_BufferValue.GetWriteBuf(nDataLength);
    memcpy(pBuffer, pData, nDataLength);
    m_nBufferLength = nDataLength;
}


long wxPostgresParameter::GetDataLength() const
{
    return m_nBufferLength;
}

long* wxPostgresParameter::GetDataLengthPointer()
{
    return &m_nBufferLength;
}

const void* wxPostgresParameter::GetDataPtr()
{
    const void* pReturn = nullptr;

    switch (m_nParameterType)
    {
        case PARAM_STRING:
            m_CharBufferValue = ConvertToUnicodeStream(m_strValue);
            pReturn = m_CharBufferValue;
            break;
        case PARAM_INT:
            //pReturn = &m_nValue;
            m_CharBufferValue = ConvertToUnicodeStream(m_strValue);
            pReturn = m_CharBufferValue;
            break;
        case PARAM_DOUBLE:
            //pReturn = &m_dblValue;
            m_CharBufferValue = ConvertToUnicodeStream(m_strValue);
            pReturn = m_CharBufferValue;
            break;
        case PARAM_DATETIME:
            m_CharBufferValue = ConvertToUnicodeStream(m_strDateValue);
            pReturn = m_CharBufferValue;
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

int wxPostgresParameter::GetParameterType() const
{
    return m_nParameterType;
}

bool wxPostgresParameter::IsBinary() const
{
    return (PARAM_BLOB == m_nParameterType);
}

#endif //wxUSE_DATABASE_POSTGRESQL

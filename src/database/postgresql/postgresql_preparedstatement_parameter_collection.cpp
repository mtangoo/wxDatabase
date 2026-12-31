#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_POSTGRESQL

#include "wx/arrimpl.cpp"
WX_DEFINE_OBJARRAY(ArrayOfPostgresParameters);

wxPostgresPreparedStatementParameterCollection::~wxPostgresPreparedStatementParameterCollection()
{
    m_Parameters.Clear();
}

int wxPostgresPreparedStatementParameterCollection::GetSize() const
{
    return m_Parameters.size();
}

char** wxPostgresPreparedStatementParameterCollection::GetParamValues() const
{
    auto** paramValues = new char*[m_Parameters.size()];

    for (unsigned int i = 0; i < m_Parameters.size(); i++)
    {
        // Get a pointer to the appropriate data member variable for this parameter
        paramValues[i] = (char*)(m_Parameters[i].GetDataPtr());
    }

    return paramValues;
}

int* wxPostgresPreparedStatementParameterCollection::GetParamLengths() const
{
    auto* paramLengths = new int[m_Parameters.size()];

    for (unsigned int i = 0; i < m_Parameters.size(); i++)
    {
        // Get a pointer to the m_nBufferLength member variable for this parameter
        paramLengths[i] = m_Parameters[i].GetDataLength();
    }

    return paramLengths;
}

int* wxPostgresPreparedStatementParameterCollection::GetParamFormats() const
{
    auto* paramFormats = new int[m_Parameters.size()];

    for (unsigned int i = 0; i < m_Parameters.size(); i++)
    {
        paramFormats[i] = (m_Parameters[i].IsBinary()) ? 1 : 0;
    }

    return paramFormats;
}

void wxPostgresPreparedStatementParameterCollection::SetParam(const int nPosition, const int nValue)
{
    const wxPostgresParameter Parameter(nValue);
    SetParam(nPosition, Parameter);
}

void wxPostgresPreparedStatementParameterCollection::SetParam(const int nPosition, const double dblValue)
{
    const wxPostgresParameter Parameter(dblValue);
    SetParam(nPosition, Parameter);
}

void wxPostgresPreparedStatementParameterCollection::SetParam(const int nPosition, const wxString& strValue)
{
    const wxPostgresParameter Parameter(strValue);
    SetParam(nPosition, Parameter);
}

void wxPostgresPreparedStatementParameterCollection::SetParam(const int nPosition)
{
    const wxPostgresParameter Parameter;
    SetParam(nPosition, Parameter);
}

void wxPostgresPreparedStatementParameterCollection::SetParam(const int nPosition, const void* pData, long nDataLength)
{
    const wxPostgresParameter Parameter(pData, nDataLength);
    SetParam(nPosition, Parameter);
}

void wxPostgresPreparedStatementParameterCollection::SetParam(const int nPosition, const wxDateTime& dateValue)
{
    const wxPostgresParameter Parameter(dateValue);
    SetParam(nPosition, Parameter);
}

void wxPostgresPreparedStatementParameterCollection::SetParam(const int nPosition, const bool bValue)
{
    const wxPostgresParameter Parameter(bValue);
    SetParam(nPosition, Parameter);
}

void wxPostgresPreparedStatementParameterCollection::SetParam(const int nPosition, const wxPostgresParameter& Parameter)
{
    // First make sure that there are enough elements in the collection
    while (m_Parameters.size() < static_cast<unsigned int>(nPosition))
    {
        wxPostgresParameter EmptyParameter;
        m_Parameters.push_back(EmptyParameter);
    }
    m_Parameters[nPosition - 1] = Parameter;
}

#endif //wxUSE_DATABASE_POSTGRESQL

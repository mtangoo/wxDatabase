#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_MYSQL

wxMysqlPreparedStatementParameterCollection::wxMysqlPreparedStatementParameterCollection()
{
}

wxMysqlPreparedStatementParameterCollection::~wxMysqlPreparedStatementParameterCollection()
{
    auto start = m_Parameters.begin();
    const auto stop = m_Parameters.end();

    while (start != stop)
    {
        if ((*start) != nullptr)
        {
            auto* pParameter = *start;
            wxDELETE(pParameter);
            *start = nullptr;
        }
        ++start;
    }
}

int wxMysqlPreparedStatementParameterCollection::GetSize()
{
    return m_Parameters.size();
}

MYSQL_BIND* wxMysqlPreparedStatementParameterCollection::GetMysqlParameterBindings()
{
    auto* pBindings = new MYSQL_BIND[m_Parameters.size()];

    memset(pBindings, 0, sizeof(MYSQL_BIND) * m_Parameters.size());

    for (unsigned int i = 0; i < m_Parameters.size(); i++)
    {
        pBindings[i].buffer_type = m_Parameters[i]->GetBufferType();
        pBindings[i].buffer = m_Parameters[i]->GetDataPtr();
        pBindings[i].buffer_length = m_Parameters[i]->GetDataLength();
        pBindings[i].length = m_Parameters[i]->GetDataLengthPtr();
    }

    return pBindings;
}

void wxMysqlPreparedStatementParameterCollection::SetParam(int nPosition, int nValue)
{
    //MysqlParameter Parameter(nValue);
    //SetParam(nPosition, Parameter);
    wxMysqlParameter* pParameter = new wxMysqlParameter(nValue);
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(int nPosition, double dblValue)
{
    //MysqlParameter Parameter(dblValue);
    //SetParam(nPosition, Parameter);
    wxMysqlParameter* pParameter = new wxMysqlParameter(dblValue);
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(int nPosition, const wxString& strValue)
{
    //MysqlParameter Parameter(strValue);
    //SetParam(nPosition, Parameter);
    wxMysqlParameter* pParameter = new wxMysqlParameter(strValue);
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(int nPosition)
{
    //MysqlParameter Parameter;
    //SetParam(nPosition, Parameter);
    wxMysqlParameter* pParameter = new wxMysqlParameter();
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(int nPosition, const void* pData, long nDataLength)
{
    //MysqlParameter Parameter(pData, nDataLength);
    //SetParam(nPosition, Parameter);
    wxMysqlParameter* pParameter = new wxMysqlParameter(pData, nDataLength);
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(int nPosition, const wxDateTime& dateValue)
{
    //MysqlParameter Parameter(dateValue);
    //SetParam(nPosition, Parameter);
    wxMysqlParameter* pParameter = new wxMysqlParameter(dateValue);
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(int nPosition, bool bValue)
{
    //MysqlParameter Parameter(bValue);
    //SetParam(nPosition, Parameter);
    wxMysqlParameter* pParameter = new wxMysqlParameter(bValue);
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(int nPosition, wxMysqlParameter* pParameter)
{
    if (nPosition <= 0)
    {
        delete pParameter;
        return;
    }
    const auto position = static_cast<size_t>(nPosition);
    while (m_Parameters.size() < position)
        m_Parameters.push_back(nullptr);

    delete m_Parameters[position - 1];
    m_Parameters[position - 1] = pParameter;
}

#endif //wxUSE_DATABASE_MYSQL

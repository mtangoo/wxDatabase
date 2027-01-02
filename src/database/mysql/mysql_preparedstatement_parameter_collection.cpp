#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_MYSQL

wxMysqlPreparedStatementParameterCollection::~wxMysqlPreparedStatementParameterCollection()
{
    auto start = m_Parameters.begin();
    const auto stop = m_Parameters.end();

    while (start != stop)
    {
        if (*start != nullptr)
        {
            auto* pParameter = *start;
            wxDELETE(pParameter);
            *start = nullptr;
        }
        ++start;
    }
}

int wxMysqlPreparedStatementParameterCollection::GetSize() const
{
    return m_Parameters.size();
}

MYSQL_BIND* wxMysqlPreparedStatementParameterCollection::GetMysqlParameterBindings() const
{
    for (auto* parameter : m_Parameters)
        if (!parameter) return nullptr;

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

void wxMysqlPreparedStatementParameterCollection::SetParam(const int nPosition)
{
    auto* pParameter = new wxMysqlParameter();
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(const int nPosition, const bool bValue)
{
    auto* pParameter = new wxMysqlParameter(bValue);
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(const int nPosition, const int nValue)
{
    auto* pParameter = new wxMysqlParameter(nValue);
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(const int nPosition, const long long nValue)
{
    auto* pParameter = new wxMysqlParameter(nValue);
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(const int nPosition, const double dblValue)
{
    auto* pParameter = new wxMysqlParameter(dblValue);
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(const int nPosition, const wxTimeSpan& timeValue)
{
    auto* pParameter = new wxMysqlParameter(timeValue);
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(const int nPosition, const wxDateTime& dateValue)
{
    auto* pParameter = new wxMysqlParameter(dateValue);
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(const int nPosition, const wxString& strValue)
{
    auto* pParameter = new wxMysqlParameter(strValue);
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(const int nPosition, const void* pData,
                                                           const long nDataLength)
{
    auto* pParameter = new wxMysqlParameter(pData, nDataLength);
    pParameter->SetEncoding(GetEncoding());
    SetParam(nPosition, pParameter);
}

void wxMysqlPreparedStatementParameterCollection::SetParam(const int nPosition, wxMysqlParameter* pParameter)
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

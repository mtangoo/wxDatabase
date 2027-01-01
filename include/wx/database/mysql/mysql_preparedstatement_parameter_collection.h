#ifndef _WX_DATABASE_MYSQL_PREPARED_STATEMENT_PARAMETER_COLLECTION_H_
#define _WX_DATABASE_MYSQL_PREPARED_STATEMENT_PARAMETER_COLLECTION_H_

WX_DEFINE_ARRAY_PTR(wxMysqlParameter*, MysqlParameterArray);

class wxMysqlPreparedStatementParameterCollection : public wxDatabaseStringConverter
{
public:
    // ctor
    wxMysqlPreparedStatementParameterCollection() = default;

    // dtor
    ~wxMysqlPreparedStatementParameterCollection() override;

    int GetSize() const;
    MYSQL_BIND* GetMysqlParameterBindings() const;

    void SetParam(int nPosition);
    void SetParam(int nPosition, bool bValue);
    void SetParam(int nPosition, int nValue);
    void SetParam(int nPosition, long long nValue);
    void SetParam(int nPosition, double dblValue);
    void SetParam(int nPosition, const wxTimeSpan& timeValue);
    void SetParam(int nPosition, const wxDateTime& dateValue);
    void SetParam(int nPosition, const wxString& strValue);
    void SetParam(int nPosition, const void* pData, long nDataLength);
    void SetParam(int nPosition, wxMysqlParameter* pParameter);

private:
    MysqlParameterArray m_Parameters;
};

#endif //_WX_DATABASE_MYSQL_PREPARED_STATEMENT_PARAMETER_COLLECTION_H_

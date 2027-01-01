#ifndef _WX_DATABASE_MYSQL_PREPARED_STATEMENT_PARAMETER_H_
#define _WX_DATABASE_MYSQL_PREPARED_STATEMENT_PARAMETER_H_

typedef struct bind_data
{
    wxString strValue;
    int nValue;
    double dblValue;
    MYSQL_TIME dateValue;
    bool bValue;
    wxMemoryBuffer bufferValue;
    wxCharBuffer charBufferValue;
    unsigned long nBufferLength;
} MysqlBindData;

class wxMysqlPreparedStatementParameter : public wxDatabaseErrorReporter, public wxDatabaseStringConverter
{
public:
    // ctor
    explicit wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind); // Default to nullptr
    wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind, const wxString& strValue);
    wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind, int nValue);
    wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind, double dblValue);
    wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind, const void* pData, long nDataLength);
    wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind, const wxDateTime& dateValue);
    wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind, bool bValue);
    wxMysqlPreparedStatementParameter(MYSQL_BIND* pBind, const MYSQL_FIELD* pField);

    // dtor
    ~wxMysqlPreparedStatementParameter() override = default;

    MYSQL_BIND* GetMysqlBind() const { return m_pBind; }
    MysqlBindData* GetBindData() { return &m_Data; }

    void SetInt(int nValue);
    void SetDouble(double dblValue);
    void SetString(const wxString& strValue);
    void SetNull();
    void SetBlob(const void* pData, long nDataLength);
    void SetDate(const wxDateTime& dateValue);
    void SetBool(bool bValue);

    void ClearBuffer() const;

private:
    MYSQL_BIND* m_pBind{};
    MysqlBindData m_Data{};
    my_bool m_bIsNull{};
};

#endif //_WX_DATABASE_MYSQL_PREPARED_STATEMENT_PARAMETER_H_

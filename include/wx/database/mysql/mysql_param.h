#ifndef _WX_DATABASE_MYSQL_PARAMETER_H_
#define _WX_DATABASE_MYSQL_PARAMETER_H_

class wxMysqlParameter : public wxDatabaseStringConverter
{
public:
    // ctor
    wxMysqlParameter();
    explicit wxMysqlParameter(const wxString& strValue);
    explicit wxMysqlParameter(int nValue);
    explicit wxMysqlParameter(long long nValue);
    explicit wxMysqlParameter(double dblValue);
    explicit wxMysqlParameter(bool bValue);
    explicit wxMysqlParameter(const wxDateTime& dateValue);
    wxMysqlParameter(const void* pData, long nDataLength);

    // dtor
    ~wxMysqlParameter() override;

    enum
    {
        PARAM_STRING = 0,
        PARAM_INT,
        PARAM_DOUBLE,
        PARAM_DATETIME,
        PARAM_BOOL,
        PARAM_BLOB,
        PARAM_NULL,
        PARAM_LONG_LONG
    };

    long unsigned int GetDataLength();
    long unsigned int* GetDataLengthPtr();

    void* GetDataPtr();
    int GetParameterType();

    enum_field_types GetBufferType() const;

private:
    int m_nParameterType;

    // A union would probably be better here
    wxString m_strValue;
    int m_nValue;
    long long m_longLongValue{};
    double m_dblValue;
    MYSQL_TIME* m_pDate;
    bool m_bValue;
    wxMemoryBuffer m_BufferValue;
    wxCharBuffer m_CharBufferValue;
    long unsigned int m_nBufferLength;
};


#endif //_WX_DATABASE_MYSQL_PARAMETER_H_

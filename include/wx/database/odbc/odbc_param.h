#ifndef _WX_DATABASE_ODBC_PARAMETER_H_
#define _WX_DATABASE_ODBC_PARAMETER_H_

class wxOdbcParameter : public wxDatabaseStringConverter
{
public:
    // ctor
    wxOdbcParameter();
    explicit wxOdbcParameter(const wxString& strValue, const wxCSConv* encoding = nullptr);
    explicit wxOdbcParameter(int nValue);
    explicit wxOdbcParameter(long long nValue);
    explicit wxOdbcParameter(double dblValue);
    explicit wxOdbcParameter(bool bValue);
    explicit wxOdbcParameter(const wxDateTime& dateValue);
    wxOdbcParameter(const void* pData, long nDataLength);

    // dtor
    ~wxOdbcParameter() override = default;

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

    long GetDataLength() const;
    long* GetDataLengthPointer();

    void* GetDataPtr();
    SQLSMALLINT GetValueType() const;
    SQLSMALLINT GetParameterType() const;
    SQLSMALLINT GetDecimalDigits() const;
    SQLUINTEGER GetColumnSize() const;

    SQLLEN* GetParameterLengthPtr(); // ???

    bool IsBinary() const;

private:
    int m_nParameterType;

    // A union would probably be better here
    TIMESTAMP_STRUCT m_DateValue{};
    wxString m_strValue;
    long m_nValue{};
    long long m_longLongValue{};
    double m_dblValue{};
    wxString m_strDateValue;
    bool m_bValue{};
    wxMemoryBuffer m_BufferValue;
    wxCharBuffer m_CharBufferValue;
    long m_nBufferLength;
};


#endif //_WX_DATABASE_ODBC_PARAMETER_H_

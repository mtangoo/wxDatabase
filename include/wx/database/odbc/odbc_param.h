#ifndef _WX_DATABASE_ODBC_PARAMETER_H_
#define _WX_DATABASE_ODBC_PARAMETER_H_

class wxOdbcParameter : public wxDatabaseStringConverter, public wxDatabaseParameterTypes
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

    SQLLEN GetDataLength() const;
    SQLLEN* GetDataLengthPointer();

    void* GetDataPtr();
    SQLSMALLINT GetValueType() const;
    SQLSMALLINT GetParameterType() const;
    SQLSMALLINT GetDecimalDigits() const;
    SQLUINTEGER GetColumnSize() const;

    SQLLEN* GetParameterLengthPtr(); // ???

    bool IsBinary() const;

private:
    ParameterType m_nParameterType = PARAM_NULL;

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
    SQLLEN m_nBufferLength;
};


#endif //_WX_DATABASE_ODBC_PARAMETER_H_

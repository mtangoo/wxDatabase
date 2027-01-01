#ifndef _WX_DATABASE_POSTGRESQL_PARAMETER_H_
#define _WX_DATABASE_POSTGRESQL_PARAMETER_H_

class wxPostgresParameter : public wxDatabaseStringConverter, public wxDatabaseParameterTypes
{
public:
    // ctor
    wxPostgresParameter();
    explicit wxPostgresParameter(const wxString& strValue);
    explicit wxPostgresParameter(int nValue);
    explicit wxPostgresParameter(double dblValue);
    explicit wxPostgresParameter(bool bValue);
    explicit wxPostgresParameter(const wxDateTime& dateValue);
    wxPostgresParameter(const void* pData, long nDataLength);

    // dtor
    ~wxPostgresParameter() override = default;

    long GetDataLength() const;
    long* GetDataLengthPointer();

    const void* GetDataPtr();
    int GetParameterType() const;

    bool IsBinary() const;

private:
    ParameterType m_nParameterType = PARAM_NULL;

    // A union would probably be better here
    wxString m_strValue;
    int m_nValue{};
    double m_dblValue{};
    wxString m_strDateValue;
    bool m_bValue{};
    wxMemoryBuffer m_BufferValue;
    wxCharBuffer m_CharBufferValue;
    long m_nBufferLength{};
};


#endif //_WX_DATABASE_POSTGRESQL_PARAMETER_H_

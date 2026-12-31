#ifndef _WX_DATABASE_POSTGRESQL_PARAMETER_H_
#define _WX_DATABASE_POSTGRESQL_PARAMETER_H_

class wxPostgresParameter : public wxDatabaseStringConverter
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

    enum
    {
        PARAM_STRING = 0,
        PARAM_INT,
        PARAM_DOUBLE,
        PARAM_DATETIME,
        PARAM_BOOL,
        PARAM_BLOB,
        PARAM_NULL
    };

    long GetDataLength() const;
    long* GetDataLengthPointer();

    const void* GetDataPtr();
    int GetParameterType() const;

    bool IsBinary() const;

private:
    int m_nParameterType;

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

#ifndef _WX_DATABASE_POSTGRESQL_RESULT_SET_H_
#define _WX_DATABASE_POSTGRESQL_RESULT_SET_H_

class wxPostgresResultSet : public wxDatabaseResultSet
{
public:
    // ctor
    explicit wxPostgresResultSet(wxDynamicPostgresInterface* pInterface);
    wxPostgresResultSet(wxDynamicPostgresInterface* pInterface, PGresult* pResult);

    // dtor
    ~wxPostgresResultSet() override;

    bool Next() override;
    void Close() override;

    int LookupField(const wxString& strField) override;

    // get field
    int GetResultInt(int nField) override;
    wxString GetResultString(int nField) override;
    long GetResultLong(int nField) override;
    bool GetResultBool(int nField) override;
    wxDateTime GetResultDate(int nField) override;
    void* GetResultBlob(int nField, wxMemoryBuffer& Buffer) override;
    double GetResultDouble(int nField) override;
    bool IsFieldNull(int nField) override;

    // get MetaData
    wxResultSetMetaData* GetMetaData() override;

private:
    wxDynamicPostgresInterface* m_pInterface;
    PGresult* m_pResult;

    StringToIntMap m_FieldLookupMap;
    int m_nCurrentRow;
    int m_nTotalRows;
    bool m_bBinaryResults;
};

#endif //_WX_DATABASE_POSTGRESQL_RESULT_SET_H_

#ifndef _WX_DATABASE_TDS_RESULT_SET_H_
#define _WX_DATABASE_TDS_RESULT_SET_H_

class wxResultSetMetaData;

class wxTdsResultSet : public wxDatabaseResultSet
{
public:
    // ctor
    explicit wxTdsResultSet(TDSSOCKET* pDatabase);

    // dtor
    ~wxTdsResultSet() override;

    bool Next() override;
    void Close() override;

    int LookupField(const wxString& strField) override;

    // get field
    int GetResultInt(int nField) override;
    wxString GetResultString(int nField) override;
    using wxDatabaseResultSet::GetResultLongLong;
    long long GetResultLongLong(int nField) override;
    long GetResultLong(int nField) override;
    bool GetResultBool(int nField) override;
    using wxDatabaseResultSet::GetResultDateTime;
    wxDateTime GetResultDateTime(int field) override { return GetResultDate(field); }
    wxDateTime GetResultDate(int nField) override;
    void* GetResultBlob(int nField, wxMemoryBuffer& Buffer) override;
    double GetResultDouble(int nField) override;
    bool IsFieldNull(int nField) override;

    // get MetaData
    wxResultSetMetaData* GetMetaData() override;

private:
    void FreeResultSets();
    bool PopulateFieldMap();
    void CreateResultSetMetaData();
    void SetErrorInformationFromDatabaseLayer();

    StringToIntMap m_FieldLookupMap;

    TDSSOCKET* m_pDatabase;
    TDSRESULTINFO* m_pResultInfo;
    wxResultSetMetaData* m_pResultSetMetaData;
};

#endif //_WX_DATABASE_TDS_RESULT_SET_H_

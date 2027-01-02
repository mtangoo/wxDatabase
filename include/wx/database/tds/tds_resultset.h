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
    bool NextResultSet() override;
    void Close() override;

    int LookupField(const wxString& strField) override;

    // get field
    bool IsFieldNull(int nField) override;
    bool GetResultBool(int nField) override;
    int GetResultInt(int nField) override;
    long GetResultLong(int nField) override;
    using wxDatabaseResultSet::GetResultLongLong;
    long long GetResultLongLong(int nField) override;
    double GetResultDouble(int nField) override;
    wxDateTime GetResultDate(int nField) override;
    using wxDatabaseResultSet::GetResultDateTime;
    wxDateTime GetResultDateTime(int field) override;
    wxString GetResultString(int nField) override;
    void* GetResultBlob(int nField, wxMemoryBuffer& Buffer) override;

    // get MetaData
    wxResultSetMetaData* GetMetaData() override;

private:
    wxString DoGetResultDecimal(int field) override;
    long long DoGetResultTime(int field) override;
    void FreeResultSets();
    bool PopulateFieldMap();
    void CreateResultSetMetaData();
    void SetErrorInformationFromDatabaseLayer();

    StringToIntMap m_FieldLookupMap;

    TDSSOCKET* m_pDatabase;
    bool m_nextSetPending = false;
    TDSRESULTINFO* m_pResultInfo;
    wxResultSetMetaData* m_pResultSetMetaData;
};

#endif //_WX_DATABASE_TDS_RESULT_SET_H_

#ifndef _WX_DATABASE_ODBC_RESULT_SET_H_
#define _WX_DATABASE_ODBC_RESULT_SET_H_

class wxOdbcPreparedStatement;
class wxOdbcDatabase;

WX_DECLARE_OBJARRAY(wxVariant, ValuesArray);

WX_DECLARE_HASH_SET(int, wxIntegerHash, wxIntegerEqual, IntegerSet);

WX_DECLARE_HASH_MAP(int, wxMemoryBuffer, wxIntegerHash, wxIntegerEqual, BlobMap);

class wxOdbcResultSet : public wxDatabaseResultSet
{
public:
    // ctor
    explicit wxOdbcResultSet(wxOdbcInterface* pInterface);
    wxOdbcResultSet(wxOdbcInterface* pInterface, wxOdbcPreparedStatement* pStatement, bool bManageStatement = false,
                    int nCol = 0);

    // dtor
    ~wxOdbcResultSet() override;

    bool Next() override;
    void Close() override;

    // get field
    int GetResultInt(int nField) override;
    wxString GetResultString(int nField) override;
    long GetResultLong(int nField) override;
    bool GetResultBool(int nField) override;
    using wxDatabaseResultSet::GetResultDateTime;
    wxDateTime GetResultDateTime(int field) override { return GetResultDate(field); }
    wxDateTime GetResultDate(int nField) override;
    void* GetResultBlob(int nField, wxMemoryBuffer& Buffer) override;
    double GetResultDouble(int nField) override;
    bool IsFieldNull(int nField) override;
    virtual int GetFieldLength(int nField);

    virtual int GetFieldLength(const wxString& strField);

    // get MetaData
    wxResultSetMetaData* GetMetaData() override;

private:
    void RetrieveFieldData(int nField);
    void InterpretErrorCodes(long nCode, SQLHSTMT stmth_ptr = nullptr);
    int LookupField(const wxString& strField) override;
    bool IsBlob(int nField) const;

    wxOdbcPreparedStatement* m_pStatement;
    SQLHSTMT m_pOdbcStatement;

    StringToIntMap m_FieldLookupMap;
    ValuesArray m_fieldValues;
    // List of values that have been retrieved
    IntegerSet m_RetrievedValues;
    // List of values that are nullptr
    IntegerSet m_NullValues;

    bool m_bManageStatement;
    SQLHSTMT m_pHStmt{};
    wxOdbcInterface* m_pInterface;

    BlobMap m_BlobMap;
};

#endif //_WX_DATABASE_ODBC_RESULT_SET_H_

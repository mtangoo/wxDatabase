#ifndef _WX_DATABASE_SQLITE_RESULT_SET_H_
#define _WX_DATABASE_SQLITE_RESULT_SET_H_

class wxSqlitePreparedStatement;
class wxResultSetMetaData;

class wxSqliteResultSet : public wxDatabaseResultSet
{
public:
    // ctor
    wxSqliteResultSet();
    explicit wxSqliteResultSet(wxSqlitePreparedStatement* pStatement, bool bManageStatement = false);

    // dtor
    ~wxSqliteResultSet() override;

    bool Next() override;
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
    wxString GetResultString(int nField) override;
    void* GetResultBlob(int nField, wxMemoryBuffer& Buffer) override;

    // get MetaData
    wxResultSetMetaData* GetMetaData() override;

private:
    wxSqlitePreparedStatement* m_pStatement;
    sqlite3_stmt* m_pSqliteStatement;

    StringToIntMap m_FieldLookupMap;

    bool m_bManageStatement;
};

#endif //_WX_DATABASE_SQLITE_RESULT_SET_H_

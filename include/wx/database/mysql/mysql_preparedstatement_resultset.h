#ifndef _WX_DATABASE_MYSQL_PREPARED_STATEMENT_RESULT_SET_H_
#define _WX_DATABASE_MYSQL_PREPARED_STATEMENT_RESULT_SET_H_

WX_DECLARE_HASH_MAP(int, wxMysqlPreparedStatementParameter*, wxIntegerHash, wxIntegerEqual, IntToMysqlParameterMap);

class wxMysqlPreparedStatementResultSet : public wxDatabaseResultSet
{
public:
    // ctor
    wxMysqlPreparedStatementResultSet(wxMysqlDynamicInterface* pInterface);
    wxMysqlPreparedStatementResultSet(wxMysqlDynamicInterface* pInterface, MYSQL_STMT* pStatement,
                                      bool bManageStatement = false);

    //dtor
    ~wxMysqlPreparedStatementResultSet() override;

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
    wxDateTime GetResultDateTime(int field) override { return GetResultDate(field); }
    wxString GetResultString(int nField) override;
    void* GetResultBlob(int nField, wxMemoryBuffer& Buffer) override;

    // get MetaData
    wxResultSetMetaData* GetMetaData() override;

private:
    long long DoGetResultTime(int field) override;
    void BindColumns();
    void ReleaseColumns();
    void ClearPreviousData();
    MYSQL_BIND* GetResultBinding(int nField);

    wxMysqlDynamicInterface* m_pInterface;
    MYSQL_STMT* m_pStatement;
    MYSQL_BIND* m_pResultBindings;

    StringToIntMap m_FieldLookupMap;

    IntToMysqlParameterMap m_BindingWrappers;

    bool m_bManageStatement;
};

#endif //_WX_DATABASE_MYSQL_PREPARED_STATEMENT_RESULT_SET_H_

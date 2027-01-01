#ifndef _WX_DATABASE_TDS_PREPARED_STATEMENT_H_
#define _WX_DATABASE_TDS_PREPARED_STATEMENT_H_

class wxDatabaseResultSet;

class wxTdsPreparedStatement : public wxPreparedStatement
{
public:
    // ctor
    wxTdsPreparedStatement(TDSSOCKET* pDatabase, TDSDYNAMIC* pStatement, const wxString& strQuery);

    // dtor
    ~wxTdsPreparedStatement() override;

    void Close() override;

protected:
    void DoSetParamInt(int nPosition, int nValue) override;
    void DoSetParamLongLong(int nPosition, long long nValue) override;
    void DoSetParamDouble(int nPosition, double dblValue) override;
    void DoSetParamString(int nPosition, const wxString& strValue) override;
    void DoSetParamNull(int nPosition) override;
    void DoSetParamBlob(int nPosition, const void* pData, long nDataLength) override;
    void DoSetParamDate(int nPosition, const wxDateTime& dateValue) override;
    void DoSetParamBool(int nPosition, bool bValue) override;
    int DoGetParameterCount() override;

    int DoRunQuery() override;
    wxDatabaseResultSet* DoRunQueryWithResults() override;

private:
    void FreeAllocatedResultSets();
    void AllocateParameter(int nPosition);
    static int FindStatementAndAdjustPositionIndex(int* pPosition);
    void SetErrorInformationFromDatabaseLayer();

    TDSSOCKET* m_pDatabase;
    TDSDYNAMIC* m_pStatement;
    wxString m_strOriginalQuery;
};

#endif //_WX_DATABASE_TDS_PREPARED_STATEMENT_H_

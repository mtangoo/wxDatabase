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

    // get field
    void SetParamInt(int nPosition, int nValue) override;
    void SetParamDouble(int nPosition, double dblValue) override;
    void SetParamString(int nPosition, const wxString& strValue) override;
    void SetParamNull(int nPosition) override;
    void SetParamBlob(int nPosition, const void* pData, long nDataLength) override;
    void SetParamDate(int nPosition, const wxDateTime& dateValue) override;
    void SetParamBool(int nPosition, bool bValue) override;
    int GetParameterCount() override;

    int RunQuery() override;
    wxDatabaseResultSet* RunQueryWithResults() override;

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

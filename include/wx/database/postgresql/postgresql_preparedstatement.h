#ifndef _WX_DATABASE_POSTGRESQL_PREPARED_STATEMENT_H_
#define _WX_DATABASE_POSTGRESQL_PREPARED_STATEMENT_H_

#include "wx/database/postgresql/postgresql_preparedstatement_wrapper.h"

WX_DECLARE_OBJARRAY(wxPostgresPreparedStatementWrapper, ArrayOfPostgresPreparedStatementWrappers);

class wxPostgresPreparedStatement : public wxPreparedStatement
{
public:
    // ctor
    explicit wxPostgresPreparedStatement(wxDynamicPostgresInterface* pInterface);
    wxPostgresPreparedStatement(wxDynamicPostgresInterface* pInterface, PGconn* pDatabase, const wxString& strSQL,
                                const wxString& strStatementName);

    // dtor
    ~wxPostgresPreparedStatement() override;

    void Close() override;

    void AddStatement(PGconn* pDatabase, const wxString& strSQL, const wxString& strStatementName);
    static wxPostgresPreparedStatement* CreateStatement(wxDynamicPostgresInterface* pInterface, PGconn* pDatabase,
                                                        const wxString& strSQL);

    // set field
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

    static wxString TranslateSQL(const wxString& strOriginalSQL);

private:
    wxDynamicPostgresInterface* m_pInterface;
    int FindStatementAndAdjustPositionIndex(int* pPosition) const;
    static wxString GenerateRandomStatementName();

    ArrayOfPostgresPreparedStatementWrappers m_Statements;
};

#endif //_WX_DATABASE_POSTGRESQL_PREPARED_STATEMENT_H_

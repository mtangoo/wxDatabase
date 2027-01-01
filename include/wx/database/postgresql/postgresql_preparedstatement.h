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

protected:
    // set field
    void DoSetParamNull(int nPosition) override;
    void DoSetParamBool(int nPosition, bool bValue) override;
    void DoSetParamInt(int nPosition, int nValue) override;
    void DoSetParamDouble(int nPosition, double dblValue) override;
    void DoSetParamDate(int nPosition, const wxDateTime& dateValue) override;
    void DoSetParamString(int nPosition, const wxString& strValue) override;
    void DoSetParamBlob(int nPosition, const void* pData, long nDataLength) override;
    int DoGetParameterCount() override;

    int DoRunQuery() override;
    wxDatabaseResultSet* DoRunQueryWithResults() override;

public:
    static wxString TranslateSQL(const wxString& strOriginalSQL);

private:
    wxDynamicPostgresInterface* m_pInterface;
    int FindStatementAndAdjustPositionIndex(int* pPosition) const;
    static wxString GenerateRandomStatementName();

    ArrayOfPostgresPreparedStatementWrappers m_Statements;
};

#endif //_WX_DATABASE_POSTGRESQL_PREPARED_STATEMENT_H_

#ifndef _WX_DATABASE_MYSQL_PREPARED_STATEMENT_H_
#define _WX_DATABASE_MYSQL_PREPARED_STATEMENT_H_

#include "wx/database/mysql/mysql_preparedstatement_wrapper.h"

class wxDatabaseResultSet;

WX_DEFINE_ARRAY_PTR(wxMysqlPreparedStatementWrapper*, MysqlStatementWrapperArray);

class wxMysqlPreparedStatement : public wxPreparedStatement
{
public:
    // ctor
    explicit wxMysqlPreparedStatement(wxMysqlDynamicInterface* pInterface);
    wxMysqlPreparedStatement(wxMysqlDynamicInterface* pInterface, MYSQL_STMT* pStatement);

    // dtor
    ~wxMysqlPreparedStatement() override;

    void Close() override;

    void AddPreparedStatement(MYSQL_STMT* pStatement);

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
    int FindStatementAndAdjustPositionIndex(int* pPosition);

    wxMysqlDynamicInterface* m_pInterface;
    MysqlStatementWrapperArray m_Statements;
};

#endif //_WX_DATABASE_MYSQL_PREPARED_STATEMENT_H_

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

protected:
    void DoSetParamNull(int nPosition) override;
    void DoSetParamBool(int nPosition, bool bValue) override;
    void DoSetParamInt(int nPosition, int nValue) override;
    void DoSetParamLongLong(int nPosition, long long nValue) override;
    void DoSetParamDouble(int nPosition, double dblValue) override;
    void DoSetParamTime(int nPosition, const wxTimeSpan& timeValue) override;
    void DoSetParamDate(int nPosition, const wxDateTime& dateValue) override;
    void DoSetParamDateTime(int position, const wxDateTime& value) override { DoSetParamDate(position, value); }
    void DoSetParamString(int nPosition, const wxString& strValue) override;
    void DoSetParamBlob(int nPosition, const void* pData, long nDataLength) override;
    int DoGetParameterCount() override;

    int DoRunQuery() override;
    wxDatabaseResultSet* DoRunQueryWithResults() override;

private:
    int FindStatementAndAdjustPositionIndex(int* pPosition);

    wxMysqlDynamicInterface* m_pInterface;
    MysqlStatementWrapperArray m_Statements;
};

#endif //_WX_DATABASE_MYSQL_PREPARED_STATEMENT_H_

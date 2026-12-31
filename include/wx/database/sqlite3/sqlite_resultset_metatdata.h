#ifndef _WX_DATABASE_SQLITE_RESULT_SET_METADATA_H_
#define _WX_DATABASE_SQLITE_RESULT_SET_METADATA_H_

class wxSqliteResultSetMetaData : public wxResultSetMetaData
{
public:
    // ctor
    explicit wxSqliteResultSetMetaData(sqlite3_stmt* pStmt);

    int GetColumnType(int i) override;
    int GetColumnSize(int i) override;
    wxString GetColumnName(int i) override;
    int GetColumnCount() override;

private:
    sqlite3_stmt* m_pSqliteStatement;
};

#endif //_WX_DATABASE_SQLITE_RESULT_SET_METADATA_H_

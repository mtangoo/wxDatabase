#ifndef _WX_DATABASE_ODBC_RESULT_SET_METADATA_H_
#define _WX_DATABASE_ODBC_RESULT_SET_METADATA_H_

class wxOdbcResultSetMetaData : public wxResultSetMetaData
{
public:
    // ctor
    wxOdbcResultSetMetaData(wxOdbcInterface* pInterface, SQLHSTMT sqlOdbcStatement);

    // dtor
    ~wxOdbcResultSetMetaData() override = default;

    int GetColumnType(int i) override;
    int GetColumnSize(int i) override;
    wxString GetColumnName(int i) override;
    int GetColumnCount() override;

private:
    wxOdbcInterface* m_pInterface;
    SQLHSTMT m_pOdbcStatement;
};

#endif //_WX_DATABASE_ODBC_RESULT_SET_METADATA_H_

#ifndef _WX_DATABASE_MYSQL_RESULT_SET_METADATA_H_
#define _WX_DATABASE_MYSQL_RESULT_SET_METADATA_H_

class wxMysqlResultSetMetaData : public wxResultSetMetaData
{
public:
    // ctor
    wxMysqlResultSetMetaData(wxMysqlDynamicInterface* pInterface, MYSQL_RES* pMetaData);

    // dtor
    ~wxMysqlResultSetMetaData() override;

    int GetColumnType(int i) override;
    int GetColumnSize(int i) override;
    wxString GetColumnName(int i) override;
    int GetColumnCount() override;

private:
    MYSQL_FIELD* GetColumn(int nField) const;

    wxMysqlDynamicInterface* m_pInterface;
    MYSQL_RES* m_pMetaData;
};

#endif //_WX_DATABASE_MYSQL_RESULT_SET_METADATA_H_

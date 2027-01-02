#ifndef _WX_DATABASE_TDS_RESULT_SET_METADATA_H_
#define _WX_DATABASE_TDS_RESULT_SET_METADATA_H_

WX_DECLARE_OBJARRAY(wxTdsColumnData, ArrayOfTdsColumns);

class wxTdsResultSetMetaData : public wxResultSetMetaData
{
public:
    // ctor
    explicit wxTdsResultSetMetaData(const TDSRESULTINFO* pInfo);

    int GetColumnType(int i) override;
    int GetColumnSize(int i) override;
    wxString GetColumnName(int i) override;
    int GetColumnCount() override;

private:
    ArrayOfTdsColumns m_Columns;
};

#endif //_WX_DATABASE_TDS_RESULT_SET_METADATA_H_

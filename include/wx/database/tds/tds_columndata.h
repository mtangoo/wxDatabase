#ifndef _WX_DATABASE_TDS_RESULT_SET_COLUMN_METADATA_H_
#define _WX_DATABASE_TDS_RESULT_SET_COLUMN_METADATA_H_

class wxTdsColumnData
{
public:
    // ctor
    explicit wxTdsColumnData(TDSCOLUMN* pColumn);

    int GetColumnType() const { return m_nColumnType; }
    int GetColumnSize() const { return m_nColumnSize; }
    wxString GetColumnName() { return m_strColumnName; }

private:
    static int GetColumnType(const TDSCOLUMN* pColumn);
    static int GetColumnSize(const TDSCOLUMN* pColumn);
    static wxString GetColumnName(const TDSCOLUMN* pColumn);

    int m_nColumnType;
    int m_nColumnSize;
    wxString m_strColumnName;
};

#endif //_WX_DATABASE_TDS_RESULT_SET_COLUMN_METADATA_H_

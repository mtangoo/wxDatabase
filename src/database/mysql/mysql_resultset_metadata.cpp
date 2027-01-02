#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_MYSQL

// ctor
wxMysqlResultSetMetaData::wxMysqlResultSetMetaData(wxMysqlDynamicInterface* pInterface, MYSQL_RES* pMetaData)
{
    m_pInterface = pInterface;
    m_pMetaData = pMetaData;
}

// dtor
wxMysqlResultSetMetaData::~wxMysqlResultSetMetaData()
{
    m_pInterface->GetMysqlFreeResult()(m_pMetaData);
}

int wxMysqlResultSetMetaData::GetColumnType(const int i)
{
    int returnType = COLUMN_UNKNOWN;
    MYSQL_FIELD const* pField = GetColumn(i);
    if (pField)
    {
        switch (pField->type)
        {
            case MYSQL_TYPE_SHORT:
            case MYSQL_TYPE_BIT:
            case MYSQL_TYPE_TINY:
            case MYSQL_TYPE_LONG:
            case MYSQL_TYPE_INT24:
                returnType = COLUMN_INTEGER;
                break;
            case MYSQL_TYPE_DECIMAL:
            case MYSQL_TYPE_NEWDECIMAL:
                return COLUMN_DECIMAL;
            case MYSQL_TYPE_FLOAT:
            case MYSQL_TYPE_DOUBLE:
                returnType = COLUMN_DOUBLE;
                break;
            case MYSQL_TYPE_TIME: return COLUMN_TIME;
            case MYSQL_TYPE_DATE:
            case MYSQL_TYPE_NEWDATE:
                returnType = COLUMN_DATE;
                break;
            case MYSQL_TYPE_TINY_BLOB:
            case MYSQL_TYPE_MEDIUM_BLOB:
            case MYSQL_TYPE_LONG_BLOB:
            case MYSQL_TYPE_BLOB:
            case MYSQL_TYPE_VARCHAR:
            case MYSQL_TYPE_VAR_STRING:
            case MYSQL_TYPE_STRING:
                // Binary and text columns share these protocol types.
                returnType = pField->charsetnr == 63 ? COLUMN_BLOB : COLUMN_STRING;
                break;
            case MYSQL_TYPE_LONGLONG:
                returnType = COLUMN_LONG_LONG;
                break;
            case MYSQL_TYPE_DATETIME:
            case MYSQL_TYPE_TIMESTAMP:
                returnType = COLUMN_DATETIME;
                break;
            default:
                wxPrintf(_("Don't understand type : %d\n"), returnType);
                returnType = COLUMN_UNKNOWN;
                break;
        };
    }
    return returnType;
}

int wxMysqlResultSetMetaData::GetColumnSize(int i)
{
    MYSQL_FIELD const* pField = GetColumn(i);
    if (pField)
    {
        return pField->length;
    }
    return -1;
}

wxString wxMysqlResultSetMetaData::GetColumnName(int i)
{
    MYSQL_FIELD const* pField = GetColumn(i);
    if (pField)
    {
        wxString columnName = ConvertFromUnicodeStream(pField->name, static_cast<size_t>(pField->name_length));
        return columnName;
    }
    return wxEmptyString;
}

int wxMysqlResultSetMetaData::GetColumnCount()
{
    return m_pInterface->GetMysqlNumFields()(m_pMetaData);
}

MYSQL_FIELD* wxMysqlResultSetMetaData::GetColumn(const int nField) const
{
    MYSQL_FIELD* pFields = m_pMetaData->fields;
    return &(pFields[nField - 1]);
}

#endif //wxUSE_DATABASE_MYSQL

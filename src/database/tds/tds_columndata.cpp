#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_TDS

wxTdsColumnData::wxTdsColumnData(TDSCOLUMN* pColumn)
{
    m_nColumnType = GetColumnType(pColumn);
    m_nColumnSize = GetColumnSize(pColumn);
    m_strColumnName = GetColumnName(pColumn);
}

int wxTdsColumnData::GetColumnType(const TDSCOLUMN* pColumn)
{
    int returnType;
    switch (pColumn->column_type)
    {
        case SYBINT8:
            return wxResultSetMetaData::COLUMN_LONG_LONG;
        case SYBINTN:
            return pColumn->column_size == 8 ? wxResultSetMetaData::COLUMN_LONG_LONG
                                             : wxResultSetMetaData::COLUMN_INTEGER;
        case SYBBIT:
        case SYBBITN:
            return wxResultSetMetaData::COLUMN_BOOL;
        case SYBINT1:
        case SYBINT2:
        case SYBINT4:
        case SYBSINT1:
            returnType = wxResultSetMetaData::COLUMN_INTEGER;
            break;
        case SYBNUMERIC:
        case SYBDECIMAL:
            return wxResultSetMetaData::COLUMN_DECIMAL;
        case SYBREAL:
        case SYBFLT8:
        case SYBFLTN:
        case SYBMONEY:
        case SYBMONEYN:
            returnType = wxResultSetMetaData::COLUMN_DOUBLE;
            break;
        case SYBVARCHAR:
        case XSYBVARCHAR:
        case XSYBNVARCHAR:
            returnType = wxResultSetMetaData::COLUMN_STRING;
            break;
        case XSYBVARBINARY:
        case XSYBBINARY:
        case SYBVARBINARY:
        case SYBBINARY:
        case SYBIMAGE:
            returnType = wxResultSetMetaData::COLUMN_BLOB;
            break;
        case SYBMSTIME:
            return wxResultSetMetaData::COLUMN_TIME;
        case SYBMSDATE:
            return wxResultSetMetaData::COLUMN_DATE;
        case SYBMSDATETIME2:
        case SYBMSDATETIMEOFFSET:
        case SYBDATETIME:
        case SYBDATETIMN:
            returnType = wxResultSetMetaData::COLUMN_DATETIME;
            break;
        default:
            returnType = wxResultSetMetaData::COLUMN_UNKNOWN;
            break;
    }

    return returnType;
}

int wxTdsColumnData::GetColumnSize(const TDSCOLUMN* pColumn)
{
    return pColumn->column_size;
}

wxString wxTdsColumnData::GetColumnName(const TDSCOLUMN* pColumn)
{
    // We might consider a version of ConvertFromUnicodeStream that excepts the string length parameter
    return {pColumn->column_name->dstr_s, pColumn->column_name->dstr_size};
}

#endif //wxUSE_DATABASE_TDS

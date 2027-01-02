#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_ODBC

// ctor
wxOdbcResultSetMetaData::wxOdbcResultSetMetaData(wxOdbcInterface* pInterface, SQLHSTMT sqlOdbcStatement)
{
    m_pInterface = pInterface;
    m_pOdbcStatement = sqlOdbcStatement;
}

int wxOdbcResultSetMetaData::GetColumnType(const int i)
{
    int returnType = COLUMN_UNKNOWN;

    SQLCHAR col_name[8192];
    SQLSMALLINT col_name_length;
    SQLSMALLINT col_data_type;
    SQLULEN col_size;
    SQLSMALLINT col_decimal_digits;
    SQLSMALLINT col_nullable;

    memset(col_name, 0, sizeof(col_name));

    const SQLRETURN nRet = m_pInterface->GetSQLDescribeCol()(
        m_pOdbcStatement, i, col_name, sizeof(col_name), &col_name_length,
        &col_data_type, &col_size, &col_decimal_digits, &col_nullable);

    if (nRet != SQL_SUCCESS)
        return returnType;

    switch (col_data_type)
    {
        case SQL_SMALLINT:
        case SQL_INTEGER:
        case SQL_TINYINT:
            returnType = COLUMN_INTEGER;
            break;
        case SQL_DECIMAL:
        case SQL_NUMERIC:
            return COLUMN_DECIMAL;
        case SQL_REAL:
        case SQL_FLOAT:
        case SQL_DOUBLE:
            returnType = COLUMN_DOUBLE;
            break;
        case SQL_CHAR:
        case SQL_VARCHAR:
        case SQL_LONGVARCHAR:
        case SQL_WCHAR:
        case SQL_WVARCHAR:
        case SQL_WLONGVARCHAR:
            returnType = COLUMN_STRING;
            break;
        case SQL_BIT: return COLUMN_BOOL;
        case SQL_BINARY:
        case SQL_VARBINARY:
        case SQL_LONGVARBINARY:
            returnType = COLUMN_BLOB;
            break;
        case SQL_TYPE_TIME: return COLUMN_TIME;
        case SQL_TYPE_DATE:
            returnType = COLUMN_DATE;
            break;
        case SQL_BIGINT:
            returnType = COLUMN_LONG_LONG;
            break;
        case SQL_TYPE_TIMESTAMP:
            returnType = COLUMN_DATETIME;
            break;
        default:
            returnType = COLUMN_UNKNOWN;
            break;
    };

    return returnType;
}

int wxOdbcResultSetMetaData::GetColumnSize(const int i)
{
    constexpr int returnSize = -1;

    SQLCHAR col_name[8192];
    SQLSMALLINT col_name_length;
    SQLSMALLINT col_data_type;
    SQLULEN col_size;
    SQLSMALLINT col_decimal_digits;
    SQLSMALLINT col_nullable;

    memset(col_name, 0, sizeof(col_name));

    const SQLRETURN nRet = m_pInterface->GetSQLDescribeCol()(
        m_pOdbcStatement, i, col_name, sizeof(col_name), &col_name_length,
        &col_data_type, &col_size, &col_decimal_digits, &col_nullable);

    if (nRet == SQL_SUCCESS)
        return col_size;

    return returnSize;
}

wxString wxOdbcResultSetMetaData::GetColumnName(int i)
{
    wxString columnName;

    SQLCHAR col_name[8192];
    SQLSMALLINT col_name_length;
    SQLSMALLINT col_data_type;
    SQLULEN col_size;
    SQLSMALLINT col_decimal_digits;
    SQLSMALLINT col_nullable;

    memset(col_name, 0, sizeof(col_name));

    const SQLRETURN nRet = m_pInterface->GetSQLDescribeCol()(
        m_pOdbcStatement, i, col_name, sizeof(col_name), &col_name_length,
        &col_data_type, &col_size, &col_decimal_digits, &col_nullable);

    if (nRet == SQL_SUCCESS)
    {
        if (col_name_length >= 0 && static_cast<size_t>(col_name_length) < sizeof(col_name))
            columnName = ConvertFromUnicodeStream(reinterpret_cast<const char*>(col_name),
                                                  static_cast<size_t>(col_name_length));
    }

    return columnName;
}

int wxOdbcResultSetMetaData::GetColumnCount()
{
    SQLSMALLINT col_count;

    const SQLRETURN nRet = m_pInterface->GetSQLNumResultCols()(m_pOdbcStatement, &col_count);
    if (nRet == SQL_SUCCESS) return col_count;

    return 0;
}

#endif //wxUSE_DATABASE_ODBC

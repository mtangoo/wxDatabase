#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_ODBC

#include <string>

#include <wx/arrimpl.cpp> // this is a magic incantation which must be done!
WX_DEFINE_OBJARRAY(ValuesArray);

constexpr SQLSMALLINT ODBC_FIELD_NAME_LEN = 8192;

// ctor
wxOdbcResultSet::wxOdbcResultSet(wxOdbcInterface* pInterface) : wxDatabaseResultSet()
{
    m_pInterface = pInterface;
    m_pStatement = nullptr;
    m_pOdbcStatement = nullptr;
    m_bManageStatement = false;
}

wxOdbcResultSet::wxOdbcResultSet(wxOdbcInterface* pInterface, wxOdbcPreparedStatement* pStatement,
                                 const bool bManageStatement, const int nCol)
    : wxDatabaseResultSet()
{
    m_pInterface = pInterface;
    m_pStatement = pStatement;
    SetEncoding(pStatement->GetEncoding());
    m_pOdbcStatement = m_pStatement->GetLastStatement();
    m_bManageStatement = bManageStatement;

    Describe(nCol);
}

void wxOdbcResultSet::Describe(int nCol)
{
    m_columnCount = nCol;
    m_FieldLookupMap.clear();
    // Populate field lookup map
    SQLCHAR field_name[ODBC_FIELD_NAME_LEN];
    SQLSMALLINT colnamelen;

    for (int i = 0; i < nCol; i++)
    {
        const UWORD col = i + 1;
        const long nReturn = m_pInterface->GetSQLColAttributes()(
            m_pOdbcStatement, col, SQL_COLUMN_NAME, field_name, ODBC_FIELD_NAME_LEN, &colnamelen, 0);
        if (nReturn != SQL_SUCCESS && nReturn != SQL_SUCCESS_WITH_INFO)
        {
            InterpretErrorCodes(nReturn, m_pOdbcStatement);
            ThrowDatabaseException();
            return;
        }

        if (colnamelen < 0 || static_cast<size_t>(colnamelen) >= sizeof(field_name))
        {
            SetErrorCode(wxDATABASE_ENCODING_ERROR);
            SetErrorMessage("Invalid ODBC column name length");
            ThrowDatabaseException();
        }
        wxString strField = ConvertFromUnicodeStream(reinterpret_cast<const char*>(field_name),
                                                     static_cast<size_t>(colnamelen));
        m_FieldLookupMap[strField.Upper()] = i;
    }
}

// dtor
wxOdbcResultSet::~wxOdbcResultSet()
{
    Close();

    m_FieldLookupMap.clear();
    m_fieldValues.Clear();

    m_RetrievedValues.clear();
    m_NullValues.clear();

    m_BlobMap.clear();
}


void wxOdbcResultSet::Close()
{
    CloseMetaData();

    if (m_bManageStatement && m_pStatement != nullptr)
        wxDELETE(m_pStatement);
}


bool wxOdbcResultSet::NextResultSet()
{
    if (!m_pInterface->more || !m_pOdbcStatement) return false;
    CloseMetaData();
    SQLSMALLINT columns = 0;
    do
    {
        auto rc = m_pInterface->more(m_pOdbcStatement);
        if (rc == SQL_NO_DATA) return false;
        if (SQL_SUCCEEDED(rc)) rc = m_pInterface->GetSQLNumResultCols()(m_pOdbcStatement, &columns);
        if (!SQL_SUCCEEDED(rc))
        {
            InterpretErrorCodes(rc, m_pOdbcStatement);
            ThrowDatabaseException();
            return false;
        }
    } while (!columns);
    Describe(columns);
    return true;
}

bool wxOdbcResultSet::Next()
{
    if (!m_columnCount) return false;
    m_RetrievedValues.clear();
    m_NullValues.clear();

    m_BlobMap.clear();

    if (m_pOdbcStatement == nullptr)
        m_pOdbcStatement = m_pStatement->GetLastStatement();

    const long nReturn = m_pInterface->GetSQLFetch()(m_pOdbcStatement);
    if (nReturn != SQL_SUCCESS && nReturn != SQL_SUCCESS_WITH_INFO)
    {
        if (nReturn == SQL_NO_DATA)
            return false;

        InterpretErrorCodes(nReturn, m_pOdbcStatement);
        ThrowDatabaseException();
        return false;
    }

    m_fieldValues.Clear();
    for (int i = 0; i < m_columnCount; i++)
        m_fieldValues.push_back(wxVariant());

    return true;
}


// get field
bool wxOdbcResultSet::IsFieldNull(const int nField)
{
    // Some ODBC drivers (i.e. MS SQL SERVER) need the fields to be retrieved in order
    for (int ctr = 1; ctr < nField; ctr++)
    {
        if (m_RetrievedValues.find(ctr) == m_RetrievedValues.end())
        {
            if (IsBlob(ctr))
            {
                wxMemoryBuffer buffer;
                GetResultBlob(ctr, buffer);
            }
            else
            {
                RetrieveFieldData(ctr);
            }
        }
    }

    if (!IsBlob(nField))
    {
        if (m_RetrievedValues.find(nField) == m_RetrievedValues.end())
        {
            RetrieveFieldData(nField);
        }
    }
    else
    {
        wxMemoryBuffer buffer;
        void const* pBlob = GetResultBlob(nField, buffer);
        if (pBlob == nullptr)
            m_NullValues.insert(nField);
    }

    return (m_NullValues.find(nField) != m_NullValues.end());
}

int wxOdbcResultSet::GetFieldLength(const int nField)
{
    // Some ODBC drivers (i.e. MS SQL SERVER) need the fields to be retrieved in order
    for (int ctr = 1; ctr <= nField; ctr++)
    {
        if (m_RetrievedValues.find(ctr) == m_RetrievedValues.end())
        {
            if (!IsBlob(ctr))
            {
                RetrieveFieldData(ctr);
            }
            else
            {
                wxMemoryBuffer buffer;
                GetResultBlob(ctr, buffer);
            }
        }
    }

    wxString strValue = m_fieldValues[nField - 1].GetString();
    return strValue.Trim().Length();
}

void wxOdbcResultSet::RetrieveFieldData(const int nField)
{
    if (nField != -1)
    {
        SQLSMALLINT buflen;
        unsigned long int colType;
        SQLRETURN rc = m_pInterface->GetSQLColAttribute()(
            m_pOdbcStatement, nField, SQL_DESC_CONCISE_TYPE, nullptr, 0, &buflen, &colType);

        if (SQL_FLOAT == colType || SQL_DOUBLE == colType)
        {
            SQLFLOAT ret;
            SQLLEN sqlPtr;
            rc = m_pInterface->GetSQLGetData()(m_pOdbcStatement, nField, SQL_C_DOUBLE, &ret, 0, &sqlPtr);
            if (rc != SQL_SUCCESS && rc != SQL_SUCCESS_WITH_INFO)
            {
                InterpretErrorCodes(rc, m_pOdbcStatement);
                ThrowDatabaseException();
                return;
            }

            // Mark this field as retrieved
            m_RetrievedValues.insert(nField);
            // Record whether this field is nullptr
            if (sqlPtr == SQL_NULL_DATA)
            {
                m_NullValues.insert(nField);
                ret = 0;
                m_fieldValues[nField - 1] = ret;
            }
            else
            {
                m_fieldValues[nField - 1] = ret;
            }
        }
        // Fetch TIME as text because SQL_TIME_STRUCT has no fractional seconds.
        else if (colType == SQL_TYPE_DATE || colType == SQL_TYPE_TIMESTAMP ||
                 colType == SQL_DATE || colType == SQL_TIMESTAMP)
        {
            TIMESTAMP_STRUCT ret;
            SQLLEN sqlPtr;
            rc = m_pInterface->GetSQLGetData()(m_pOdbcStatement, nField, SQL_C_TIMESTAMP, &ret, sizeof(ret),
                                               &sqlPtr);

            if (rc != SQL_SUCCESS && rc != SQL_SUCCESS_WITH_INFO)
            {
                InterpretErrorCodes(rc, m_pOdbcStatement);
                ThrowDatabaseException();
                return;
            }

            // Mark this field as retrieved
            m_RetrievedValues.insert(nField);
            // Record whether this field is nullptr
            if (sqlPtr == SQL_NULL_DATA)
            {
                m_NullValues.insert(nField);
            }
            else
            {
                const wxDateTime dt(ret.day, static_cast<wxDateTime::Month>(ret.month - 1), ret.year, ret.hour,
                                    ret.minute, ret.second, ret.fraction / 1000000);
                m_fieldValues[nField - 1] = dt;
            }
        }
        else
        {
            if (m_pOdbcStatement == nullptr)
                m_pOdbcStatement = m_pStatement->GetLastStatement();

            // Decode only after joining chunks, since a UTF-8 character can span two reads.
            std::string bytes;
            char buffer[8192];
            SQLLEN length = 0;
            for (;;)
            {
                rc = m_pInterface->GetSQLGetData()(m_pOdbcStatement, nField, SQL_C_CHAR,
                                                   buffer, sizeof(buffer), &length);
                if (rc == SQL_NO_DATA)
                    break;
                if (!SQL_SUCCEEDED(rc))
                {
                    InterpretErrorCodes(rc, m_pOdbcStatement);
                    ThrowDatabaseException();
                    return;
                }
                if (length == SQL_NULL_DATA)
                {
                    m_NullValues.insert(nField);
                    break;
                }

                if (length >= 0 && static_cast<size_t>(length) < sizeof(buffer))
                    bytes.append(buffer, static_cast<size_t>(length));
                else
                {
                    buffer[sizeof(buffer) - 1] = 0;
                    bytes.append(buffer);
                }
                if (rc == SQL_SUCCESS || (length != SQL_NO_TOTAL && length < static_cast<SQLLEN>(sizeof(buffer))))
                    break;
            }

            m_fieldValues[nField - 1] = ConvertFromUnicodeStream(bytes.data(), bytes.size());
            m_RetrievedValues.insert(nField);
        }
    }
}

int wxOdbcResultSet::GetFieldLength(const wxString& strField)
{
    const int nIndex = LookupField(strField);
    return nIndex == -1 ? -1 : GetFieldLength(nIndex);
}

bool wxOdbcResultSet::GetResultBool(const int nField)
{
    if (m_fieldValues[nField - 1].IsNull() && GetFieldLength(nField) < 0)
        return false;
    return m_fieldValues[nField - 1].GetBool();
}

int wxOdbcResultSet::GetResultInt(const int nField)
{
    return CheckedInteger<int>(GetResultLong(nField));
}

long wxOdbcResultSet::GetResultLong(const int nField)
{
    if (m_fieldValues[nField - 1].IsNull() && GetFieldLength(nField) < 0)
        return 0;
    return m_fieldValues[nField - 1].GetLong();
}

double wxOdbcResultSet::GetResultDouble(const int nField)
{
    if (m_fieldValues[nField - 1].IsNull() && GetFieldLength(nField) < 0)
        return 0;
    return m_fieldValues[nField - 1].GetDouble();
}

wxDateTime wxOdbcResultSet::GetResultDate(const int nField)
{
    if (m_fieldValues[nField - 1].IsNull() && GetFieldLength(nField) <= 0)
        return wxInvalidDateTime;
    return m_fieldValues[nField - 1].GetDateTime();
}

wxString wxOdbcResultSet::GetResultString(const int nField)
{
    if (m_fieldValues[nField - 1].IsNull() && GetFieldLength(nField) < 0)
        return wxEmptyString;
    return m_fieldValues[nField - 1].GetString();
}

void* wxOdbcResultSet::GetResultBlob(const int nField, wxMemoryBuffer& Buffer)
{
    if (m_BlobMap.find(nField) == m_BlobMap.end())
    {
        if (m_pOdbcStatement == nullptr)
            m_pOdbcStatement = m_pStatement->GetLastStatement();

        if (m_NullValues.find(nField) != m_NullValues.end())
            return nullptr;

        constexpr SQLINTEGER iLength = 8192;
        unsigned char buff[iLength + 1] = {};
        SQLLEN iSize = 0;

        long nReturn = m_pInterface->GetSQLBindParameter()(
            m_pOdbcStatement, nField, SQL_PARAM_OUTPUT, SQL_C_BINARY, SQL_BINARY,
            iLength, 0, &buff, iLength, &iSize);

        // Mark this field as retrieved
        m_RetrievedValues.insert(nField);
        // Record whether this field is nullptr
        if (iSize == SQL_NULL_DATA)
        {
            m_NullValues.insert(nField);
            return nullptr;
        }

        nReturn = m_pInterface->GetSQLGetData()(m_pOdbcStatement, nField, SQL_C_BINARY, &buff, iLength, &iSize);
        if (nReturn != SQL_SUCCESS && nReturn != SQL_SUCCESS_WITH_INFO)
        {
            wxLogError(_T("Error with RunQueryWithResults - 1\n"));
            InterpretErrorCodes(nReturn, m_pOdbcStatement);
            ThrowDatabaseException();
        }

        // nullptr data
        if (iSize < 0)
        {
            wxMemoryBuffer tempBuffer(0);
            tempBuffer.SetDataLen(0);
            tempBuffer.SetBufSize(0);
            Buffer = tempBuffer;

            // Add null blobs to the map as well
            m_BlobMap[nField] = tempBuffer;
            return nullptr;
        }

        size_t dataLength = iLength < iSize ? iLength : iSize;
        size_t bufferSize = dataLength;
        wxMemoryBuffer tempBuffer(dataLength);

        tempBuffer.AppendData(buff, dataLength);

        while (iSize > iLength)
        {
            nReturn = m_pInterface->GetSQLGetData()(m_pOdbcStatement, nField, SQL_C_BINARY, &buff, iLength, &iSize);
            if (nReturn != SQL_SUCCESS && nReturn != SQL_SUCCESS_WITH_INFO)
            {
                wxLogError(_T("Error with RunQueryWithResults - 2\n"));
                InterpretErrorCodes(nReturn, m_pOdbcStatement);
                ThrowDatabaseException();
            }

            dataLength = (iLength < iSize) ? iLength : iSize;
            tempBuffer.AppendData(buff, dataLength);
            bufferSize += dataLength;
        }

        wxMemoryBuffer tempBufferExactSize(bufferSize);
        void* pData = tempBufferExactSize.GetWriteBuf(bufferSize);
        memcpy(pData, tempBuffer.GetData(), bufferSize);
        tempBufferExactSize.UngetWriteBuf(bufferSize);
        tempBufferExactSize.SetDataLen(bufferSize);
        tempBufferExactSize.SetBufSize(bufferSize);
        Buffer = tempBufferExactSize;

        const wxMemoryBuffer localCopy(Buffer);
        m_BlobMap[nField] = localCopy;

        return Buffer.GetData();
    }

    const auto it = m_BlobMap.find(nField);
    if (it == m_BlobMap.end())
    {
        wxMemoryBuffer tempBuffer(0);
        tempBuffer.SetDataLen(0);
        tempBuffer.SetBufSize(0);
        Buffer = tempBuffer;
        return nullptr;
    }

    Buffer = it->second;
    return Buffer.GetData();
}

int wxOdbcResultSet::LookupField(const wxString& strField)
{
    const auto SearchIterator = m_FieldLookupMap.find(strField.Upper());
    if (SearchIterator == m_FieldLookupMap.end())
    {
        const wxString msg(_("Field '") + strField + _("' not found in the resultset"));
#if wxUSE_DATABASE_EXCEPTIONS
        throw wxDatabaseException(wxDATABASE_FIELD_NOT_IN_RESULTSET, msg);
#else
        wxLogError(msg);
#endif
        //return -1;
    }

    return ((*SearchIterator).second + 1); // Add +1 to make the result set 1-based rather than 0-based
}

wxResultSetMetaData* wxOdbcResultSet::GetMetaData()
{
    wxResultSetMetaData* pMetaData = new wxOdbcResultSetMetaData(m_pInterface, m_pOdbcStatement);
    pMetaData->SetEncoding(GetEncoding());
    LogMetaDataForCleanup(pMetaData);
    return pMetaData;
}

void wxOdbcResultSet::InterpretErrorCodes(long WXUNUSED(nCode), SQLHSTMT stmth_ptr)
{
    //if ((nCode != SQL_SUCCESS) ) // && (nCode != SQL_SUCCESS_WITH_INFO))
    {
        SQLINTEGER iNativeCode;
        SQLCHAR strState[ERR_STATE_LEN];
        SQLCHAR strBuffer[ERR_BUFFER_LEN];
        SQLSMALLINT iMsgLen;

        memset(strState, 0, ERR_STATE_LEN * sizeof(SQLCHAR));
        memset(strBuffer, 0, ERR_BUFFER_LEN * sizeof(SQLCHAR));

        m_pInterface->GetSQLGetDiagRec()(SQL_HANDLE_STMT, stmth_ptr, 1, strState, &iNativeCode,
                                         strBuffer, ERR_BUFFER_LEN, &iMsgLen);

        SetErrorCode(static_cast<int>(iNativeCode));
        SetErrorMessage(ConvertFromUnicodeStream(reinterpret_cast<const char*>(strBuffer)));
    }
}

bool wxOdbcResultSet::IsBlob(const int nField) const
{
    SQLCHAR col_name[8192];
    SQLSMALLINT col_name_length;
    SQLSMALLINT col_data_type;
    SQLULEN col_size;
    SQLSMALLINT col_decimal_digits;
    SQLSMALLINT col_nullable;

    memset(col_name, 0, sizeof(col_name));
    m_pInterface->GetSQLDescribeCol()(m_pOdbcStatement, nField, col_name,
                                      8192, &col_name_length, &col_data_type, &col_size, &col_decimal_digits,
                                      &col_nullable);
    //not used so mark it so

    return (col_data_type == SQL_BIT || col_data_type == SQL_BINARY ||
        col_data_type == SQL_VARBINARY || col_data_type == SQL_LONGVARBINARY);
}

#endif //wxUSE_DATABASE_ODBC

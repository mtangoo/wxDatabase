#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_SQLITE

// ctor
wxSqliteResultSet::wxSqliteResultSet()
    : wxDatabaseResultSet()
{
    m_pStatement = nullptr;
    m_pSqliteStatement = nullptr;
    m_bManageStatement = false;
}

wxSqliteResultSet::wxSqliteResultSet(wxSqlitePreparedStatement* pStatement, bool bManageStatement /*= false*/)
    : wxDatabaseResultSet()
{
    m_pStatement = pStatement;
    m_pSqliteStatement = m_pStatement->GetLastStatement();
    m_bManageStatement = bManageStatement;

    // Populate field lookup map
    int nFieldCount = sqlite3_column_count(m_pSqliteStatement);
    for (int i = 0; i < nFieldCount; i++)
    {
        wxString strField = ConvertFromUnicodeStream(sqlite3_column_name(m_pSqliteStatement, i));
        m_FieldLookupMap[strField] = i;
    }
}

// dtor
wxSqliteResultSet::~wxSqliteResultSet()
{
    Close();
}


void wxSqliteResultSet::Close()
{
    CloseMetaData();

    if (m_bManageStatement)
    {
        if (m_pStatement != nullptr)
        {
            m_pStatement->Close();
            wxDELETE(m_pStatement);
        }
    }
}


bool wxSqliteResultSet::Next()
{
    if (m_pSqliteStatement == nullptr)
        m_pSqliteStatement = m_pStatement->GetLastStatement();
    int nReturn = sqlite3_step(m_pSqliteStatement);

    if (nReturn != SQLITE_ROW)
        sqlite3_reset(m_pSqliteStatement);

    if ((nReturn != SQLITE_ROW) && (nReturn != SQLITE_DONE))
    {
        wxLogError(_("Error with RunQueryWithResults\n"));
        SetErrorCode(wxSqliteDatabase::TranslateErrorCode(nReturn));
#if SQLITE_VERSION_NUMBER>=3002002
        // sqlite3_db_handle wasn't added to the SQLite3 API until version 3.2.2
        SetErrorMessage(ConvertFromUnicodeStream(sqlite3_errmsg(sqlite3_db_handle(m_pSqliteStatement))));
#else
        SetErrorMessage(_("Unknown error advancing result set"));
#endif
        ThrowDatabaseException();
        return false;
    }

    return nReturn == SQLITE_ROW && RowAvailable();
}


// get field
bool wxSqliteResultSet::IsFieldNull(const int nField)
{
    if (m_pSqliteStatement == nullptr)
        m_pSqliteStatement = m_pStatement->GetLastStatement();
    return (nullptr == sqlite3_column_text(m_pSqliteStatement, nField - 1));
}

bool wxSqliteResultSet::GetResultBool(const int nField)
{
    if (m_pSqliteStatement == nullptr)
        m_pSqliteStatement = m_pStatement->GetLastStatement();
    return sqlite3_column_int64(m_pSqliteStatement, nField - 1) != 0;
}

int wxSqliteResultSet::GetResultInt(const int nField)
{
    if (m_pSqliteStatement == nullptr)
        m_pSqliteStatement = m_pStatement->GetLastStatement();
    return CheckedInteger<int>(sqlite3_column_int64(m_pSqliteStatement, nField - 1));
}

long wxSqliteResultSet::GetResultLong(const int nField)
{
    return CheckedInteger<long>(GetResultLongLong(nField));
}

long long wxSqliteResultSet::GetResultLongLong(const int nField)
{
    if (m_pSqliteStatement == nullptr)
        m_pSqliteStatement = m_pStatement->GetLastStatement();
    return sqlite3_column_int64(m_pSqliteStatement, nField - 1);
}

double wxSqliteResultSet::GetResultDouble(const int nField)
{
    double dblValue = -1;
    if (m_pSqliteStatement == nullptr)
        m_pSqliteStatement = m_pStatement->GetLastStatement();
    dblValue = sqlite3_column_double(m_pSqliteStatement, nField - 1);

    return dblValue;
}

wxDateTime wxSqliteResultSet::GetResultDate(const int nField)
{
    // Don't use nField-1 here since GetResultString will take care of that
    const wxString strDate = GetResultString(nField);
    wxDateTime date;
    // First check for the 2-digit year format
    if (date.ParseFormat(strDate, wxT("%m/%d/%y %H:%M:%S"))) return date;
    if (date.ParseDateTime(strDate)) return date;
    if (date.ParseDate(strDate)) return date;
    return wxInvalidDateTime;
}

wxString wxSqliteResultSet::GetResultString(const int nField)
{
    if (m_pSqliteStatement == nullptr)
        m_pSqliteStatement = m_pStatement->GetLastStatement();
    const auto* text = sqlite3_column_text(m_pSqliteStatement, nField - 1);
    if (!text) return {};
    const auto length = static_cast<size_t>(sqlite3_column_bytes(m_pSqliteStatement, nField - 1));
    return ConvertFromUnicodeStream(reinterpret_cast<const char*>(text), length, "UTF-8");
}

void* wxSqliteResultSet::GetResultBlob(int nField, wxMemoryBuffer& Buffer)
{
    int nLength = 0;
    if (m_pSqliteStatement == nullptr)
        m_pSqliteStatement = m_pStatement->GetLastStatement();
    nLength = sqlite3_column_bytes(m_pSqliteStatement, nField - 1);
    if (nLength < 1)
    {
        wxMemoryBuffer tempBuffer(0);
        tempBuffer.SetDataLen(0);
        tempBuffer.SetBufSize(0);
        Buffer = tempBuffer;

        return nullptr;
    }

    const void* pBlob = sqlite3_column_blob(m_pSqliteStatement, nField - 1);

    wxMemoryBuffer tempBuffer(nLength);
    void* pBuffer = tempBuffer.GetWriteBuf(nLength);
    memcpy(pBuffer, pBlob, nLength);
    tempBuffer.UngetWriteBuf(nLength);
    tempBuffer.SetDataLen(nLength);
    tempBuffer.SetBufSize(nLength);

    Buffer = tempBuffer;

    return Buffer.GetData();
}

int wxSqliteResultSet::LookupField(const wxString& strField)
{
    auto SearchIterator = m_FieldLookupMap.find(strField);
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

wxResultSetMetaData* wxSqliteResultSet::GetMetaData()
{
    wxResultSetMetaData* pMetaData = new wxSqliteResultSetMetaData(m_pSqliteStatement);
    LogMetaDataForCleanup(pMetaData);
    return pMetaData;
}

#endif //wxUSE_DATABASE_SQLITE

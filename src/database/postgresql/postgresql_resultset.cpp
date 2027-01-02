#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_POSTGRESQL

wxPostgresResultSet::wxPostgresResultSet(wxDynamicPostgresInterface* pInterface)
    : wxDatabaseResultSet()
{
    m_pInterface = pInterface;
    m_pResult = nullptr;
    m_FieldLookupMap.clear();
    m_nCurrentRow = -1;
    m_nTotalRows = 0;
    m_bBinaryResults = false;
}

wxPostgresResultSet::wxPostgresResultSet(wxDynamicPostgresInterface* pInterface, PGresult* pResult)
    : wxDatabaseResultSet()
{
    m_pInterface = pInterface;
    m_pResult = pResult;
    m_nCurrentRow = -1;
    m_nTotalRows = m_pInterface->GetPQntuples()(m_pResult);
    m_bBinaryResults = m_pInterface->GetPQbinaryTuples()(m_pResult);

    const int nFields = m_pInterface->GetPQnfields()(m_pResult);
    for (int i = 0; i < nFields; i++)
    {
        wxString strField = ConvertFromUnicodeStream(m_pInterface->GetPQfname()(pResult, i));
        strField.MakeUpper();
        m_FieldLookupMap[strField] = i;
    }
}

wxPostgresResultSet::~wxPostgresResultSet()
{
    Close();
}

bool wxPostgresResultSet::Next()
{
    if (m_nTotalRows < 1)
        return false;

    m_nCurrentRow++;

    return m_nCurrentRow < m_nTotalRows && RowAvailable();
}

void wxPostgresResultSet::Close()
{
    CloseMetaData();

    if (m_pResult != nullptr)
    {
        m_pInterface->GetPQclear()(m_pResult);
        m_pResult = nullptr;
    }
    m_FieldLookupMap.clear();
}


// get field
bool wxPostgresResultSet::IsFieldNull(const int nField)
{
    return m_pInterface->GetPQgetisnull()(m_pResult, m_nCurrentRow, nField - 1) == 1;
}

bool wxPostgresResultSet::GetResultBool(const int nField)
{
    bool bValue = false;
    if (m_bBinaryResults)
    {
        wxLogError(_("Not implemented\n"));
    }
    else if (nField != -1 && m_pInterface->GetPQgetisnull()(m_pResult, m_nCurrentRow, nField - 1) != 1)
    {
        const wxString strValue = GetResultString(nField);
        bValue = strValue == "t" || strValue == "1" || strValue.IsSameAs("true", false);
    }

    return bValue;
}

int wxPostgresResultSet::GetResultInt(const int nField)
{
    // Don't use nField-1 here since GetResultLong will take care of that
    return CheckedInteger<int>(GetResultLong(nField));
}

long wxPostgresResultSet::GetResultLong(const int nField)
{
    long nValue = 0;
    if (m_bBinaryResults)
    {
        wxLogError(_("Not implemented\n"));
    }
    else if (nField != -1 && m_pInterface->GetPQgetisnull()(m_pResult, m_nCurrentRow, nField - 1) != 1)
    {
        const wxString strValue = GetResultString(nField);
        strValue.ToLong(&nValue);
    }

    return nValue;
}

double wxPostgresResultSet::GetResultDouble(const int nField)
{
    double dblValue = 0;
    if (m_bBinaryResults)
    {
        wxLogError(_("Not implemented\n"));
    }
    else if (m_pInterface->GetPQgetisnull()(m_pResult, m_nCurrentRow, nField - 1) != 1)
    {
        const wxString strValue = GetResultString(nField);
        strValue.ToDouble(&dblValue);
    }

    return dblValue;
}

wxDateTime wxPostgresResultSet::GetResultDate(const int nField)
{
    wxDateTime dateValue = wxInvalidDateTime;
    // TIMESTAMP results should be the same in binary or text results
    if (m_bBinaryResults)
    {
        if (m_pInterface->GetPQgetisnull()(m_pResult, m_nCurrentRow, nField - 1) != 1)
        {
            const wxString strDateValue = GetResultString(nField);
            if (!dateValue.ParseDateTime(strDateValue))
            {
                if (dateValue.ParseDate(strDateValue))
                {
                    dateValue.SetHour(0);
                    dateValue.SetMinute(0);
                    dateValue.SetSecond(0);
                    dateValue.SetMillisecond(0);
                }
                else
                {
                    dateValue = wxInvalidDateTime;
                }
            }
        }
    }
    else
    {
        if (m_pInterface->GetPQgetisnull()(m_pResult, m_nCurrentRow, nField - 1) != 1)
        {
            const wxString strDateValue = GetResultString(nField);
            if (!dateValue.ParseDateTime(strDateValue))
            {
                if (dateValue.ParseDate(strDateValue))
                {
                    dateValue.SetHour(0);
                    dateValue.SetMinute(0);
                    dateValue.SetSecond(0);
                    dateValue.SetMillisecond(0);
                }
                else
                {
                    dateValue = wxInvalidDateTime;
                }
            }
        }
    }

    return dateValue;
}

wxString wxPostgresResultSet::GetResultString(const int nField)
{
    wxString strValue = wxT("");
    if (m_bBinaryResults)
    {
        wxLogError(_("Not implemented\n"));
    }
    else
    {
        if (nField != -1)
        {
            if (m_pInterface->GetPQgetisnull()(m_pResult, m_nCurrentRow, nField - 1) != 1)
            {
                const int column = nField - 1;
                const int length = m_pInterface->GetPQgetlength()(m_pResult, m_nCurrentRow, column);
                const char* data = m_pInterface->GetPQgetvalue()(m_pResult, m_nCurrentRow, column);
                if (length > 0) strValue = ConvertFromUnicodeStream(data, static_cast<size_t>(length));
            }
        }
    }

    return strValue;
}

void* wxPostgresResultSet::GetResultBlob(const int nField, wxMemoryBuffer& Buffer)
{
    auto const* pBlob = reinterpret_cast<const unsigned char*>(
        m_pInterface->GetPQgetvalue()(m_pResult, m_nCurrentRow, nField - 1));
    size_t nUnescapedLength = 0;
    unsigned char* pUnescapedBlob = m_pInterface->GetPQunescapeBytea()(pBlob, &nUnescapedLength);

    wxMemoryBuffer tempBuffer(nUnescapedLength);
    void* pUnescapedBuffer = tempBuffer.GetWriteBuf(nUnescapedLength);
    memcpy(pUnescapedBuffer, pUnescapedBlob, nUnescapedLength);
    m_pInterface->GetPQfreemem()(pUnescapedBlob);
    tempBuffer.UngetWriteBuf(nUnescapedLength);

    tempBuffer.SetBufSize(nUnescapedLength);
    tempBuffer.SetDataLen(nUnescapedLength);
    Buffer = tempBuffer;

    Buffer.UngetWriteBuf(nUnescapedLength);

    if (nUnescapedLength < 1)
        return nullptr;

    return Buffer.GetData();
}

int wxPostgresResultSet::LookupField(const wxString& strField)
{
    wxString strLocalCopy(strField);
    strLocalCopy.MakeUpper();
    const auto SearchIterator = m_FieldLookupMap.find(strLocalCopy);
    if (SearchIterator == m_FieldLookupMap.end())
    {
        const wxString msg(_("Field '") + strField + _("' not found in the resultset"));
#if wxUSE_DATABASE_EXCEPTIONS
        throw wxDatabaseException(wxDATABASE_FIELD_NOT_IN_RESULTSET, msg);
#else
        wxLogError(msg);
#endif
        return -1;
    }

    return SearchIterator->second + 1; // Add +1 to make the result set 1-based rather than 0-based
}

wxResultSetMetaData* wxPostgresResultSet::GetMetaData()
{
    wxResultSetMetaData* pMetaData = new wxPostgresResultSetMetaData(m_pInterface, m_pResult);
    LogMetaDataForCleanup(pMetaData);
    return pMetaData;
}

#endif //wxUSE_DATABASE_POSTGRESQL

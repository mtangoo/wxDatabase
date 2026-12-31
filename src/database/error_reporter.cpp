#include "wx/database/wxprec.h"

wxDatabaseErrorReporter::wxDatabaseErrorReporter()
{
    ResetErrorCodes();
}

const wxString& wxDatabaseErrorReporter::GetErrorMessage() const
{
    return m_strErrorMessage;
}

int wxDatabaseErrorReporter::GetErrorCode() const
{
    return m_nErrorCode;
}

void wxDatabaseErrorReporter::SetErrorMessage(const wxString& strErrorMessage)
{
    m_strErrorMessage = strErrorMessage;
}

void wxDatabaseErrorReporter::SetErrorCode(int nErrorCode)
{
    m_nErrorCode = nErrorCode;
}

void wxDatabaseErrorReporter::ResetErrorCodes()
{
    m_strErrorMessage = wxT("");
    m_nErrorCode = wxDATABASE_OK;
}

void wxDatabaseErrorReporter::ThrowDatabaseException() const
{
#if wxUSE_DATABASE_EXCEPTIONS
    throw wxDatabaseException(GetErrorCode(), GetErrorMessage());
#endif
}

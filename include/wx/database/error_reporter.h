#ifndef _WX_DATABASE_ERROR_REPORTER_H_
#define _WX_DATABASE_ERROR_REPORTER_H_

class WXDLLIMPEXP_DATABASE wxDatabaseErrorReporter
{
public:
    // ctor
    wxDatabaseErrorReporter();

    // dtor
    virtual ~wxDatabaseErrorReporter() = default;

    const wxString& GetErrorMessage() const;
    int GetErrorCode() const;

    void ResetErrorCodes();

protected:
    void SetErrorMessage(const wxString& strErrorMessage);
    void SetErrorCode(int nErrorCode);

    [[noreturn]] void ThrowDatabaseException() const;

private:
    wxString m_strErrorMessage;
    int m_nErrorCode{};
};

#endif //_WX_DATABASE_ERROR_REPORTER_H_

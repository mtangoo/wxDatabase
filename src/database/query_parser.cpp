#include "wx/database/wxprec.h"

static bool IsEmptyQuery(const wxString& strQuery)
{
    wxString strQueryCopy(strQuery);
    strQueryCopy.Replace(_(";"), wxT("")); // Remove all query delimiting semi-colons
    return (strQueryCopy.Trim(true).Trim(false) == wxEmptyString);
}

wxArrayString ParseQueries(const wxString& strQuery)
{
    wxArrayString returnArray;
    bool bInQuote = false;
    size_t nLast = 0;
    const size_t length = strQuery.length();

    for (size_t i = 0; i < length; ++i)
    {
        if (strQuery.SubString(i, i) == _T("'"))
            bInQuote = !bInQuote;
        else if (strQuery.SubString(i, i) == _T(";") && !bInQuote)
        {
            wxString str;
            str << strQuery.SubString(nLast, i);
            if (!IsEmptyQuery(str)) returnArray.Add(str);
            nLast = i + 1;
        }
    }

    if (nLast < length)
    {
        wxString str;
        str << strQuery.SubString(nLast, length - 1) << _T(";");
        if (!IsEmptyQuery(str)) returnArray.Add(str);
    }

    return returnArray;
}

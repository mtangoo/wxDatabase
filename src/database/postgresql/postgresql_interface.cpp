#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_POSTGRESQL

bool wxDynamicPostgresInterface::Init()
{
    bool bLoaded = false;
#if defined(WXDATABASE_POSTGRESQL_CLIENT_LIBRARY)
    bLoaded = m_PostgresDLL.Load(wxString::FromUTF8(WXDATABASE_POSTGRESQL_CLIENT_LIBRARY), wxDL_VERBATIM);
    if (!bLoaded)
#endif
#ifdef __WIN32__
        bLoaded = m_PostgresDLL.Load(wxT("libpq.dll"), wxDL_VERBATIM);
#else
        bLoaded = m_PostgresDLL.Load(wxDynamicLibrary::CanonicalizeName(wxT("pq")));
#endif
    if (!bLoaded)
    {
        return false;
    }

    wxString symbol = wxT("PQstatus");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQstatus = reinterpret_cast<PQstatusType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQsetdbLogin");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQsetdbLogin = reinterpret_cast<PQsetdbLoginType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQerrorMessage");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQerrorMessage = reinterpret_cast<PQerrorMessageType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQclientEncoding");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQclientEncoding = reinterpret_cast<PQclientEncodingType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQsetClientEncoding");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQsetClientEncoding = reinterpret_cast<PQsetClientEncodingType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("pg_encoding_to_char");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQencodingToChar = reinterpret_cast<PQencodingToCharType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQfinish");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQfinish = reinterpret_cast<PQfinishType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQexec");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQexec = reinterpret_cast<PQexecType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQresultStatus");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQresultStatus = reinterpret_cast<PQresultStatusType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQclear");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQclear = reinterpret_cast<PQclearType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQcmdTuples");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQcmdTuples = reinterpret_cast<PQcmdTuplesType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQprepare");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQprepare = reinterpret_cast<PQprepareType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQresultStatus");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQresultStatus = reinterpret_cast<PQresultStatusType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQexecPrepared");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQexecPrepared = reinterpret_cast<PQexecPreparedType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQresultErrorMessage");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQresultErrorMessage = reinterpret_cast<PQresultErrorMessageType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQntuples");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQntuples = reinterpret_cast<PQntuplesType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQbinaryTuples");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQbinaryTuples = reinterpret_cast<PQbinaryTuplesType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQfname");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQfname = reinterpret_cast<PQfnameType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQgetisnull");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQgetisnull = reinterpret_cast<PQgetisnullType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQgetvalue");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQgetvalue = reinterpret_cast<PQgetvalueType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQgetlength");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQgetlength = reinterpret_cast<PQgetlengthType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQunescapeBytea");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQunescapeBytea = reinterpret_cast<PQunescapeByteaType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQnfields");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQnfields = reinterpret_cast<PQnfieldsType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQfreemem");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQfreemem = reinterpret_cast<PQfreememType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("PQftype");
    if (m_PostgresDLL.HasSymbol(symbol))
    {
        m_pPQftype = reinterpret_cast<PQftypeType>(m_PostgresDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    return true;
}

#endif //wxUSE_DATABASE_POSTGRESQL

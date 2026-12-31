#ifndef _WX_DATABASE_POSTGRESQL_INTERFACES_H_
#define _WX_DATABASE_POSTGRESQL_INTERFACES_H_

#include <wx/dynlib.h>

typedef ConnStatusType (*PQstatusType)(const PGconn*);
typedef PGconn* (*PQsetdbLoginType)(const char*, const char*,
                                    const char*, const char*, const char*, const char*, const char*);
typedef char* (*PQerrorMessageType)(const PGconn*);
typedef int (*PQclientEncodingType)(const PGconn*);
typedef int (*PQsetClientEncodingType)(const PGconn*, const char*);
typedef const char* (*PQencodingToCharType)(int);
typedef void (*PQfinishType)(const PGconn*);
typedef PGresult* (*PQexecType)(const PGconn*, const char*);
typedef ExecStatusType (*PQresultStatusType)(const PGresult*);
typedef void (*PQclearType)(PGresult*);
typedef char* (*PQcmdTuplesType)(const PGresult*);
typedef PGresult* (*PQprepareType)(PGconn*, const char*, const char*, int, const Oid*);
typedef PGresult* (*PQexecPreparedType)(PGconn*, const char*, int, const char* const*,
                                        const int*, const int*, int resultFormat);
typedef char* (*PQresultErrorMessageType)(const PGresult*);
typedef int (*PQntuplesType)(const PGresult*);
typedef int (*PQbinaryTuplesType)(const PGresult*);
typedef char* (*PQfnameType)(const PGresult*, int);
typedef int (*PQgetisnullType)(const PGresult*, int, int);
typedef char* (*PQgetvalueType)(const PGresult*, int, int);
typedef int (*PQgetlengthType)(const PGconn*);
typedef unsigned char* (*PQunescapeByteaType)(const unsigned char*, size_t*);
typedef void (*PQfreememType)(void*);
typedef Oid (*PQftypeType)(const PGresult*, int);
typedef int (*PQfsizeType)(const PGresult*, int);
typedef int (*PQnfieldsType)(const PGresult*);


//class PostgresInterface
class wxDynamicPostgresInterface
{
public:
    wxDynamicPostgresInterface() = default;

    bool Init();

    PQstatusType GetPQstatus() const { return m_pPQstatus; }
    PQsetdbLoginType GetPQsetdbLogin() const { return m_pPQsetdbLogin; }
    PQerrorMessageType GetPQerrorMessage() const { return m_pPQerrorMessage; }
    PQclientEncodingType GetPQclientEncoding() const { return m_pPQclientEncoding; }
    PQsetClientEncodingType GetPQsetClientEncoding() const { return m_pPQsetClientEncoding; }
    PQencodingToCharType GetPQencodingToChar() const { return m_pPQencodingToChar; }
    PQfinishType GetPQfinish() const { return m_pPQfinish; }
    PQexecType GetPQexec() const { return m_pPQexec; }
    PQresultStatusType GetPQresultStatus() const { return m_pPQresultStatus; }
    PQclearType GetPQclear() const { return m_pPQclear; }
    PQcmdTuplesType GetPQcmdTuples() const { return m_pPQcmdTuples; }
    PQprepareType GetPQprepare() const { return m_pPQprepare; }
    PQexecPreparedType GetPQexecPrepared() const { return m_pPQexecPrepared; }
    PQresultErrorMessageType GetPQresultErrorMessage() const { return m_pPQresultErrorMessage; }
    PQntuplesType GetPQntuples() const { return m_pPQntuples; }
    PQbinaryTuplesType GetPQbinaryTuples() const { return m_pPQbinaryTuples; }
    PQfnameType GetPQfname() const { return m_pPQfname; }
    PQgetisnullType GetPQgetisnull() const { return m_pPQgetisnull; }
    PQgetvalueType GetPQgetvalue() const { return m_pPQgetvalue; }
    PQgetlengthType GetPQgetlength() const { return m_pPQgetlength; }
    PQunescapeByteaType GetPQunescapeBytea() const { return m_pPQunescapeBytea; }
    PQfreememType GetPQfreemem() const { return m_pPQfreemem; }
    PQftypeType GetPQftype() const { return m_pPQftype; }
    PQfsizeType GetPQfsize() const { return m_pPQfsize; }
    PQnfieldsType GetPQnfields() const { return m_pPQnfields; }

private:
    wxDynamicLibrary m_PostgresDLL;

    PQstatusType m_pPQstatus{};
    PQsetdbLoginType m_pPQsetdbLogin{};
    PQerrorMessageType m_pPQerrorMessage{};
    PQclientEncodingType m_pPQclientEncoding{};
    PQsetClientEncodingType m_pPQsetClientEncoding{};
    PQencodingToCharType m_pPQencodingToChar{};
    PQfinishType m_pPQfinish{};
    PQexecType m_pPQexec{};
    PQresultStatusType m_pPQresultStatus{};
    PQclearType m_pPQclear{};
    PQcmdTuplesType m_pPQcmdTuples{};
    PQprepareType m_pPQprepare{};
    PQexecPreparedType m_pPQexecPrepared{};
    PQresultErrorMessageType m_pPQresultErrorMessage{};
    PQntuplesType m_pPQntuples{};
    PQbinaryTuplesType m_pPQbinaryTuples{};
    PQfnameType m_pPQfname{};
    PQgetisnullType m_pPQgetisnull{};
    PQgetvalueType m_pPQgetvalue{};
    PQgetlengthType m_pPQgetlength{};
    PQunescapeByteaType m_pPQunescapeBytea{};
    PQfreememType m_pPQfreemem{};
    PQftypeType m_pPQftype{};
    PQfsizeType m_pPQfsize{};
    PQnfieldsType m_pPQnfields{};
};

#endif //_WX_DATABASE_POSTGRESQL_INTERFACES_H_

#ifndef WX_DATABASE_TDS_COMPAT_H
#define WX_DATABASE_TDS_COMPAT_H

#include <cstddef>

// Resolve the signature after the bundled FreeTDS headers have been generated.
namespace wxTdsDetail
{
    inline void SetParamType(void (*setType)(TDSCONNECTION*, TDSCOLUMN*, TDS_SERVER_TYPE, std::size_t),
                             TDSCONNECTION* connection, TDSCOLUMN* column,
                             const TDS_SERVER_TYPE type, const std::size_t size)
    {
        setType(connection, column, type, size);
    }

    inline void SetParamType(void (*setType)(TDSCONNECTION*, TDSCOLUMN*, TDS_SERVER_TYPE),
                             TDSCONNECTION* connection, TDSCOLUMN* column,
                             const TDS_SERVER_TYPE type, std::size_t)
    {
        setType(connection, column, type);
    }
}

inline void wxTdsSetParamType(TDSCONNECTION* connection, TDSCOLUMN* column,
                              const TDS_SERVER_TYPE type, const std::size_t size)
{
    wxTdsDetail::SetParamType(tds_set_param_type, connection, column, type, size);
}

#endif

#ifndef WX_DATABASE_TDS_COMPAT_H
#define WX_DATABASE_TDS_COMPAT_H

#include <cstddef>

inline void wxTdsSetParamType(TDSCONNECTION* connection, TDSCOLUMN* column,
                              TDS_SERVER_TYPE type, std::size_t size)
{
#if defined(WXDATABASE_FREETDS_HAS_SIZED_SET_PARAM_TYPE)
    tds_set_param_type(connection, column, type, size);
#else
    (void)size;
    tds_set_param_type(connection, column, type);
#endif
}

#endif

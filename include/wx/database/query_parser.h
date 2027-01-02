#ifndef _WX_DATABASE_QUERY_PARSER_H_
#define _WX_DATABASE_QUERY_PARSER_H_

#include <wx/arrstr.h>

#include "wx/database/dlimpexp.h"
#include "wx/database/private/parameter_map.h"

// Returns non-empty statements without comments, each terminated by a semicolon.
WXDLLIMPEXP_DATABASE wxArrayString ParseQueries(const wxString& sql);
WXDLLIMPEXP_DATABASE wxArrayString ParseQueries(const wxString& sql, wxDatabaseDialect dialect);

#endif //_WX_DATABASE_QUERY_PARSER_H_

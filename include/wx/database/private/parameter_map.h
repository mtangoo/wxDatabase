#pragma once

#include <map>
#include <vector>
#include "wx/string.h"

enum class wxDatabaseDialect { Generic, Sqlite3, Tds, Mysql, Postgresql, Oracle };

struct wxDatabaseParameterMap
{
    std::map<wxString, int> names;
    std::vector<std::vector<int>> positions;
    std::vector<bool> bound;
    int count = 0;
};

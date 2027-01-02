#pragma once
#include "wx/database/private/parameter_map.h"
#include <climits>

namespace wxDatabaseParameters
{
    struct Parsed
    {
        wxString sql;
        wxString error;
        bool explicitParameters = false;
        wxDatabaseParameterMap parameters;
    };

    inline bool Digit(const wxUniChar c) { return c >= '0' && c <= '9'; }

    inline bool Initial(const wxUniChar c)
    {
        return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    }

    // Return the first character after a comment or quoted token, or i for normal SQL.
    inline size_t Skip(const wxString& sql, size_t i, const wxDatabaseDialect dialect, bool* comment = nullptr)
    {
        const size_t n = sql.size();
        const wxUniChar c = sql[i];
        const wxUniChar next = i + 1 < n ? wxUniChar(sql[i + 1]) : wxUniChar(0);
        const bool pg = dialect == wxDatabaseDialect::Postgresql;
        const bool mysql = dialect == wxDatabaseDialect::Mysql;

        const bool lineComment = (c == '-' && next == '-' &&
                                  (!mysql || i + 2 == n || sql[i + 2] <= ' ')) || (mysql && c == '#');
        if (comment) *comment = lineComment || (c == '/' && next == '*');
        if (lineComment)
        {
            while (i < n && sql[i] != '\n' && sql[i] != '\r') ++i;
            return i;
        }

        if (c == '/' && next == '*')
        {
            int depth = 1;
            i += 2;
            while (i + 1 < n)
            {
                if (sql[i] == '*' && sql[i + 1] == '/')
                {
                    i += 2;
                    if (!--depth) return i;
                }
                else if ((pg || dialect == wxDatabaseDialect::Tds) && sql[i] == '/' && sql[i + 1] == '*')
                {
                    ++depth;
                    i += 2;
                }
                else ++i;
            }
            return n;
        }

        if (pg && c == '$' && (next == '$' || Initial(next)) &&
            (!i || (!Initial(sql[i - 1]) && !Digit(sql[i - 1]))))
        {
            size_t j = i + 1;
            while (j < n && (Initial(sql[j]) || Digit(sql[j]))) ++j;
            if (j < n && sql[j] == '$')
            {
                const auto tag = sql.Mid(i, j - i + 1);
                const auto end = sql.find(tag, j + 1);
                return end == wxString::npos ? n : end + tag.size();
            }
        }

        if (dialect == wxDatabaseDialect::Oracle && (c == 'q' || c == 'Q') && next == '\'' && i + 2 < n)
        {
            wxUniChar end = sql[i + 2];
            if (end == '[') end = ']';
            else if (end == '(') end = ')';
            else if (end == '{') end = '}';
            else if (end == '<') end = '>';
            for (i += 3; i + 1 < n; ++i)
                if (sql[i] == end && sql[i + 1] == '\'') return i + 2;
            return n;
        }

        const bool bracket = c == '[' && !pg && !mysql && dialect != wxDatabaseDialect::Oracle;
        if (!bracket && c != '\'' && c != '"' && c != '`') return i;
        const wxUniChar end = bracket ? wxUniChar(']') : c;
        const bool escape = mysql || (pg && c == '\'' && i && (sql[i - 1] == 'E' || sql[i - 1] == 'e'));
        while (++i < n)
        {
            if (escape && sql[i] == '\\' && i + 1 < n) ++i;
            else if (sql[i] == end)
            {
                if (i + 1 == n || sql[i + 1] != end) return i + 1;
                ++i;
            }
        }

        return n;
    }

    // Drivers that require numbered markers translate each individual statement
    // after splitting so numbering restarts at one for each native statement.
    inline Parsed Parse(const wxString& sql, wxDatabaseDialect dialect, char prefix = 0)
    {
        Parsed result;
        auto& map = result.parameters;
        enum Style { None, Anonymous, Indexed, Named } style = None;
        const size_t n = sql.size();
        size_t start = 0;
        bool native = false;

        for (size_t i = 0; i < n;)
        {
            const auto end = Skip(sql, i, dialect);
            if (end != i)
            {
                i = end;
                continue;
            }

            const wxUniChar c = sql[i];
            const wxUniChar next = i + 1 < n ? wxUniChar(sql[i + 1]) : wxUniChar(0);
            if (c == ':' && next == ':')
            {
                i += 2;
                continue;
            }

            if (dialect == wxDatabaseDialect::Postgresql && c == '?' &&
                (next == '?' || next == '|' || next == '&'))
            {
                if (prefix && next == '?')
                {
                    result.sql += sql.Mid(start, i - start + 1);
                    start = i + 2;
                }
                i += 2;
                continue;
            }

            if ((dialect == wxDatabaseDialect::Oracle && c == ':' && Digit(next)) ||
                (dialect == wxDatabaseDialect::Sqlite3 && (c == '@' || c == '$') && (Initial(next) || Digit(next))) ||
                (dialect == wxDatabaseDialect::Postgresql && c == '$' && Digit(next)))
                native = true;
            if (c != '?' && (prefix || c != ':' || !Initial(next)))
            {
                ++i;
                continue;
            }

            const Style current = c == ':' ? Named : !prefix && Digit(next) ? Indexed : Anonymous;
            if (style != None && style != current)
            {
                result.error = "Cannot mix SQL parameter styles";
                return result;
            }

            style = current;
            result.sql += sql.Mid(start, i - start);
            ++i;
            int index = ++map.count;
            if (style == Named)
            {
                const size_t begin = i;
                while (i < n && (Initial(sql[i]) || Digit(sql[i]))) ++i;
                index = map.names.emplace(sql.Mid(begin, i - begin),
                                          static_cast<int>(map.names.size()) + 1).first->second;
            }
            else if (style == Indexed)
            {
                index = 0;
                while (i < n && Digit(sql[i]))
                {
                    const int digit = sql[i++].GetValue() - '0';
                    if (index > (INT_MAX - digit) / 10)
                    {
                        result.error = "SQL parameter index overflow";
                        return result;
                    }
                    index = index * 10 + digit;
                }
                if (index < 1 || size_t(index) > n)
                {
                    result.error = "Invalid SQL parameter index";
                    return result;
                }
            }

            if (!prefix)
            {
                if (map.positions.size() < static_cast<size_t>(index)) map.positions.resize(index);
                map.positions[index - 1].push_back(map.count);
                result.sql += '?';
            }
            else
                result.sql += wxString::Format("%c%d", prefix, map.count);
            start = i;
        }

        for (const auto& slots : map.positions)
            if (slots.empty()) result.error = "SQL parameter indices must be contiguous from 1";
        if (!prefix && native && map.count)
            result.error = "Cannot mix native and portable parameters";
        result.explicitParameters = style == Indexed || style == Named;
        map.bound.resize(map.positions.size());
        result.sql += sql.Mid(start);
        return result;
    }
}

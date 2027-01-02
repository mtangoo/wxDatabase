#include "wx/database/wxprec.h"
#include "parameter_parser.h"

namespace
{
    bool Newline(const wxUniChar c)
    {
        return c == '\r' || c == '\n';
    }

    // A batch separator must be the only token on its line.
    bool EndsLine(const wxString& sql, size_t i, const wxDatabaseDialect dialect)
    {
        const size_t limit = sql.size();
        while (i < limit && !Newline(sql[i]))
        {
            if (wxIsspace(sql[i]))
            {
                ++i;
                continue;
            }

            bool comment;
            const auto end = wxDatabaseParameters::Skip(sql, i, dialect, &comment);
            if (!comment) return false;

            while (i < end)
                if (Newline(sql[i++])) return true;
        }
        return true;
    }
}

wxArrayString ParseQueries(const wxString& sql)
{
    return ParseQueries(sql, wxDatabaseDialect::Generic);
}

wxArrayString ParseQueries(const wxString& sql, wxDatabaseDialect dialect)
{
    const size_t limit = sql.size();
    wxArrayString queries;
    wxString query;
    wxString delimiter = ";";
    size_t depth = 0;
    bool lineStart = true;
    auto flush = [&]
    {
        query.Trim();
        if (!query.empty()) queries.Add(query + ";");
        query.clear();
    };

    for (size_t i = 0; i < limit;)
    {
        const wxUniChar c = sql[i];
        if (wxIsspace(c))
        {
            if (Newline(c)) lineStart = true;
            if (!query.empty()) query += c;
            ++i;
            continue;
        }

        if (!depth && lineStart)
        {
            if (dialect == wxDatabaseDialect::Mysql && query.empty() &&
                (c == 'D' || c == 'd') && i + 9 < limit &&
                sql.Mid(i, 9).CmpNoCase("DELIMITER") == 0 &&
                wxIsspace(sql[i + 9]))
            {
                size_t start = i + 9;
                while (start < limit && !Newline(sql[start]) && wxIsspace(sql[start])) ++start;
                size_t end = start;
                while (end < limit && !wxIsspace(sql[end])) ++end;
                if (end > start && EndsLine(sql, end, dialect))
                {
                    delimiter = sql.Mid(start, end - start);
                    i = end;
                    lineStart = false;
                    continue;
                }
            }

            const bool go = dialect == wxDatabaseDialect::Tds && (c == 'g' || c == 'G') &&
                    i + 1 < limit && (sql[i + 1] == 'o' || sql[i + 1] == 'O');
            const bool slash = dialect == wxDatabaseDialect::Oracle && c == '/';
            if ((go || slash) && EndsLine(sql, i + (go ? 2 : 1), dialect))
            {
                flush();
                i += go ? 2 : 1;
                lineStart = false;
                continue;
            }
        }

        if (!depth && c == delimiter[0] &&
            (delimiter.size() == 1 || sql.Mid(i, delimiter.size()) == delimiter))
        {
            flush();
            i += delimiter.size();
            lineStart = false;
            continue;
        }

        bool comment;
        const auto end = wxDatabaseParameters::Skip(sql, i, dialect, &comment);
        if (comment)
        {
            // Keep adjacent tokens separate and preserve physical line boundaries.
            if (!query.empty() && !wxIsspace(query.Last()) && end < limit && !wxIsspace(sql[end]))
                query += ' ';
            while (i < end)
            {
                if (Newline(sql[i])) lineStart = true;
                ++i;
            }
            continue;
        }

        lineStart = false;
        if (end > i)
        {
            query += sql.Mid(i, end - i);
            i = end;
            continue;
        }
        if (c == '(') ++depth;
        if (c == ')' && depth) --depth;
        query += c;
        ++i;
    }

    flush();

    return queries;
}

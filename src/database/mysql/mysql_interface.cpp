#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_MYSQL

bool wxMysqlDynamicInterface::Init()
{
    bool bLoaded = false;
#if defined(WXDATABASE_MYSQL_CLIENT_LIBRARY)
    bLoaded = m_MysqlDLL.Load(wxString::FromUTF8(WXDATABASE_MYSQL_CLIENT_LIBRARY), wxDL_VERBATIM);
#endif
    if (!bLoaded)
#ifdef __WIN32__
        bLoaded = m_MysqlDLL.Load(wxT("libmySQL.dll"), wxDL_VERBATIM);
#else
        bLoaded = m_MysqlDLL.Load(wxDynamicLibrary::CanonicalizeName(wxT("mysqlclient")));
#endif
    if (!bLoaded)
    {
        return false;
    }

    wxString symbol = wxT("mysql_server_end");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlServerEnd = reinterpret_cast<MysqlServerEndType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_init");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlInit = reinterpret_cast<MysqlInitType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_real_connect");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlRealConnect = reinterpret_cast<MysqlRealConnectType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_select_db");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlSelectDatabase = reinterpret_cast<MysqlSelectDatabaseType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_set_character_set");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlSetCharacterSet = reinterpret_cast<MysqlSetCharacterSetType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_real_query");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlRealQuery = reinterpret_cast<MysqlRealQueryType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_error");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlError = reinterpret_cast<MysqlErrorType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_errno");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlErrno = reinterpret_cast<MysqlErrnoType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_close");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlClose = reinterpret_cast<MysqlCloseType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_autocommit");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlAutoCommit = reinterpret_cast<MysqlAutoCommitType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_commit");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlCommit = reinterpret_cast<MysqlCommitType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_rollback");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlRollback = reinterpret_cast<MysqlRollbackType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_query");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlQuery = reinterpret_cast<MysqlQueryType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_stmt_affected_rows");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlStmtAffectedRows = reinterpret_cast<MysqlStmtAffectedRows>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_affected_rows");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlAffectedRows = reinterpret_cast<MysqlAffectedRowsType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_stmt_init");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlStmtInit = reinterpret_cast<MysqlStmtInitType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_stmt_prepare");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlStmtPrepare = reinterpret_cast<MysqlStmtPrepareType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_stmt_execute");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlStmtExecute = reinterpret_cast<MysqlStmtExecuteType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_stmt_error");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlStmtError = reinterpret_cast<MysqlStmtErrorType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_stmt_errno");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlStmtErrno = reinterpret_cast<MysqlStmtErrnoType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_stmt_free_result");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlStmtFreeResult = reinterpret_cast<MysqlStmtFreeResultType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_stmt_close");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlStmtClose = reinterpret_cast<MysqlStmtCloseType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_list_tables");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlListTables = reinterpret_cast<MysqlListTablesType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_fetch_row");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlFetchRow = reinterpret_cast<MysqlFetchRowType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_fetch_field");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlFetchField = reinterpret_cast<MysqlFetchFieldType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_free_result");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlFreeResult = reinterpret_cast<MysqlFreeResultType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_get_server_version");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlGetServerVersion = reinterpret_cast<MysqlGetServerVersionType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_stmt_result_metadata");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlStmtResultMetadata = reinterpret_cast<MysqlStmtResultMetadataType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_num_fields");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlNumFields = reinterpret_cast<MysqlNumFieldsType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_stmt_param_count");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlStmtParamCount = reinterpret_cast<MysqlStmtParamCountType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_stmt_bind_param");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlStmtBindParam = reinterpret_cast<MysqlStmtBindParamType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_stmt_next_result");
    if (m_MysqlDLL.HasSymbol(symbol))
        m_pMysqlStmtNextResult = reinterpret_cast<MysqlStmtNextResultType>(m_MysqlDLL.GetSymbol(symbol));

    symbol = wxT("mysql_stmt_fetch");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlStmtFetch = reinterpret_cast<MysqlStmtFetchType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    symbol = wxT("mysql_stmt_bind_result");
    if (m_MysqlDLL.HasSymbol(symbol))
    {
        m_pMysqlStmtBindResult = reinterpret_cast<MysqlStmtBindResultType>(m_MysqlDLL.GetSymbol(symbol));
    }
    else
    {
        return false;
    }

    return true;
}

#endif //wxUSE_DATABASE_MYSQL

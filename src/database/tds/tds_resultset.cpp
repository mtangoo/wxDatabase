#include "wx/database/wxprec.h"

#if wxUSE_DATABASE_TDS

static bool wxTdsIsBlobType(TDS_SERVER_TYPE type)
{
	switch (type)
	{
	case SYBTEXT:
	case SYBNTEXT:
	case SYBIMAGE:
	case SYBUNITEXT:
		return true;
	default:
		return false;
	}
}

// ctor
wxTdsResultSet::wxTdsResultSet(TDSSOCKET* pDatabase)
 : wxDatabaseResultSet()
{
  m_pDatabase = pDatabase;
  m_pResultSetMetaData = nullptr;
  m_pResultInfo = nullptr;
}

// dtor
wxTdsResultSet::~wxTdsResultSet()
{
  Close();
}


void wxTdsResultSet::Close()
{
  //fprintf(stderr, "wxTdsResultSet::Close()\n");

  CloseMetaData();

  //if (m_pResultInfo == nullptr)
    //fprintf(stderr, "m_pResultInfo is still nullptr!!!\n");
  
  //AML if (m_pResultInfo != nullptr)
  //AML   tds_free_results(m_pResultInfo);
 
  FreeResultSets();
}

void wxTdsResultSet::FreeResultSets()
{
  //fprintf(stderr, "In wxTdsResultSet::FreeResultSets()\n");
	int rc;
	int result_type;
	//while ((rc = tds_process_tokens(m_pDatabase, &result_type, nullptr, TDS_TOKEN_RESULTS)) == TDS_SUCCEED)
	while ((rc = tds_process_tokens(m_pDatabase, &result_type, nullptr, TDS_RETURN_ROW|TDS_TOKEN_RESULTS|TDS_RETURN_COMPUTE)) == /*AML TDS_SUCCEED*/TDS_SUCCESS)
	// while ((rc = tds_process_tokens(m_pDatabase, &result_type, nullptr, TDS_TOKEN_RESULTS|TDS_RETURN_ROWFMT|TDS_RETURN_ROW|TDS_RETURN_COMPUTE)) == TDS_SUCCEED)
  {
	switch (result_type)
    {
		case TDS_DONE_RESULT:
		case TDS_DONEPROC_RESULT:
		case TDS_DONEINPROC_RESULT:
			/* ignore possible spurious result (TDS7+ send it) */
		case TDS_STATUS_RESULT:
			break;
		case TDS_ROWFMT_RESULT:
		case TDS_COMPUTEFMT_RESULT:
		case TDS_DESCRIBE_RESULT:
			break;
	   case TDS_ROW_RESULT:
			//fprintf(stderr, "Warning:  wxTdsResultSet query should not return results.  Type: %d\n", result_type);
//AML start/*
			  if (m_pDatabase->current_results && m_pDatabase->current_results->num_cols > 0)
			  {
  					while (tds_process_tokens(m_pDatabase, &result_type, nullptr, TDS_RETURN_ROWFMT|TDS_RETURN_DONE|TDS_RETURN_ROW) == /*AML TDS_SUCCEED*/TDS_SUCCESS)
				{
		  			  //fprintf(stderr, "Warning:  wxTdsResultSet TDS_ROW_RESULT query should not return results.  Type: %d\n", result_type);
						if (result_type != TDS_ROW_RESULT)
						  break;
		 
    					if (!m_pDatabase->current_results)
	      				continue;
		  			}
			  }
//AML end*/
	if (m_pDatabase != nullptr)
        tds_free_all_results(m_pDatabase);
      return;
//AML			  break;
		default:
			//fprintf(stderr, "Error:  wxTdsResultSet query should not return results.  Type: %d\n", result_type);
      // Clean up after ourselves
      if (m_pDatabase != nullptr)
        tds_free_all_results(m_pDatabase);
			return;
		}
	}

  // Clean up after ourselves
  if (m_pDatabase != nullptr)
    tds_free_all_results(m_pDatabase);

	if (rc == TDS_FAIL)
  {
		//fprintf(stderr, "tds_process_tokens() returned TDS_FAIL\n");
    SetErrorInformationFromDatabaseLayer();
    ThrowDatabaseException();
		return;
	}
  else if (rc != TDS_NO_MORE_RESULTS)
  {
		//fprintf(stderr, "tds_process_tokens() unexpected return\n");
    SetErrorInformationFromDatabaseLayer();
    ThrowDatabaseException();
		return;
	}
}


bool wxTdsResultSet::Next()
{
  int nResultType = 0;
  const unsigned int stopAtRowMask = TDS_STOPAT_ROWFMT | TDS_RETURN_DONE |
      TDS_RETURN_ROW | TDS_RETURN_COMPUTE;

  for (;;)
  {
    TDSRET nReturn = tds_process_tokens(m_pDatabase, &nResultType, nullptr, TDS_TOKEN_RESULTS);
    if (nReturn == TDS_FAIL)
    {
      SetErrorInformationFromDatabaseLayer();
      if (GetErrorMessage().IsEmpty())
      {
        SetErrorCode(wxDATABASE_ERROR);
        SetErrorMessage("FreeTDS failed while reading query results.");
      }
      ThrowDatabaseException();
      return false;
    }
    if (nReturn != TDS_SUCCESS)
      return false;

    if (nResultType == TDS_ROWFMT_RESULT)
    {
      if (!PopulateFieldMap())
      {
        SetErrorCode(wxDATABASE_ERROR);
        SetErrorMessage("FreeTDS returned column metadata without a result set.");
        ThrowDatabaseException();
        return false;
      }
      if (m_pResultSetMetaData == nullptr)
        CreateResultSetMetaData();
      continue;
    }

    if (nResultType == TDS_ROW_RESULT || nResultType == TDS_COMPUTE_RESULT)
    {
      // TDS_TOKEN_RESULTS stops before the row token. Process it so the
      // current row's column data is populated before returning to the caller.
      nReturn = tds_process_tokens(m_pDatabase, &nResultType, nullptr, stopAtRowMask);
      if (nReturn == TDS_FAIL)
      {
        SetErrorInformationFromDatabaseLayer();
        if (GetErrorMessage().IsEmpty())
        {
          SetErrorCode(wxDATABASE_ERROR);
          SetErrorMessage("FreeTDS failed while reading query results.");
        }
        ThrowDatabaseException();
        return false;
      }
      if (nReturn != TDS_SUCCESS)
        return false;

      if (nResultType == TDS_ROW_RESULT || nResultType == TDS_COMPUTE_RESULT)
      {
        if (m_pResultInfo == nullptr && !PopulateFieldMap())
        {
          SetErrorCode(wxDATABASE_ERROR);
          SetErrorMessage("FreeTDS returned a row without result metadata.");
          ThrowDatabaseException();
          return false;
        }
        if (m_pResultSetMetaData == nullptr)
          CreateResultSetMetaData();
        return true;
      }

      // The token was a DONE result rather than a row. Continue until the
      // next row or the end of the result stream.
    }
  }
}

bool wxTdsResultSet::PopulateFieldMap()
{
  //fprintf(stderr, "In wxTdsResultSet::PopulateFieldMap()\n");

  m_pResultInfo = m_pDatabase
      ? (m_pDatabase->current_results ? m_pDatabase->current_results : m_pDatabase->res_info)
      : nullptr;
  if (m_pResultInfo == nullptr)
    return false;

  TDSCOLUMN* curcol;
  //switch (nResultType)
  //{
  //  case TDS_ROW_RESULT:
      for (int i = 0; i < m_pResultInfo->num_cols; i++)
      {
        curcol = m_pResultInfo->columns[i];
        char* pCharBuffer = new char[(curcol->column_name/*AML len*/->dstr_size)+1];
        memset(pCharBuffer, 0, (curcol->column_name/*AML len*/->dstr_size)+1);
        strncpy(pCharBuffer, curcol->column_name->dstr_s, curcol->column_name/*AML len*/->dstr_size);
        wxString colName = ConvertFromUnicodeStream(pCharBuffer);
        wxDELETEA(pCharBuffer);
        //fprintf(stderr, "column name(%d) = '%s'\n", i, colName.c_str());
        m_FieldLookupMap[colName] = i;

        /*
        src = curcol->column_data;
        if (verbose)
        {
          srctype = curcol->column_type;
          srclen = curcol->column_size;
          tds_convert(&ctx, srctype, (TDS_CHAR *) src, srclen, SYBCHAR, &cr);
          printf("col %i is %s\n", i, cr.c);
        }
        if (i == 0)
        {
          src_id = *(int *) src;
        }
        else
        {
          src_val = *(float *) src;
          src_err = src_val - sybreal[src_id];
          if (src_err != 0.0)
          {
            src_err = src_err / src_val;
          }
          if (src_err < -tolerance || src_err > tolerance)
          {
            //fprintf(stderr, "SYBREAL expected %.8g  got %.8g\n",
            sybreal[src_id], src_val);
            //fprintf(stderr, "Error was %.4g%%\n", 100 * src_err);
            return 1;
          }
        }*/
      }
  return true;
  //    row_count++;
  //  case TDS_COMPUTE_RESULT:
  //    break;
  //  default:
  //    fprintf(stderr, "tds_process_tokens() unexpected result\n");
  //    break;
  //}
}


// get field
int wxTdsResultSet::GetResultInt(int nField)
{
  return (int)GetResultLong(nField);
}

wxString wxTdsResultSet::GetResultString(int nField)
{
  TDSCOLUMN *curcol = m_pDatabase->current_results->columns[nField-1];
  TDS_CHAR *src = (TDS_CHAR *) curcol->column_data;

  wxString strValue = wxEmptyString;
  if (curcol->column_cur_size > 0)
  {
    char* pCharBuffer = new char[(curcol->column_cur_size)+1];
    memset(pCharBuffer, 0, (curcol->column_cur_size)+1);
    strncpy(pCharBuffer, src, curcol->column_cur_size);
    //fprintf(stderr, "char buffer: '%s'\n", pCharBuffer);
    strValue = ConvertFromUnicodeStream(pCharBuffer);
    //fprintf(stderr, "strValue: '%s'\n", strValue.c_str());
    wxDELETEA(pCharBuffer);
  }

  return strValue;
}

long wxTdsResultSet::GetResultLong(int nField)
{
  //fprintf(stderr, "In GetResultLong(%d)\n", nField);
  TDSCOLUMN* curcol = m_pDatabase->current_results->columns[nField-1];
  const int* src = (const int*) curcol->column_data;
  //fprintf(stderr, "%d\n", *src);

  long nValue = 0;
  wxString strValue = wxString::Format(_("%d"), *src);
  strValue.ToLong(&nValue);

  return nValue;
}

bool wxTdsResultSet::GetResultBool(int nField)
{
  long nValue = GetResultLong(nField);

  return (nValue != 0);
}

wxDateTime wxTdsResultSet::GetResultDate(int nField)
{
  // Don't use nField-1 here since GetResultString will take care of that
  TDSCOLUMN* curcol = m_pDatabase->current_results->columns[nField-1];
  TDS_DATETIME* dateTime = (TDS_DATETIME*) curcol->column_data;
  //fprintf(stderr, "Retrieved dtdays = %d, dttime = %d\n", dateTime->dtdays, dateTime->dttime);

  if (curcol->column_cur_size < 0)
    return wxInvalidDateTime;

  TDSDATEREC dateRec;
  TDS_INT nReturn = tds_datecrack(/*curcol->on_server.column_type*/SYBDATETIME, dateTime, &dateRec);
  if (nReturn == TDS_FAIL)
    return wxInvalidDateTime;

  //fprintf(stderr, "Second retrieved as %d\n", dateRec.second);

  wxDateTime date;
  date.Set(dateRec.day, wxDateTime::Month(dateRec.month), dateRec.year,
    dateRec.hour, dateRec.minute, dateRec.second, dateRec./*AML millisecond*/decimicrosecond*10000);

  return date;
}

double wxTdsResultSet::GetResultDouble(int nField)
{
  TDSCOLUMN *curcol = m_pDatabase->current_results->columns[nField-1];
  const double* src = (const double*) curcol->column_data;

  double dblValue = *src;
  
  return dblValue;
}

void* wxTdsResultSet::GetResultBlob(int nField, wxMemoryBuffer& Buffer)
{
  TDSCOLUMN *curcol = m_pDatabase->current_results->columns[nField-1];
  TDS_CHAR *src = (TDS_CHAR *) curcol->column_data;

  if (curcol->column_cur_size < 0)
    return nullptr;

  if (wxTdsIsBlobType(curcol->column_type))
  {
    TDSBLOB *blob = (TDSBLOB*) src;

    src = blob->textvalue;
  }
  else
  {
    //fprintf(stderr, "Not a blob!!!\n");
    return nullptr;
  }

  int nLength = curcol->column_cur_size;
  //fprintf(stderr, "Blob size = %d\n", nLength);
  void* pBuffer = Buffer.GetWriteBuf(nLength);
  memcpy(pBuffer, src, nLength);
  //AML start
	Buffer.SetDataLen(nLength);
	//AML end

  return Buffer.GetData();

/*
  CONV_RESULT cr;
  int conv_type = tds_get_conversion_type(curcol->column_type, curcol->column_size);
  if (tds_convert(test_context, conv_type, src, curcol->column_cur_size, SYBVARCHAR, &cr) < 0)
  {
    //fprintf(stderr, "Error converting\n");
    free(cr.c);
    return nullptr;
  }
  else
  {
    if (strcmp(data[i_row].result, cr.c) != 0)
    {
      //fprintf(stderr, "Failed! Is \n%s\nShould be\n%s\n", cr.c, data[i_row].result);
      free(cr.c);
      return nullptr;
    }
    free(cr.c);
  }

  return Buffer.GetData();
*/
}

bool wxTdsResultSet::IsFieldNull(int nField)
{
  TDSCOLUMN *curcol = m_pDatabase->current_results->columns[nField-1];
  if (curcol == nullptr)
    return true;
  if (curcol->column_cur_size < 0)
    return true;

  return false;
}

int wxTdsResultSet::LookupField(const wxString& strField)
{
  StringToIntMap::iterator SearchIterator = m_FieldLookupMap.find(strField);
  if (SearchIterator == m_FieldLookupMap.end())
  {
    wxString msg(_("Field '") + strField + _("' not found in the resultset"));
#if wxUSE_DATABASE_EXCEPTIONS
    wxDatabaseException error(wxDATABASE_FIELD_NOT_IN_RESULTSET, msg);
    throw error;
#else
    wxLogError(msg);
#endif
    //return -1;
  }
  else
  {
    return ((*SearchIterator).second + 1);  // Add +1 to make the result set 1-based rather than 0-based
  }
}

void wxTdsResultSet::CreateResultSetMetaData()
{
  m_pResultSetMetaData = new wxTdsResultSetMetaData(m_pResultInfo);
  LogMetaDataForCleanup(m_pResultSetMetaData);
}

wxResultSetMetaData* wxTdsResultSet::GetMetaData()
{
  if (m_pResultSetMetaData == nullptr)
  {
    // Just grab the result set info
    int nResultType;
    int nReturn = tds_process_tokens(m_pDatabase, &nResultType, nullptr, TDS_RETURN_ROWFMT);

    if (nReturn == /*AML TDS_SUCCEED*/TDS_SUCCESS && nResultType == TDS_ROWFMT_RESULT)
    {
      if (PopulateFieldMap())
        CreateResultSetMetaData();
    }
  }

  return m_pResultSetMetaData;
}

void wxTdsResultSet::SetErrorInformationFromDatabaseLayer()
{
  wxTdsDatabase* pDatabase = wxTdsDatabase::LookupTdsLayer(/*AML m_pDatabase->tds_ctx*/tds_get_ctx(m_pDatabase));
  if (pDatabase != nullptr)
  {
    SetErrorCode(pDatabase->GetErrorCode());
    SetErrorMessage(pDatabase->GetErrorMessage());
  }
}

#endif//wxUSE_DATABASE_TDS

#include "wx/database/wxprec.h"

// Default the encoding converter
wxDatabaseStringConverter::wxDatabaseStringConverter()
  : m_Encoding(wxT("UTF-8"))
{
}

wxDatabaseStringConverter::wxDatabaseStringConverter(const wxChar* charset)
  : m_Encoding(charset)
{
}

void wxDatabaseStringConverter::SetEncoding(wxFontEncoding encoding)
{
  m_Encoding = wxCSConv(encoding);
}

void wxDatabaseStringConverter::SetEncoding(const wxCSConv* conv)
{
  m_Encoding = *conv;
}

wxCharBuffer wxDatabaseStringConverter::ConvertToUnicodeStream(const wxString& inputString)
{
  return inputString.utf8_str();
}

size_t wxDatabaseStringConverter::GetEncodedStreamLength(const wxString& inputString)
{
  return inputString.utf8_str().length();
}

wxString wxDatabaseStringConverter::ConvertFromUnicodeStream(const char* inputBuffer)
{
  return wxString::FromUTF8(inputBuffer);
}

wxString wxDatabaseStringConverter::ConvertFromUnicodeStream(const wxChar* inputBuffer)
{
  return {inputBuffer};
}

wxCharBuffer wxDatabaseStringConverter::ConvertToUnicodeStream(const wxString& inputString, const char* WXUNUSED(encoding))
{
  return inputString.utf8_str();
}

size_t wxDatabaseStringConverter::GetEncodedStreamLength(const wxString& inputString, const char* WXUNUSED(encoding))
{
  return inputString.utf8_str().length();
}

wxString wxDatabaseStringConverter::ConvertFromUnicodeStream(const char* inputBuffer, const char* WXUNUSED(encoding))
{
  return wxString::FromUTF8(inputBuffer);
}  

wxString wxDatabaseStringConverter::ConvertFromUnicodeStream(const wxChar* inputBuffer, const char*  WXUNUSED(encoding))
{
  return {inputBuffer};
}




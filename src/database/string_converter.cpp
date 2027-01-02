#include "wx/database/wxprec.h"
#include <stdexcept>

namespace
{
    [[noreturn]] void ConversionError(const char* message)
    {
#if wxUSE_DATABASE_EXCEPTIONS
        throw wxDatabaseException(wxDATABASE_ENCODING_ERROR, wxString::FromAscii(message));
#else
        throw std::runtime_error(message);
#endif
    }

    void Validate(const wxCSConv& conv)
    {
        if (!conv.IsOk())
            ConversionError("Unknown or unavailable character encoding");
    }

    wxCSConv Encoding(const char* name)
    {
        if (!name || !*name) return {wxFONTENCODING_UTF8};
        const auto charset = wxString::FromUTF8(name);
        if (charset.empty()) ConversionError("Invalid character encoding name");
        wxCSConv conv(charset);
        Validate(conv);
        return conv;
    }

    wxString Decode(const char* data, const size_t length, const wxCSConv& conv)
    {
        if (!data || !length) return {};
        size_t count = 0;
        const auto wide = conv.cMB2WC(data, length, &count);
        if (!wide.data())
            ConversionError("Invalid or incomplete byte sequence in database text");
        return {wide.data(), count};
    }

    wxCharBuffer Encode(const wxString& text, const wxCSConv& conv)
    {
        if (text.empty()) return {""};
        const auto wide = text.wc_str();
#if wxUSE_UNICODE_WCHAR
        const size_t count = text.length();
#else
        const size_t count = wide.length();
#endif
        size_t bytes = 0;
        auto buffer = conv.cWC2MB(wide, count, &bytes);
        if (!buffer.data())
            ConversionError("Text cannot be represented in the database encoding");
        // Multibyte terminators can occupy extra space in wxCharBuffer.
        if (buffer.length() > bytes) buffer.shrink(bytes);
        return buffer;
    }
}

wxDatabaseStringConverter::wxDatabaseStringConverter()
    : m_Encoding(wxFONTENCODING_UTF8)
{
}

wxDatabaseStringConverter::wxDatabaseStringConverter(const wxChar* charset)
    : m_Encoding(charset && *charset ? charset : wxT("UTF-8"))
{
    Validate(m_Encoding);
}

void wxDatabaseStringConverter::SetEncoding(wxFontEncoding encoding)
{
    const wxCSConv conv(encoding);
    SetEncoding(&conv);
}

void wxDatabaseStringConverter::SetEncoding(const wxCSConv* conv)
{
    if (!conv)
    {
        m_Encoding = wxCSConv(wxFONTENCODING_UTF8);
        return;
    }
    Validate(*conv);
    m_Encoding = *conv;
}

wxCharBuffer wxDatabaseStringConverter::ConvertToUnicodeStream(const wxString& inputString)
{
    return Encode(inputString, m_Encoding);
}

size_t wxDatabaseStringConverter::GetEncodedStreamLength(const wxString& inputString)
{
    return ConvertToUnicodeStream(inputString).length();
}

wxString wxDatabaseStringConverter::ConvertFromUnicodeStream(const char* inputBuffer)
{
    return Decode(inputBuffer, wxNO_LEN, m_Encoding);
}

wxString wxDatabaseStringConverter::ConvertFromUnicodeStream(const char* data, const size_t length)
{
    return Decode(data, length, m_Encoding);
}

wxString wxDatabaseStringConverter::ConvertFromUnicodeStream(const wxChar* inputBuffer)
{
    return inputBuffer ? wxString(inputBuffer) : wxString();
}

wxString wxDatabaseStringConverter::ConvertFromUnicodeStream(const wxChar* data, const size_t length)
{
    return data ? wxString(data, length) : wxString();
}

wxCharBuffer wxDatabaseStringConverter::ConvertToUnicodeStream(const wxString& inputString, const char* encoding)
{
    return Encode(inputString, Encoding(encoding));
}

size_t wxDatabaseStringConverter::GetEncodedStreamLength(const wxString& inputString, const char* encoding)
{
    return ConvertToUnicodeStream(inputString, encoding).length();
}

wxString wxDatabaseStringConverter::ConvertFromUnicodeStream(const char* inputBuffer, const char* encoding)
{
    return Decode(inputBuffer, wxNO_LEN, Encoding(encoding));
}

wxString wxDatabaseStringConverter::ConvertFromUnicodeStream(const char* data, const size_t length, const char* encoding)
{
    return Decode(data, length, Encoding(encoding));
}

// Native wxChar input has already been decoded.
wxString wxDatabaseStringConverter::ConvertFromUnicodeStream(const wxChar* inputBuffer, const char* WXUNUSED(encoding))
{
    return inputBuffer ? wxString(inputBuffer) : wxString();
}

#ifndef _WX_DATABASE_STRING_CONVERTER_H_
#define _WX_DATABASE_STRING_CONVERTER_H_

#include <cstddef>
#include <type_traits>

class WXDLLIMPEXP_DATABASE wxDatabaseStringConverter
{
public:
    // ctor
    wxDatabaseStringConverter();
    explicit wxDatabaseStringConverter(const wxChar* charset);

    // dtor
    virtual ~wxDatabaseStringConverter() = default;

    void SetEncoding(wxFontEncoding encoding);
    // nullptr restores UTF-8. Invalid encodings leave the previous converter intact.
    void SetEncoding(const wxCSConv* conv);
    const wxCSConv* GetEncoding() const { return &m_Encoding; }

    virtual wxCharBuffer ConvertToUnicodeStream(const wxString& inputString);
    virtual size_t GetEncodedStreamLength(const wxString& inputString);
    virtual wxString ConvertFromUnicodeStream(const char* inputBuffer);
    virtual wxString ConvertFromUnicodeStream(const wxChar* inputBuffer);

    // Explicit lengths exclude the terminator and preserve embedded NULs.
    // Narrow lengths count bytes, native lengths count wxChar units.
    wxString ConvertFromUnicodeStream(const char* data, size_t length);
    wxString ConvertFromUnicodeStream(const wxChar* data, size_t length);

    // Prevent a literal zero length from selecting the encoding overload.
    template <typename Char, typename Length,
              std::enable_if_t<std::is_integral<Length>::value &&
                               !std::is_same<Length, size_t>::value &&
                               (std::is_same<Char, char>::value || std::is_same<Char, wxChar>::value), int> = 0>
    wxString ConvertFromUnicodeStream(const Char* data, Length length)
    {
        if (length <= 0) return {};
        return ConvertFromUnicodeStream(data, static_cast<size_t>(length));
    }

    static wxString ConvertFromUnicodeStream(std::nullptr_t) { return {}; }
    static wxString ConvertFromUnicodeStream(std::nullptr_t, size_t) { return {}; }
    static wxString ConvertFromUnicodeStream(const char* data, size_t length, const char* encoding);

    static wxCharBuffer ConvertToUnicodeStream(const wxString& inputString, const char* encoding);
    static wxString ConvertFromUnicodeStream(const char* inputBuffer, const char* encoding);
    static size_t GetEncodedStreamLength(const wxString& inputString, const char* encoding);
    static wxString ConvertFromUnicodeStream(const wxChar* inputBuffer, const char* encoding);

private:
    wxCSConv m_Encoding;
};

#endif //_WX_DATABASE_STRING_CONVERTER_H_

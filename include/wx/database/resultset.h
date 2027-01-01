#ifndef _WX_DATABASE_RESULT_SET_H_
#define _WX_DATABASE_RESULT_SET_H_

#include <wx/wx.h>
#include <limits>

WX_DECLARE_STRING_HASH_MAP(int, StringToIntMap);

WX_DECLARE_HASH_SET(wxResultSetMetaData*, wxPointerHash, wxPointerEqual, wxMetaDataHashSet);

class WXDLLIMPEXP_DATABASE wxDatabaseResultSet :
        public wxDatabaseErrorReporter,
        public wxDatabaseStringConverter
{
public:
    /// Constructor
    wxDatabaseResultSet() = default;

    /// Destructor
    ~wxDatabaseResultSet() override;

    /// Move to the next record in the result set
    virtual bool Next() = 0;
    /// Close the result set (call wxDatabase::CloseResultSet() instead on the result set)
    virtual void Close() = 0;

    virtual int LookupField(const wxString& strField) = 0;

    // get field
    /// Retrieve an integer from the result set by the 1-based field index
    virtual int GetResultInt(int nField) = 0;
    /// Retrieve a wxString from the result set by the 1-based field index
    virtual wxString GetResultString(int nField) = 0;
    /// Read a signed 64-bit integer.
    virtual long long GetResultLongLong(int nField);
    /// Retrieve a long from the result set by the 1-based field index
    virtual long GetResultLong(int nField) = 0;
    /// Retrieve a boolean from the result set by the 1-based field index
    virtual bool GetResultBool(int nField) = 0;
    /// Read a timestamp with millisecond precision, or wxInvalidDateTime for NULL.
    virtual wxDateTime GetResultDateTime(int nField);
    /// Retrieve a wxDateTime from the result set by the 1-based field index
    virtual wxDateTime GetResultDate(int nField) = 0;
    /// Retrieve a BLOB from the result set by the 1-based field index
    virtual void* GetResultBlob(int nField, wxMemoryBuffer& Buffer) = 0;
    /// Retrieve a double from the result set by the 1-based field index
    virtual double GetResultDouble(int nField) = 0;
    /// Check if a field in the current result set record is nullptr
    virtual bool IsFieldNull(int nField) = 0;

    /// Retrieve an integer from the result set by the result set column name
    virtual int GetResultInt(const wxString& strField);
    /// Retrieve a wxString from the result set by the result set column name
    virtual wxString GetResultString(const wxString& strField);
    /// Read a signed 64-bit integer.
    virtual long long GetResultLongLong(const wxString& strField);
    /// Retrieve a long from the result set by the result set column name
    virtual long GetResultLong(const wxString& strField);
    /// Retrieve a boolean from the result set by the result set column name
    virtual bool GetResultBool(const wxString& strField);
    /// Read a timestamp with millisecond precision, or wxInvalidDateTime for NULL.
    virtual wxDateTime GetResultDateTime(const wxString& strField);
    /// Retrieve a wxDateTime from the result set by the result set column name
    virtual wxDateTime GetResultDate(const wxString& strField);
    /// Retrieve a BLOB from the result set by the result set column name
    virtual void* GetResultBlob(const wxString& strField, wxMemoryBuffer& Buffer);
    /// Retrieve a double from the result set by the result set column name
    virtual double GetResultDouble(const wxString& strField);
    /// Check if a field in the current result set record is nullptr
    virtual bool IsFieldNull(const wxString& strField);

    // get MetaData
    /// Retrieve the MetaData associated with this result set
    virtual wxResultSetMetaData* GetMetaData() = 0;
    /// Close MetaData previously returned by the result set
    virtual bool CloseMetaData(wxResultSetMetaData* pMetaData);

protected:
    template<typename T>
    T CheckedInteger(long long value)
    {
        if (value < (std::numeric_limits<T>::min)() || value > (std::numeric_limits<T>::max)())
            IntegerOutOfRange();
        return static_cast<T>(value);
    }

    [[noreturn]] void IntegerOutOfRange();

    /// Close all metadata objects that have been generated but not yet closed
    void CloseMetaData();
    /// Add metadata object pointer to the list for "garbage collection"
    void LogMetaDataForCleanup(wxResultSetMetaData* pMetaData) { m_MetaData.insert(pMetaData); }

private:
    wxMetaDataHashSet m_MetaData;
};

#endif //_WX_DATABASE_RESULT_SET_H_

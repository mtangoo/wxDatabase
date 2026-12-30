# Find the FreeTDS headers and client library used by wxDatabase's TDS backend.
#
# Set FreeTDS_ROOT (or the legacy FREETDS variable) to a non-standard install
# prefix. The module exports FreeTDS_INCLUDE_DIRS, FreeTDS_LIBRARIES and
# FreeTDS_FOUND.

include(FindPackageHandleStandardArgs)

if(DEFINED FREETDS AND NOT DEFINED FreeTDS_ROOT)
    set(FreeTDS_ROOT "${FREETDS}")
endif()

find_path(FreeTDS_INCLUDE_DIR
    NAMES freetds/tds.h
    HINTS ${FreeTDS_ROOT} ${FreeTDS}
    PATH_SUFFIXES include
)
find_path(FreeTDS_CONVERT_INCLUDE_DIR
    NAMES freetds/convert.h freetds/tds/convert.h
    HINTS ${FreeTDS_ROOT} ${FreeTDS}
    PATH_SUFFIXES include
)
find_path(FreeTDS_CONFIG_INCLUDE_DIR
    NAMES config.h
    HINTS ${FreeTDS_ROOT} ${FreeTDS}
    PATH_SUFFIXES include
)

# Some source builds keep this generated header outside the installed include
# tree. It is required by FreeTDS internal headers included by wxDatabase.
find_path(FreeTDS_BUILD_INCLUDE_DIR
    NAMES tds_sysdep_public.h
    HINTS ${FreeTDS_ROOT} ${FreeTDS}
    PATH_SUFFIXES build/include include
)

find_library(FreeTDS_LIBRARY
    NAMES sybdb
    HINTS ${FreeTDS_ROOT} ${FreeTDS}
    PATH_SUFFIXES src/dblib/.libs lib lib64
)

# wxDatabase calls FreeTDS internal TDS symbols, which are hidden by the
# shared libsybdb on macOS. Prefer the static archive from a source build.
find_file(FreeTDS_STATIC_LIBRARY
    NAMES libsybdb.a
    HINTS ${FreeTDS_ROOT} ${FreeTDS}
    PATH_SUFFIXES src/dblib/.libs lib lib64
)
if(FreeTDS_STATIC_LIBRARY)
    set(FreeTDS_LIBRARY "${FreeTDS_STATIC_LIBRARY}")
endif()

set(FreeTDS_INCLUDE_DIRS "${FreeTDS_INCLUDE_DIR}" "${FreeTDS_CONVERT_INCLUDE_DIR}" "${FreeTDS_CONFIG_INCLUDE_DIR}")
if(FreeTDS_BUILD_INCLUDE_DIR)
    list(APPEND FreeTDS_INCLUDE_DIRS "${FreeTDS_BUILD_INCLUDE_DIR}")
endif()
set(FreeTDS_LIBRARIES "${FreeTDS_LIBRARY}")

if(FreeTDS_CONFIG_INCLUDE_DIR AND EXISTS "${FreeTDS_CONFIG_INCLUDE_DIR}/config.h")
    file(STRINGS "${FreeTDS_CONFIG_INCLUDE_DIR}/config.h" _FreeTDS_OPENSSL_CONFIG
        REGEX "^#define HAVE_OPENSSL 1")
    if(_FreeTDS_OPENSSL_CONFIG)
        set(FreeTDS_HAS_OPENSSL TRUE)
    endif()
endif()

if(WIN32 AND FreeTDS_LIBRARY)
    list(PREPEND FreeTDS_LIBRARIES ws2_32)
endif()

find_package_handle_standard_args(FreeTDS
    REQUIRED_VARS FreeTDS_INCLUDE_DIR FreeTDS_CONVERT_INCLUDE_DIR FreeTDS_CONFIG_INCLUDE_DIR FreeTDS_BUILD_INCLUDE_DIR FreeTDS_LIBRARY
)

mark_as_advanced(FreeTDS_INCLUDE_DIR FreeTDS_CONVERT_INCLUDE_DIR FreeTDS_CONFIG_INCLUDE_DIR FreeTDS_BUILD_INCLUDE_DIR FreeTDS_LIBRARY FreeTDS_STATIC_LIBRARY)

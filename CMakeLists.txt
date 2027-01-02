cmake_minimum_required (VERSION 3.10)

if (NOT CMAKE_VERSION VERSION_LESS "3.3")
    # Don't ignore visibility related properties for non-SHARED targets
    cmake_policy (SET CMP0063 NEW)
endif ()

if (NOT CMAKE_VERSION VERSION_LESS "3.13")
    # CMP0077: option() honors normal variables
    # https://cmake.org/cmake/help/latest/policy/CMP0077.html
    cmake_policy (SET CMP0077 NEW)
endif ()

if (NOT CMAKE_VERSION VERSION_LESS "3.12")
    # find_package() honors FreeTDS_ROOT when locating non-standard installs.
    cmake_policy (SET CMP0074 NEW)
endif ()

# Set Options
option (USE_VCPKG "Install dependencies from the wxDatabase manifest" OFF)
option (ENABLE_ODBC "Enable ODBC Access" ON)
option (ENABLE_SQLITE "Enable SQLite3 Database" OFF)
option (ENABLE_TDS "Enable MSSQL Access with TDS Database" OFF)
option (ENABLE_MYSQL "Enable MariaDB and MYSQL Database" OFF)
option (ENABLE_PGS "Enable PostGreSQL Database" OFF)
option (ENABLE_ORACLE "Enable Oracle Instant Client via ODPI-C" OFF)
option (BUILD_BUNDLED_FREETDS "Build the vendored FreeTDS dependency" ON)
option (BUILD_SAMPLE "Build Sample Application" OFF)
option (BUILD_TESTS "Build wxDatabase regression tests" OFF)
option (STRICT_CASTS "Warn about casts and implicit conversions" OFF)

# The vcpkg toolchain resolves manifest features during project().
if (USE_VCPKG)
    if (NOT CMAKE_TOOLCHAIN_FILE AND NOT DEFINED ENV{CMAKE_TOOLCHAIN_FILE})
        file (TO_CMAKE_PATH "$ENV{VCPKG_ROOT}" vcpkg_root)
        set (CMAKE_TOOLCHAIN_FILE "${vcpkg_root}/scripts/buildsystems/vcpkg.cmake")
        if (NOT EXISTS "${CMAKE_TOOLCHAIN_FILE}")
            message (FATAL_ERROR "Set VCPKG_ROOT or pass the vcpkg CMAKE_TOOLCHAIN_FILE")
        endif ()
    endif ()
    set (VCPKG_MANIFEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/cmake/vcpkg")
    if (ENABLE_ODBC)
        list (APPEND VCPKG_MANIFEST_FEATURES odbc)
    endif ()
    if (ENABLE_SQLITE)
        list (APPEND VCPKG_MANIFEST_FEATURES sqlite)
    endif ()
    if (ENABLE_MYSQL)
        list (APPEND VCPKG_MANIFEST_FEATURES mysql)
    endif ()
    if (ENABLE_PGS)
        list (APPEND VCPKG_MANIFEST_FEATURES postgresql)
    endif ()
    if (ENABLE_TDS)
        list (APPEND VCPKG_MANIFEST_FEATURES tds)
        set (VCPKG_OVERLAY_PORTS
                "${CMAKE_CURRENT_SOURCE_DIR}/cmake/vcpkg/ports;${VCPKG_OVERLAY_PORTS}")
    endif ()
endif ()
if (USE_VCPKG AND NOT VCPKG_MANIFEST_MODE)
    message (FATAL_ERROR "Use a fresh build directory with the vcpkg toolchain in manifest mode")
endif ()

project (wxDatabase)
string (TOLOWER ${PROJECT_NAME} LIB_OUTPUT_NAME)

# The version number.
set (wxDATABASE_VERSION_MAJOR 1)
set (wxDATABASE_VERSION_MINOR 1)

if (MSVC)
    add_compile_options (/wd4005 /wd4189 /wd4996)
elseif (CMAKE_C_COMPILER_ID MATCHES "Clang|AppleClang" OR
       CMAKE_CXX_COMPILER_ID MATCHES "Clang|AppleClang")
    add_compile_options (
        -Wno-macro-redefined
        -Wno-parentheses-equality
        -Wno-deprecated-declarations
        -Wno-unused-but-set-variable
    )
elseif (CMAKE_C_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options (-Wno-deprecated-declarations -Wno-unused-but-set-variable)
endif ()

# Build type
# set(CMAKE_BUILD_TYPE Debug)

# Set Directories
set (CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Modules/")

# Homebrew installs client SDKs under opt prefixes which the legacy find
# modules do not search by themselves.
if (APPLE AND NOT USE_VCPKG)
    list (PREPEND CMAKE_PREFIX_PATH
        /opt/homebrew/opt/mysql-client
        /opt/homebrew/opt/libpq
        /usr/local/opt/mysql-client
        /usr/local/opt/libpq
    )
endif ()

# Core include directories
INCLUDE_DIRECTORIES (${CMAKE_CURRENT_SOURCE_DIR}/include)

set (EXECUTABLE_OUTPUT_PATH ${CMAKE_BINARY_DIR}/bin)
set (LIBRARY_OUTPUT_PATH ${CMAKE_BINARY_DIR}/lib)

set (wxDATABASE_LIBRARIES ${LIB_OUTPUT_NAME} CACHE INTERNAL "")
set (wxDATABASE_INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include CACHE INTERNAL "")

# Core Sources
file (GLOB CORE_SRC "src/base/*.cpp")
file (GLOB CORE_DB_SRC "src/database/*.cpp")
# append to main SRC
list (APPEND SOURCES ${CORE_SRC})
list (APPEND SOURCES ${CORE_DB_SRC})

if (USE_VCPKG)
    find_package (wxWidgets CONFIG REQUIRED COMPONENTS base core xml)
    set (wxWidgets_LIBRARIES wx::core wx::xml wx::base)
else ()
    find_package (wxWidgets REQUIRED)
    include (${wxWidgets_USE_FILE})
endif ()

# Support for ODBC?
if (ENABLE_ODBC)
    find_package (ODBC REQUIRED)
    if (ODBC_FOUND)
        # add ODBC include.
        include_directories (${ODBC_INCLUDE_DIR})

        # add wxDatabase ODBC Include and sources for compiling
        INCLUDE_DIRECTORIES (${CMAKE_CURRENT_SOURCE_DIR}/include/database/odbc)

        # append to main SRC
        file (GLOB CORE_ODBC_SRC "src/database/odbc/*.cpp")
        list (APPEND SOURCES ${CORE_ODBC_SRC})
        # Tell CMake to Pass this variable_requires
        add_definitions (-DwxUSE_DATABASE_ODBC=1)
    endif (ODBC_FOUND)
endif (ENABLE_ODBC)

# Support for SQLite3?
if (ENABLE_SQLITE)
    if (USE_VCPKG)
        find_package (unofficial-sqlite3 CONFIG REQUIRED)
        set (SQLITE3_LIBRARIES unofficial::sqlite3::sqlite3)
    elseif (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/vendors/sqlite3/sqlite3.h")
        include_directories ("${CMAKE_CURRENT_SOURCE_DIR}/vendors/sqlite3")
        list (APPEND SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/vendors/sqlite3/sqlite3.c")
        message (STATUS "Using bundled SQLite amalgamation")
    else ()
        find_package (SQLite3 REQUIRED)
        include_directories (${SQLite3_INCLUDE_DIRS})
        list (APPEND SQLITE3_LIBRARIES ${SQLite3_LIBRARIES})
    endif ()

    include_directories (${CMAKE_CURRENT_SOURCE_DIR}/include/database/sqlite3)
    file (GLOB CORE_SQLITE_SRC "src/database/sqlite3/*.cpp")
    list (APPEND SOURCES ${CORE_SQLITE_SRC})
    add_definitions (-DwxUSE_DATABASE_SQLITE=1)
endif (ENABLE_SQLITE)

# Support for FreeTDS?
if (ENABLE_TDS)
    if (BUILD_BUNDLED_FREETDS AND NOT USE_VCPKG)
        include (ExternalProject)

        set (FREETDS_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/vendors/freetds")
        set (FREETDS_BINARY_DIR "${CMAKE_CURRENT_BINARY_DIR}/.deps/freetds")
        if (NOT EXISTS "${FREETDS_SOURCE_DIR}/configure.ac")
            message (FATAL_ERROR "Vendored FreeTDS sources were not found in ${FREETDS_SOURCE_DIR}")
        endif ()

        find_program (FREETDS_AUTORECONF_EXECUTABLE NAMES autoreconf)
        find_program (FREETDS_AUTOMAKE_EXECUTABLE NAMES automake)
        find_program (FREETDS_GPERF_EXECUTABLE NAMES gperf
                PATHS "${CMAKE_CURRENT_SOURCE_DIR}/.tools/gperf/usr/bin")
        if (NOT FREETDS_GPERF_EXECUTABLE)
            message (FATAL_ERROR "Building the FreeTDS Git submodule requires gperf. Install gperf or set FREETDS_GPERF_EXECUTABLE to its path.")
        endif ()
        if (NOT FREETDS_AUTORECONF_EXECUTABLE OR NOT FREETDS_AUTOMAKE_EXECUTABLE)
            message (FATAL_ERROR "Building the FreeTDS Git submodule requires Autoconf and Automake (autoreconf and automake). Install them, then reconfigure.")
        endif ()

        find_package (OpenSSL REQUIRED)
        find_package (Threads REQUIRED)
        find_program (FREETDS_MAKE_EXECUTABLE NAMES gmake make)
        if (NOT FREETDS_MAKE_EXECUTABLE)
            message (FATAL_ERROR "A make executable is required to build vendored FreeTDS")
        endif ()

        set (FREETDS_CONFIGURE_ENV "GPERF=${FREETDS_GPERF_EXECUTABLE}")
        if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
            set (FREETDS_CFLAGS "$ENV{CFLAGS}")
            if (FREETDS_CFLAGS)
                string (APPEND FREETDS_CFLAGS " ")
            endif ()
            string (APPEND FREETDS_CFLAGS "-Wno-unused-but-set-variable -Wno-macro-redefined")
            list (APPEND FREETDS_CONFIGURE_ENV "CFLAGS=${FREETDS_CFLAGS}")
        endif ()

        set (FREETDS_BOOTSTRAP_DIR "${FREETDS_BINARY_DIR}/source")
        ExternalProject_Add (freetds_vendor
                SOURCE_DIR "${FREETDS_SOURCE_DIR}"
                BINARY_DIR "${FREETDS_BINARY_DIR}"
                CONFIGURE_COMMAND
                ${CMAKE_COMMAND} -E copy_directory "${FREETDS_SOURCE_DIR}" "${FREETDS_BOOTSTRAP_DIR}"
                COMMAND ${CMAKE_COMMAND} -E rm -f "${FREETDS_BOOTSTRAP_DIR}/.git"
                COMMAND ${CMAKE_COMMAND} -E chdir "${FREETDS_BOOTSTRAP_DIR}"
                "${FREETDS_AUTORECONF_EXECUTABLE}" --install --force
                COMMAND
                ${CMAKE_COMMAND} -E env ${FREETDS_CONFIGURE_ENV}
                "${FREETDS_BOOTSTRAP_DIR}/configure"
                "--srcdir=${FREETDS_BOOTSTRAP_DIR}"
                "--prefix=${FREETDS_BINARY_DIR}/install"
                --disable-odbc --enable-static --disable-shared --with-openssl
                BUILD_COMMAND
                ${FREETDS_MAKE_EXECUTABLE} -C <BINARY_DIR>/include/freetds sysconfdir.h encodings.h
                COMMAND ${FREETDS_MAKE_EXECUTABLE} -C <BINARY_DIR>/src/tds tds_willconvert.h num_limits.h tds_types.h ucs2_upper.h
                COMMAND ${FREETDS_MAKE_EXECUTABLE} -C <BINARY_DIR>/src/tds libtds.la
                COMMAND ${FREETDS_MAKE_EXECUTABLE} -C <BINARY_DIR>/src/utils libtdsutils.la
                COMMAND ${FREETDS_MAKE_EXECUTABLE} -C <BINARY_DIR>/src/replacements iconv_charsets.h
                COMMAND ${FREETDS_MAKE_EXECUTABLE} -C <BINARY_DIR>/src/replacements libreplacements.la
                COMMAND ${FREETDS_MAKE_EXECUTABLE} -C <BINARY_DIR>/src/dblib libsybdb.la
                INSTALL_COMMAND ""
                BUILD_BYPRODUCTS "${FREETDS_BINARY_DIR}/src/dblib/.libs/libsybdb.a"
        )

        set (FreeTDS_INCLUDE_DIRS
                "${FREETDS_SOURCE_DIR}/include"
                "${FREETDS_BINARY_DIR}/include"
                "${FREETDS_BINARY_DIR}/src/tds"
        )
        set (FreeTDS_LIBRARIES
                "${FREETDS_BINARY_DIR}/src/dblib/.libs/libsybdb.a"
                OpenSSL::SSL OpenSSL::Crypto Threads::Threads
        )
        set (FREETDS_BUILD_TARGET freetds_vendor)
    else ()
        if (USE_VCPKG)
            set (FreeTDS_ROOT "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}")
            foreach (_freetds_cache_var
                    FreeTDS_INCLUDE_DIR FreeTDS_CONVERT_INCLUDE_DIR FreeTDS_CONFIG_INCLUDE_DIR
                    FreeTDS_BUILD_INCLUDE_DIR FreeTDS_LIBRARY FreeTDS_TDS_LIBRARY FreeTDS_STATIC_LIBRARY)
                unset (${_freetds_cache_var} CACHE)
            endforeach ()
            foreach (_freetds_component DB TDS REPLACEMENTS UTILS)
                unset (FreeTDS_${_freetds_component}_LIBRARY_RELEASE CACHE)
                unset (FreeTDS_${_freetds_component}_LIBRARY_DEBUG CACHE)
            endforeach ()
        endif ()
        find_package (FreeTDS REQUIRED)
        if (FreeTDS_HAS_OPENSSL)
            find_package (OpenSSL REQUIRED)
            find_package (Threads REQUIRED)
            list (APPEND FreeTDS_LIBRARIES OpenSSL::SSL OpenSSL::Crypto Threads::Threads)
        endif ()
    endif ()

    if (FreeTDS_INCLUDE_DIRS)
        # Add the directories containing the public and internal FreeTDS headers.
        include_directories (${FreeTDS_INCLUDE_DIRS})

        # add wxDatabase TDS include and sources for compiling
        include_directories (${CMAKE_CURRENT_SOURCE_DIR}/include/database/tds)

        # append to main SRC
        file (GLOB CORE_TDS_SRC "src/database/tds/*.cpp")
        if (BUILD_BUNDLED_FREETDS AND NOT USE_VCPKG AND UNIX)
            # Match FreeTDS configure flags: pthread condition variables affect TDSSOCKET layout.
            set_property (SOURCE ${CORE_TDS_SRC} APPEND PROPERTY COMPILE_DEFINITIONS _THREAD_SAFE _REENTRANT)
        endif ()
        list (APPEND SOURCES ${CORE_TDS_SRC})

        # Tell CMake to Pass this variable_requires
        add_definitions (-DwxUSE_DATABASE_TDS=1)
    endif ()
endif (ENABLE_TDS)

if (ENABLE_TDS AND FreeTDS_INCLUDE_DIRS)
    include (CheckCXXSourceCompiles)
    set (CMAKE_REQUIRED_INCLUDES ${FreeTDS_INCLUDE_DIRS})
    check_cxx_source_compiles (
            "#include <config.h>
             #include <freetds/tds.h>
             int main() {
                 tds_set_param_type(nullptr, nullptr, static_cast<TDS_SERVER_TYPE>(0), 0);
                 return 0;
             }"
            WXDATABASE_FREETDS_HAS_SIZED_SET_PARAM_TYPE)
    unset (CMAKE_REQUIRED_INCLUDES)
endif ()

# Support for MySQL?
if (ENABLE_MYSQL)
    if (USE_VCPKG)
        find_package (unofficial-libmysql CONFIG REQUIRED)
        set (MYSQL_CLIENT_LIBS unofficial::libmysql::libmysql)
        include_directories ("${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include/mysql")
    else ()
        find_package (MySQL)
        if (MYSQL_FOUND)
            include_directories (${MYSQL_INCLUDE_DIR})
            list (APPEND LINKER_DIRS ${MYSQL_LIB_DIR})
            list (APPEND MYSQL_CLIENT_LIBS ${MYSQL_LIBRARIES})
        else ()
            find_package (MariaDB REQUIRED)
            include_directories (${MARIADB_INCLUDE_DIR})
            list (APPEND LINKER_DIRS ${MARIADB_LIBRARY_DIR})
            list (APPEND MYSQL_CLIENT_LIBS mariadb)
        endif ()
    endif ()
    include_directories (${CMAKE_CURRENT_SOURCE_DIR}/include/database/mysql)
    file (GLOB CORE_MYSQL_SRC "src/database/mysql/*.cpp")
    list (APPEND SOURCES ${CORE_MYSQL_SRC})
    add_definitions (-DwxUSE_DATABASE_MYSQL=1)
endif (ENABLE_MYSQL)

# Support for PostgreSQL?
if (ENABLE_PGS)
    find_package (PostgreSQL REQUIRED)
    if (USE_VCPKG)
        set (PostgreSQL_LIBRARIES PostgreSQL::PostgreSQL)
    endif ()
    if (PostgreSQL_FOUND)
        # add PGS include. libs are seemed to dealt with in find_package
        include_directories (${PostgreSQL_INCLUDE_DIRS})
        LINK_DIRECTORIES (${PostgreSQL_LIBRARY_DIRS})

        # add wxDatabase PGS Include and sources for compiling
        INCLUDE_DIRECTORIES (${CMAKE_CURRENT_SOURCE_DIR}/include/database/postgresql)

        # append to main SRC
        file (GLOB CORE_PGS_SRC "src/database/postgresql/*.cpp")
        list (APPEND SOURCES ${CORE_PGS_SRC})
        # Tell CMake to Pass this variable_requires
        add_definitions (-DwxUSE_DATABASE_POSTGRESQL=1)
        # Ignore the definition of timespec in pthread.h
        if (MINGW)
            add_definitions (-DHAVE_STRUCT_TIMESPEC)
        endif (MINGW)
    endif (PostgreSQL_FOUND)
endif (ENABLE_PGS)

# Compile library
LINK_DIRECTORIES (${LINKER_DIRS})
add_library (${LIB_OUTPUT_NAME} SHARED ${SOURCES})

# Decimal depends on integer and the common code. The rational module is independent.
file (GLOB BIGNUM_SRC "vendors/bignum/*.cpp")
file (GLOB BIGNUM_HEADERS "vendors/bignum/*.hpp")
list (FILTER BIGNUM_SRC EXCLUDE REGEX "/rational[^/]*$")
list (FILTER BIGNUM_HEADERS EXCLUDE REGEX "/rational[^/]*$")
add_library (wxdatabase_bignum STATIC ${BIGNUM_SRC} ${BIGNUM_HEADERS})
set_target_properties (wxdatabase_bignum PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_features (wxdatabase_bignum PUBLIC cxx_std_14)
target_include_directories (wxdatabase_bignum SYSTEM PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/vendors")
if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options (wxdatabase_bignum PRIVATE -Wno-unqualified-std-cast-call)
endif ()

target_link_libraries (${LIB_OUTPUT_NAME}
        wxdatabase_bignum
        ${wxWidgets_LIBRARIES}
        ${ODBC_LIBRARIES}
        ${SQLITE3_LIBRARIES}
        ${FreeTDS_LIBRARIES}
        ${MYSQL_CLIENT_LIBS}
        ${PostgreSQL_LIBRARIES}
)

if (STRICT_CASTS AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options (${LIB_OUTPUT_NAME} PRIVATE
        "$<$<COMPILE_LANGUAGE:CXX>:-Wold-style-cast;-Wcast-qual;-Wcast-align;-Wconversion;-Wsign-conversion>")
endif ()

target_compile_definitions (${LIB_OUTPUT_NAME} PRIVATE WXMAKINGDLL_DATABASE=1 WXMAKINGDLL_MLBASE=1)
if (WXDATABASE_FREETDS_HAS_SIZED_SET_PARAM_TYPE)
    target_compile_definitions (${LIB_OUTPUT_NAME} PRIVATE WXDATABASE_FREETDS_HAS_SIZED_SET_PARAM_TYPE=1)
endif ()

# On Windows, FindODBC returns an import library (.lib), not a loadable DLL.
if (ENABLE_ODBC AND ODBC_FOUND AND ODBC_LIBRARIES AND NOT WIN32)
    target_compile_definitions (${LIB_OUTPUT_NAME} PRIVATE
            "WXDATABASE_ODBC_LIBRARY=\"${ODBC_LIBRARIES}\"")
endif ()

if (FREETDS_BUILD_TARGET)
    add_dependencies (${LIB_OUTPUT_NAME} ${FREETDS_BUILD_TARGET})
endif ()

if (ENABLE_MYSQL AND MYSQL_FOUND AND MYSQL_LIBRARIES)
    target_compile_definitions (${LIB_OUTPUT_NAME} PRIVATE
            "WXDATABASE_MYSQL_CLIENT_LIBRARY=\"${MYSQL_LIBRARIES}\"")
endif ()

if (ENABLE_PGS AND PostgreSQL_FOUND AND PostgreSQL_LIBRARY AND NOT USE_VCPKG)
    target_compile_definitions (${LIB_OUTPUT_NAME} PRIVATE
            "WXDATABASE_POSTGRESQL_CLIENT_LIBRARY=\"${PostgreSQL_LIBRARY}\"")
endif ()

if (ENABLE_ORACLE)
    set (ODPIC_SOURCE_DIR "" CACHE PATH "Local ODPI-C source tree (optional)")
    if (NOT ODPIC_SOURCE_DIR)
        if (CMAKE_VERSION VERSION_LESS 3.14)
            message (FATAL_ERROR "Set ODPIC_SOURCE_DIR or use CMake 3.14+")
        endif ()

        include (FetchContent)
        FetchContent_Declare (odpic
                GIT_REPOSITORY https://github.com/oracle/odpi.git
                GIT_TAG 8c522b965cba883d08907aa0dca3aa02137d2da2) # 5.5.0
        FetchContent_MakeAvailable (odpic)
        set (ODPIC_SOURCE_DIR "${odpic_SOURCE_DIR}")
    endif ()

    target_sources (${LIB_OUTPUT_NAME} PRIVATE
            "${ODPIC_SOURCE_DIR}/embed/dpi.c"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/database/oracle/oracle_database.cpp")
    target_include_directories (${LIB_OUTPUT_NAME} PRIVATE "${ODPIC_SOURCE_DIR}/include")
    target_compile_definitions (${LIB_OUTPUT_NAME} PUBLIC wxUSE_DATABASE_ORACLE=1)
    target_compile_features (${LIB_OUTPUT_NAME} PRIVATE cxx_std_11)
    target_link_libraries (${LIB_OUTPUT_NAME} ${CMAKE_DL_LIBS})
endif ()

if (BUILD_TESTS)
    enable_testing ()
    add_executable (wxDatabaseStringTests tests/string_converter.cpp)
    target_compile_features (wxDatabaseStringTests PRIVATE cxx_std_14)
    target_link_libraries (wxDatabaseStringTests ${LIB_OUTPUT_NAME} ${wxWidgets_LIBRARIES})
    add_test (NAME string_converter COMMAND wxDatabaseStringTests)
    add_executable (wxDatabaseParameterTests tests/parameters.cpp)
    target_compile_features (wxDatabaseParameterTests PRIVATE cxx_std_14)
    target_link_libraries (wxDatabaseParameterTests ${LIB_OUTPUT_NAME} ${wxWidgets_LIBRARIES})
    add_test (NAME parameters COMMAND wxDatabaseParameterTests)
endif ()

if (BUILD_SAMPLE) # build Samples
	set (SAMPLE_CONF_FILENAME wxDatabaseApp.conf)
	set (SAMPLE_CONF_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/samples/${SAMPLE_CONF_FILENAME})
	set (SAMPLE_CONF_TARGET ${EXECUTABLE_OUTPUT_PATH}/${SAMPLE_CONF_FILENAME})
    if (NOT EXISTS ${SAMPLE_CONF_SOURCE})
        message (FATAL_ERROR "Sample config is missing. Copy samples/wxDatabaseApp.conf.prototype to samples/wxDatabaseApp.conf and edit it before configuring.")
    endif ()

    file (MAKE_DIRECTORY ${EXECUTABLE_OUTPUT_PATH})
    configure_file (${SAMPLE_CONF_SOURCE} ${SAMPLE_CONF_TARGET} COPYONLY)
	add_executable (wxDatabaseApp ${CMAKE_CURRENT_SOURCE_DIR}/samples/wxDatabaseApp.cpp)
	target_compile_features (wxDatabaseApp PRIVATE cxx_std_14)
	target_link_libraries (wxDatabaseApp ${LIB_OUTPUT_NAME} ${wxWidgets_LIBRARIES})

    if (WIN32)
        add_custom_command (TARGET wxDatabaseApp POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${SAMPLE_CONF_SOURCE}" "$<TARGET_FILE_DIR:wxDatabaseApp>"
            VERBATIM)
    endif ()
endif (BUILD_SAMPLE)

set (database_runtime_dir lib)
set (sample_runtime_dir samples)
if (WIN32 AND USE_VCPKG)
    set (database_runtime_dir bin)
    set (sample_runtime_dir bin)
    set_target_properties (${LIB_OUTPUT_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${EXECUTABLE_OUTPUT_PATH}")
    include (cmake/vcpkg/Deploy.cmake)
endif ()

# Install
install (DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include/ DESTINATION include)
install (FILES ${BIGNUM_HEADERS} DESTINATION include/bignum)
install (FILES vendors/bignum/LICENSE_1_0.txt DESTINATION share/wxDatabase/bignum)
install (TARGETS wxdatabase_bignum ARCHIVE DESTINATION lib)
install (TARGETS ${LIB_OUTPUT_NAME}
        ARCHIVE DESTINATION lib
        LIBRARY DESTINATION lib
        RUNTIME DESTINATION ${database_runtime_dir}
        COMPONENT library
)

if (BUILD_SAMPLE)
    install (TARGETS wxDatabaseApp RUNTIME DESTINATION ${sample_runtime_dir})
endif (BUILD_SAMPLE)

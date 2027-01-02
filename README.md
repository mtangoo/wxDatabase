# wxDatabase

wxDatabase is a shared C++ library for wxWidgets applications, based on
Joseph Blough's [DatabaseLayer](HISTORY.md). Use `wxDatabase` to open a
connection and run queries, `wxPreparedStatement` to bind parameters, and
`wxDatabaseResultSet` to read rows. The API is common across backends,
but SQL syntax and transaction behavior depend on the database.

## Supported backends

CMake enables only ODBC by default. Combine options on the command line
to build multiple backends, or pass `-DENABLE_ODBC=OFF` to omit ODBC.

| Backend | CMake option | Dependencies for a standard build |
| --- | --- | --- |
| ODBC | `ENABLE_ODBC` | Windows SDK or a driver manager such as unixODBC. Install the database-specific ODBC driver separately. |
| SQLite 3 | `ENABLE_SQLITE` | Bundled SQLite sources. No database server required. |
| MySQL / MariaDB | `ENABLE_MYSQL` | MySQL client development files or MariaDB Connector/C |
| PostgreSQL | `ENABLE_PGS` | libpq headers and client library |
| SQL Server via TDS | `ENABLE_TDS` | Bundled FreeTDS on Unix by default, external FreeTDS elsewhere |
| Oracle Instant Client | `ENABLE_ORACLE` | Embedded ODPI-C and [Instant Client at runtime](#using-oracle-instant-client) |

## Install dependencies

Use a C/C++ toolchain, wxWidgets 3.x and CMake. The project declares
CMake 3.10 as its minimum. Use 3.15 or newer for the commands below,
including `cmake --install`. The optional sample requires C++14.

On Ubuntu 24.04, install the tools and dependencies for the default build.

```sh
sudo apt update
sudo apt install build-essential cmake libwxgtk3.2-dev unixodbc-dev
# Optional MySQL and PostgreSQL clients
sudo apt install default-libmysqlclient-dev libpq-dev
```

On macOS, install the Xcode Command Line Tools and use Homebrew.

```sh
brew install cmake wxwidgets unixodbc
# Optional MySQL and PostgreSQL clients
brew install mysql-client libpq
```

For SQLite alone, skip unixODBC. On Windows, see the
[vcpkg instructions](#optional-vcpkg-build-on-windows).

For bundled FreeTDS on Unix, run `git submodule update --init --recursive vendors/freetds`
from the repository root. Install Autoconf, Automake, Libtool, gperf and Make
(`sudo apt install autoconf automake libtool gperf make` or
`brew install autoconf automake libtool gperf make`). If gperf is outside your PATH, set
`-DFREETDS_GPERF_EXECUTABLE=/path/to/gperf` or place the executable at
`.tools/gperf/usr/bin/gperf` in the project root. To use an external FreeTDS build,
pass `-DBUILD_BUNDLED_FREETDS=OFF -DFreeTDS_ROOT=/path/to/prefix`.
The TDS backend needs internal headers such as `freetds/tds.h` as well as
the DB-Library client.

## Build and install

From the repository root, build the default ODBC library and optionally
install it under a local prefix.

```sh
cmake -S . -B build/odbc -DCMAKE_BUILD_TYPE=Release
cmake --build build/odbc --parallel
cmake --install build/odbc --prefix "$PWD/build/stage-odbc"
```

The standard installation puts headers in `include/`, the library in
`lib/` and the optional sample in `samples/` under the prefix.

## Run the console sample

[wxDatabaseApp](samples/wxDatabaseApp.cpp) lists the backends compiled
into the library. Set `BUILD_SAMPLE=ON` to build it. CMake requires a local
[configuration file](samples/wxDatabaseApp.conf.prototype) before configuration.

**Use a disposable database.** The SQLite test deletes the configured file
before opening it. The prototype uses `wxDatabase.db` beside the executable.
All backend tests, including Oracle, attempt to drop any existing
`wxDatabaseAppTest` table, create it, insert and display five rows, then
drop the table again.

For a server-free test on Linux or macOS, use the prototype's SQLite settings.
If you already have a local configuration, check its `[SQLite]` filename first.

```sh
test -f samples/wxDatabaseApp.conf || cp samples/wxDatabaseApp.conf.prototype samples/wxDatabaseApp.conf
cmake -S . -B build/sqlite -DENABLE_ODBC=OFF -DENABLE_SQLITE=ON -DBUILD_SAMPLE=ON
cmake --build build/sqlite --parallel
./build/sqlite/bin/wxDatabaseApp
```

Enter the number beside SQLite, then enter `0` to exit after
`SQLite: test complete.` For another backend, edit its section in
`samples/wxDatabaseApp.conf`, enable its CMake option and rebuild.
The application reads `wxDatabaseApp.conf` beside the executable.
Keep credentials local. Installation omits this file, so copy it beside
the installed executable before running it.

## Optional vcpkg build on Windows

Use a fresh build directory and a bootstrapped [vcpkg checkout](https://github.com/microsoft/vcpkg).
With Visual Studio 2022 and the C++ desktop tools installed, run in PowerShell
from the project root (adjust the checkout path):

```powershell
$env:VCPKG_ROOT = 'C:\src\vcpkg'
if (!(Test-Path samples/wxDatabaseApp.conf)) {
    Copy-Item samples/wxDatabaseApp.conf.prototype samples/wxDatabaseApp.conf
}
cmake -S . -B build/vcpkg -G "Visual Studio 17 2022" -A x64 -DUSE_VCPKG=ON -DVCPKG_TARGET_TRIPLET=x64-windows -DENABLE_SQLITE=ON -DBUILD_SAMPLE=ON
cmake --build build/vcpkg --config Release
cmake --install build/vcpkg --config Release --prefix build/stage
```

You can also pass the vcpkg toolchain via `-DCMAKE_TOOLCHAIN_FILE=...`.
With `USE_VCPKG` off (the default), the existing dependency
search and bundled sources remain in use.

CMake selects features from [the manifest](cmake/vcpkg/vcpkg.json) before
loading the toolchain. wxWidgets is always included.

| Option | Dependency with vcpkg |
| --- | --- |
| `ENABLE_ODBC` (on by default) | Windows SDK on Windows, unixODBC elsewhere |
| `ENABLE_SQLITE` | sqlite3 in place of the bundled amalgamation |
| `ENABLE_MYSQL` | libmysql |
| `ENABLE_PGS` | libpq |
| `ENABLE_TDS` | FreeTDS, including internal headers required by wxDatabase |

Use a dynamic Windows triplet for MySQL and PostgreSQL because the backends
load their client DLLs at runtime. FreeTDS and Oracle retain their existing
build procedures outside vcpkg. With vcpkg, enabling `ENABLE_TDS` selects
the project overlay port for FreeTDS and its required `gperf` host tool.
Install any required ODBC drivers and Oracle Instant Client separately.

The Windows build copies the triplet's top-level runtime DLLs next to
`wxdatabase.dll` in `build/vcpkg/bin/Release`, including transitive dependencies.
Installation places these DLLs and the optional sample in `build/stage/bin`,
headers in `include` and the import library in `lib`. Use separate staging
directories for Debug and Release to avoid mixing DLLs. The build copies
the local sample configuration next to the executable. Installation omits
it to keep credentials private. To run the installed sample, create
`wxDatabaseApp.conf` beside it from the prototype.

## Stored procedures and functions

`db.PrepareCall("schema.routine")` reads the connected database's catalog and
returns a reusable `wxPreparedStatement*`. Preparation never executes the
routine. Pass an ordinary unquoted name, optionally schema-qualified, without
parentheses or SQL. Oracle also accepts `owner.package.routine`. The caller
needs catalog visibility and execution rights. A missing routine or multiple
matching signatures raise the usual database error. Use `PrepareStatement`
with explicit SQL to select an overload or omit default arguments.

Use `Execute()` when only scalar outputs are needed. It executes the routine
once, consumes all row sets and copies the output values before closing the
result. For example, a SQL Server procedure returning an integer status and
a decimal OUTPUT parameter can be called like this.

```cpp
auto* call = db.PrepareCall("dbo.calculate");
call->SetParamInt("quantity", 4);
if (call->Execute())
{
    const int status = call->GetReturnValueInt();
    if (status == 0 && !call->IsParamNull("total"))
    {
        const auto total = call->GetParamDecimal("total");
        // Use the exact decimal value here.
    }
}
db.CloseStatement(call);
```

`GetCallInfo()` describes the resolved name, kind, return type and parameters.
Bind IN and INOUT by their exact catalog name or 1-based `inputIndex`.
OUT starts at SQL NULL and consumes no input index. SQL Server exposes both
output-only and input/output parameters as OUTPUT. These start at NULL too,
and an explicit setter overrides the default. Omit the leading SQL Server
`@`. Oracle usually reports uppercase names.

Read outputs with `GetParamInt(name)`, `GetParamString(name)` and the other
typed getters. Numeric getter positions count **all declared parameters**
from 1, including OUT. For example, in `(IN x, OUT y, INOUT z)`, set z at
input index 2 and read it at declaration position 3. Using names avoids this
distinction. Use `GetReturnValueInt()`, `GetReturnValueString()` and their
typed counterparts for scalar functions and SQL Server return codes.
Use `IsParamNull()` and `IsReturnValueNull()` to distinguish SQL NULL from
zero or empty data. BLOB getters accept a caller-owned `wxMemoryBuffer&`.

Use `ExecuteQuery()` once and consume all result sets in order. For example,
a SQL Server procedure may emit rows before its status and output values.

```cpp
auto* call = db.PrepareCall("dbo.calculate");
call->SetParamInt("quantity", 4);
auto* rows = call->ExecuteQuery();
do
{
    while (rows->Next())
    {
        // Inspect rows->GetMetaData() for this set and use typed getters.
        // The final set has return_value followed by each OUTPUT column.
    }
} while (rows->NextResultSet());
call->CloseResultSet(rows);
const int status = call->GetReturnValueInt();
db.CloseStatement(call);
```

The getters become available after reading the output row. They remain valid
after closing the result and until the next execution. Closing the result
early can skip the output row. Cursors and table results require `ExecuteQuery()`.
Close the result before reusing the statement. Read metadata again for each
set. Use `ExecuteUpdate()` only when no returned data is needed. Its affected
row count is separate from the routine's return value.

| Driver | Result convention |
| --- | --- |
| PostgreSQL 11+ | Scalar or tabular function rows, or the output row of a procedure. A PostgreSQL refcursor is a cursor name to fetch in the same transaction. |
| MySQL / MariaDB | Procedure result sets followed by the native OUT/INOUT row when present. Requires a client supporting prepared CALL and multiple results. |
| SQL Server | Procedure row sets followed by a row containing the integer return status and OUTPUT columns. Supports scalar and table-valued functions. |
| Oracle 12c+ | Implicit results and output REF CURSORs followed by a row for scalar returns and outputs. Supports common scalar types and LOBs. PL/SQL records and collections are unsupported. |
| SQLite | Registered scalar functions with a single fixed arity. SQLite provides no argument names or declared types for these functions. |
| ODBC | Uses the SQL Server, PostgreSQL, MySQL/MariaDB or SQLite catalog identified by SQLGetInfo. Multiple results and output support depend on the ODBC driver. |

Variadic signatures, quoted identifiers and SQL Server table-valued
parameters are outside this API. Rebuild consumers against the updated
library because the public statement and result set classes changed.

## Prepared statement parameters

Use one style per call to `PrepareStatement(sql)`. Each `?` takes a separate
value in appearance order. Numbered parameters such as `?2, ?1, ?2` may be
reordered and repeated. Indices must be contiguous from 1. Named parameters
such as `:user_id` are case sensitive and use ASCII letters, digits and
underscores, starting with a letter or underscore.

```cpp
auto* stmt = db.PrepareStatement(
    "SELECT id FROM users WHERE first_name = :name OR last_name = :name");
stmt->SetParamString("name", "Michel");
auto* rows = stmt->ExecuteQuery();
while (rows->Next())
    wxPrintf("%d\n", rows->GetResultInt(1));
stmt->CloseResultSet(rows);
db.CloseStatement(stmt);
```

**Exact decimals.** Use `SetParamDecimal` and `GetResultDecimal` with
`bignum::decimal`. Construct values from decimal strings to avoid introducing
binary floating-point rounding. Both methods accept a name or a one-based index.

```cpp
auto* stmt = db.PrepareStatement("SELECT CAST(:amount AS DECIMAL(38,10)) AS amount");
stmt->SetParamDecimal("amount", bignum::decimal("-1234567890123456789012345678.1234567891"));
auto* rows = stmt->ExecuteQuery();
if (rows && rows->Next() && !rows->IsFieldNull(1))
{
    const auto amount = rows->GetResultDecimal("amount");
    wxPuts(wxString::FromUTF8(amount.to_string()));
}
stmt->CloseResultSet(rows);
db.CloseStatement(stmt);
```

For Oracle, append `FROM dual` to the query. For SQLite, use
`SELECT :amount AS amount` and store exact values in a `TEXT` column.
SQLite may convert a value in a `DECIMAL` or `NUMERIC` column to a binary
floating-point number before wxDatabase reads it.

The bundled library supports 38 significant digits by default. Invalid decimal
text, excess precision and values requiring implicit rounding raise
`wxDATABASE_INCOMPATIBLE_FIELD_TYPE`. The database may still round values to
the column's declared scale. The string constructor normalizes trailing zeros.
Use `value.set_user_scale(4)` to bind four fractional digits. A result's
`scale()` reflects the scale returned by the driver. SQL NULL reads as zero,
so check `IsFieldNull` when the distinction matters. Use `SetParamNull` to
write NULL. Decimal metadata uses `COLUMN_DECIMAL`.

Use `SetParamTime` and `GetResultTime` with a `wxTimeSpan` measured from
midnight. Valid times run from `00:00:00.000` through `23:59:59.999`.
Negative values and durations of 24 hours or more raise
`wxDATABASE_INCOMPATIBLE_FIELD_TYPE`. Bind NULL with `SetParamNull`.
A NULL time reads as zero, so check `IsFieldNull` to distinguish it from midnight.

```cpp
auto* stmt = db.PrepareStatement("SELECT :opening AS start_time"); // SQLite
stmt->SetParamTime("opening", wxTimeSpan(8, 30, 0, 125));
auto* rows = stmt->ExecuteQuery();
if (rows && rows->Next() && !rows->IsFieldNull("start_time"))
{
    const wxTimeSpan opening = rows->GetResultTime("start_time");
}
stmt->CloseResultSet(rows);
db.CloseStatement(stmt);
```

Use a `TIME(3)` column where supported. SQLite stores `HH:MM:SS.sss`.
Oracle uses `INTERVAL DAY TO SECOND` with zero days. ODBC time precision
depends on the driver's text conversion. The metadata type is `COLUMN_TIME`.

Use `SetParamLongLong` and `GetResultLongLong` for signed 64-bit integers.
Use `SetParamDateTime` and `GetResultDateTime` for timestamps with milliseconds.
For example, this SQLite query returns both bound values.

```cpp
auto* stmt = db.PrepareStatement("SELECT :id AS event_id, :time AS created_at");
stmt->SetParamLongLong("id", 9007199254740993LL);
stmt->SetParamDateTime("time", wxDateTime::UNow());
auto* rows = stmt->ExecuteQuery();
if (rows && rows->Next())
{
    const long long id = rows->GetResultLongLong("event_id");
    const wxDateTime created = rows->GetResultDateTime(2);
}
stmt->CloseResultSet(rows);
db.CloseStatement(stmt);
```

An invalid `wxDateTime` binds SQL NULL. A NULL timestamp reads back as
`wxInvalidDateTime`. Use `IsFieldNull` to distinguish a NULL integer from zero.
SQLite stores timestamps as `YYYY-MM-DD HH:MM:SS.sss`. Use a column with at
least three fractional digits on other databases, such as MySQL `DATETIME(3)`
or SQL Server `DATETIME2(3)`. The API preserves wall-clock fields without
an explicit time zone conversion. Finer fractions are truncated on read.

Metadata now distinguishes `COLUMN_LONG_LONG` and `COLUMN_DATETIME` where
the declared SQL type provides that information. Rebuild applications and
driver modules after updating the library because its virtual interfaces changed.

All `SetParam*` methods accept a name without the colon or a one-based index.
Named parameters receive indices in order of first appearance.
`GetParameterIndex(name)` returns zero for unknown names. In this example
`HasParameter("name")` is true, `GetParameterCount()` returns 1 and
`GetPlaceholderCount()` returns 2.

Bind every value before executing. Use `SetParamNull` for SQL NULL. The
library checks for missing bindings by default for named and numbered
parameters. Call `SetStrictBinding()` to enable this check for anonymous
markers. Close the result set before rebinding or executing again.

For PostgreSQL, write `??` for a literal JSON question-mark operator.
The operators `?|` and `?&` are preserved. For driver-specific syntax such
as sparse SQLite indices, `PrepareNativeStatement(sql)` skips portable
mapping and uses the driver's existing preparation logic.

Rebuild applications against this version. Custom drivers must override
`DoPrepareStatement`, `DoSetParam*`, `DoGetParameterCount`, `DoRunQuery`
and `DoRunQueryWithResults` to handle physical positions.

## Using Oracle Instant Client

Install Oracle Instant Client Basic for the architecture of your application.
The optional backend embeds Oracle ODPI-C 5.5.0 and loads the client at runtime.
CMake 3.14+ downloads the pinned ODPI-C sources from GitHub when enabled.
For an offline build, pass `-DODPIC_SOURCE_DIR=/path/to/odpi` pointing to
the source tree containing `embed/dpi.c` and `include/dpi.h`.

```sh
cmake -S . -B build-oracle -DENABLE_ORACLE=ON -DENABLE_ODBC=OFF
cmake --build build-oracle
```

Include `wx/database/oracle/oracle_database.h` and call
`wxOracleDatabase::Open(service, user, password, clientDirectory)`.
The optional last argument selects the Instant Client directory on first load.
The one-argument overload uses external authentication. For
`wxDatabase::GetDatabase`, use a local configuration group like this one.

```ini
[Oracle]
database=//localhost:1521/FREEPDB1
user=example
password=replace-locally
library_path=/absolute/path/to/instantclient
```

The database value can also be a TNS alias. Omit `library_path` when the
client is already discoverable. Keep credentials out of version control.

Oracle also accepts native positional placeholders such as `:1`. Close a result set before executing its statement again. Omit the
trailing semicolon for prepared SQL and SELECT queries. Pass PL/SQL blocks
with their final semicolon to `RunQuery(block, false)` to disable splitting.
Writes commit automatically outside `BeginTransaction()` through `Commit()`
or `RollBack()`. Oracle DDL can implicitly commit an open transaction.

## Building documentation

Run `cd docs && doxygen Doxyfile` from the repository root with
[Doxygen](https://www.doxygen.nl/) installed.

## The wxDatabase Team
wxDatabase is community driven and have a number of contributors. The following list includes only collaborators. Once we have a list of contributors, we will have special file for acknowledging them.
- Stefano Mtangoo (@mtangoo)
- Andrew (@manyleaves)
- Patrick Geltinger (@patlkli)
- Michel Mbem (@michelmbem)

## Third-party credits

**Bill Seymour** wrote [bignum](vendors/bignum/bignum.html), the library
behind wxDatabase's [decimal support](vendors/bignum/decimal.html).
It is distributed under the [Boost Software License 1.0](vendors/bignum/LICENSE_1_0.txt).
The wxDatabase CMake target links `wxdatabase_bignum` automatically. When
linking an installed build manually, link `wxdatabase_bignum` after `wxdatabase`.

## wxDatabase LICENCE
wxDatabase Library is released under wxWidgets License. If you are using native libraries be sure to check their respective licenses before using them. Please use issue tracker for bug report, or feature requests. Before you ask, please search the issues and the internet as someone might have asked.

### IMPORTANT NOTICE
Please use issue tracker for bugs and feature requests. Questions can be asked at the [forum](https://forums.wxwidgets.org/viewforum.php?f=34)

# Building on Windows

## Prerequisites

1. Install Visual Studio 2026 with the **Desktop development with C++** workload and a Windows SDK. Install CMake and Git, and make sure both are on `PATH`. Visual Studio Code can be used as an editor, but it does not replace the compiler toolchain.
2. Clone and bootstrap vcpkg:

   ```powershell
   git clone https://github.com/microsoft/vcpkg.git
   cd vcpkg
   .\bootstrap-vcpkg.bat
   ```

3. Set the `VCPKG_ROOT` user or system environment variable to the vcpkg directory, for example `C:\Users\my-name\source\repos\vcpkg`. Adding that directory to `PATH` is optional; it is only needed to invoke `vcpkg` without its full path.
4. Clone wxDatabase with `git clone https://github.com/michelmbem/wxDatabase.git`. If you plan to use the sample, copy `samples\wxDatabaseApp.conf.prototype` to `samples\wxDatabaseApp.conf` and edit the copy with your database connection settings.

## Configure and build

From the wxDatabase repository root, configure the ARM64 build:

```powershell
cmake -S . -B build-vcpkg-arm64 -G "Visual Studio 18 2026" -A ARM64 `
  -DWXDATABASE_USE_VCPKG=ON `
  -DVCPKG_MANIFEST_MODE=ON `
  -DVCPKG_TARGET_TRIPLET=arm64-windows `
  -DVCPKG_INSTALLED_DIR="C:\path\to\wxDatabase\_vcpkg_installed" `
  -DENABLE_SQLITE=ON `
  -DBUILD_SAMPLE=ON `
  -DWXDATABASE_BUILD_TESTS=ON
```

This enables the ODBC and SQLite backends, the sample, and the tests. ODBC is enabled by default; SQLite must be explicitly enabled. `VCPKG_INSTALLED_DIR` is the package installation root, not its `arm64-windows` subdirectory. The repository ignores `_vcpkg_installed/`.

If `VCPKG_ROOT` is not set, add `-DCMAKE_TOOLCHAIN_FILE="C:\path\to\vcpkg\scripts\buildsystems\vcpkg.cmake"` to the configure command.

Build and run the tests:

```powershell
cmake --build build-vcpkg-arm64 --config Release
ctest --test-dir build-vcpkg-arm64 -C Release --output-on-failure
```

Choose `Debug` instead of `Release` as needed. Visual Studio generators are multi-configuration, so specify `--config` to select the configuration.

To launch the sample:

```powershell
.\build-vcpkg-arm64\bin\Release\wxDatabaseApp.exe
```

SQLite can be tested locally. ODBC requires a running database, a matching ODBC driver, and a valid connection profile in the sample configuration.

## Additional backends

To enable the vcpkg-provided MySQL, PostgreSQL, and FreeTDS backends, configure with:

```powershell
cmake -S . -B build-vcpkg-arm64 -G "Visual Studio 18 2026" -A ARM64 `
  -DWXDATABASE_USE_VCPKG=ON `
  -DVCPKG_MANIFEST_MODE=ON `
  -DVCPKG_TARGET_TRIPLET=arm64-windows `
  -DVCPKG_INSTALLED_DIR="C:\path\to\wxDatabase\_vcpkg_installed" `
  -DENABLE_SQLITE=ON `
  -DENABLE_TDS=ON `
  -DENABLE_MYSQL=ON `
  -DENABLE_PGS=ON `
  -DBUILD_SAMPLE=ON `
  -DWXDATABASE_BUILD_TESTS=ON
```

The project supplies a FreeTDS overlay port with the internal headers required by its TDS backend. In vcpkg mode, vcpkg also installs FreeTDS's `gperf` host dependency; the vendored FreeTDS submodule is not needed. MySQL and PostgreSQL use the Windows triplet's client DLLs at runtime.

Use `-A x64` and `-DVCPKG_TARGET_TRIPLET=x64-windows` for x64 builds. Keep the generator architecture and vcpkg triplet aligned.

## Notes

- `WXDATABASE_USE_VCPKG=ON` requires manifest mode. The project stops configuration if `VCPKG_MANIFEST_MODE` is not enabled.
- Set `VCPKG_MANIFEST_INSTALL=OFF` only when the selected triplet already contains every package required by the enabled features. Missing packages then cause configuration to fail instead of being installed.
- Keeping `VCPKG_INSTALLED_DIR` outside the build directory lets separate build directories reuse installed packages. vcpkg may still rebuild packages if their manifest, triplet, features, or ABI changes.
- Oracle Instant Client was unavailable for Windows ARM64 in the author's test environment, so that backend was not verified there.
- CMake also supports Ninja. Run it from a Visual Studio developer environment so the compiler and Windows SDK are available. With a Visual Studio generator, you can alternatively open the generated solution in Visual Studio.

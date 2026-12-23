:: Build and run the plugin unit tests (gtest) on Windows/MSVC in a separate
:: build directory, so the packaging build is left untouched.
::
:: Expects the MSVC environment and wxWidgets_LIB_DIR / wxWidgets_ROOT_DIR
:: to be set up already (see ci\circleci-build-msvc.bat).

@echo off
setlocal enabledelayedexpansion

set "SCRIPTDIR=%~dp0"
set "SRCDIR=%SCRIPTDIR%.."
if "%BUILD_TEST_DIR%" == "" set "BUILD_TEST_DIR=%SRCDIR%\build-test"
:: Only the release wxWidgets DLLs are installed by win_deps.bat, so build
:: the tests in the same configuration as the package.
if "%TEST_CONFIG%" == "" set "TEST_CONFIG=RelWithDebInfo"
:: The test executable needs the wxWidgets and zlib DLLs at runtime.
set "PATH=!wxWidgets_LIB_DIR!;%SRCDIR%\opencpn-libs\zlib\win;%PATH%"

echo Running unit tests: source=%SRCDIR% build=%BUILD_TEST_DIR%

if exist "%BUILD_TEST_DIR%" rmdir /s /q "%BUILD_TEST_DIR%"

cmake -S "%SRCDIR%" -B "%BUILD_TEST_DIR%" ^
    -A Win32 -G "Visual Studio 17 2022" ^
    -DOCPN_BUILD_TEST=ON ^
    -DCMAKE_BUILD_TYPE=%TEST_CONFIG% ^
    -DwxWidgets_LIB_DIR=!wxWidgets_LIB_DIR! ^
    -DwxWidgets_ROOT_DIR=!wxWidgets_ROOT_DIR!
if errorlevel 1 exit /b 1

cmake --build "%BUILD_TEST_DIR%" --target weather_routing_pi_tests weather_routing_e2e --config %TEST_CONFIG%
if errorlevel 1 exit /b 1

:: Show the DLLs the executable depends on, to diagnose load failures.
dumpbin /dependents "%BUILD_TEST_DIR%\test\%TEST_CONFIG%\weather_routing_pi_tests.exe"
:: Anything imported from opencpn.exe is an API function the mocks lack.
dumpbin /imports:opencpn.exe "%BUILD_TEST_DIR%\test\%TEST_CONFIG%\weather_routing_pi_tests.exe"

ctest --test-dir "%BUILD_TEST_DIR%" -C %TEST_CONFIG% --output-on-failure --timeout 300 ^
    --output-junit "%BUILD_TEST_DIR%\ctest-results.xml"
if errorlevel 1 exit /b 1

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

echo Running unit tests: source=%SRCDIR% build=%BUILD_TEST_DIR%

if exist "%BUILD_TEST_DIR%" rmdir /s /q "%BUILD_TEST_DIR%"

cmake -S "%SRCDIR%" -B "%BUILD_TEST_DIR%" ^
    -A Win32 -G "Visual Studio 17 2022" ^
    -DOCPN_BUILD_TEST=ON ^
    -DCMAKE_BUILD_TYPE=Debug ^
    -DwxWidgets_LIB_DIR=!wxWidgets_LIB_DIR! ^
    -DwxWidgets_ROOT_DIR=!wxWidgets_ROOT_DIR!
if errorlevel 1 exit /b 1

cmake --build "%BUILD_TEST_DIR%" --target weather_routing_pi_tests --config Debug
if errorlevel 1 exit /b 1

ctest --test-dir "%BUILD_TEST_DIR%" -C Debug --output-on-failure ^
    --output-junit "%BUILD_TEST_DIR%\ctest-results.xml"
if errorlevel 1 exit /b 1

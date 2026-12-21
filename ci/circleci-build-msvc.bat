:: Build script for CircleCI Windows (MSVC 2022, wxWidgets 3.2, Win32).
:: Based on ci\appveyor.bat: builds the tarball, runs the unit tests, then
:: uploads and pushes metadata (both skip cleanly without secrets).

@echo off
setlocal enabledelayedexpansion

set "SCRIPTDIR=%~dp0"
set "GIT_HOME=C:\Program Files\Git"
if "%CONFIGURATION%" == "" set "CONFIGURATION=RelWithDebInfo"

git submodule update --init opencpn-libs
if errorlevel 1 exit /b 1

call %SCRIPTDIR%..\buildwin\win_deps.bat
echo USING wxWidgets_LIB_DIR: !wxWidgets_LIB_DIR!
echo USING wxWidgets_ROOT_DIR: !wxWidgets_ROOT_DIR!

if not defined VCINSTALLDIR (
  for /f "tokens=* USEBACKQ" %%p in (
    `"%programfiles(x86)%\Microsoft Visual Studio\Installer\vswhere" ^
    -latest -property installationPath`
  ) do call "%%p\Common7\Tools\vsDevCmd.bat"
)

if exist build (rmdir /s /q build)
mkdir build && cd build

cmake -A Win32 -G "Visual Studio 17 2022" ^
    -DCMAKE_GENERATOR_PLATFORM=Win32 ^
    -DCMAKE_BUILD_TYPE=%CONFIGURATION% ^
    -DwxWidgets_LIB_DIR=!wxWidgets_LIB_DIR! ^
    -DwxWidgets_ROOT_DIR=!wxWidgets_ROOT_DIR! ^
    -DOCPN_TARGET_TUPLE=msvc-wx32;10;x86_64 ^
    ..
if errorlevel 1 exit /b 1
cmake --build . --target tarball --config %CONFIGURATION%
if errorlevel 1 exit /b 1
cd ..

:: Build and run the unit tests in a separate build directory.
call %SCRIPTDIR%run-unit-tests.bat
if errorlevel 1 exit /b 1

cd build
echo Uploading artifact
call upload.bat

echo Pushing updates to catalog
python %SCRIPTDIR%..\ci\git-push
cd ..

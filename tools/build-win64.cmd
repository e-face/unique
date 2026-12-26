@echo off
rem Builds the 64-bit release and the x64 MSI.
rem Needs Visual Studio 2017/2019/2022 with the C++ toolset and Qt 5.9.9 msvc2017_64.
rem Usage: tools\build-win64.cmd [--rebuild]
rem Incremental nmake release by default; --rebuild adds /A for a full rebuild.
rem The 64-bit runtime goes to bin64\: bin\ belongs to the 32-bit build.
setlocal
set REBUILD=0
set NMAKE_A=
if /i "%~1"=="--rebuild" set REBUILD=1
if /i "%~1"=="rebuild" set REBUILD=1
if "%REBUILD%"=="1" set NMAKE_A=/A
set QT64=C:\Qt\Qt5.9.9\5.9.9\msvc2017_64
set OUT64=%~dp0..\bin64

set VCVARS=%ProgramW6432%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat
if not exist "%VCVARS%" set VCVARS=%ProgramW6432%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat
if not exist "%VCVARS%" set VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2017\Community\VC\Auxiliary\Build\vcvars64.bat
if not exist "%VCVARS%" set VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2017\Professional\VC\Auxiliary\Build\vcvars64.bat
if not exist "%VCVARS%" (
    echo Visual Studio with the C++ toolset was not found.
    echo Set VCVARS to your vcvars64.bat and run this script again.
    exit /b 1
)
if not exist "%QT64%\bin\qmake.exe" (
    echo Qt 64-bit was not found: %QT64%
    exit /b 1
)

call "%VCVARS%" >nul
if errorlevel 1 exit /b 1

pushd "%~dp0.."
if not exist build64 mkdir build64
if not exist "%OUT64%" mkdir "%OUT64%"
pushd build64
rem DESTDIR after the .pro file: unique.pro sets DESTDIR = $$PWD/bin and
rem QMAKE_POST_LINK deploys Qt into $(DESTDIR), so without -after the 64-bit
rem runtime would land in the 32-bit bin\.
"%QT64%\bin\qmake.exe" ..\unique.pro -spec win32-msvc "CONFIG+=release" "QMAKE_MSC_VER=1916" -after "DESTDIR=%OUT64%"
if errorlevel 1 goto :fail
nmake /nologo %NMAKE_A% release
if errorlevel 1 goto :fail
popd

if not exist dist\stage-win64 mkdir dist\stage-win64
copy /y "%OUT64%\Unique.exe" dist\stage-win64\Unique.exe >nul
if errorlevel 1 goto :fail

rem The MSI script also refreshes config from assets/defaults and the update channel.
powershell -NoProfile -ExecutionPolicy Bypass -File installer\build-msi.ps1 -Only x64
if errorlevel 1 goto :fail

popd
echo Done: the x64 MSI is in dist\, the 64-bit runtime is in bin64\.
exit /b 0

:fail
popd
echo Build failed.
exit /b 1

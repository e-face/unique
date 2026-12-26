@echo off
rem Builds the CAD plugin into bin\plugins\cad.dll and copies its translations
rem into bin\plugins\strings\<lang>\cad.txt (plain UTF-8 text).
rem Usage: tools\build-cad-plugin.cmd [--rebuild]
rem Incremental mingw32-make by default; --rebuild passes -B.
rem Toolchain: MinGW 5.3 and qmake from Qt 5.9.9 (the same as build-win32).
setlocal
set REBUILD=0
set MAKE_FLAGS=-j4
if /i "%~1"=="--rebuild" set REBUILD=1
if /i "%~1"=="rebuild" set REBUILD=1
if "%REBUILD%"=="1" set MAKE_FLAGS=-B -j4
set ROOT=%~dp0..
set PATH=C:\Qt\Qt5.9.9\Tools\mingw530_32\bin;C:\Qt\Qt5.9.9\5.9.9\mingw53_32\bin;%PATH%
if not exist "%ROOT%\build\cad" mkdir "%ROOT%\build\cad"
if not exist "%ROOT%\bin\plugins" mkdir "%ROOT%\bin\plugins"
cd /d "%ROOT%\build\cad"
qmake "%ROOT%\plugins\cad\cad.pro" -o Makefile > qmake.log 2>&1
if errorlevel 1 (type qmake.log & exit /b 1)
mingw32-make.exe %MAKE_FLAGS% > build.log 2>&1
if errorlevel 1 (echo BUILD FAILED & type build.log & exit /b 1)
if exist "%ROOT%\bin\plugins\libcad.dll" move /y "%ROOT%\bin\plugins\libcad.dll" "%ROOT%\bin\plugins\cad.dll" > nul
rem The import library MinGW writes next to the DLL is not part of the shipment.
if exist "%ROOT%\bin\plugins\libcad.a" del "%ROOT%\bin\plugins\libcad.a" > nul
rem Translations: plain UTF-8 text, the plugin loads it itself
rem (plugins/common/plugintranslate.h). No lrelease, no .qm.
for %%L in (ru zh) do (
  if not exist "%ROOT%\bin\plugins\strings\%%L" mkdir "%ROOT%\bin\plugins\strings\%%L"
  copy /y "%ROOT%\plugins\strings\%%L\cad.txt" "%ROOT%\bin\plugins\strings\%%L\cad.txt" > nul
)
echo BUILD OK
dir /b "%ROOT%\bin\plugins"
exit /b 0

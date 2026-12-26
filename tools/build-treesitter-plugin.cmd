@echo off
rem Builds the file_schema plugin (tree-sitter) into bin\plugins\treesitter.dll.
rem Usage: tools\build-treesitter-plugin.cmd [--rebuild]
rem Incremental mingw32-make by default; --rebuild passes -B.
rem Toolchain: MinGW 5.3 and qmake from Qt 5.9.9 (the same as build-win32).
rem The tree-sitter runtime and the grammars are not tracked by git:
rem 3rdparty\tree-sitter must be filled as written in plugins\treesitter\README.md.
setlocal
set REBUILD=0
set MAKE_FLAGS=-j4
if /i "%~1"=="--rebuild" set REBUILD=1
if /i "%~1"=="rebuild" set REBUILD=1
if "%REBUILD%"=="1" set MAKE_FLAGS=-B -j4
set ROOT=%~dp0..
set PATH=C:\Qt\Qt5.9.9\Tools\mingw530_32\bin;C:\Qt\Qt5.9.9\5.9.9\mingw53_32\bin;%PATH%
if not exist "%ROOT%\3rdparty\tree-sitter\runtime\lib\src\parser.c" (
  echo tree-sitter runtime is missing: see plugins\treesitter\README.md
  exit /b 1
)
if not exist "%ROOT%\3rdparty\tree-sitter\grammars\cpp\src\parser.c" (
  echo tree-sitter grammars are missing: see plugins\treesitter\README.md
  exit /b 1
)
if not exist "%ROOT%\build\plugins-treesitter" mkdir "%ROOT%\build\plugins-treesitter"
if not exist "%ROOT%\bin\plugins" mkdir "%ROOT%\bin\plugins"
cd /d "%ROOT%\build\plugins-treesitter"
qmake "%ROOT%\plugins\treesitter\treesitter.pro" -o Makefile > qmake.log 2>&1
if errorlevel 1 (type qmake.log & exit /b 1)
mingw32-make.exe %MAKE_FLAGS% > build.log 2>&1
if errorlevel 1 (echo BUILD FAILED & type build.log & exit /b 1)
if exist "%ROOT%\bin\plugins\libtreesitter.dll" move /y "%ROOT%\bin\plugins\libtreesitter.dll" "%ROOT%\bin\plugins\treesitter.dll" > nul
rem The import library MinGW writes next to the DLL is not part of the shipment.
if exist "%ROOT%\bin\plugins\libtreesitter.a" del "%ROOT%\bin\plugins\libtreesitter.a" > nul
rem Translations: plain UTF-8 text, the plugin loads it itself
rem (plugins/common/plugintranslate.h). No lrelease, no .qm.
for %%L in (ru zh) do (
  if not exist "%ROOT%\bin\plugins\strings\%%L" mkdir "%ROOT%\bin\plugins\strings\%%L"
  copy /y "%ROOT%\plugins\strings\%%L\treesitter.txt" "%ROOT%\bin\plugins\strings\%%L\treesitter.txt" > nul
)
echo BUILD OK
dir /b "%ROOT%\bin\plugins"
exit /b 0

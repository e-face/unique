@echo off
rem Builds the manifold CAD plugin into bin\plugins\manifold.dll and copies its
rem text catalogues into bin\plugins\strings\<lang>\manifold.txt.
rem Usage: tools\build-manifold-plugin.cmd [--rebuild]
rem The direct g++ compile is skipped when manifold.dll is newer than its
rem sources/headers; --rebuild forces the compile.
rem Toolchain: GCC 13 (ignore\mingw32) and the prebuilt Manifold in
rem ignore\manifold-install. This DLL must not use Qt, so its catalogue is the
rem same plain UTF-8 text file as the other plugins (plugins/common/plugintranslate.h).
setlocal
set REBUILD=0
if /i "%~1"=="--rebuild" set REBUILD=1
if /i "%~1"=="rebuild" set REBUILD=1
set ROOT=%~dp0..
set GCC=%ROOT%\ignore\mingw32\mingw32\bin\g++.exe
if not exist "%GCC%" (
  echo GCC 13 is missing: %GCC%
  exit /b 1
)
if not exist "%ROOT%\ignore\manifold-install\lib\libmanifold.a" (
  echo the prebuilt Manifold library is missing: ignore\manifold-install\lib
  exit /b 1
)
if not exist "%ROOT%\build\manifold" mkdir "%ROOT%\build\manifold"
if not exist "%ROOT%\bin\plugins" mkdir "%ROOT%\bin\plugins"
set PATH=%ROOT%\ignore\mingw32\mingw32\bin;%PATH%
cd /d "%ROOT%\build\manifold"
if "%REBUILD%"=="1" goto :do_compile
if not exist "%ROOT%\build\manifold\manifold.dll" goto :do_compile
if not exist "%ROOT%\bin\plugins\manifold.dll" goto :do_compile
powershell -NoProfile -Command "$out = Get-Item -LiteralPath '%ROOT%\build\manifold\manifold.dll'; $src = Get-ChildItem -LiteralPath '%ROOT%\plugins\manifold','%ROOT%\plugins\common' -Recurse -File -Include *.cpp,*.h | Sort-Object LastWriteTime -Descending | Select-Object -First 1; if ($src -and $src.LastWriteTime -gt $out.LastWriteTime) { exit 0 } else { exit 1 }"
if not errorlevel 1 goto :do_compile
echo manifold plugin is up to date
goto :copies

:do_compile
"%GCC%" -O2 -std=c++17 -shared -static-libstdc++ -static-libgcc -o manifold.dll "%ROOT%\plugins\manifold\manifoldplugin.cpp" -I"%ROOT%\plugins\manifold" -I"%ROOT%\plugins\common" -I"%ROOT%\src" -I"%ROOT%\ignore\manifold-install\include" -I"%ROOT%\ignore\manifold-install\include\manifold" -L"%ROOT%\ignore\manifold-install\lib" -lmanifold -lpolygon -lClipper2 -lglm > build.log 2>&1
if errorlevel 1 (echo BUILD FAILED & type build.log & exit /b 1)
if exist "%ROOT%\bin\plugins\manifold.dll" copy /y "%ROOT%\bin\plugins\manifold.dll" "%ROOT%\bin\plugins\manifold.dll.prev" > nul
copy /y "%ROOT%\build\manifold\manifold.dll" "%ROOT%\bin\plugins\manifold.dll" > nul
:copies
rem Catalogues: the plugin loads them itself from plugins\strings\<lang>.
for %%L in (ru zh) do (
  if not exist "%ROOT%\bin\plugins\strings\%%L" mkdir "%ROOT%\bin\plugins\strings\%%L"
  copy /y "%ROOT%\plugins\strings\%%L\manifold.txt" "%ROOT%\bin\plugins\strings\%%L\manifold.txt" > nul
)
echo BUILD OK
dir /b "%ROOT%\bin\plugins"
exit /b 0

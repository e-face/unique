@echo off
rem Downloads the agent-desktop MCP server pinned by tag and sha256 (Windows x64):
rem   3rdparty/agent-desktop/win-x64 - agent-desktop.exe + LICENSE
rem and copies it next to the program:
rem   bin/agent-desktop              - agent-desktop.exe + LICENSE
rem Unique adds the MCP server agent-desktop (command: <dir>\agent-desktop\agent-desktop.exe,
rem arguments: mcp) to mcp.ini by itself when the file lies next to Unique.exe; the model
rem opens the server with the mcp_control tool.
rem The binaries are not kept in git: run this script before packaging.
setlocal enabledelayedexpansion
set ROOT=%~dp0..
set TAG=v1.4.1
set NAME=agent-desktop-%TAG%-x86_64-pc-windows-msvc.tar.gz
set SHA=6eedf935ad62b73bd8fe2ce029d870694455f9a0b26bc5a548d4e0eebf8a0f7d
set LICENSE_SHA=cfc7749b96f63bd31c3c42b5c471bf756814053e847c10f3eb003417bc523d30
set URLBASE=https://github.com/vercel-labs/agent-desktop/releases/download/%TAG%
set LICENSE_URL=https://raw.githubusercontent.com/vercel-labs/agent-desktop/%TAG%/LICENSE
set CACHE=%ROOT%\___project___\tmp\agent-desktop
set UNPACK=%CACHE%\unpack-win-x64
set DEST=%ROOT%\3rdparty\agent-desktop\win-x64
set RUN=%ROOT%\bin\agent-desktop

if not exist "%CACHE%" mkdir "%CACHE%"
if not exist "%DEST%" mkdir "%DEST%"
if not exist "%RUN%" mkdir "%RUN%"

set ZIP=%CACHE%\%NAME%
if not exist "%ZIP%" (
  echo Downloading %URLBASE%/%NAME%
  curl.exe -fL --retry 3 -o "%ZIP%" "%URLBASE%/%NAME%" || goto :fail
)
call :hash "%ZIP%" "%SHA%" || goto :fail

if exist "%UNPACK%" rmdir /s /q "%UNPACK%"
mkdir "%UNPACK%"
tar.exe -xzf "%ZIP%" -C "%UNPACK%" || goto :fail
if not exist "%UNPACK%\agent-desktop.exe" (
  echo agent-desktop.exe is missing after unpacking %ZIP%
  goto :fail
)
copy /y "%UNPACK%\agent-desktop.exe" "%DEST%\agent-desktop.exe"

rem The Apache-2.0 license travels with the binary in every distribution.
set LIC=%CACHE%\LICENSE-%TAG%
if not exist "%LIC%" (
  echo Downloading %LICENSE_URL%
  curl.exe -fL --retry 3 -o "%LIC%" "%LICENSE_URL%" || goto :fail
)
call :hash "%LIC%" "%LICENSE_SHA%" || goto :fail
copy /y "%LIC%" "%DEST%\LICENSE"

rem Next to the program.
xcopy /e /i /y /q "%DEST%\*" "%RUN%\" >nul

if not exist "%RUN%\agent-desktop.exe" (
  echo agent-desktop.exe is missing in bin\agent-desktop
  goto :fail
)
if not exist "%RUN%\LICENSE" (
  echo LICENSE is missing in bin\agent-desktop
  goto :fail
)
echo agent-desktop %TAG% (Windows x64) is ready: %DEST% and %RUN%
exit /b 0

rem :hash <file> <expected sha256>
:hash
powershell -NoProfile -Command "$h = (Get-FileHash -LiteralPath '%~1' -Algorithm SHA256).Hash.ToLower(); if ($h -ne '%~2') { Write-Output ('sha256 mismatch: ' + $h); exit 1 } else { Write-Output ('sha256 ok: ' + $h) }" || exit /b 1
exit /b 0

:fail
echo fetch-agent-desktop failed: the agent-desktop server was not prepared.
exit /b 1

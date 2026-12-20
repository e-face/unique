@echo off
rem One click: sync the Unique release to the production site over FTP.
rem Arguments are passed through to tools\sync-site.ps1.
rem
rem   tools\sync-site.cmd            check the server first (compact report), show the plan,
rem                                  ask "Apply? [y/N]", change only on y / yes / d / da
rem   tools\sync-site.cmd -DryRun    check the server, show the plan, no question, nothing changed
rem   tools\sync-site.cmd -Yes       check the server, show the plan and apply without asking
rem   tools\sync-site.cmd -NoProbe   skip the server check stage, print the plan right away
rem   tools\sync-site.cmd -Probe     detailed diagnosis: base path, PWD/CWD, raw listings, ftp codes
rem   tools\sync-site.cmd -Ftps      explicit TLS instead of plain FTP
rem   tools\sync-site.cmd -SelfTest -SelfTestLocal <a> -SelfTestRemote <b>
rem                                  same plan/confirm path on two local folders, no network
rem
rem Exit codes: 0 done, 1 server check failed, 2 no password entered, 5 unexpected error.
rem The window is kept open on a non-zero exit so the message can be read.
rem This file must stay without a BOM: cmd.exe chokes on one.
setlocal
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0sync-site.ps1" %*
set RESULT=%ERRORLEVEL%
if not "%RESULT%"=="0" pause
endlocal & exit /b %RESULT%

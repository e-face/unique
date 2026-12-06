@echo off
rem Copies the tracked default configuration (assets\defaults) into bin\config,
rem which is what the program reads at run time. The copy is additive: files the
rem program creates there (settings.ini, config\ai, config\themes) are kept.
setlocal
set ROOT=%~dp0..
xcopy /e /i /y "%ROOT%\assets\defaults" "%ROOT%\bin\config" >nul
if errorlevel 1 exit /b 1
exit /b 0

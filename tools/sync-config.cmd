@echo off
rem Copies the tracked default configuration (assets\defaults) into bin\config,
rem which is what the program reads at run time. The copy is additive: files the
rem program creates there (settings.ini, config\ai, config\themes) are kept.
rem The .ts sources are compiled first, so assets\defaults\strings\<lang>\unique.qm
rem is never older than the text it comes from.
setlocal
set ROOT=%~dp0..
set LRELEASE=C:\Qt\Qt5.9.9\5.9.9\mingw53_32\bin\lrelease.exe
if exist "%LRELEASE%" (
    for %%F in ("%ROOT%\translations\*.ts") do (
        rem unique_ru.ts -> strings\ru\unique.qm
        for %%L in ("%%~nF") do set LANGCODE=%%~L
        setlocal enabledelayedexpansion
        set "NAME=!LANGCODE:unique_=!"
        if exist "%ROOT%\assets\defaults\strings\!NAME!" (
            "%LRELEASE%" "%%~fF" -qm "%ROOT%\assets\defaults\strings\!NAME!\unique.qm" >nul
        )
        endlocal
    )
)
xcopy /e /i /y "%ROOT%\assets\defaults" "%ROOT%\bin\config" >nul
if errorlevel 1 exit /b 1
exit /b 0

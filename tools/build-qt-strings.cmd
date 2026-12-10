@echo off
rem Regenerates assets/defaults/strings/<lang>/qt.qm - the strings of Qt itself
rem (file dialogs, standard buttons). Run after changing translations/qt-platform-*.ts
rem or after switching the Qt version.
setlocal
set QTROOT=C:\Qt\Qt5.9.9\5.9.9\mingw53_32
set REPO=%~dp0..
set WORK=%TEMP%\unique-qt-strings

if not exist "%WORK%" mkdir "%WORK%"

rem Russian: qtbase_ru.qm already carries the QPlatformTheme context.
"%QTROOT%\bin\lconvert.exe" "%QTROOT%\translations\qtbase_ru.qm" -o "%WORK%\ru.ts"
if errorlevel 1 exit /b 1
"%QTROOT%\bin\lrelease.exe" "%WORK%\ru.ts" -qm "%REPO%\assets\defaults\strings\ru\qt.qm"
if errorlevel 1 exit /b 1

rem Chinese: the Qt 5.9.9 aggregate has no QPlatformTheme, so our own entries are merged in.
"%QTROOT%\bin\lconvert.exe" "%QTROOT%\translations\qt_zh_CN.qm" -o "%WORK%\zh.ts"
if errorlevel 1 exit /b 1
"%QTROOT%\bin\lconvert.exe" -i "%WORK%\zh.ts" "%REPO%\translations\qt-platform-zh.ts" -o "%WORK%\zh-merged.ts"
if errorlevel 1 exit /b 1
"%QTROOT%\bin\lrelease.exe" "%WORK%\zh-merged.ts" -qm "%REPO%\assets\defaults\strings\zh\qt.qm"
if errorlevel 1 exit /b 1

echo qt.qm updated in assets\defaults\strings\{ru,zh}

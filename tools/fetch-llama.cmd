@echo off
rem Downloads the llama.cpp server builds pinned by tag and sha256:
rem   3rdparty/llama/win-x64/cpu    - processor build (llama-server.exe)
rem   3rdparty/llama/win-x64/vulkan - GPU build (llama-server.exe + ggml-vulkan.dll)
rem and copies them next to the program:
rem   bin/llm        - processor build, used when the GPU cannot be used
rem   bin/llm/vulkan - GPU build, the two builds never share one folder because
rem                    their DLL names are the same
rem The binaries are not kept in git: run this script before packaging.
setlocal enabledelayedexpansion
set ROOT=%~dp0..
set TAG=b13418
set CPU_NAME=llama-%TAG%-bin-win-cpu-x64.zip
set CPU_SHA=04e64b1c07fb7ef70a332fcb6ed44accbc444ef56600b3b4046cfdbf870d36b9
set GPU_NAME=llama-%TAG%-bin-win-vulkan-x64.zip
set GPU_SHA=a11727d76da7202156f9f06b46a06b043d09c6071465c590301c45f25cb8ea0a
set URLBASE=https://github.com/ggml-org/llama.cpp/releases/download/%TAG%
set CACHE=%ROOT%\___project___\tmp\llama
set BASE=%ROOT%\3rdparty\llama\win-x64
set DESTCPU=%BASE%\cpu
set DESTGPU=%BASE%\vulkan

if not exist "%CACHE%" mkdir "%CACHE%"
if not exist "%DESTCPU%" mkdir "%DESTCPU%"
if not exist "%DESTGPU%" mkdir "%DESTGPU%"

set FAILED=0
call :fetch "%CPU_NAME%" "%CPU_SHA%" "%DESTCPU%"
if errorlevel 1 set FAILED=1
call :fetch "%GPU_NAME%" "%GPU_SHA%" "%DESTGPU%"
if errorlevel 1 set FAILED=1
if "%FAILED%"=="1" goto :fail

rem Next to the program. The processor build is the fallback and stays in bin\llm;
rem the GPU build goes into bin\llm\vulkan with its ggml-vulkan.dll.
if not exist "%ROOT%\bin\llm" mkdir "%ROOT%\bin\llm"
xcopy /e /i /y /q "%DESTCPU%\*" "%ROOT%\bin\llm\" >nul || goto :fail
xcopy /e /i /y /q "%DESTGPU%\*" "%ROOT%\bin\llm\vulkan\" >nul || goto :fail

rem installer\build-msi.ps1 copies 3rdparty\llama\win-x64 as a whole into the
rem package and looks for llama-server.exe right there: keep the processor build
rem in that folder too, next to cpu\ and vulkan\.
xcopy /e /i /y /q "%DESTCPU%\*" "%BASE%\" >nul || goto :fail

if not exist "%ROOT%\bin\llm\llama-server.exe" (
  echo llama-server.exe of the processor build is missing in bin\llm
  goto :fail
)
if not exist "%ROOT%\bin\llm\vulkan\llama-server.exe" (
  echo llama-server.exe of the GPU build is missing in bin\llm\vulkan
  goto :fail
)
if not exist "%ROOT%\bin\llm\vulkan\ggml-vulkan.dll" (
  echo ggml-vulkan.dll is missing in bin\llm\vulkan
  goto :fail
)
echo llama.cpp %TAG% is ready: CPU in %DESTCPU%, GPU (Vulkan) in %DESTGPU%
echo Runtime folders: bin\llm (CPU) and bin\llm\vulkan (GPU)
exit /b 0

rem :fetch <zip name> <sha256> <destination folder>
:fetch
set FNAME=%~1
set FSHA=%~2
set FDEST=%~3
set FZIP=%CACHE%\%FNAME%
if not exist "%FZIP%" (
  echo Downloading %URLBASE%/%FNAME%
  curl.exe -L --retry 3 -o "%FZIP%" "%URLBASE%/%FNAME%" || exit /b 1
)
powershell -NoProfile -Command "$h = (Get-FileHash -LiteralPath '%FZIP%' -Algorithm SHA256).Hash.ToLower(); if ($h -ne '%FSHA%') { Write-Output ('sha256 mismatch: ' + $h); exit 1 } else { Write-Output ('sha256 ok: ' + $h) }" || exit /b 1
powershell -NoProfile -Command "Expand-Archive -LiteralPath '%FZIP%' -DestinationPath '%FDEST%' -Force" || exit /b 1
if not exist "%FDEST%\llama-server.exe" (
  echo llama-server.exe is missing after unpacking %FZIP%
  exit /b 1
)
exit /b 0

:fail
echo fetch-llama failed: the llama.cpp server was not prepared.
exit /b 1

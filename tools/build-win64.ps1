$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$qt64 = 'C:\Qt\Qt5.9.9\5.9.9\msvc2017_64'
$candidates = @(
    'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat',
    'C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat',
    'C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat',
    'C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat'
)
$vcvars = $null
foreach ($candidate in $candidates)
{
    if (Test-Path -LiteralPath $candidate) { $vcvars = $candidate; break }
}
if (-not $vcvars) { throw 'vcvars64.bat not found: install Visual Studio with the C++ toolset' }
if (-not (Test-Path -LiteralPath (Join-Path $qt64 'bin\qmake.exe')))
{
    throw "Qt 64-bit not found: $qt64"
}
Write-Output ("vcvars: " + $vcvars)

# The MSVC environment must reach qmake and nmake: import what vcvars prints.
$envDump = & cmd.exe /c ('"' + $vcvars + '" >nul && set')
foreach ($line in $envDump)
{
    if ($line -match '^([^=]+)=(.*)$')
    {
        [System.Environment]::SetEnvironmentVariable($matches[1], $matches[2])
    }
}
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue))
{
    throw 'cl.exe is not on PATH after vcvars64.bat'
}

$build = Join-Path $repo 'build64'
if (-not (Test-Path -LiteralPath $build)) { New-Item -ItemType Directory -Path $build | Out-Null }
$env:QMAKE_MSC_VER = '1916'
$env:QMAKE_MSC_FULL_VER = '191627045'
$start = Get-Date
Push-Location $build
try
{
    & (Join-Path $qt64 'bin\qmake.exe') '..\unique.pro' '-spec' (Join-Path $repo 'tools\mkspec-win64') 'CONFIG+=release' '-after' ('DESTDIR=' + (Join-Path $build 'bin')) 'QMAKE_MSC_VER=1916'
    if ($LASTEXITCODE -ne 0) { throw 'qmake failed' }
    & nmake.exe /nologo release
    if ($LASTEXITCODE -ne 0) { throw 'nmake failed' }
}
finally
{
    Pop-Location
}

$exe = Join-Path $build 'bin\Unique.exe'
if (-not (Test-Path -LiteralPath $exe)) { throw "No 64-bit binary: $exe" }
if ((Get-Item -LiteralPath $exe).LastWriteTime -lt $start)
{
    throw "The 64-bit binary was not refreshed: $exe (check the DESTDIR override in unique.pro)"
}
Write-Output ("binary: " + (Get-Item -LiteralPath $exe).LastWriteTime + " " + (Get-Item -LiteralPath $exe).Length)

$stage = Join-Path $repo 'dist\stage-win64'
if (-not (Test-Path -LiteralPath $stage)) { New-Item -ItemType Directory -Path $stage | Out-Null }
Copy-Item -LiteralPath $exe -Destination (Join-Path $stage 'Unique.exe') -Force

& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $repo 'installer\build-msi.ps1') -Only x64
if ($LASTEXITCODE -ne 0) { throw 'MSI build failed' }

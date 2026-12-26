# Builds the Windows 32-bit binary of Unique.
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File tools\build-win32.ps1
#        powershell -NoProfile -ExecutionPolicy Bypass -File tools\build-win32.ps1 -Rebuild
# Steps:
#   qmake -o Makefile unique.pro                 (Qt 5.9.9 mingw53_32)
#   mingw32-make -f Makefile.Release -j4         (incremental: only changed
#                                                 files; -B only with -Rebuild;
#                                                 windeployqt and
#                                                 tools\sync-config.cmd run
#                                                 from QMAKE_POST_LINK)
# Result: bin\Unique.exe and the 32-bit runtime next to it. No packaging.
# The version comes from src\appversion.h; the script asks for no input and
# exits with a non-zero code when any step fails.
# Log: ___project___\tmp\build-win32.log
param([switch]$Rebuild)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $repo
$script:logFile = $null

function Write-Log([string] $line)
{
    [Console]::Out.WriteLine($line)
    if ($script:logFile)
    {
        [System.IO.File]::AppendAllText($script:logFile, $line + "`r`n", (New-Object System.Text.UTF8Encoding($false)))
    }
}

function Get-AppVersion
{
    $header = Join-Path $repo 'src\appversion.h'
    if (-not (Test-Path -LiteralPath $header)) { throw "Version header not found: $header" }
    $text = [System.IO.File]::ReadAllText($header)
    $m = [System.Text.RegularExpressions.Regex]::Match($text, 'UNIQUE_APP_VERSION\s+"([^"]+)"')
    if (-not $m.Success) { throw "Cannot read UNIQUE_APP_VERSION from $header" }
    return $m.Groups[1].Value
}

function Invoke-Step([string] $label, [string] $prog, [string[]] $params)
{
    Write-Log ("--- " + $label)
    Write-Log ("> " + $prog + ' ' + ($params -join ' '))
    $started = Get-Date
    $ErrorActionPreference = 'Continue'
    $output = & $prog @params 2>&1
    $ErrorActionPreference = 'Stop'
    $rc = $LASTEXITCODE
    if ($null -eq $rc) { $rc = 0 }
    foreach ($line in @($output)) { Write-Log ([string]$line) }
    $elapsed = [int]((Get-Date) - $started).TotalSeconds
    Write-Log ("--- exit code: $rc ($elapsed s)")
    return $rc
}

$version = Get-AppVersion
$logDir = Join-Path $repo '___project___\tmp'
if (-not (Test-Path -LiteralPath $logDir)) { New-Item -ItemType Directory -Force -Path $logDir | Out-Null }
$script:logFile = Join-Path $logDir 'build-win32.log'
[System.IO.File]::WriteAllText($script:logFile, '', (New-Object System.Text.UTF8Encoding($false)))

Write-Log ("Unique build-win32: version " + $version + ", repo " + $repo + $(if ($Rebuild) { ", FULL REBUILD (-Rebuild)" } else { ", incremental" }))
$qtBin = 'C:\Qt\Qt5.9.9\5.9.9\mingw53_32\bin'
$mingwBin = 'C:\Qt\Qt5.9.9\Tools\mingw530_32\bin'
$qmake = Join-Path $qtBin 'qmake.exe'
$make = Join-Path $mingwBin 'mingw32-make.exe'
if (-not (Test-Path -LiteralPath $qmake)) { Write-Log ("ERROR: qmake not found: " + $qmake); exit 1 }
if (-not (Test-Path -LiteralPath $make)) { Write-Log ("ERROR: mingw32-make not found: " + $make); exit 1 }
$env:PATH = $mingwBin + ';' + $qtBin + ';' + $env:PATH

$rc = Invoke-Step 'qmake (32-bit)' $qmake @('-o', 'Makefile', 'unique.pro')
if ($rc -ne 0) { Write-Log 'FAILED: qmake'; exit $rc }

if ($Rebuild)
{
    $makeLabel = 'mingw32-make (32-bit, full rebuild -B)'
    $makeArgs = @('-B', '-f', 'Makefile.Release', '-j4')
}
else
{
    $makeLabel = 'mingw32-make (32-bit, incremental)'
    $makeArgs = @('-f', 'Makefile.Release', '-j4')
}
$rc = Invoke-Step $makeLabel $make $makeArgs
if ($rc -ne 0) { Write-Log 'FAILED: mingw32-make'; exit $rc }

$exe = 'bin\Unique.exe'
$exeFull = Join-Path $repo $exe
if (-not (Test-Path -LiteralPath $exeFull)) { Write-Log ("FAILED: binary missing: " + $exe); exit 2 }
$ei = Get-Item -LiteralPath $exeFull
Write-Log ("    " + $exe + "  " + $ei.Length + " bytes  " + $ei.LastWriteTime.ToString('yyyy-MM-dd HH:mm:ss'))
Write-Log 'DONE: build-win32 OK'
exit 0

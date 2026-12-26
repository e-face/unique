# Builds Unique for Windows 64-bit and packs the MSI, all in one run.
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File tools\dist-win64.ps1 [-Rebuild]
# Steps:
#   tools\build-win64.ps1 [-Rebuild]            (MSVC 2022 x64, bin64\Unique.exe,
#                                               64-bit treesitter plugin, stage)
#   installer\build-msi.ps1 -Only x64           -> dist\Unique-<ver>-win64.msi
# The version comes from src\appversion.h; the script asks for no input and
# exits with a non-zero code when any step fails.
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
$script:logFile = Join-Path $logDir 'dist-win64.log'
[System.IO.File]::WriteAllText($script:logFile, '', (New-Object System.Text.UTF8Encoding($false)))

Write-Log ("Unique dist-win64: version " + $version + ", repo " + $repo)

$buildArgs = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', (Join-Path $repo 'tools\build-win64.ps1'))
if ($Rebuild) { $buildArgs += '-Rebuild' }
$rc = Invoke-Step 'build-win64.ps1 (MSVC x64 + plugin + stage)' 'powershell.exe' $buildArgs
if ($rc -ne 0) { Write-Log 'FAILED: tools\build-win64.ps1'; exit $rc }

$rc = Invoke-Step 'MSI win64' 'powershell.exe' @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', (Join-Path $repo 'installer\build-msi.ps1'), '-Only', 'x64')
if ($rc -ne 0) { Write-Log 'FAILED: build-msi.ps1 -Only x64'; exit $rc }

$msi = 'dist\Unique-' + $version + '-win64.msi'
$msiFull = Join-Path $repo $msi
if (-not (Test-Path -LiteralPath $msiFull)) { Write-Log ("FAILED: artifact missing: " + $msi); exit 2 }
$mi = Get-Item -LiteralPath $msiFull
Write-Log ("    " + $msi + "  " + $mi.Length + " bytes  " + $mi.LastWriteTime.ToString('yyyy-MM-dd HH:mm:ss'))
Write-Log 'DONE: dist-win64 OK'
exit 0

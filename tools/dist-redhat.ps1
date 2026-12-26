# Builds the Linux binary of Unique and packs the Red Hat rpm package.
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File tools\dist-redhat.ps1
# Steps (in WSL Ubuntu-24.04, Qt 5.15 + g++):
#   qmake -spec linux-g++ unique.pro -o Makefile.ubuntu && make -f Makefile.ubuntu -j4
#   bash tools/build-treesitter-plugin.sh   (incremental, file_schema plugin)
#   installer/pack-rpm.sh needs the stage in /home/user/pkg from pack-deb.sh;
#   when the stage is missing, pack-deb.sh all is run first
#   bash installer/pack-rpm.sh              -> dist\unique-<ver>-1.x86_64.rpm
# The version comes from src\appversion.h; the script asks for no input and
# exits with a non-zero code when any step fails.
param([string] $Distro = 'Ubuntu-24.04', [switch] $Rebuild)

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

function Find-Wsl
{
    $cmd = Get-Command wsl.exe -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    $candidates = @(
        (Join-Path $env:SystemRoot 'Sysnative\wsl.exe'),
        (Join-Path $env:SystemRoot 'System32\wsl.exe'),
        (Join-Path $env:ProgramFiles 'WSL\wsl.exe')
    )
    foreach ($c in $candidates) { if (Test-Path -LiteralPath $c) { return $c } }
    return $null
}

function ConvertTo-WslPath([string] $winPath)
{
    $full = (Resolve-Path -LiteralPath $winPath).Path
    if ($full -notmatch '^([A-Za-z]):\\(.*)$') { throw "Cannot convert path to WSL form: $full" }
    return '/mnt/' + $matches[1].ToLowerInvariant() + '/' + $matches[2].Replace('\', '/')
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
$script:logFile = Join-Path $logDir 'dist-redhat.log'
[System.IO.File]::WriteAllText($script:logFile, '', (New-Object System.Text.UTF8Encoding($false)))

Write-Log ("Unique dist-redhat: version " + $version + ", repo " + $repo)
$wsl = Find-Wsl
if (-not $wsl) { Write-Log 'ERROR: wsl.exe not found: install WSL with the Ubuntu-24.04 distribution'; exit 1 }
$wslRepo = ConvertTo-WslPath $repo
Write-Log ("WSL: " + $wsl + " (" + $Distro + "), repo " + $wslRepo)

$cmd = 'cd "' + $wslRepo + '" && sed -i ''s/\r$//'' installer/pack-deb.sh installer/pack-rpm.sh tools/*.sh && echo wsl-ok'
$rc = Invoke-Step 'WSL probe + strip CR from shell scripts' $wsl @('-d', $Distro, '-e', 'bash', '-c', $cmd)
if ($rc -ne 0) { Write-Log 'FAILED: WSL probe'; exit $rc }

$makeCmd = if ($Rebuild) { 'make -B -f Makefile.ubuntu -j4' } else { 'make -f Makefile.ubuntu -j4' }
$cmd = 'cd "' + $wslRepo + '" && /usr/bin/qmake -spec linux-g++ unique.pro -o Makefile.ubuntu && ' + $makeCmd
$rc = Invoke-Step 'Linux build (qmake + make)' $wsl @('-d', $Distro, '-e', 'bash', '-c', $cmd)
if ($rc -ne 0) { Write-Log 'FAILED: Linux build'; exit $rc }

$pluginArg = if ($Rebuild) { ' --rebuild' } else { '' }
$cmd = 'cd "' + $wslRepo + '" && bash tools/build-treesitter-plugin.sh' + $pluginArg
$rc = Invoke-Step 'treesitter plugin (Linux)' $wsl @('-d', $Distro, '-e', 'bash', '-c', $cmd)
if ($rc -ne 0) { Write-Log 'FAILED: tools/build-treesitter-plugin.sh'; exit $rc }

# pack-rpm.sh packs the stage left by pack-deb.sh: build the stage when absent.
$rc = Invoke-Step 'stage check (/home/user/pkg)' $wsl @('-d', $Distro, '-e', 'test', '-d', '/home/user/pkg/opt/unique')
if ($rc -ne 0)
{
    Write-Log '    stage missing, packing it with installer/pack-deb.sh all'
    $cmd = 'cd "' + $wslRepo + '" && bash installer/pack-deb.sh all'
    $rc = Invoke-Step 'deb all (stage for rpm)' $wsl @('-d', $Distro, '-e', 'bash', '-c', $cmd)
    if ($rc -ne 0) { Write-Log 'FAILED: installer/pack-deb.sh all'; exit $rc }
}

$cmd = 'cd "' + $wslRepo + '" && bash installer/pack-rpm.sh'
$rc = Invoke-Step 'rpm (Red Hat)' $wsl @('-d', $Distro, '-e', 'bash', '-c', $cmd)
if ($rc -ne 0) { Write-Log 'FAILED: installer/pack-rpm.sh'; exit $rc }

$rpm = 'dist\unique-' + $version + '-1.x86_64.rpm'
$rpmFull = Join-Path $repo $rpm
if (-not (Test-Path -LiteralPath $rpmFull)) { Write-Log ("FAILED: artifact missing: " + $rpm); exit 2 }
$ri = Get-Item -LiteralPath $rpmFull
Write-Log ("    " + $rpm + "  " + $ri.Length + " bytes  " + $ri.LastWriteTime.ToString('yyyy-MM-dd HH:mm:ss'))
Write-Log 'DONE: dist-redhat OK'
exit 0

# Rebuilds every Unique distribution package by running the five platform
# wrappers one after another.
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File tools\dist-all.ps1
# Order: dist-win32, dist-win64, dist-ubuntu, dist-debian, dist-redhat.
# The version comes from src\appversion.h; the script asks for no input.
# Every wrapper logs to ___project___\tmp\dist-<name>.log; the final table
# reports the exit code of each step and the five packages in dist\.
# Exits with a non-zero code when any wrapper failed.
param()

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

$version = Get-AppVersion
$logDir = Join-Path $repo '___project___\tmp'
if (-not (Test-Path -LiteralPath $logDir)) { New-Item -ItemType Directory -Force -Path $logDir | Out-Null }
$script:logFile = Join-Path $logDir 'dist-all.log'
[System.IO.File]::WriteAllText($script:logFile, '', (New-Object System.Text.UTF8Encoding($false)))

$steps = @('dist-win32', 'dist-win64', 'dist-ubuntu', 'dist-debian', 'dist-redhat')
$artifacts = @{
    'dist-win32'  = 'dist\Unique-' + $version + '-win32.msi'
    'dist-win64'  = 'dist\Unique-' + $version + '-win64.msi'
    'dist-ubuntu' = 'dist\unique_' + $version + '_ubuntu_amd64.deb'
    'dist-debian' = 'dist\unique_' + $version + '_debian_amd64.deb'
    'dist-redhat' = 'dist\unique-' + $version + '-1.x86_64.rpm'
}

Write-Log ("Unique dist-all: version " + $version + ", repo " + $repo)
Write-Log ("steps: " + ($steps -join ', '))
$results = @()
foreach ($name in $steps)
{
    $wrapper = Join-Path $repo ('tools\' + $name + '.ps1')
    Write-Log ''
    Write-Log ('==================== ' + $name + ' ====================')
    if (-not (Test-Path -LiteralPath $wrapper)) { Write-Log ('ERROR: script not found: ' + $wrapper); $results += @{ Step = $name; Rc = 1; Elapsed = 0 }; continue }
    $started = Get-Date
    $ErrorActionPreference = 'Continue'
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $wrapper
    $rc = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
    if ($null -eq $rc) { $rc = 0 }
    $elapsed = [int]((Get-Date) - $started).TotalSeconds
    Write-Log ('--- ' + $name + ': exit code ' + $rc + ' (' + $elapsed + ' s)')
    $results += @{ Step = $name; Rc = $rc; Elapsed = $elapsed }
}

Write-Log ''
Write-Log ('== RESULT: Unique ' + $version)
$failed = 0
foreach ($res in $results)
{
    $text = '  {0,-12} rc={1} {2} s' -f $res.Step, $res.Rc, $res.Elapsed
    Write-Log $text
    if ($res.Rc -ne 0) { $failed++ }
    $path = $artifacts[$res.Step]
    $full = Join-Path $repo $path
    if (Test-Path -LiteralPath $full)
    {
        $i = Get-Item -LiteralPath $full
        Write-Log ('      ' + $path + '  ' + $i.Length + ' bytes  ' + $i.LastWriteTime.ToString('yyyy-MM-dd HH:mm:ss'))
    }
    else
    {
        Write-Log ('      MISSING: ' + $path)
        $failed++
    }
}
Write-Log ('  log: ' + $script:logFile)
if ($failed -gt 0) { Write-Log ('FAILED: ' + $failed + ' problem(s)'); exit 1 }
Write-Log 'ALL FIVE PACKAGES OK'
exit 0

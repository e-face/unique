# Builds the Windows 64-bit binary of Unique into bin64\.
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File tools\build-win64.ps1 [-Rebuild] [-NoMsi]
# Normal runs are incremental (nmake release); -Rebuild passes /A to nmake.
param([switch]$NoMsi, [switch]$Rebuild)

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

# Two separate runtime directories, so the two architectures cannot break each
# other: bin\ belongs to build-win32 (32-bit exe and 32-bit Qt), bin64\ belongs
# to this script (64-bit exe and 64-bit Qt). Objects and makefiles stay in
# build64\. The whole 32-bit runtime is fingerprinted here and compared after the
# build: a DESTDIR regression fails loudly instead of leaving a 64-bit Qt in bin\.
function Get-SharedBinState
{
    $state = @{}
    $exe = Join-Path $repo 'bin\Unique.exe'
    if (Test-Path -LiteralPath $exe)
    {
        $state['bin\Unique.exe'] = (Get-Item -LiteralPath $exe).LastWriteTimeUtc
    }
    foreach ($mask in @('bin\Qt5*.dll', 'bin\platforms\*', 'bin\imageformats\*', 'bin\iconengines\*', 'bin\bearer\*'))
    {
        foreach ($file in (Get-ChildItem -Path (Join-Path $repo $mask) -File -ErrorAction SilentlyContinue))
        {
            $state[$file.FullName.Substring($repo.Length).TrimStart('\')] = $file.LastWriteTimeUtc
        }
    }
    return $state
}

$sharedBinBefore = Get-SharedBinState

$build = Join-Path $repo 'build64'
$out = Join-Path $repo 'bin64'
if (-not (Test-Path -LiteralPath $build)) { New-Item -ItemType Directory -Path $build | Out-Null }
if (-not (Test-Path -LiteralPath $out)) { New-Item -ItemType Directory -Path $out | Out-Null }
$env:QMAKE_MSC_VER = '1916'
$env:QMAKE_MSC_FULL_VER = '191627045'
$start = Get-Date
Push-Location $build
try
{
    # DESTDIR must come after the .pro file: unique.pro sets DESTDIR = $$PWD/bin,
    # and QMAKE_POST_LINK deploys Qt into $(DESTDIR). Without -after both the link
    # and windeployqt would land in the 32-bit bin\.
    & (Join-Path $qt64 'bin\qmake.exe') '..\unique.pro' '-spec' (Join-Path $repo 'tools\mkspec-win64') 'CONFIG+=release' '-after' ('DESTDIR=' + $out) 'QMAKE_MSC_VER=1916'
    if ($LASTEXITCODE -ne 0) { throw 'qmake failed' }
    $nmakeArgs = @('/nologo')
    if ($Rebuild) { $nmakeArgs += '/A' }
    $nmakeArgs += 'release'
    & nmake.exe @nmakeArgs
    if ($LASTEXITCODE -ne 0) { throw 'nmake failed' }
}
finally
{
    Pop-Location
}

$exe = Join-Path $out 'Unique.exe'
if (-not (Test-Path -LiteralPath $exe)) { throw "No 64-bit binary: $exe" }
$exeInfo = Get-Item -LiteralPath $exe
if ($exeInfo.LastWriteTime -lt $start)
{
    # nmake can legitimately have nothing to relink (every .obj is already newer
    # than its source). Then the binary must not be older than its own inputs:
    # that is what makes it fresh or stale, not the start time of this script.
    $inputs = @(Get-ChildItem -Path (Join-Path $repo 'src') -Recurse -File |
        Where-Object { $_.Extension -eq '.cpp' -or $_.Extension -eq '.h' -or $_.Extension -eq '.ui' -or $_.Extension -eq '.qrc' })
    $inputs += @(Get-ChildItem -Path $repo -File -Filter '*.qrc')
    $newest = @($inputs | Sort-Object LastWriteTime -Descending | Select-Object -First 1)
    if ($newest.Count -gt 0 -and $newest[0].LastWriteTime -gt $exeInfo.LastWriteTime)
    {
        throw ("The 64-bit binary is stale: {0:yyyy-MM-dd HH:mm:ss}, older than {1} ({2:yyyy-MM-dd HH:mm:ss}) - check the DESTDIR override in unique.pro" -f $exeInfo.LastWriteTime, $newest[0].Name, $newest[0].LastWriteTime)
    }
    Write-Output ("binary is up to date, nothing to relink: " + $exeInfo.LastWriteTime)
}
Write-Output ("binary: " + $exeInfo.LastWriteTime + " " + $exeInfo.Length)

# Tool plugins are shared libraries loaded by the host from <program>\plugins,
# so the 64-bit package needs its own 64-bit build: the 32-bit DLL from
# bin\plugins cannot be loaded there. The tree-sitter plugin (file_schema)
# links no Qt and is built with the same MSVC and the same qmake as the exe.
$pluginBuild = Join-Path $build 'plugins-treesitter'
$pluginOut = Join-Path $out 'plugins'
$treeSitterSources = @(
    (Join-Path $repo '3rdparty\tree-sitter\runtime\lib\src\parser.c'),
    (Join-Path $repo '3rdparty\tree-sitter\grammars\cpp\src\parser.c')
)
foreach ($need in $treeSitterSources)
{
    if (-not (Test-Path -LiteralPath $need))
    {
        throw ("tree-sitter sources are missing: $need - see plugins\treesitter\README.md")
    }
}
if (-not (Test-Path -LiteralPath $pluginBuild)) { New-Item -ItemType Directory -Force -Path $pluginBuild | Out-Null }
if (-not (Test-Path -LiteralPath $pluginOut)) { New-Item -ItemType Directory -Force -Path $pluginOut | Out-Null }
$pluginDll = Join-Path $pluginOut 'treesitter.dll'
$pluginTmpDll = Join-Path $pluginOut 'libtreesitter.dll'
$pluginStarted = Get-Date
Push-Location $pluginBuild
try
{
    & (Join-Path $qt64 'bin\qmake.exe') (Join-Path $repo 'plugins\treesitter\treesitter.pro') '-spec' (Join-Path $repo 'tools\mkspec-win64') 'CONFIG+=release' '-after' ('DESTDIR=' + $pluginOut) ('OBJECTS_DIR=' + (Join-Path $pluginBuild 'obj'))
    if ($LASTEXITCODE -ne 0) { throw 'qmake of the treesitter plugin failed' }
    $pluginNmakeArgs = @('/nologo')
    if ($Rebuild) { $pluginNmakeArgs += '/A' }
    $pluginNmakeArgs += 'release'
    & nmake.exe @pluginNmakeArgs
    if ($LASTEXITCODE -ne 0) { throw 'nmake of the treesitter plugin failed' }
}
finally
{
    Pop-Location
}
if ((Test-Path -LiteralPath $pluginTmpDll) -and -not (Test-Path -LiteralPath $pluginDll))
{
    Move-Item -LiteralPath $pluginTmpDll -Destination $pluginDll -Force
}
if (-not (Test-Path -LiteralPath $pluginDll))
{
    throw ("No 64-bit treesitter plugin: " + $pluginDll)
}
$pluginInfo = Get-Item -LiteralPath $pluginDll
if ($pluginInfo.LastWriteTime -lt $pluginStarted)
{
    $pluginInputs = @(Get-ChildItem -Path (Join-Path $repo 'plugins\treesitter') -Recurse -File |
        Where-Object { $_.Extension -eq '.cpp' -or $_.Extension -eq '.c' -or $_.Extension -eq '.h' -or $_.Extension -eq '.pro' })
    $newestPlugin = @($pluginInputs | Sort-Object LastWriteTime -Descending | Select-Object -First 1)
    if ($newestPlugin.Count -gt 0 -and $newestPlugin[0].LastWriteTime -gt $pluginInfo.LastWriteTime)
    {
        throw ("The 64-bit treesitter plugin is stale: {0:yyyy-MM-dd HH:mm:ss}, older than {1} ({2:yyyy-MM-dd HH:mm:ss})" -f $pluginInfo.LastWriteTime, $newestPlugin[0].Name, $newestPlugin[0].LastWriteTime)
    }
}
# The text catalogues are shared by both architectures; take them from git.
if (-not (Test-Path -LiteralPath (Join-Path $pluginOut 'strings'))) { New-Item -ItemType Directory -Force -Path (Join-Path $pluginOut 'strings') | Out-Null }
Copy-Item -Path (Join-Path $repo 'plugins\strings\*') -Destination (Join-Path $pluginOut 'strings') -Recurse -Force
Write-Output ("plugin: " + $pluginInfo.LastWriteTime + " " + $pluginInfo.Length + " " + $pluginDll)

$sharedBinAfter = Get-SharedBinState
$touched = @()
foreach ($key in $sharedBinAfter.Keys)
{
    if (-not $sharedBinBefore.ContainsKey($key) -or $sharedBinBefore[$key] -ne $sharedBinAfter[$key])
    {
        $touched += $key
    }
}
foreach ($key in $sharedBinBefore.Keys)
{
    if (-not $sharedBinAfter.ContainsKey($key))
    {
        $touched += ($key + ' (removed)')
    }
}
if ($touched.Count -gt 0)
{
    throw ('The 64-bit build touched the 32-bit runtime in bin\: ' + ($touched -join ', ') + '. DESTDIR must stay on bin64 (see QMAKE_POST_LINK in unique.pro)')
}

# The MSI stage and the installer are skipped with -NoMsi: the user gets only
# bin64\ (exe, Qt runtime, plugins) and nothing under dist\ is touched.
if (-not $NoMsi)
{
# The MSI stage mirrors what this script produced: the 64-bit exe plus the Qt
# runtime that windeployqt deployed into bin64\, so the package can never carry a
# 32-bit or a stale Qt next to the 64-bit exe.
$stage = Join-Path $repo 'dist\stage-win64'
if (-not (Test-Path -LiteralPath $stage)) { New-Item -ItemType Directory -Path $stage | Out-Null }
Copy-Item -LiteralPath $exe -Destination (Join-Path $stage 'Unique.exe') -Force
foreach ($name in @('*.dll', 'platforms', 'imageformats', 'iconengines', 'bearer', 'styles', 'plugins'))
{
    foreach ($item in (Get-ChildItem -Path (Join-Path $out $name) -ErrorAction SilentlyContinue))
    {
        Copy-Item -LiteralPath $item.FullName -Destination $stage -Recurse -Force
    }
}

& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $repo 'installer\build-msi.ps1') -Only x64
if ($LASTEXITCODE -ne 0) { throw 'MSI build failed' }
}


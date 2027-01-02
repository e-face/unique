# Builds Unique-<version>-win32.msi and Unique-<version>-win64.msi from dist/stage-win32 and dist/stage-win64 (version from src\appversion.h).
# -Only x86 or -Only x64 packages one architecture; without it both are built.
param([string] $Only = '')
$ErrorActionPreference = 'Stop'

# Журнал должен читаться: просим UTF-8 без BOM вместо UTF-16, который пишет
# перенаправление PowerShell по умолчанию.
try
{
    [Console]::OutputEncoding = New-Object System.Text.UTF8Encoding $false
}
catch
{
}
$OutputEncoding = New-Object System.Text.UTF8Encoding $false

$repo = Split-Path -Parent $PSScriptRoot
$wix = Join-Path $repo 'build\wix-tool\wix.exe'
if (-not (Test-Path -LiteralPath $wix))
{
    throw "WiX не найден: $wix"
}

function Get-AppVersion
{
    $header = Join-Path $repo 'src\appversion.h'
    if (-not (Test-Path -LiteralPath $header))
    {
        throw "Version header not found: $header"
    }
    $text = [System.IO.File]::ReadAllText($header)
    $m = [System.Text.RegularExpressions.Regex]::Match($text, 'UNIQUE_APP_VERSION\s+"([^"]+)"')
    if (-not $m.Success)
    {
        throw "Cannot read UNIQUE_APP_VERSION from $header"
    }
    return $m.Groups[1].Value
}
$version = Get-AppVersion

function ConvertTo-MsiId([string] $relativePath)
{
    $id = ($relativePath -replace '[^A-Za-z0-9_.]', '_')
    if ($id -notmatch '^[A-Za-z_]')
    {
        $id = '_' + $id
    }
    if ($id.Length -gt 68)
    {
        $md5 = [System.Security.Cryptography.MD5]::Create()
        $hash = ($md5.ComputeHash([System.Text.Encoding]::UTF8.GetBytes($relativePath.ToLowerInvariant())) | ForEach-Object { $_.ToString('x2') }) -join ''
        $id = $id.Substring(0, 40) + '_' + $hash.Substring(0, 12)
    }
    return $id
}

function New-StableGuid([string] $seed)
{
    $md5 = [System.Security.Cryptography.MD5]::Create()
    $bytes = $md5.ComputeHash([System.Text.Encoding]::UTF8.GetBytes($seed))
    $bytes[7] = (($bytes[7] -band 0x0F) -bor 0x30)
    $bytes[8] = (($bytes[8] -band 0x3F) -bor 0x80)
    return (New-Object System.Guid (, $bytes)).ToString().ToUpperInvariant()
}

function Escape-Xml([string] $value)
{
    return $value.Replace('&', '&amp;').Replace('<', '&lt;').Replace('>', '&gt;').Replace('"', '&quot;')
}

function Sync-Config([string] $stage)
{
    # The stage directories live in dist/ and are not tracked; assets/defaults is.
    # Copy it in every time so strings, themes, mcp.ini and activity_sheet.png
    # cannot be left behind by a hand-made stage.
    $source = Join-Path $repo 'assets\defaults'
    if (-not (Test-Path -LiteralPath $source))
    {
        throw "Нет каталога настроек: $source"
    }
    $target = Join-Path $stage 'config'
    # The stage config is generated, never hand-made: mirror it exactly so a
    # file removed from assets/defaults (mcp.ini, settings.ini, ai/) cannot
    # survive in a package.
    if (Test-Path -LiteralPath $target)
    {
        Remove-Item -LiteralPath $target -Recurse -Force
    }
    New-Item -ItemType Directory -Force -Path $target | Out-Null
    Copy-Item -Path (Join-Path $source '*') -Destination $target -Recurse -Force
}

function Write-FileList([string] $stage, [string] $archId, [string] $outFile)
{
    if (Test-Path -LiteralPath (Join-Path $stage 'config\settings.ini'))
    {
        throw "В поставке есть settings.ini: $stage"
    }
    if (Test-Path -LiteralPath (Join-Path $stage 'config\ai'))
    {
        throw "В поставке есть config\ai: $stage"
    }

    $root = (Resolve-Path -LiteralPath $stage).Path.TrimEnd('\')
    $files = @(Get-ChildItem -LiteralPath $root -Recurse -File)
    if ($files.Count -eq 0)
    {
        throw "Пустая поставка: $stage"
    }

    $byDir = @{}
    $dirSet = New-Object System.Collections.Generic.List[string]
    foreach ($file in $files)
    {
        $rel = $file.FullName.Substring($root.Length).TrimStart('\')
        $dir = Split-Path -Parent $rel
        if ($null -eq $dir)
        {
            $dir = ''
        }
        if (-not $byDir.ContainsKey($dir))
        {
            $byDir[$dir] = New-Object System.Collections.Generic.List[System.IO.FileInfo]
            $walk = $dir
            while ($walk)
            {
                if (-not $dirSet.Contains($walk))
                {
                    $dirSet.Add($walk)
                }
                $parent = Split-Path -Parent $walk
                if ($parent -eq $walk)
                {
                    break
                }
                $walk = $parent
            }
        }
        $byDir[$dir].Add($file)
    }

    $ids = @{}
    $sb = New-Object System.Text.StringBuilder
    [void]$sb.AppendLine('<Include xmlns="http://wixtoolset.org/schemas/v4/wxs">')
    [void]$sb.AppendLine('<Fragment>')
    [void]$sb.AppendLine('    <DirectoryRef Id="INSTALLFOLDER">')

    function Emit-Level([string] $dir, [int] $depth)
    {
        $pad = '    ' + ('    ' * $depth)
        $children = @($dirSet | Where-Object {
            if ($dir -eq '')
            {
                return (($_ -split '\\').Count -eq 1)
            }
            $parent = Split-Path -Parent $_
            if ($null -eq $parent)
            {
                $parent = ''
            }
            return ($parent -eq $dir)
        } | Sort-Object)
        foreach ($child in $children)
        {
            $name = Split-Path -Leaf $child
            $dirId = 'dir_' + (ConvertTo-MsiId $child)
            if ($ids.ContainsKey($dirId))
            {
                throw "Повторяется идентификатор каталога: $dirId"
            }
            $ids[$dirId] = $true
            [void]$sb.AppendLine("$pad<Directory Id=`"$dirId`" Name=`"$(Escape-Xml $name)`">")
            Emit-Level $child ($depth + 1)
            [void]$sb.AppendLine("$pad</Directory>")
        }
        if ($byDir.ContainsKey($dir))
        {
            foreach ($file in ($byDir[$dir] | Sort-Object Name))
            {
                $rel = $file.FullName.Substring($root.Length).TrimStart('\')
                $baseId = ConvertTo-MsiId $rel
                $cmpId = 'cmp_' + $baseId
                $filId = 'fil_' + $baseId
                if ($cmpId.Length -gt 72 -or $filId.Length -gt 72)
                {
                    throw "Слишком длинный идентификатор: $rel"
                }
                if ($ids.ContainsKey($cmpId))
                {
                    throw "Повторяется компонент: $cmpId"
                }
                $ids[$cmpId] = $rel
                $source = $file.FullName.Replace('\', '/')
                $guid = New-StableGuid ("Unique-0.1.1-$archId|$rel")
                [void]$sb.AppendLine("$pad<Component Id=`"$cmpId`" Guid=`"$guid`">")
                [void]$sb.AppendLine("$pad    <File Id=`"$filId`" Source=`"$(Escape-Xml $source)`" KeyPath=`"yes`" />")
                [void]$sb.AppendLine("$pad</Component>")
            }
        }
    }

    Emit-Level '' 1
    [void]$sb.AppendLine('    </DirectoryRef>')
    [void]$sb.AppendLine('</Fragment>')
    [void]$sb.AppendLine('<Fragment>')
    [void]$sb.AppendLine('    <ComponentGroup Id="AppFiles">')
    foreach ($cmpId in ($ids.Keys | Where-Object { $_.StartsWith('cmp_') } | Sort-Object))
    {
        [void]$sb.AppendLine("        <ComponentRef Id=`"$cmpId`" />")
    }
    [void]$sb.AppendLine('    </ComponentGroup>')
    [void]$sb.AppendLine('</Fragment>')
    [void]$sb.AppendLine('</Include>')

    $utf8 = New-Object System.Text.UTF8Encoding $false
    [System.IO.File]::WriteAllText($outFile, $sb.ToString(), $utf8)
}

function Get-BinDir([string] $archId)
{
    if ($archId -eq 'x64')
    {
        return (Join-Path $repo 'bin64')
    }
    return (Join-Path $repo 'bin')
}

function Copy-StagePayload([string] $stage, [string] $archId)
{
    # stage собирается заново каждый раз: иначе в пакет уезжает старый exe.
    $binDir = Get-BinDir $archId
    $srcExe = Join-Path $binDir 'Unique.exe'
    if (-not (Test-Path -LiteralPath $srcExe))
    {
        throw "Нет исполняемого файла для пакета: $srcExe — сначала соберите эту разрядность"
    }

    # Документация и лицензии сторонних библиотек не собираются и должны пережить очистку.
    $keepDir = Join-Path ([System.IO.Path]::GetTempPath()) ('unique-stage-keep-' + [Guid]::NewGuid().ToString('N'))
    $keep = @()
    foreach ($name in @('docs', 'thirdparty'))
    {
        $from = Join-Path $stage $name
        if (Test-Path -LiteralPath $from)
        {
            New-Item -ItemType Directory -Force -Path $keepDir | Out-Null
            Copy-Item -LiteralPath $from -Destination (Join-Path $keepDir $name) -Recurse -Force
            $keep += $name
        }
    }

    if (Test-Path -LiteralPath $stage)
    {
        Remove-Item -LiteralPath $stage -Recurse -Force
    }
    New-Item -ItemType Directory -Force -Path $stage | Out-Null

    Copy-Item -LiteralPath $srcExe -Destination (Join-Path $stage 'Unique.exe') -Force
    foreach ($dll in @(Get-ChildItem -LiteralPath $binDir -Filter '*.dll' -File))
    {
        Copy-Item -LiteralPath $dll.FullName -Destination $stage -Force
    }
    foreach ($dirName in @('platforms', 'imageformats', 'iconengines', 'bearer', 'plugins', 'models', 'vosk'))
    {
        $from = Join-Path $binDir $dirName
        if (Test-Path -LiteralPath $from)
        {
            Copy-Item -LiteralPath $from -Destination (Join-Path $stage $dirName) -Recurse -Force
        }
    }
    # Tool plugins travel from <bin>\plugins: bin\plugins for the 32-bit package,
    # bin64\plugins for the 64-bit one (built by tools\build-win64.ps1). The
    # stage must not carry backup copies and import libraries left by the plugin
    # build, and the text catalogues are shared by both architectures, so they
    # are copied from the source tree, not only from bin\plugins.
    $stagePlugins = Join-Path $stage 'plugins'
    if (-not (Test-Path -LiteralPath $stagePlugins))
    {
        New-Item -ItemType Directory -Force -Path $stagePlugins | Out-Null
    }
    $junkExtensions = @('.prev', '.a', '.lib', '.exp', '.pdb')
    foreach ($junk in @(Get-ChildItem -LiteralPath $stagePlugins -Recurse -File |
        Where-Object { $junkExtensions -contains $_.Extension.ToLowerInvariant() }))
    {
        Remove-Item -LiteralPath $junk.FullName -Force
    }
    $pluginStringsSource = Join-Path $repo 'plugins\strings'
    if (Test-Path -LiteralPath $pluginStringsSource)
    {
        foreach ($langDir in @(Get-ChildItem -LiteralPath $pluginStringsSource -Directory))
        {
            $targetLang = Join-Path (Join-Path $stagePlugins 'strings') $langDir.Name
            New-Item -ItemType Directory -Force -Path $targetLang | Out-Null
            foreach ($txt in @(Get-ChildItem -LiteralPath $langDir.FullName -Filter '*.txt' -File))
            {
                Copy-Item -LiteralPath $txt.FullName -Destination $targetLang -Force
            }
        }
    }
    # file_schema is the tool of the tree-sitter plugin. A package without the
    # library silently loses the tool, so the stage is checked before WiX runs.
    $treeSitterDll = Join-Path $stagePlugins 'treesitter.dll'
    if (-not (Test-Path -LiteralPath $treeSitterDll))
    {
        $hint = if ($archId -eq 'x64') { 'tools\build-win64.ps1' } else { 'tools\build-treesitter-plugin.cmd' }
        throw ("В stage нет плагина file_schema: {0}. Соберите плагин ({1}) перед упаковкой." -f $treeSitterDll, $hint)
    }
    $peBytes = [System.IO.File]::ReadAllBytes($treeSitterDll)
    $peOffset = [System.BitConverter]::ToInt32($peBytes, 0x3C)
    $machine = [System.BitConverter]::ToUInt16($peBytes, $peOffset + 4)
    $expectedMachine = if ($archId -eq 'x64') { 0x8664 } else { 0x014C }
    if ($machine -ne $expectedMachine)
    {
        throw ("Плагин treesitter.dll в stage не той разрядности: 0x{0:X4}, нужен 0x{1:X4} ({2})." -f $machine, $expectedMachine, $archId)
    }
    foreach ($lang in @('ru', 'zh'))
    {
        $catalogue = Join-Path $stagePlugins ('strings\' + $lang + '\treesitter.txt')
        if (-not (Test-Path -LiteralPath $catalogue))
        {
            throw ("В stage нет переводов плагина file_schema: {0}" -f $catalogue)
        }
    }
    # bin64\ carries the 64-bit exe and the Qt runtime only: the speech model and
    # the Vosk library are not deployed by windeployqt. The 32-bit runtime takes
    # them from bin\, the 64-bit one takes the model from bin\models (the data
    # does not depend on the architecture) and the library from the local
    # 3rdparty\vosk\win64 download. Without this the 64-bit package silently
    # loses speech recognition (the MSI drops from ~150 MB to ~21 MB).
    if ($archId -eq 'x64')
    {
        $models = Join-Path $repo 'bin\models'
        if (Test-Path -LiteralPath $models)
        {
            Copy-Item -LiteralPath $models -Destination (Join-Path $stage 'models') -Recurse -Force
        }
        else
        {
            Write-Output 'warning: bin\models not found — the 64-bit package has no speech model'
        }
        $vosk64 = Join-Path $repo '3rdparty\vosk\win64'
        if (Test-Path -LiteralPath $vosk64)
        {
            New-Item -ItemType Directory -Force -Path (Join-Path $stage 'vosk') | Out-Null
            foreach ($name in @('libvosk.dll', 'libgcc_s_seh-1.dll', 'libstdc++-6.dll', 'libwinpthread-1.dll'))
            {
                $file = Join-Path $vosk64 $name
                if (Test-Path -LiteralPath $file)
                {
                    Copy-Item -LiteralPath $file -Destination (Join-Path $stage 'vosk') -Force
                }
            }
        }
        else
        {
            Write-Output 'warning: 3rdparty\vosk\win64 not found — the 64-bit package has no speech library'
        }
    }
    # The llama.cpp server runs the local models. It is not in git: tools\fetch-llama.cmd
    # puts it into 3rdparty\llama\win-x64. A package without it must not be built.
    $llama = Join-Path $repo '3rdparty\llama\win-x64'
    if (-not (Test-Path -LiteralPath (Join-Path $llama 'llama-server.exe')))
    {
        throw "Нет сервера llama.cpp: $llama\llama-server.exe. Запустите tools\fetch-llama.cmd перед упаковкой."
    }
    Copy-Item -LiteralPath $llama -Destination (Join-Path $stage 'llm') -Recurse -Force
    # agent-desktop (MCP desktop automation) is not in git either:
    # tools\fetch-agent-desktop.cmd puts it into 3rdparty\agent-desktop\win-x64.
    # The whole folder travels (agent-desktop.exe + LICENSE), and a package
    # without the server must not be built.
    $agentDesktop = Join-Path $repo '3rdparty\agent-desktop\win-x64'
    if (-not (Test-Path -LiteralPath (Join-Path $agentDesktop 'agent-desktop.exe')))
    {
        throw "Нет сервера agent-desktop: $agentDesktop\agent-desktop.exe. Запустите tools\fetch-agent-desktop.cmd перед упаковкой."
    }
    Copy-Item -LiteralPath $agentDesktop -Destination (Join-Path $stage 'agent-desktop') -Recurse -Force
    foreach ($name in $keep)
    {
        Copy-Item -LiteralPath (Join-Path $keepDir $name) -Destination (Join-Path $stage $name) -Recurse -Force
    }
    if (Test-Path -LiteralPath $keepDir)
    {
        Remove-Item -LiteralPath $keepDir -Recurse -Force
    }
    $license = Join-Path $repo 'LICENSE'
    if (Test-Path -LiteralPath $license)
    {
        Copy-Item -LiteralPath $license -Destination $stage -Force
    }

    # В stage обязан лежать именно тот exe, что собран: тот же размер и то же время.
    $stageExe = Join-Path $stage 'Unique.exe'
    if (-not (Test-Path -LiteralPath $stageExe))
    {
        throw "В stage нет Unique.exe: $stageExe"
    }
    $src = Get-Item -LiteralPath $srcExe
    $dst = Get-Item -LiteralPath $stageExe
    if ($src.Length -ne $dst.Length)
    {
        throw ("В stage попал exe другого размера: {0} байт вместо {1} — stage не обновился ({2})" -f $dst.Length, $src.Length, $stageExe)
    }
    if ($dst.LastWriteTime -ne $src.LastWriteTime)
    {
        throw ("В stage exe не того времени: {0:yyyy-MM-dd HH:mm:ss} вместо {1:yyyy-MM-dd HH:mm:ss} — stage не обновился ({2})" -f $dst.LastWriteTime, $src.LastWriteTime, $stageExe)
    }
    Write-Output ("stage {0}: Unique.exe {1} байт, {2:yyyy-MM-dd HH:mm:ss} (из {3})" -f $archId, $dst.Length, $dst.LastWriteTime, (Split-Path -Leaf (Split-Path -Parent $srcExe)))
}

function Test-StageConfig([string] $stage)
{
    # Сверка stage с assets\defaults своим кодом: список файлов и размеры.
    # mcp.ini, settings.ini и каталог ai в поставку не входят; update.ini
    # намеренно берётся из installer\update и потому не сравнивается.
    $source = Join-Path $repo 'assets\defaults'
    $target = Join-Path $stage 'config'
    if (-not (Test-Path -LiteralPath $target))
    {
        throw "В stage нет каталога config: $target"
    }
    $skipNames = @('mcp.ini', 'settings.ini')
    $refRoot = (Resolve-Path -LiteralPath $source).Path.TrimEnd('\')
    $tgtRoot = (Resolve-Path -LiteralPath $target).Path.TrimEnd('\')
    $ref = @{}
    foreach ($file in @(Get-ChildItem -LiteralPath $refRoot -Recurse -File))
    {
        $rel = $file.FullName.Substring($refRoot.Length).TrimStart('\')
        if ($skipNames -contains (Split-Path -Leaf $rel))
        {
            continue
        }
        if ($rel -eq 'ai' -or $rel.StartsWith('ai\'))
        {
            continue
        }
        $ref[$rel] = $file.Length
    }
    $problems = @()
    foreach ($rel in @($ref.Keys | Sort-Object))
    {
        $path = Join-Path $tgtRoot $rel
        if (-not (Test-Path -LiteralPath $path))
        {
            $problems += ('нет в stage: ' + $rel)
            continue
        }
        $size = (Get-Item -LiteralPath $path).Length
        if ($size -ne $ref[$rel])
        {
            $problems += ('размер не совпал: {0} ({1} вместо {2})' -f $rel, $size, $ref[$rel])
        }
    }
    foreach ($file in @(Get-ChildItem -LiteralPath $tgtRoot -Recurse -File))
    {
        $rel = $file.FullName.Substring($tgtRoot.Length).TrimStart('\')
        if ($skipNames -contains (Split-Path -Leaf $rel))
        {
            continue
        }
        if ($rel -eq 'ai' -or $rel.StartsWith('ai\'))
        {
            continue
        }
        if ($rel -eq 'update.ini')
        {
            continue
        }
        if (-not $ref.ContainsKey($rel))
        {
            $problems += ('лишнее в stage: ' + $rel)
        }
    }
    if ($problems.Count -gt 0)
    {
        throw ("Конфигурация stage не совпала с assets\defaults (кроме mcp.ini, settings.ini, ai):`n  " + ($problems -join "`n  "))
    }
    Write-Output ("config {0}: совпал с assets\defaults, {1} файлов" -f $stage, $ref.Count)
}

$outDir = Join-Path $repo 'build\wix'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$builds = @(
    @{
        Arch = 'x86'
        ArchId = 'x86'
        Label = '32-bit'
        ProgramFilesId = 'ProgramFilesFolder'
        Stage = Join-Path $repo 'dist\stage-win32'
        UpgradeCode = '7C4E9A2B-1F6D-4C8A-9E3B-5A1D8F0C2E64'
        ShortcutGuid = '3B8E1D54-6A27-4F9C-8D10-C5E7A9B24F31'
        Out = Join-Path $repo ('dist\Unique-' + $version + '-win32.msi')
    },
    @{
        Arch = 'x64'
        ArchId = 'x64'
        Label = '64-bit'
        ProgramFilesId = 'ProgramFiles64Folder'
        Stage = Join-Path $repo 'dist\stage-win64'
        UpgradeCode = '9E2A6C48-5B71-4D0F-A3E8-1C7F5D9B60A2'
        ShortcutGuid = '6F1C4A90-8D32-4E5B-B7A1-2D8E0C5F93B6'
        Out = Join-Path $repo ('dist\Unique-' + $version + '-win64.msi')
    }
)

foreach ($build in $builds)
{
    if ($Only -ne '' -and $build.ArchId -ne $Only)
    {
        continue
    }
    Copy-StagePayload $build.Stage $build.ArchId
    Sync-Config $build.Stage
    # The update channel differs per architecture: assets/defaults carries the
    # 32-bit file, the x64 package must not point at the x86 download page.
    $updName = if ($build.ArchId -eq 'x64') { 'win64.ini' } else { 'win32.ini' }
    Copy-Item -LiteralPath (Join-Path $repo ('installer\update\' + $updName)) `
        -Destination (Join-Path $build.Stage 'config\update.ini') -Force
    Test-StageConfig $build.Stage
    $wxi = Join-Path $outDir ("files-" + $build.ArchId + '.wxi')
    Write-FileList $build.Stage $build.ArchId $wxi
    & $wix build -arch $build.Arch -pdbtype none `
        -d ("ArchLabel=" + $build.Label) `
        -d ("ArchId=" + $build.ArchId) `
        -d ("UpgradeCode=" + $build.UpgradeCode) `
        -d ("ShortcutGuid=" + $build.ShortcutGuid) `
        -d ("ProgramFilesId=" + $build.ProgramFilesId) `
        -d ("Version=" + $version + ".0") `
        -d ("Repo=" + ($repo -replace '\\', '/')) `
        -d ("FilesWxi=" + ($wxi -replace '\\', '/')) `
        -o $build.Out `
        (Join-Path $PSScriptRoot 'unique.wxs')
    if ($LASTEXITCODE -ne 0)
    {
        throw "Сборка MSI не удалась: $($build.Out)"
    }
    Write-Output $build.Out
}

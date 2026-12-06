<#
.SYNOPSIS
    Рекурсивное копирование файлов из одной директории в другую с настраиваемой политикой коллизий.

.DESCRIPTION
    Копирует все файлы из исходной директории (включая все подкаталоги)
    в целевую директорию, сохраняя структуру подкаталогов.
    Отсутствующие целевые каталоги создаются автоматически.

    Скрипт НИЧЕГО НЕ УДАЛЯЕТ и НЕ ИЗМЕНЯЕТ в источнике. Лишние файлы в целевой
    директории остаются на месте.

    Обработка коллизий (параметр -OnConflict):
      Overwrite (по умолчанию) — существующий файл в цели перезаписывается.
      Skip                    — существующий файл в цели остаётся нетронутым.
      Rename                  — оба файла сохраняются: к имени добавляется
                                суффикс " (1)", " (2)", ... до первого свободного имени.

    Особые случаи:
      * Коллизия регистра: на Windows имена, различающиеся только регистром
        (например, Case.txt и case.txt), соответствуют одному файлу. Такие
        случаи определяются и считаются отдельно в сводке; в режиме Rename
        файлы не затирают друг друга.
      * Каталог на месте целевого файла: это конфликт. Скрипт не падает,
        выводит предупреждение, считает случай в категорию "конфликты-каталоги"
        и переходит к следующему файлу.

.PARAMETER Source
    Исходная директория (обязательный).

.PARAMETER Destination
    Целевая директория (обязательный). Создаётся, если её нет.

.PARAMETER OnConflict
    Политика при совпадении имён: Overwrite | Skip | Rename.
    По умолчанию Overwrite.

.PARAMETER SkipExisting
    Устаревший синоним -OnConflict Skip (оставлен для совместимости).

.OUTPUTS
    Итоговая сводка: скопировано, перезаписано, пропущено, переименовано,
    конфликтов-каталогов, коллизий регистра, ошибок копирования.

    Коды выхода:
      0 — успех;
      1 — ошибка параметров или исходной директории;
      2 — были ошибки копирования отдельных файлов.
    Конфликты-каталоги не являются ошибкой: они попадают в сводку, код выхода 0.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File tools\copy-recursive.ps1 -Source D:\data -Destination E:\backup
    Перезапись совпадающих имён (политика по умолчанию).

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File tools\copy-recursive.ps1 -Source D:\data -Destination E:\backup -OnConflict Skip
    Существующие файлы в цели не трогаются.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File tools\copy-recursive.ps1 -Source .\src -Destination .\copy -OnConflict Rename
    Совпадающие имена получают суффикс " (1)", " (2)" и т. д. — сохраняются оба файла.
#>

[CmdletBinding()]
param(
    [Parameter(Mandatory = $true, Position = 0)]
    [string]$Source,

    [Parameter(Mandatory = $true, Position = 1)]
    [string]$Destination,

    [ValidateSet('Overwrite', 'Skip', 'Rename')]
    [string]$OnConflict = 'Overwrite',

    [switch]$SkipExisting
)

$ErrorActionPreference = 'Stop'

function Fail([string]$message) {
    Write-Host "ОШИБКА: $message" -ForegroundColor Red
    exit 1
}

function Get-FreeTargetPath([string]$directory, [string]$leafName) {
    $base = [System.IO.Path]::GetFileNameWithoutExtension($leafName)
    $ext  = [System.IO.Path]::GetExtension($leafName)
    $n = 1
    while ($n -le 10000) {
        $candidate = Join-Path $directory ('{0} ({1}){2}' -f $base, $n, $ext)
        if (-not (Test-Path -LiteralPath $candidate)) { return $candidate }
        $n++
    }
    throw "не удалось подобрать свободное имя для '$leafName'"
}

# --- Параметры -----------------------------------------------------------------
if ([string]::IsNullOrWhiteSpace($Source)) { Fail 'не задана исходная директория.' }
if (-not (Test-Path -LiteralPath $Source -PathType Container)) {
    Fail "исходная директория не существует или не является каталогом: '$Source'."
}
if ([string]::IsNullOrWhiteSpace($Destination)) { Fail 'не задана целевая директория.' }

if ($SkipExisting -and $OnConflict -eq 'Overwrite') {
    $OnConflict = 'Skip'
    Write-Host 'Примечание: -SkipExisting устарел, используется -OnConflict Skip.'
}

$sourceRoot = (Resolve-Path -LiteralPath $Source).ProviderPath.TrimEnd('\', '/')
$destRoot   = [System.IO.Path]::GetFullPath($Destination).TrimEnd('\', '/')

if (-not (Test-Path -LiteralPath $destRoot -PathType Container)) {
    try {
        New-Item -ItemType Directory -Path $destRoot -Force | Out-Null
        Write-Host "Создана целевая директория: $destRoot"
    }
    catch {
        Fail "не удалось создать целевую директорию '$destRoot': $($_.Exception.Message)"
    }
}

Write-Host "Источник    : $sourceRoot"
Write-Host "Цель        : $destRoot"
Write-Host "Коллизии    : $OnConflict"
Write-Host ''

# --- Копирование ---------------------------------------------------------------
$copied       = 0
$overwritten  = 0
$skipped      = 0
$renamed      = 0
$dirConflicts = 0
$caseHits     = 0
$failed       = 0

$files = Get-ChildItem -LiteralPath $sourceRoot -File -Recurse -Force -ErrorAction SilentlyContinue

foreach ($file in $files) {
    $relative  = $file.FullName.Substring($sourceRoot.Length).TrimStart('\', '/')
    $target    = Join-Path $destRoot $relative
    $targetDir = [System.IO.Path]::GetDirectoryName($target)

    try {
        if (-not (Test-Path -LiteralPath $targetDir -PathType Container)) {
            New-Item -ItemType Directory -Path $targetDir -Force | Out-Null
        }

        $existingLeaf = $null
        if (Test-Path -LiteralPath $target) {
            # Реальное имя на диске берём из содержимого каталога: Get-Item возвращает имя
            # из переданного пути, а для коллизии регистра нужно настоящее имя элемента.
            $existingItem = Get-ChildItem -LiteralPath $targetDir -Force -ErrorAction SilentlyContinue |
                Where-Object { [string]::Equals($_.Name, $file.Name, [System.StringComparison]::OrdinalIgnoreCase) } |
                Select-Object -First 1

            if ($existingItem -and $existingItem.PSIsContainer) {
                $dirConflicts++
                Write-Host "ПРЕДУПРЕЖДЕНИЕ: на месте целевого файла находится каталог, файл пропущен: $target" -ForegroundColor Yellow
                continue
            }

            if ($existingItem) {
                $existingLeaf = $existingItem.Name
                if (-not [string]::Equals($existingLeaf, $file.Name, [System.StringComparison]::Ordinal)) {
                    $caseHits++
                    Write-Host "ВНИМАНИЕ: имена различаются только регистром: '$($file.Name)' -> '$existingLeaf' ($target)" -ForegroundColor DarkYellow
                }
            }
            else {
                $existingLeaf = $file.Name
            }
        }

        if (-not $existingLeaf) {
            Copy-Item -LiteralPath $file.FullName -Destination $target -Force -ErrorAction Stop
            $copied++
            continue
        }

        switch ($OnConflict) {
            'Overwrite' {
                Copy-Item -LiteralPath $file.FullName -Destination $target -Force -ErrorAction Stop
                $overwritten++
            }
            'Skip' {
                $skipped++
            }
            'Rename' {
                $free = Get-FreeTargetPath -directory $targetDir -leafName $file.Name
                Copy-Item -LiteralPath $file.FullName -Destination $free -Force -ErrorAction Stop
                $renamed++
            }
        }
    }
    catch {
        $failed++
        Write-Host "ОШИБКА копирования '$($file.FullName)': $($_.Exception.Message)" -ForegroundColor Yellow
    }
}

# --- Сводка --------------------------------------------------------------------
Write-Host ''
Write-Host 'Итог:'
Write-Host "  Скопировано новых файлов : $copied"
Write-Host "  Перезаписано             : $overwritten"
Write-Host "  Пропущено                : $skipped"
Write-Host "  Переименовано            : $renamed"
Write-Host "  Конфликты-каталоги       : $dirConflicts"
Write-Host "  Коллизии регистра        : $caseHits"
Write-Host "  Ошибки копирования       : $failed"

if ($failed -gt 0) { exit 2 }
exit 0

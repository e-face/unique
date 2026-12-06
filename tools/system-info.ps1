<#
.SYNOPSIS
    Отчёт о системе: компьютер, ОС, процессор, память, диски, интерпретатор, дата и часовой пояс.

.DESCRIPTION
    Собирает сведения о системе и печатает их читаемыми подписями и значениями.
    Не требует внешних модулей и прав администратора, ничего не изменяет в системе.

    Если данные по какой-то строке получить не удалось, печатается «н/д»,
    а отчёт продолжается: одна недоступная команда не останавливает остальные.

.PARAMETER NoBanner
    Не печатать строку-заголовок отчёта.

.OUTPUTS
    Текст отчёта в стандартный поток вывода.

    Коды выхода:
      0 — успех (хотя бы одна строка данных получена);
      1 — полный провал (ни одной строки данных получить не удалось).

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File tools\system-info.ps1

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File tools\system-info.ps1 -NoBanner
#>

[CmdletBinding()]
param(
    [switch]$NoBanner
)

$ErrorActionPreference = 'Continue'

$script:okCount = 0
$script:ndCount = 0
$labelWidth = 32

function Format-Size([double]$bytes) {
    if ($bytes -le 0) { return 'н/д' }
    $units = @('Б', 'КБ', 'МБ', 'ГБ', 'ТБ', 'ПБ')
    $i = 0
    $v = $bytes
    while ($v -ge 1024 -and $i -lt ($units.Count - 1)) { $v = $v / 1024; $i++ }
    return ('{0:0.##} {1}' -f $v, $units[$i])
}

# Безопасный вызов: любая ошибка внутри блока даёт «н/д» вместо остановки отчёта.
function Get-Safe {
    param(
        [scriptblock]$Block,
        [string]$Fallback = 'н/д'
    )
    try {
        $value = & $Block
        if ($null -eq $value) { return $Fallback }
        $text = ([string]$value).Trim()
        if ($text.Length -eq 0) { return $Fallback }
        return $text
    }
    catch {
        return $Fallback
    }
}

function Add-Row {
    param(
        [string]$Label,
        [string]$Value
    )
    $text = ([string]$Value).Trim()
    if ($text.Length -eq 0) { $text = 'н/д' }
    if ($text -eq 'н/д') { $script:ndCount++ } else { $script:okCount++ }
    Write-Host ('{0,-32}: {1}' -f $Label, $text)
}

function Add-Block {
    param(
        [string]$Label,
        [string[]]$Lines
    )
    $items = @($Lines | Where-Object { -not [string]::IsNullOrWhiteSpace($_) })
    if ($items.Count -eq 0) {
        $script:ndCount++
        Write-Host ('{0,-32}: {1}' -f $Label, 'н/д')
        return
    }
    $script:okCount++
    Write-Host ('{0,-32}: {1}' -f $Label, $items[0])
    for ($i = 1; $i -lt $items.Count; $i++) {
        Write-Host ('{0,-32}  {1}' -f '', $items[$i])
    }
}

try {
    if (-not $NoBanner) {
        Write-Host ''
        Write-Host '=== Отчёт о системе ==='
        Write-Host ('Сформирован: ' + (Get-Safe { Get-Date -Format 'yyyy-MM-dd HH:mm:ss' }))
        Write-Host ''
    }

    # --- Компьютер и пользователь ------------------------------------------------
    Add-Row 'Имя компьютера' (Get-Safe { $env:COMPUTERNAME })
    Add-Row 'Пользователь' (Get-Safe {
            $domain = $env:USERDOMAIN
            if ([string]::IsNullOrWhiteSpace($domain)) { $domain = $env:USERDNSDOMAIN }
            if ([string]::IsNullOrWhiteSpace($domain)) { $env:USERNAME } else { "$domain\$env:USERNAME" }
        })

    # --- Операционная система ----------------------------------------------------
    $osInfo = $null
    try { $osInfo = Get-CimInstance -ClassName Win32_OperatingSystem -ErrorAction Stop } catch { $osInfo = $null }

    Add-Row 'Операционная система' (Get-Safe {
            if ($osInfo) { $osInfo.Caption.Trim() } else {
                (Get-ItemProperty -Path 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion' -ErrorAction Stop).ProductName
            }
        })
    Add-Row 'Версия ОС' (Get-Safe {
            if ($osInfo) { $osInfo.Version } else {
                (Get-ItemProperty -Path 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion' -ErrorAction Stop).CurrentVersion
            }
        })
    Add-Row 'Сборка ОС' (Get-Safe {
            if ($osInfo) { [string]$osInfo.BuildNumber } else {
                $cv = Get-ItemProperty -Path 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion' -ErrorAction Stop
                $ubr = 0
                if ($null -ne $cv.UBR) { $ubr = $cv.UBR }
                [string]$cv.CurrentBuild + '.' + [string]$ubr
            }
        })
    Add-Row 'Архитектура' (Get-Safe {
            $arch = $env:PROCESSOR_ARCHITECTURE
            if (-not [string]::IsNullOrWhiteSpace($env:PROCESSOR_ARCHITEW6432)) { $arch = $env:PROCESSOR_ARCHITEW6432 }
            $bits = if ([Environment]::Is64BitOperatingSystem) { 'ОС 64-разрядная' } else { 'ОС 32-разрядная' }
            "$arch, $bits"
        })

    # --- Процессор ---------------------------------------------------------------
    $cpus = @()
    try { $cpus = @(Get-CimInstance -ClassName Win32_Processor -ErrorAction Stop) } catch { $cpus = @() }

    Add-Row 'Модель процессора' (Get-Safe {
            if ($cpus.Count -gt 0) {
                ($cpus | ForEach-Object { $_.Name -replace '\s+', ' ' } | Select-Object -Unique) -join '; '
            } else { $env:PROCESSOR_IDENTIFIER }
        })
    Add-Row 'Ядра (физические)' (Get-Safe {
            if ($cpus.Count -gt 0) {
                $sum = ($cpus | Measure-Object -Property NumberOfCores -Sum).Sum
                if ($sum) { [string][int]$sum } else { 'н/д' }
            } else { 'н/д' }
        })
    Add-Row 'Потоки (логические)' (Get-Safe {
            if ($cpus.Count -gt 0) {
                $sum = ($cpus | Measure-Object -Property NumberOfLogicalProcessors -Sum).Sum
                if ($sum) { [string][int]$sum } else { $env:NUMBER_OF_PROCESSORS }
            } else { $env:NUMBER_OF_PROCESSORS }
        })

    # --- Оперативная память ------------------------------------------------------
    Add-Row 'ОЗУ всего' (Get-Safe {
            if ($osInfo -and $osInfo.TotalVisibleMemorySize) {
                Format-Size ([double]$osInfo.TotalVisibleMemorySize * 1KB)
            } else { 'н/д' }
        })
    Add-Row 'ОЗУ свободно' (Get-Safe {
            if ($osInfo -and $null -ne $osInfo.FreePhysicalMemory) {
                Format-Size ([double]$osInfo.FreePhysicalMemory * 1KB)
            } else { 'н/д' }
        })

    # --- Логические диски --------------------------------------------------------
    $diskLines = @()
    try {
        $disks = @(Get-CimInstance -ClassName Win32_LogicalDisk -Filter 'DriveType=3' -ErrorAction Stop)
    }
    catch {
        $disks = @()
    }
    if ($disks.Count -eq 0) {
        try {
            $disks = @(Get-PSDrive -PSProvider FileSystem -ErrorAction Stop |
                    Where-Object { $null -ne $_.Used -or $null -ne $_.Free } |
                    ForEach-Object {
                        [pscustomobject]@{
                            DeviceID  = $_.Name + ':'
                            Size      = $(if ($null -ne $_.Used -and $null -ne $_.Free) { [double]$_.Used + [double]$_.Free } else { $null })
                            FreeSpace = $_.Free
                        }
                    })
        }
        catch {
            $disks = @()
        }
    }
    foreach ($d in $disks) {
        $total = if ($d.Size) { Format-Size ([double]$d.Size) } else { 'н/д' }
        $free = if ($null -ne $d.FreeSpace) { Format-Size ([double]$d.FreeSpace) } else { 'н/д' }
        $diskLines += ('{0}  всего {1}, свободно {2}' -f $d.DeviceID, $total, $free)
    }
    Add-Block 'Логические диски' $diskLines

    # --- Интерпретатор -----------------------------------------------------------
    Add-Row 'Интерпретатор' (Get-Safe {
            $psv = $PSVersionTable.PSVersion
            $edition = $PSVersionTable.PSEdition
            if ([string]::IsNullOrWhiteSpace($edition)) { $edition = 'Desktop' }
            "PowerShell $psv ($edition)"
        })
    Add-Row 'Версия CLR' (Get-Safe { $PSVersionTable.CLRVersion })

    # --- Дата и часовой пояс -----------------------------------------------------
    Add-Row 'Текущая дата и время' (Get-Safe { Get-Date -Format 'yyyy-MM-dd HH:mm:ss' })
    Add-Row 'Часовой пояс' (Get-Safe {
            $tz = [System.TimeZoneInfo]::Local
            $name = $tz.DisplayName
            if ($name -match 'UTC[+-]') { return $name }
            $offset = $tz.BaseUtcOffset
            $sign = if ($offset.Ticks -lt 0) { '-' } else { '+' }
            '{0} (UTC{1}{2:00}:{3:00})' -f $name, $sign, [math]::Abs($offset.Hours), [math]::Abs($offset.Minutes)
        })

    # --- Итог --------------------------------------------------------------------
    Write-Host ''
    Write-Host ('Строк с данными: {0}, недоступно: {1}' -f $script:okCount, $script:ndCount)

    if ($script:okCount -eq 0) {
        Write-Host 'ОШИБКА: не удалось получить ни одной строки данных.' -ForegroundColor Red
        exit 1
    }
    exit 0
}
catch {
    Write-Host ''
    Write-Host ('ОШИБКА отчёта: ' + $_.Exception.Message) -ForegroundColor Red
    exit 1
}

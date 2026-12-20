<#
.SYNOPSIS
    Синхронизирует выпуск Unique на продакшен-сайт по FTP.

.DESCRIPTION
    Скрипт приводит удалённый каталог выпуска к локальному состоянию.
    Область работы — ТОЛЬКО softcraft/unique:
      * пять страниц info.php: windows/x86, windows/x64, ubuntu/x64, debian/x64, redhat/x64;
      * дистрибутивы softcraft/unique/<os>/<arch>/<major>/<minor>/*.msi|*.deb|*.rpm.

    Как сравнивается:
      * info.php — по содержимому: удалённый файл скачивается в память и сравнивается
        SHA256 с локальным (файлы маленькие), при расхождении загружается локальный;
      * дистрибутивы — по размеру: нет файла или размер другой — файл загружается.

    Что удаляется на сервере:
      * только дистрибутивы (.msi, .deb, .rpm), которых нет в локальном каталоге;
      * опустевшие после этого каталоги версий (<major>/<minor>).

    Что скрипт НЕ трогает никогда:
      * index.php и любые другие страницы, кроме пяти info.php;
      * счётчики скачиваний download.count;
      * cgi-bin, softcraft вне каталога unique, остальной сайт;
      * непустые каталоги и каталоги выше уровня версии;
      * mcp.ini и settings.ini: в выпуске их нет, скрипт их не создаёт.

    Базовый путь на сервере ищется обходом, а не угадыванием: стартовые каталоги —
    PWD (что сервер сообщает после логина), / и -RemoteRoot; в ширину до трёх уровней
    вглубь ищется каталог, в котором есть softcraft/unique (и каталог public_html,
    в котором есть softcraft). Найденные пути печатаются одной строкой, рабочим
    становится первый, и все дальнейшие FTP-операции идут уже от него. Так работает
    и тюрьма FTP-пользователя, когда абсолютный путь сайта извне не существует.
    Если обход ничего не нашёл, печатается дамп: PWD, сырой листинг верхнего уровня
    (20 строк) и одного уровня вглубь в найденных каталогах, затем «Проверка сервера
    не пройдена» и выход с кодом 1.

    Каталоги читаются сначала по MLSD (ListDirectory), при неудаче — по LIST
    (ListDirectoryDetails) с разбором Unix- и DOS-формата. Ошибка чтения печатает
    путь, код ответа и текст, а нечитаемый каталог прерывает прогон: пустым списком
    он больше не считается, иначе применение залило бы всё заново и удалило лишнее.

    Порядок работы по умолчанию: спросить пароль, подключиться, построить план,
    напечатать отчёт и спросить «Применить правки? [y/N]». Пустой ответ, n, no, н,
    нет — выход без единого изменения; y, yes, д, да — применить и напечатать итог
    по каждому действию. Если план пуст, скрипт печатает «Изменений нет, сайт
    совпадает с локальной копией.» и вопроса не задаёт. Ключ -DryRun печатает
    только план и вопроса не задаёт, ключ -Yes применяет без вопроса.

    Каждый прогон, кроме -SelfTest, начинается с этапа проверки сервера
    (Invoke-ProbeStage): он выбирает базовый путь и читает удалённое состояние,
    печатая компактный отчёт «Проверка сервера:» — базовый путь и число отвергнутых
    вариантов, формат листинга, сколько info.php и дистрибутивов видно. Если каталог
    не читается, печатается путь и код FtpStatusCode, и прогон останавливается до
    плана и без вопроса. Ключ -NoProbe этот этап пропускает: сервер уже проверен,
    нужен только план. Ключ -Probe, наоборот, печатает после отчёта подробный сырой
    листинг для разбора сложных случаев.

    FTP идёт напрямую, системный прокси игнорируется; если нужен прокси, укажите -Proxy.
    Причина: FtpWebRequest, увидев HTTP-прокси (WinINET/IE или переменные среды),
    отказывается выполнять команды PWD, LIST, CWD и падает с «Указанная команда FTP
    не поддерживается, если используется HTTP-прокси». Поэтому в начале сетевой части
    DefaultWebProxy сбрасывается в $null, а каждый FTP-запрос получает явный Proxy.
    Строка «Прокси: отключён» (или адрес) печатается перед этапом проверки сервера.

    Пароль FTP не хранится в файле и не пишется в лог: скрипт спрашивает его через
    Read-Host -AsSecureString и держит открытым текстом только в памяти процесса.

.PARAMETER Host
    FTP-сервер, по умолчанию 65.109.63.247.

.PARAMETER User
    Пользователь FTP, по умолчанию lexeralexe.

.PARAMETER RemoteRoot
    Корень сайта на сервере, по умолчанию /domains/e-face.org/public_html.
    Если он не подходит, скрипт сам пробует другие базовые пути и печатает, какой сработал.

.PARAMETER LocalRoot
    Локальная копия сайта, по умолчанию H:\WebServers\home\e-face.org\public_html.

.PARAMETER Ftps
    Явный TLS для управляющего канала и данных. По умолчанию обычный FTP, порт 21.

.PARAMETER Proxy
    Адрес прокси для FTP, например http://10.0.0.1:3128. По умолчанию пусто: FTP идёт
    напрямую, системный прокси (WinINET/IE и переменные среды) игнорируется, потому
    что с прокси FtpWebRequest отказывается выполнять команды PWD, LIST и CWD.

.PARAMETER DryRun
    Подключиться, прочитать удалённое состояние, напечатать план и ничего не менять.
    Вопрос «Применить правки? [y/N]» в этом режиме не задаётся.

.PARAMETER Yes
    Показать план и применить его без вопроса. Нужен для автоматизации и повторных
    прогонов; без этого ключа скрипт всегда спрашивает подтверждение.

.PARAMETER Probe
    Диагностика без единого изменения на сервере: печатает PrintWorkingDirectory,
    попытки SetCurrentDirectory для -RemoteRoot и альтернатив, сырые листинги MLSD и
    LIST для softcraft/unique и для одной версии, SIZE и попытку скачать info.php со
    кодом ответа FTP, и итог — какой базовый путь работает и каким форматом отдаётся
    листинг. Пароль спрашивается так же, как в обычном прогоне.

.PARAMETER NoProbe
    Пропустить этап проверки сервера и сразу печатать план. Нужен, когда сервер уже
    проверен ключом -Probe и нужен только план. Базовый путь и удалённое состояние
    скрипт вычисляет в любом случае, поэтому ошибка чтения всё равно остановит прогон.

.PARAMETER SelfTest
    Без сети: сравнить два локальных макета корня сайта тем же кодом и напечатать план.
    Нужны -SelfTestLocal и -SelfTestRemote.

.EXAMPLE
    tools\sync-site.cmd -Probe
    Покажет, видит ли сервер каталог выпуска и каким форматом отдаёт листинги.

.EXAMPLE
    tools\sync-site.cmd
    Спросит пароль FTP, построит план, спросит «Применить правки? [y/N]» и применит по «да».

.EXAMPLE
    tools\sync-site.cmd -DryRun
    Покажет план и выйдет, вопроса не будет.

.EXAMPLE
    tools\sync-site.cmd -SelfTest -SelfTestLocal ___project___\tmp\a -SelfTestRemote ___project___\tmp\b
    Проверка логики без сети на двух локальных каталогах.

.NOTES
    Каждый прогон пишет лог в %TEMP%\unique-sync-site.log (Start-Transcript), путь
    печатается первой строкой; этот файл и стоит присылать при ошибке.

    Коды возврата: 0 — успех, в том числе отказ от применения; 1 — обход не нашёл
    каталог выпуска; 2 — пароль не введён (пустой ввод), к серверу не обращались;
    5 — любая другая ошибка, текст печатается вместе с номером строки, категорией,
    типом исключения и путём лога.

    Нужен только Windows PowerShell 5.1: System.Net.FtpWebRequest, внешние FTP-клиенты
    и пакеты не требуются. Файл сохранён в UTF-8 с BOM, переводы строк CRLF.
#>
[CmdletBinding()]
param(
    [Alias('Host')]
    [string]$FtpHost = '65.109.63.247',

    [Alias('User')]
    [string]$FtpUser = 'lexeralexe',

    [string]$RemoteRoot = '/domains/e-face.org/public_html',

    [string]$LocalRoot = 'H:\WebServers\home\e-face.org\public_html',

    [switch]$Ftps,

    [string]$Proxy = '',

    [switch]$DryRun,

    [switch]$Yes,

    [switch]$Probe,

    [switch]$NoProbe,

    [switch]$SelfTest,

    [string]$SelfTestLocal = '',

    [string]$SelfTestRemote = '',

    [int]$FtpTimeoutSec = 600,

    [int]$ProgressStepPercent = 10
)

$ErrorActionPreference = 'Stop'

# ------------------------------------------------------------------ лог прогона
# Файл лога пользователь присылает, когда что-то пошло не так: в нём весь вывод.
$LogPath = Join-Path $env:TEMP 'unique-sync-site.log'
$script:TranscriptStarted = $false
try
{
    Start-Transcript -Path $LogPath -Force | Out-Null
    $script:TranscriptStarted = $true
}
catch
{
    Write-Host ('не удалось включить лог: ' + $_.Exception.Message)
    # Основной файл мог остаться занятым от прошлого прогона: пробуем свой на каждый запуск.
    $fallbackLog = Join-Path $env:TEMP ('unique-sync-site-{0}.log' -f (Get-Date -Format 'yyyyMMdd-HHmmss'))
    try
    {
        Start-Transcript -Path $fallbackLog -Force | Out-Null
        $script:TranscriptStarted = $true
        $LogPath = $fallbackLog
    }
    catch
    {
        Write-Host ('не удалось включить лог: ' + $_.Exception.Message)
    }
}
Write-Host ('Лог: ' + $LogPath)

# Всё содержательное выполнение — внутри try: любая ошибка печатается с номером
# строки, категорией и типом, а не закрывает окно консоли молча.
try
{

# ------------------------------------------------------------------ что в области работы
$UniqueDir = 'softcraft/unique'
$InfoPages = @(
    'softcraft/unique/windows/x86/info.php',
    'softcraft/unique/windows/x64/info.php',
    'softcraft/unique/ubuntu/x64/info.php',
    'softcraft/unique/debian/x64/info.php',
    'softcraft/unique/redhat/x64/info.php'
)
$PackageExt = @('.msi', '.deb', '.rpm')
# softcraft / unique / <os> / <arch> / <major> / <minor> — шесть частей пути
$VersionDirDepth = 6

# Пароль живёт только в памяти процесса: в файл и в вывод он не попадает.
$script:FtpPassword = $null
# Явный прокси для FTP; $null — идти напрямую, без системного прокси.
$script:FtpProxy = $null
# Найденный базовый путь сайта на сервере (см. Find-FtpSiteRoots).
$script:FtpBase = ''
# Последняя ошибка FTP для сообщений.
$script:LastFtpError = ''
# Формат листинга, которым сервер ответил последним: MLSD или LIST.
$script:ListingFormat = ''
# Стиль LIST: unix или dos, нужен для строки «листинг: LIST (unix)».
$script:ListStyle = ''
# Итоги обхода сервера: каталог из PWD, сколько каталогов проверено и что нашлось.
$script:ScanPwd = ''
$script:ScanVisited = 0
$script:ScanCandidates = @()

# ------------------------------------------------------------------ вспомогательное
function Get-Sha256Hex([byte[]]$Bytes)
{
    $sha = [System.Security.Cryptography.SHA256]::Create()
    try
    {
        return ([BitConverter]::ToString($sha.ComputeHash($Bytes))).Replace('-', '').ToLowerInvariant()
    }
    finally
    {
        $sha.Dispose()
    }
}

function Get-Sha256FileHex([string]$Path)
{
    $sha = [System.Security.Cryptography.SHA256]::Create()
    $stream = [System.IO.File]::OpenRead($Path)
    try
    {
        return ([BitConverter]::ToString($sha.ComputeHash($stream))).Replace('-', '').ToLowerInvariant()
    }
    finally
    {
        $stream.Dispose()
        $sha.Dispose()
    }
}

function Get-SiteState([string]$Root)
{
    # Одно и то же чтение состояния работает и для локальной копии сайта,
    # и для макета удалённой стороны в -SelfTest.
    $state = @{ Info = @{}; Packages = @{}; PackageCount = @{} }
    foreach ($rel in $InfoPages)
    {
        $full = Join-Path $Root ($rel -replace '/', '\')
        if (Test-Path -LiteralPath $full -PathType Leaf)
        {
            $state.Info[$rel] = Get-Sha256FileHex $full
        }
    }
    $uniqueFull = Join-Path $Root ($UniqueDir -replace '/', '\')
    if (Test-Path -LiteralPath $uniqueFull -PathType Container)
    {
        $uniqueRoot = (Resolve-Path -LiteralPath $uniqueFull).Path.TrimEnd('\')
        foreach ($file in @(Get-ChildItem -LiteralPath $uniqueRoot -Recurse -File -ErrorAction SilentlyContinue))
        {
            if ($PackageExt -notcontains $file.Extension.ToLowerInvariant())
            {
                continue
            }
            $rel = $UniqueDir + '/' + ($file.FullName.Substring($uniqueRoot.Length).TrimStart('\') -replace '\\', '/')
            $state.Packages[$rel] = [int64]$file.Length
            $dirRel = $rel.Substring(0, $rel.LastIndexOf('/'))
            if ($state.PackageCount.ContainsKey($dirRel))
            {
                $state.PackageCount[$dirRel] = $state.PackageCount[$dirRel] + 1
            }
            else
            {
                $state.PackageCount[$dirRel] = 1
            }
        }
    }
    return $state
}

# ------------------------------------------------------------------ FTP: пути и ошибки
function Join-FtpPath([string]$Base, [string]$RelPath)
{
    $base = $Base
    if ([string]::IsNullOrWhiteSpace($base))
    {
        $base = '/'
    }
    if (-not $base.StartsWith('/'))
    {
        $base = '/' + $base
    }
    if ($base -ne '/')
    {
        $base = $base.TrimEnd('/')
    }
    if ([string]::IsNullOrWhiteSpace($RelPath))
    {
        return $base
    }
    $rel = $RelPath.Trim('/')
    if ($base -eq '/')
    {
        return '/' + $rel
    }
    return $base + '/' + $rel
}

function Get-FtpStatusText($Response)
{
    # У части ошибок (например, при прокси) статус-описание пустое: не падаем на этом.
    if ($null -eq $Response)
    {
        return ''
    }
    $status = ''
    try
    {
        $status = $Response.StatusDescription
    }
    catch
    {
        return ''
    }
    if ($null -eq $status)
    {
        return ''
    }
    return $status.Trim()
}

function Get-FtpErrorText([System.Net.WebException]$Exception)
{
    $response = $Exception.Response
    if ($null -ne $response -and $response -is [System.Net.FtpWebResponse])
    {
        try
        {
            $status = Get-FtpStatusText $response
            $text = ('код {0} ({1}): {2}' -f [int]$response.StatusCode, $response.StatusCode, $status)
            if ([string]::IsNullOrWhiteSpace($status) -and -not [string]::IsNullOrWhiteSpace($Exception.Message))
            {
                $text = $text + ' ' + $Exception.Message
            }
        }
        finally
        {
            $response.Dispose()
        }
        return $text
    }
    return ('сеть: ' + $Exception.Message)
}

function New-FtpRequest([string]$RemotePath, [string]$Method, [int]$TimeoutSec)
{
    $uriText = 'ftp://' + $FtpHost + $RemotePath
    $request = [System.Net.FtpWebRequest]::Create($uriText)
    if ($null -eq $request)
    {
        throw ('Не удалось создать FTP-запрос для ' + $uriText + ' (проверьте -Host и настройки прокси)')
    }
    $request.Method = $Method
    # Прокси только явный: системный прокси ломает FTP-команды (PWD, LIST, CWD).
    $request.Proxy = $script:FtpProxy
    $request.Credentials = New-Object System.Net.NetworkCredential($FtpUser, $script:FtpPassword)
    $request.UseBinary = $true
    $request.UsePassive = $true
    $request.KeepAlive = $false
    $request.EnableSsl = $Ftps.IsPresent
    $request.Timeout = $TimeoutSec * 1000
    $request.ReadWriteTimeout = $TimeoutSec * 1000
    return $request
}

function Invoke-FtpCommand([string]$RemotePath, [string]$Command)
{
    # Произвольная FTP-команда (PWD, CWD <каталог>): нужна для -Probe.
    $result = @{ Ok = $false; Code = ''; Status = ''; Error = '' }
    try
    {
        $request = New-FtpRequest $RemotePath $Command 60
        $response = $request.GetResponse()
        $result.Ok = $true
        $result.Code = [int]$response.StatusCode
        $result.Status = (Get-FtpStatusText $response)
        $response.Dispose()
    }
    catch [System.Net.WebException]
    {
        $result.Error = Get-FtpErrorText $_.Exception
    }
    catch [System.ArgumentException]
    {
        $result.Error = ('команда не поддерживается: ' + $_.Exception.Message)
    }
    return $result
}

function Test-FtpDirectory([string]$RemotePath)
{
    # Каталог считается доступным, если сервер отдаёт его листинг.
    try
    {
        $request = New-FtpRequest $RemotePath ([System.Net.WebRequestMethods+Ftp]::ListDirectory) 60
        $response = $request.GetResponse()
        $response.Dispose()
        return $true
    }
    catch [System.Net.WebException]
    {
        $script:LastFtpError = Get-FtpErrorText $_.Exception
        return $false
    }
}

function Get-BasePathCandidates
{
    $list = @()
    if (-not [string]::IsNullOrWhiteSpace($RemoteRoot))
    {
        $list += $RemoteRoot
    }
    foreach ($extra in @('/public_html', 'public_html', '/domains/e-face.org/public_html', '/'))
    {
        if ($list -notcontains $extra)
        {
            $list += $extra
        }
    }
    return $list
}

function Get-FtpWorkingDirectory
{
    # PWD: в каком каталоге сервер держит пользователя после логина.
    $result = Invoke-FtpCommand '/' 'PWD'
    if (-not $result.Ok)
    {
        return ''
    }
    if ($result.Status -match '"([^"]*)"')
    {
        return $matches[1]
    }
    return ''
}

function Test-FtpSiteRoot([string]$Dir)
{
    if ([string]::IsNullOrWhiteSpace($Dir))
    {
        return $false
    }
    return (Test-FtpDirectory (Join-FtpPath $Dir $UniqueDir))
}

function Find-FtpSiteRoots
{
    # Обход сервера: стартуем с PWD, / и -RemoteRoot, идём в ширину до трёх
    # уровней вглубь и ищем каталог, в котором есть softcraft/unique.
    # Кандидатом считается и каталог public_html, в котором есть softcraft.
    # Возвращает список рабочих базовых путей (первый — самый близкий к старту).
    $queue = New-Object System.Collections.Queue
    $seen = @{}
    $found = @()
    $script:ScanVisited = 0
    $script:ScanPwd = Get-FtpWorkingDirectory
    foreach ($seed in @($script:ScanPwd, '/', $RemoteRoot))
    {
        if ([string]::IsNullOrWhiteSpace($seed))
        {
            continue
        }
        $normalized = Join-FtpPath $seed ''
        if ($seen.ContainsKey($normalized))
        {
            continue
        }
        $seen[$normalized] = $true
        $queue.Enqueue((New-Object psobject -Property @{ Path = $normalized; Depth = 0 }))
    }

    while ($queue.Count -gt 0 -and $script:ScanVisited -lt 80)
    {
        $node = $queue.Dequeue()
        $script:ScanVisited = $script:ScanVisited + 1
        if (Test-FtpSiteRoot $node.Path)
        {
            if ($found -notcontains $node.Path)
            {
                $found += $node.Path
            }
            # Внутрь найденного сайта не спускаемся: там тысячи файлов.
            continue
        }
        if ($node.Depth -ge 3)
        {
            continue
        }
        $entries = @()
        try
        {
            $entries = @(Get-FtpDirectoryEntries $node.Path)
        }
        catch
        {
            Write-Host ('  каталог не читается: {0} — {1}' -f $node.Path, $_.Exception.Message)
            continue
        }
        foreach ($entry in $entries)
        {
            if (-not $entry.IsDir)
            {
                continue
            }
            if ($entry.Name -eq '.' -or $entry.Name -eq '..')
            {
                continue
            }
            $child = Join-FtpPath $node.Path $entry.Name
            if ($seen.ContainsKey($child))
            {
                continue
            }
            $seen[$child] = $true
            if ($entry.Name -eq 'public_html' -and (Test-FtpDirectory (Join-FtpPath $child 'softcraft')) -and (Test-FtpSiteRoot $child))
            {
                if ($found -notcontains $child)
                {
                    $found += $child
                }
            }
            $queue.Enqueue((New-Object psobject -Property @{ Path = $child; Depth = ($node.Depth + 1) }))
        }
    }

    # Приоритет: сначала каталоги рядом с PWD, потом всё остальное, чтобы не взять
    # чужой сайт, если на сервере лежит несколько выпусков со softcraft/unique.
    $ordered = @()
    if (-not [string]::IsNullOrWhiteSpace($script:ScanPwd) -and $script:ScanPwd -ne '/')
    {
        foreach ($path in $found)
        {
            if ($path.StartsWith($script:ScanPwd))
            {
                $ordered += $path
            }
        }
    }
    foreach ($path in $found)
    {
        if ($ordered -notcontains $path)
        {
            $ordered += $path
        }
    }

    $script:ScanCandidates = $ordered
    return $ordered
}

function Write-FtpRawHead([string]$RemotePath, [int]$Lines)
{
    $raw = Get-FtpListingRaw $RemotePath ([System.Net.WebRequestMethods+Ftp]::ListDirectory)
    if (-not $raw.Ok)
    {
        $raw = Get-FtpListingRaw $RemotePath ([System.Net.WebRequestMethods+Ftp]::ListDirectoryDetails)
    }
    if (-not $raw.Ok)
    {
        Write-Host ('      ошибка листинга: ' + $raw.Error)
        return
    }
    $text = @($raw.Text -split "`r?`n" | Where-Object { -not [string]::IsNullOrWhiteSpace($_) })
    if ($text.Count -eq 0)
    {
        Write-Host '      (пусто)'
        return
    }
    foreach ($line in ($text | Select-Object -First $Lines))
    {
        Write-Host ('      | ' + $line)
    }
}

function Invoke-BasePathDump
{
    # Полная картина за один прогон: где мы, что видно наверху и на уровень ниже.
    Write-Host '  Диагностика обхода:'
    $pwd = $script:ScanPwd
    if ([string]::IsNullOrWhiteSpace($pwd))
    {
        $pwd = 'не сообщён'
    }
    Write-Host ('    PWD: {0}' -f $pwd)
    Write-Host ('    текущий каталог: {0}' -f $pwd)
    Write-Host ('    каталогов проверено: {0}' -f $script:ScanVisited)
    Write-Host '    листинг верхнего уровня (первые 20 строк):'
    Write-FtpRawHead '/' 20

    if (-not [string]::IsNullOrWhiteSpace($pwd) -and $pwd -ne '/' -and $pwd -ne 'не сообщён')
    {
        Write-Host ('    листинг PWD {0} (первые 20 строк):' -f $pwd)
        Write-FtpRawHead $pwd 20
    }

    $dirs = @()
    try
    {
        $dirs = @(Get-FtpDirectoryEntries '/' | Where-Object { $_.IsDir -and $_.Name -ne '.' -and $_.Name -ne '..' } | Select-Object -First 5)
    }
    catch
    {
        Write-Host ('    разбор верхнего уровня не удался: ' + $_.Exception.Message)
    }
    foreach ($dir in $dirs)
    {
        $child = Join-FtpPath '/' $dir.Name
        Write-Host ('    один уровень вглубь {0} (первые 10 строк):' -f $child)
        Write-FtpRawHead $child 10
    }
}

# ------------------------------------------------------------------ FTP: чтение
function Get-FtpListingRaw([string]$RemotePath, [string]$Method)
{
    $result = @{ Ok = $false; Text = ''; Error = '' }
    try
    {
        $request = New-FtpRequest $RemotePath $Method 60
        $response = $request.GetResponse()
        $stream = $response.GetResponseStream()
        $reader = New-Object System.IO.StreamReader($stream)
        $result.Text = $reader.ReadToEnd()
        $reader.Dispose()
        $response.Dispose()
        $result.Ok = $true
    }
    catch [System.Net.WebException]
    {
        $result.Error = Get-FtpErrorText $_.Exception
    }
    return $result
}

function ConvertFrom-MlsdLines([string[]]$Lines)
{
    # MLSD: "type=file;size=1234;modify=20261210232200; имя с пробелами"
    $items = @()
    foreach ($line in $Lines)
    {
        if ([string]::IsNullOrWhiteSpace($line))
        {
            continue
        }
        $split = $line.IndexOf('; ')
        if ($split -lt 1)
        {
            continue
        }
        $facts = $line.Substring(0, $split)
        $name = $line.Substring($split + 2).Trim()
        if ($name -eq '.' -or $name -eq '..')
        {
            continue
        }
        $isDir = $false
        if ($facts -match 'type=(cdir|pdir)')
        {
            continue
        }
        if ($facts -match 'type=dir')
        {
            $isDir = $true
        }
        $size = [int64]0
        if ($facts -match 'size=(\d+)')
        {
            $size = [int64]$matches[1]
        }
        $items += New-Object psobject -Property @{ Name = $name; IsDir = $isDir; Size = $size }
    }
    return $items
}

function ConvertFrom-ListLines([string[]]$Lines)
{
    # Unix: "-rw-r--r--   1 owner group   123456 Dec 10 23:22 имя с пробелами"
    # DOS:  "12-10-26  11:22PM            123456 имя"
    $items = @()
    foreach ($line in $Lines)
    {
        if ([string]::IsNullOrWhiteSpace($line))
        {
            continue
        }
        if ($line -match '^total\s+\d+')
        {
            continue
        }
        $isDir = $false
        $size = [int64]0
        $name = ''
        if ($line -match '^([\-dlbcps])(\S{8,10})\s+\d+\s+\S+\s+\S+\s+(\d+)\s+\S{3}\s+\d{1,2}\s+(?:\d{1,2}:\d{2}(?::\d{2})?|\d{4})\s+(.+)$')
        {
            $script:ListStyle = 'unix'
            $isDir = ($matches[1] -eq 'd')
            $size = [int64]$matches[3]
            $name = $matches[4]
        }
        elseif ($line -match '^(\d{2}-\d{2}-\d{2,4})\s+(\S+\s?[AP]M)\s+(<DIR>|\d+)\s+(.+)$')
        {
            $script:ListStyle = 'dos'
            $isDir = ($matches[3] -eq '<DIR>')
            if (-not $isDir)
            {
                $size = [int64]$matches[3]
            }
            $name = $matches[4]
        }
        else
        {
            continue
        }
        $name = $name.Trim()
        if ($name -eq '.' -or $name -eq '..')
        {
            continue
        }
        $items += New-Object psobject -Property @{ Name = $name; IsDir = $isDir; Size = $size }
    }
    return $items
}

function Get-FtpDirectoryEntries([string]$RemotePath)
{
    # MLSD первым: у него машинный формат. Не разобрали строки — пробуем LIST.
    $errors = @()
    $mlsd = Get-FtpListingRaw $RemotePath ([System.Net.WebRequestMethods+Ftp]::ListDirectory)
    if ($mlsd.Ok)
    {
        $entries = @(ConvertFrom-MlsdLines ($mlsd.Text -split "`r?`n"))
        if ($entries.Count -gt 0 -or [string]::IsNullOrWhiteSpace($mlsd.Text))
        {
            $script:ListingFormat = 'MLSD'
            return $entries
        }
        $errors += ('MLSD не разобран: ' + $RemotePath)
    }
    else
    {
        $errors += ('MLSD: ' + $mlsd.Error)
    }

    $list = Get-FtpListingRaw $RemotePath ([System.Net.WebRequestMethods+Ftp]::ListDirectoryDetails)
    if ($list.Ok)
    {
        $entries = @(ConvertFrom-ListLines ($list.Text -split "`r?`n"))
        if ($entries.Count -gt 0 -or [string]::IsNullOrWhiteSpace($list.Text))
        {
            $script:ListingFormat = 'LIST'
            return $entries
        }
        $errors += ('LIST не разобран: ' + $RemotePath)
    }
    else
    {
        $errors += ('LIST: ' + $list.Error)
    }

    throw ('Не удалось прочитать каталог ' + $RemotePath + ": " + ($errors -join '; '))
}

function Get-FtpFileBytes([string]$RemotePath)
{
    # Возвращает @{ Ok; Bytes; Error; Code }. Отсутствие файла (550) — это не сбой,
    # остальные ошибки вызывающая сторона обязана показать.
    $result = @{ Ok = $false; Bytes = $null; Error = ''; Code = -1 }
    try
    {
        $request = New-FtpRequest $RemotePath ([System.Net.WebRequestMethods+Ftp]::DownloadFile) 120
        $response = $request.GetResponse()
        $result.Code = [int]$response.StatusCode
        $stream = $response.GetResponseStream()
        $buffer = New-Object System.IO.MemoryStream
        $stream.CopyTo($buffer)
        $stream.Dispose()
        $response.Dispose()
        $result.Bytes = $buffer.ToArray()
        $result.Ok = $true
    }
    catch [System.Net.WebException]
    {
        $response = $_.Exception.Response
        if ($null -ne $response -and $response -is [System.Net.FtpWebResponse])
        {
            $result.Code = [int]$response.StatusCode
        }
        $result.Error = Get-FtpErrorText $_.Exception
    }
    return $result
}

function Get-FtpFileSize([string]$RemotePath)
{
    $result = @{ Ok = $false; Size = [int64]0; Error = ''; Code = -1 }
    try
    {
        $request = New-FtpRequest $RemotePath ([System.Net.WebRequestMethods+Ftp]::GetFileSize) 60
        $response = $request.GetResponse()
        $reader = New-Object System.IO.StreamReader($response.GetResponseStream())
        $text = $reader.ReadToEnd()
        $reader.Dispose()
        $result.Code = [int]$response.StatusCode
        $response.Dispose()
        $result.Size = [int64]$text.Trim()
        $result.Ok = $true
    }
    catch [System.Net.WebException]
    {
        $response = $_.Exception.Response
        if ($null -ne $response -and $response -is [System.Net.FtpWebResponse])
        {
            $result.Code = [int]$response.StatusCode
        }
        $result.Error = Get-FtpErrorText $_.Exception
    }
    return $result
}

function Add-RemotePackages([string]$RemoteDir, [string]$RelDir, [hashtable]$State, [int]$Depth)
{
    if ($Depth -gt 8)
    {
        return
    }
    foreach ($entry in @(Get-FtpDirectoryEntries $RemoteDir))
    {
        $childRel = $RelDir + '/' + $entry.Name
        if ($entry.IsDir)
        {
            Add-RemotePackages -RemoteDir (Join-FtpPath $RemoteDir $entry.Name) -RelDir $childRel -State $State -Depth ($Depth + 1)
            continue
        }
        $ext = [System.IO.Path]::GetExtension($entry.Name).ToLowerInvariant()
        if ($PackageExt -notcontains $ext)
        {
            continue
        }
        $State.Packages[$childRel] = [int64]$entry.Size
        if ($State.PackageCount.ContainsKey($RelDir))
        {
            $State.PackageCount[$RelDir] = $State.PackageCount[$RelDir] + 1
        }
        else
        {
            $State.PackageCount[$RelDir] = 1
        }
    }
}

function Get-RemoteState
{
    $state = @{ Info = @{}; Packages = @{}; PackageCount = @{} }
    foreach ($rel in $InfoPages)
    {
        $remote = Join-FtpPath $script:FtpBase $rel
        $download = Get-FtpFileBytes $remote
        if ($download.Ok)
        {
            $state.Info[$rel] = Get-Sha256Hex $download.Bytes
            continue
        }
        if ($download.Code -eq 550)
        {
            Write-Host ("  info.php на сервере нет: {0} ({1})" -f $rel, $download.Error)
            continue
        }
        throw ('Не удалось прочитать ' + $remote + ': ' + $download.Error)
    }
    $uniqueRemote = Join-FtpPath $script:FtpBase $UniqueDir
    Add-RemotePackages -RemoteDir $uniqueRemote -RelDir $UniqueDir -State $state -Depth 2
    return $state
}

# ------------------------------------------------------------------ FTP: запись
function Ensure-FtpDirectory([string]$RemoteDir)
{
    # Каталог версии мог ещё не существовать: создаём цепочку от базового пути.
    $base = $script:FtpBase
    if ([string]::IsNullOrWhiteSpace($base))
    {
        $base = '/'
    }
    $rel = $RemoteDir
    if ($rel.StartsWith($base))
    {
        $rel = $rel.Substring($base.Length)
    }
    $parts = @($rel.Trim('/') -split '/')
    $path = $base.TrimEnd('/')
    foreach ($part in $parts)
    {
        if ([string]::IsNullOrWhiteSpace($part))
        {
            continue
        }
        $path = Join-FtpPath $path $part
        if (-not (Test-FtpDirectory $path))
        {
            try
            {
                $request = New-FtpRequest $path ([System.Net.WebRequestMethods+Ftp]::MakeDirectory) 60
                $response = $request.GetResponse()
                $response.Dispose()
            }
            catch [System.Net.WebException]
            {
                $text = Get-FtpErrorText $_.Exception
                if ($text -notmatch 'код 550')
                {
                    throw ('Не удалось создать каталог ' + $path + ': ' + $text)
                }
            }
        }
    }
}

function Send-FtpFile([string]$RelPath, [int64]$Size)
{
    $local = Join-Path $LocalRoot ($RelPath -replace '/', '\')
    $remote = Join-FtpPath $script:FtpBase $RelPath
    Ensure-FtpDirectory ($remote.Substring(0, $remote.LastIndexOf('/')))
    Write-Host ("  начало:  {0} ({1:N0} байт)" -f $RelPath, $Size)
    $request = New-FtpRequest $remote ([System.Net.WebRequestMethods+Ftp]::UploadFile) $FtpTimeoutSec
    $request.ContentLength = $Size
    $input = [System.IO.File]::OpenRead($local)
    $output = $request.GetRequestStream()
    $buffer = New-Object byte[] 1048576
    $sent = [int64]0
    $mark = [int64]($Size * $ProgressStepPercent / 100)
    if ($mark -lt 1)
    {
        $mark = 1
    }
    try
    {
        while (($read = $input.Read($buffer, 0, $buffer.Length)) -gt 0)
        {
            $output.Write($buffer, 0, $read)
            $sent += $read
            if ($ProgressStepPercent -gt 0 -and $sent -ge $mark -and $sent -lt $Size)
            {
                Write-Host ("    {0,3}%  {1:N0} из {2:N0}" -f ([int]($sent * 100 / $Size)), $sent, $Size)
                $mark = $sent + [int64]($Size * $ProgressStepPercent / 100)
            }
        }
    }
    finally
    {
        $output.Dispose()
        $input.Dispose()
    }
    $response = $request.GetResponse()
    $response.Dispose()
    Write-Host ("  готово:  {0} ({1:N0} байт загружено)" -f $RelPath, $sent)
}

function Remove-FtpFile([string]$RelPath)
{
    $remote = Join-FtpPath $script:FtpBase $RelPath
    Write-Host ("  удаление: {0}" -f $RelPath)
    try
    {
        $request = New-FtpRequest $remote ([System.Net.WebRequestMethods+Ftp]::DeleteFile) 60
        $response = $request.GetResponse()
        $response.Dispose()
    }
    catch [System.Net.WebException]
    {
        throw ('Не удалось удалить ' + $remote + ': ' + (Get-FtpErrorText $_.Exception))
    }
    Write-Host ("  удалено:  {0}" -f $RelPath)
}

function Remove-FtpDirectory([string]$RelDir)
{
    $remote = Join-FtpPath $script:FtpBase $RelDir
    Write-Host ("  каталог:  {0}" -f $RelDir)
    try
    {
        $request = New-FtpRequest $remote ([System.Net.WebRequestMethods+Ftp]::RemoveDirectory) 60
        $response = $request.GetResponse()
        $response.Dispose()
    }
    catch [System.Net.WebException]
    {
        throw ('Не удалось снять каталог ' + $remote + ': ' + (Get-FtpErrorText $_.Exception))
    }
    Write-Host ("  снят:     {0}" -f $RelDir)
}

# ------------------------------------------------------------------ план
function Compare-SiteState($Local, $Remote)
{
    $plan = @{ Upload = @(); Update = @(); Delete = @(); RemoveDir = @() }

    foreach ($rel in $InfoPages)
    {
        if (-not $Local.Info.ContainsKey($rel))
        {
            continue
        }
        if (-not $Remote.Info.ContainsKey($rel))
        {
            $plan.Upload += New-Object psobject -Property @{ Path = $rel; Kind = 'info'; Size = [int64]0 }
        }
        elseif ($Local.Info[$rel] -ne $Remote.Info[$rel])
        {
            $plan.Update += New-Object psobject -Property @{ Path = $rel; Kind = 'info'; Size = [int64]0 }
        }
    }

    foreach ($rel in @($Local.Packages.Keys))
    {
        if (-not $Remote.Packages.ContainsKey($rel))
        {
            $plan.Upload += New-Object psobject -Property @{ Path = $rel; Kind = 'package'; Size = $Local.Packages[$rel] }
        }
        elseif ($Remote.Packages[$rel] -ne $Local.Packages[$rel])
        {
            $plan.Update += New-Object psobject -Property @{ Path = $rel; Kind = 'package'; Size = $Local.Packages[$rel]; RemoteSize = $Remote.Packages[$rel] }
        }
    }

    $deleted = @{}
    foreach ($rel in @($Remote.Packages.Keys))
    {
        if ($Local.Packages.ContainsKey($rel))
        {
            continue
        }
        $plan.Delete += New-Object psobject -Property @{ Path = $rel; Kind = 'package'; Size = $Remote.Packages[$rel] }
        $deleted[$rel] = $true
    }

    # Каталог версии снимается только если в нём были одни удаляемые пакеты и он опустел.
    foreach ($dirRel in @($Remote.PackageCount.Keys))
    {
        if (($dirRel -split '/').Count -ne $VersionDirDepth)
        {
            continue
        }
        $remaining = 0
        $removedHere = 0
        foreach ($rel in @($Remote.Packages.Keys))
        {
            if (-not $rel.StartsWith($dirRel + '/'))
            {
                continue
            }
            if ($deleted.ContainsKey($rel))
            {
                $removedHere = $removedHere + 1
            }
            else
            {
                $remaining = $remaining + 1
            }
        }
        if ($remaining -eq 0 -and $removedHere -gt 0)
        {
            $plan.RemoveDir += $dirRel
        }
    }

    return $plan
}

function Test-PlanScope($Plan)
{
    $prefix = $UniqueDir + '/'
    foreach ($item in @(@($Plan.Upload) + @($Plan.Update) + @($Plan.Delete)))
    {
        if (-not $item.Path.StartsWith($prefix))
        {
            throw ('Вне области синхронизации: ' + $item.Path)
        }
        if ($item.Kind -eq 'info' -and $InfoPages -notcontains $item.Path)
        {
            throw ('Не та страница info.php: ' + $item.Path)
        }
        if ($item.Kind -eq 'package')
        {
            $ext = [System.IO.Path]::GetExtension($item.Path).ToLowerInvariant()
            if ($PackageExt -notcontains $ext)
            {
                throw ('Не дистрибутив: ' + $item.Path)
            }
        }
    }
    foreach ($dirRel in @($Plan.RemoveDir))
    {
        if (-not $dirRel.StartsWith($prefix))
        {
            throw ('Вне области синхронизации: ' + $dirRel)
        }
    }
}

function Write-Plan($Plan)
{
    $total = $Plan.Upload.Count + $Plan.Update.Count + $Plan.Delete.Count + $Plan.RemoveDir.Count
    Write-Host ''
    if ($total -eq 0)
    {
        Write-Host 'Изменений нет, сайт совпадает с локальной копией.'
        return
    }
    Write-Host 'План синхронизации:'
    foreach ($item in $Plan.Upload)
    {
        if ($item.Kind -eq 'info')
        {
            Write-Host ("  [загрузить] {0}  (info.php, на сервере нет)" -f $item.Path)
        }
        else
        {
            Write-Host ("  [загрузить] {0}  ({1:N0} байт, на сервере нет)" -f $item.Path, $item.Size)
        }
    }
    foreach ($item in $Plan.Update)
    {
        if ($item.Kind -eq 'info')
        {
            Write-Host ("  [обновить]  {0}  (info.php, содержимое другое)" -f $item.Path)
        }
        else
        {
            Write-Host ("  [обновить]  {0}  (размер {1:N0} вместо {2:N0})" -f $item.Path, $item.Size, $item.RemoteSize)
        }
    }
    foreach ($item in $Plan.Delete)
    {
        Write-Host ("  [удалить]   {0}  ({1:N0} байт, локально такого нет)" -f $item.Path, $item.Size)
    }
    foreach ($dirRel in $Plan.RemoveDir)
    {
        Write-Host ("  [удалить каталог] {0}/  (опустеет)" -f $dirRel)
    }
    Write-Host ''
    Write-Host ("Итого: загрузить {0}, обновить {1}, удалить файлов {2}, каталогов {3}" -f $Plan.Upload.Count, $Plan.Update.Count, $Plan.Delete.Count, $Plan.RemoveDir.Count)
}

function Get-PlanTotal($Plan)
{
    return ($Plan.Upload.Count + $Plan.Update.Count + $Plan.Delete.Count + $Plan.RemoveDir.Count)
}

function Confirm-ApplyPlan
{
    # Read-Host работает и с перенаправлённым stdin: echo y | powershell -File ...
    $answer = Read-Host 'Применить правки? [y/N]'
    if ($null -eq $answer)
    {
        return $false
    }
    $normalized = $answer.Trim().ToLowerInvariant()
    if ($normalized -eq 'y' -or $normalized -eq 'yes' -or $normalized -eq 'д' -or $normalized -eq 'да')
    {
        return $true
    }
    # Пустой ответ, n, no, н, нет и всё остальное — отказ.
    return $false
}

function Invoke-Plan($Plan)
{
    foreach ($item in $Plan.Upload)
    {
        Send-FtpFile $item.Path $item.Size
    }
    foreach ($item in $Plan.Update)
    {
        if ($item.Kind -eq 'package')
        {
            Send-FtpFile $item.Path $item.Size
        }
        else
        {
            $local = Join-Path $LocalRoot ($item.Path -replace '/', '\')
            Send-FtpFile $item.Path ([int64](Get-Item -LiteralPath $local).Length)
        }
    }
    foreach ($item in $Plan.Delete)
    {
        Remove-FtpFile $item.Path
    }
    foreach ($dirRel in $Plan.RemoveDir)
    {
        Remove-FtpDirectory $dirRel
    }
}

# ------------------------------------------------------------------ этап проверки сервера
function Get-ListingFormatName
{
    if ([string]::IsNullOrWhiteSpace($script:ListingFormat))
    {
        return 'не определён'
    }
    if ($script:ListingFormat -eq 'MLSD')
    {
        return 'MLSD'
    }
    $style = $script:ListStyle
    if ([string]::IsNullOrWhiteSpace($style))
    {
        $style = 'unix'
    }
    return ('LIST ({0})' -f $style)
}

function Invoke-ProbeStage
{
    # Предварительный этап любого сетевого прогона и первая часть -Probe: выбирает
    # базовый путь, читает удалённое состояние и печатает компактный отчёт.
    # Возвращает состояние сервера; при нечитаемом каталоге бросает исключение,
    # и тогда план не строится и вопрос не задаётся.
    Write-Host 'Проверка сервера:'
    $roots = @(Find-FtpSiteRoots)
    $pwdText = $script:ScanPwd
    if ([string]::IsNullOrWhiteSpace($pwdText))
    {
        $pwdText = 'не сообщён'
    }
    Write-Host ('  PWD: {0}' -f $pwdText)
    if ($roots.Count -eq 0)
    {
        Write-Host ('  найдено путей: 0  (обход: каталогов проверено {0})' -f $script:ScanVisited)
        Invoke-BasePathDump
        throw ('обход не нашёл каталога ' + $UniqueDir + ' ни в PWD, ни в / до трёх уровней вглубь')
    }
    $shown = @($roots | Select-Object -First 5)
    Write-Host ('  найдено путей: {0}  (обход: каталогов проверено {1})' -f $roots.Count, $script:ScanVisited)
    Write-Host ('  кандидаты: {0}' -f ($shown -join '; '))
    $script:FtpBase = $roots[0]
    Write-Host ('  базовый путь: {0}' -f $script:FtpBase)
    try
    {
        $state = Get-RemoteState
    }
    catch
    {
        Invoke-BasePathDump
        throw
    }
    Write-Host ('  листинг: {0}' -f (Get-ListingFormatName))
    Write-Host ('  info.php на сервере: {0} из {1}' -f $state.Info.Count, $InfoPages.Count)
    Write-Host ('  дистрибутивов на сервере: {0}' -f $state.Packages.Count)
    $dirs = @($state.PackageCount.Keys | Sort-Object)
    $prefix = $UniqueDir + '/'
    if ($dirs.Count -eq 0)
    {
        Write-Host '  каталогов версий: нет'
    }
    elseif ($dirs.Count -le 8)
    {
        $parts = @()
        foreach ($dirRel in $dirs)
        {
            $short = $dirRel
            if ($short.StartsWith($prefix))
            {
                $short = $short.Substring($prefix.Length)
            }
            $parts += ('{0} ({1})' -f $short, $state.PackageCount[$dirRel])
        }
        Write-Host ('  по каталогам: {0}' -f ($parts -join '; '))
    }
    else
    {
        Write-Host ('  каталогов версий: {0}' -f $dirs.Count)
    }
    return $state
}

# ------------------------------------------------------------------ -Probe: диагностика
function Write-RawListing([string]$Title, [string]$RemotePath)
{
    Write-Host ''
    Write-Host ("  {0} для {1}:" -f $Title, $RemotePath)
    $raw = Get-FtpListingRaw $RemotePath ([System.Net.WebRequestMethods+Ftp]::ListDirectory)
    if ($raw.Ok)
    {
        $lines = @($raw.Text -split "`r?`n")
        if ($lines.Count -eq 0 -or [string]::IsNullOrWhiteSpace($raw.Text))
        {
            Write-Host '    (пусто)'
        }
        else
        {
            foreach ($line in $lines)
            {
                if ([string]::IsNullOrWhiteSpace($line))
                {
                    continue
                }
                Write-Host ('    | ' + $line)
            }
        }
    }
    else
    {
        Write-Host ('    ошибка: ' + $raw.Error)
    }

    Write-Host ("  LIST (ListDirectoryDetails) для {0}:" -f $RemotePath)
    $list = Get-FtpListingRaw $RemotePath ([System.Net.WebRequestMethods+Ftp]::ListDirectoryDetails)
    if ($list.Ok)
    {
        $lines = @($list.Text -split "`r?`n")
        if ($lines.Count -eq 0 -or [string]::IsNullOrWhiteSpace($list.Text))
        {
            Write-Host '    (пусто)'
        }
        else
        {
            foreach ($line in $lines)
            {
                if ([string]::IsNullOrWhiteSpace($line))
                {
                    continue
                }
                Write-Host ('    | ' + $line)
            }
        }
    }
    else
    {
        Write-Host ('    ошибка: ' + $list.Error)
    }
}

function Invoke-Probe
{
    $candidates = @(Get-BasePathCandidates)
    Write-Host '=== Probe: подробная диагностика, ничего не меняется ==='
    Write-Host ("Сервер: {0}, пользователь {1}" -f $FtpHost, $FtpUser)
    Write-Host ''
    # Тот же этап, что и в обычном прогоне: отчёт о базовом пути и состоянии.
    try
    {
        $null = Invoke-ProbeStage
    }
    catch
    {
        Write-Host ('  этап проверки не пройден: ' + $_.Exception.Message)
    }
    Write-Host ''

    Write-Host '1) PrintWorkingDirectory (PWD):'
    $pwd = Invoke-FtpCommand '/' 'PWD'
    if ($pwd.Ok)
    {
        Write-Host ('    код {0}: {1}' -f $pwd.Code, $pwd.Status)
    }
    else
    {
        Write-Host ('    PWD не выполнен: ' + $pwd.Error)
    }
    Write-Host ''

    Write-Host '2) SetCurrentDirectory (CWD) по кандидатам:'
    $working = ''
    foreach ($candidate in $candidates)
    {
        $cwd = Invoke-FtpCommand '/' ('CWD ' + $candidate)
        if ($cwd.Ok)
        {
            $check = Test-FtpPathForProbe (Join-FtpPath $candidate $UniqueDir)
            if ($check -and $working -eq '')
            {
                $working = $candidate
            }
            $uniqueNote = 'нет, ' + $script:LastFtpError
            if ($check)
            {
                $uniqueNote = 'есть'
            }
            Write-Host ('    CWD {0} — код {1}: {2}   softcraft/unique: {3}' -f $candidate, $cwd.Code, $cwd.Status, $uniqueNote)
        }
        else
        {
            Write-Host ('    CWD {0} — не удался: {1}' -f $candidate, $cwd.Error)
        }
    }
    Write-Host ''

    Write-Host '3) Сырые листинги:'
    $baseForLists = $script:FtpBase
    if ([string]::IsNullOrWhiteSpace($baseForLists))
    {
        $baseForLists = $working
    }
    if ([string]::IsNullOrWhiteSpace($baseForLists))
    {
        $baseForLists = $RemoteRoot
    }
    $uniquePath = Join-FtpPath $baseForLists $UniqueDir
    $versionPath = Join-FtpPath $uniquePath 'windows/x64/0/5'
    Write-RawListing 'MLSD' $uniquePath
    Write-RawListing 'MLSD' $versionPath
    Write-Host ''

    Write-Host '4) info.php (SIZE и скачивание):'
    $infoPath = Join-FtpPath $uniquePath 'windows/x86/info.php'
    $size = Get-FtpFileSize $infoPath
    if ($size.Ok)
    {
        Write-Host ('    SIZE {0} — код {1}, размер {2}' -f $infoPath, $size.Code, $size.Size)
    }
    else
    {
        Write-Host ('    SIZE {0} — ошибка: {1}' -f $infoPath, $size.Error)
    }
    $download = Get-FtpFileBytes $infoPath
    if ($download.Ok)
    {
        Write-Host ('    GET  {0} — код {1}, получено {2} байт, SHA256 {3}' -f $infoPath, $download.Code, $download.Bytes.Length, (Get-Sha256Hex $download.Bytes))
    }
    else
    {
        Write-Host ('    GET  {0} — ошибка: {1}' -f $infoPath, $download.Error)
    }
    Write-Host ''

    Write-Host '5) Разбор листинга каталога выпуска:'
    if ([string]::IsNullOrWhiteSpace($script:FtpBase))
    {
        $script:FtpBase = $baseForLists
    }
    try
    {
        $entries = @(Get-FtpDirectoryEntries $uniquePath)
        Write-Host ('    формат {0}, разобрано записей: {1}' -f $script:ListingFormat, $entries.Count)
        foreach ($entry in $entries)
        {
            $kind = 'файл'
            if ($entry.IsDir)
            {
                $kind = 'каталог'
            }
            Write-Host ('    {0,-8} {1,12}  {2}' -f $kind, $entry.Size, $entry.Name)
        }
    }
    catch
    {
        Write-Host ('    ошибка разбора: ' + $_.Exception.Message)
    }
    Write-Host ''

    Write-Host 'Итог:'
    if ([string]::IsNullOrWhiteSpace($working))
    {
        Write-Host '  рабочий базовый путь не найден: ни один кандидат не открыл softcraft/unique.'
    }
    else
    {
        Write-Host ('  рабочий базовый путь: {0}   (для -RemoteRoot это значит: {0})' -f $working)
        Write-Host ('  запускайте так: tools\sync-site.cmd -RemoteRoot "{0}"' -f $working)
    }
    if ([string]::IsNullOrWhiteSpace($script:ListingFormat))
    {
        Write-Host '  формат листинга: не определён.'
    }
    else
    {
        Write-Host ('  формат листинга: {0}' -f $script:ListingFormat)
    }
}

function Test-FtpPathForProbe([string]$RemotePath)
{
    return (Test-FtpDirectory $RemotePath)
}

# ------------------------------------------------------------------ -SelfTest: без сети
if ($SelfTest)
{
    if ([string]::IsNullOrWhiteSpace($SelfTestLocal) -or [string]::IsNullOrWhiteSpace($SelfTestRemote))
    {
        throw 'Для -SelfTest нужны -SelfTestLocal <каталог> и -SelfTestRemote <каталог>: два макета корня сайта.'
    }
    Write-Host 'SelfTest: сеть не используется, сравниваются два локальных макета.'
    Write-Host ("  локальный макет: {0}" -f $SelfTestLocal)
    Write-Host ("  макет сервера:   {0}" -f $SelfTestRemote)
    $localState = Get-SiteState $SelfTestLocal
    $remoteState = Get-SiteState $SelfTestRemote
    $plan = Compare-SiteState $localState $remoteState
    Test-PlanScope $plan
    Write-Plan $plan
    Write-Host 'Файлы вне области синхронизации (index.php, download.count, cgi-bin и прочее) в план не попали: проверено Test-PlanScope.'
    $total = Get-PlanTotal $plan
    if ($DryRun)
    {
        Write-Host 'DryRun: вопрос не задаётся, изменений нет.'
        exit 0
    }
    if ($total -eq 0)
    {
        exit 0
    }
    $apply = $Yes.IsPresent
    if (-not $apply)
    {
        $apply = Confirm-ApplyPlan
    }
    if (-not $apply)
    {
        Write-Host 'SelfTest: правки отменены, ничего не изменено.'
        exit 0
    }
    Write-Host 'SelfTest: применение подтверждено, но сети нет — ни один файл не загружен и не удалён.'
    exit 0
}

# ------------------------------------------------------------------ пароль
try
{
    if ([Console]::IsInputRedirected)
    {
        # stdin перенаправлен: Read-Host в этом случае ждёт консоль и молчит.
        Write-Host ("Пароль FTP для {0}@{1} (из stdin)" -f $FtpUser, $FtpHost)
        $plain = [Console]::In.ReadLine()
        $secure = New-Object System.Security.SecureString
        if (-not [string]::IsNullOrEmpty($plain))
        {
            foreach ($ch in $plain.ToCharArray())
            {
                $secure.AppendChar($ch)
            }
        }
        $plain = $null
    }
    else
    {
        $secure = Read-Host -Prompt ("Пароль FTP для {0}@{1}" -f $FtpUser, $FtpHost) -AsSecureString
    }
}
catch
{
    Write-Host ('Ввод пароля недоступен: ' + $_.Exception.Message)
    Write-Host 'Пароль не введён, выход без изменений.'
    exit 2
}
if ($null -eq $secure -or $secure.Length -eq 0)
{
    Write-Host 'Пароль не введён, выход без изменений.'
    exit 2
}
$bstr = [System.Runtime.InteropServices.Marshal]::SecureStringToBSTR($secure)
try
{
    $script:FtpPassword = [System.Runtime.InteropServices.Marshal]::PtrToStringBSTR($bstr)
}
finally
{
    [System.Runtime.InteropServices.Marshal]::ZeroFreeBSTR($bstr)
}
if ([string]::IsNullOrEmpty($script:FtpPassword))
{
    Write-Host 'Пароль не введён, выход без изменений.'
    exit 2
}
# Только длина: сам пароль в лог не попадает.
Write-Host ('Пароль получен: {0} символов' -f $script:FtpPassword.Length)

# ------------------------------------------------------------------ прокси
# FtpWebRequest иначе берёт системный HTTP-прокси и отказывается выполнять FTP-команды.
[System.Net.WebRequest]::DefaultWebProxy = $null
$proxyText = 'отключён'
if (-not [string]::IsNullOrWhiteSpace($Proxy))
{
    $script:FtpProxy = New-Object System.Net.WebProxy $Proxy
    [System.Net.WebRequest]::DefaultWebProxy = $script:FtpProxy
    $proxyText = $Proxy
}
Write-Host ('Прокси: ' + $proxyText)

$mode = 'FTP (порт 21)'
if ($Ftps)
{
    $mode = 'FTPS (явный TLS)'
}
Write-Host ("Сервер: {0}, пользователь {1}, режим {2}" -f $FtpHost, $FtpUser, $mode)

# ------------------------------------------------------------------ -Probe: подробно
if ($Probe)
{
    Invoke-Probe
    exit 0
}

# ------------------------------------------------------------------ рабочий прогон
Write-Host ("Локальная копия: {0}" -f $LocalRoot)

$localState = Get-SiteState $LocalRoot
if ($localState.Packages.Count -eq 0 -and $localState.Info.Count -eq 0)
{
    throw ('В локальной копии нет выпуска Unique: ' + $LocalRoot)
}

if ($NoProbe)
{
    # Этап проверки пропущен по просьбе пользователя: корень ищется тем же обходом
    # без отчёта, но ошибка чтения по-прежнему останавливает прогон.
    $roots = @(Find-FtpSiteRoots)
    if ($roots.Count -eq 0)
    {
        Invoke-BasePathDump
        Write-Host 'Проверка сервера не пройдена'
        Write-Host '  причина: обход не нашёл каталога softcraft/unique ни в PWD, ни в / до трёх уровней вглубь'
        exit 1
    }
    $script:FtpBase = $roots[0]
    $remoteState = Get-RemoteState
}
else
{
    try
    {
        $remoteState = Invoke-ProbeStage
    }
    catch
    {
        Write-Host ''
        Write-Host 'Проверка сервера не пройдена'
        Write-Host ('  причина: ' + $_.Exception.Message)
        exit 1
    }
}
Write-Host ("Каталог выпуска на сервере: {0}" -f (Join-FtpPath $script:FtpBase $UniqueDir))

Write-Host 'Строю план…'
$plan = Compare-SiteState $localState $remoteState
Test-PlanScope $plan
Write-Plan $plan
$total = Get-PlanTotal $plan

if ($DryRun)
{
    Write-Host 'DryRun: сервер только прочитан, вопроса нет, ничего не изменено.'
    exit 0
}

if ($total -eq 0)
{
    exit 0
}

if (-not $Yes)
{
    if (-not (Confirm-ApplyPlan))
    {
        Write-Host 'Правки отменены: на сервере ничего не изменено.'
        exit 0
    }
}

# Все изменения на сервере — только здесь, после -DryRun и после подтверждения.
Write-Host 'Применяю правки…'
Invoke-Plan $plan
Write-Host 'Готово.'

}
catch
{
    Write-Host ''
    Write-Host ('ОШИБКА: ' + $_.Exception.Message)
    $where = ''
    if ($null -ne $_.InvocationInfo -and $null -ne $_.InvocationInfo.Line)
    {
        $where = $_.InvocationInfo.Line.Trim()
    }
    Write-Host ('строка: {0}: {1}' -f $_.InvocationInfo.ScriptLineNumber, $where)
    Write-Host ('категория: ' + $_.CategoryInfo)
    Write-Host ('тип: ' + $_.Exception.GetType().FullName)
    Write-Host ('Полный лог: ' + $LogPath)
    exit 5
}
finally
{
    if ($script:TranscriptStarted)
    {
        try
        {
            Stop-Transcript | Out-Null
        }
        catch
        {
        }
    }
}

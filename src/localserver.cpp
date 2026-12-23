#include "localserver.h"
#include "appsettings.h"
#include "modelstore.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTcpSocket>
#include <QTimer>
#include <QUrl>
#include <QtGlobal>

#if defined(Q_OS_WIN)
#include <windows.h>
#endif

//----------------------------------------------

static const int kStartTimeoutMs = 90000;          // wait for a model to load
static const qint64 kIdleLimitMs = 5 * 60 * 1000;  // stop after five idle minutes
static const int kIdleCheckMs = 30 * 1000;         // how often the idle servers are checked
static const int kRamMarginMb = 400;               // free memory kept above minRamMb

// The script that installs the llama.cpp server: its name differs per system.
static QString fetchLlamaScript()
{
#if defined(Q_OS_WIN)
    return QString::fromUtf8("tools\\fetch-llama.cmd");
#else
    return QString::fromUtf8("tools/fetch-llama.sh");
#endif
}

//----------------------------------------------

LocalServer *LocalServer::instance()
{
    static LocalServer *server = 0;
    if (!server)
        server = new LocalServer();
    return server;
}

//----------------------------------------------

LocalServer::LocalServer(QObject *parent)
    : QObject(parent)
    , _idleTimer(0)
    , _stopping(false)
    , _idleLimitMs(kIdleLimitMs)
    , _idleCheckMs(kIdleCheckMs)
    , _ramMarginMb(kRamMarginMb)
{
    // Test knobs: the unit test shortens the idle timings without a rebuild.
    const QByteArray limitEnv = qgetenv("UNIQUE_LOCALSERVER_IDLE_LIMIT_MS");
    if (!limitEnv.isEmpty() && limitEnv.toLongLong() > 0)
        _idleLimitMs = limitEnv.toLongLong();
    const QByteArray checkEnv = qgetenv("UNIQUE_LOCALSERVER_IDLE_CHECK_MS");
    if (!checkEnv.isEmpty() && checkEnv.toInt() > 0)
        _idleCheckMs = checkEnv.toInt();
    _idleTimer = new QTimer(this);
    _idleTimer->setInterval(_idleCheckMs);
    connect(_idleTimer, SIGNAL(timeout()), this, SLOT(sltIdleCheck()));
    _idleTimer->start();
    if (QCoreApplication::instance())
    {
        // stopAll is a plain method, not a slot: the pointer-to-member connect
        // works with it (the SLOT() form failed with "No such slot").
        connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit,
                this, &LocalServer::stopAll);
    }
}

//----------------------------------------------

qint64 LocalServer::freeMemoryMb()
{
    // Test knob: pretend the OS reports another amount of free memory.
    const QByteArray override = qgetenv("UNIQUE_LOCALSERVER_FREE_RAM_MB");
    if (!override.isEmpty())
        return override.toLongLong();
#if defined(Q_OS_WIN)
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    if (!GlobalMemoryStatusEx(&status))
        return -1;
    return qint64(status.ullAvailPhys / (1024 * 1024));
#elif defined(Q_OS_LINUX)
    QFile file(QString::fromUtf8("/proc/meminfo"));
    if (!file.open(QIODevice::ReadOnly))
        return -1;
    const QByteArray text = file.readAll();
    const int at = text.indexOf("MemAvailable:");
    if (at >= 0)
    {
        const int end = text.indexOf('\n', at);
        const QByteArray line = text.mid(at + 13, end - at - 13).trimmed();
        return line.split(' ').value(0).toLongLong() / 1024;
    }
    const int freeAt = text.indexOf("MemFree:");
    if (freeAt >= 0)
    {
        const int end = text.indexOf('\n', freeAt);
        const QByteArray line = text.mid(freeAt + 8, end - freeAt - 8).trimmed();
        return line.split(' ').value(0).toLongLong() / 1024;
    }
    return -1;
#else
    return -1;
#endif
}

//----------------------------------------------

bool LocalServer::ensureMemory(const LocalModel &entry, QString *error)
{
    if (entry.minRamMb <= 0)
        return true;
    int margin = _ramMarginMb;
    const QByteArray marginEnv = qgetenv("UNIQUE_LOCALSERVER_RAM_MARGIN_MB");
    if (!marginEnv.isEmpty())
        margin = marginEnv.toInt();
    const qint64 need = qint64(entry.minRamMb) + qint64(margin);
    qint64 free = freeMemoryMb();
    if (free < 0)
        return true;   // the OS did not tell: do not block the start
    while (free < need)
    {
        // The least recently used idle server is the victim. A server that is
        // answering a request right now is not idle and is left alone.
        QString victim;
        qint64 oldest = 0;
        const QStringList ids = _servers.keys();
        for (int i = 0; i < ids.size(); ++i)
        {
            const Entry &state = _servers[ids.at(i)];
            if (!state.process || state.process->state() == QProcess::NotRunning)
                continue;
            if (state.active > 0)
                continue;
            if (victim.isEmpty() || state.lastUsed < oldest)
            {
                victim = ids.at(i);
                oldest = state.lastUsed;
            }
        }
        if (victim.isEmpty())
            break;
        qWarning("Unique: free memory %lld MB is below the %lld MB needed for %s: "
                 "stopping the idle local server %s",
                 free, need, qPrintable(entry.id), qPrintable(victim));
        stop(victim);
        if (!qgetenv("UNIQUE_LOCALSERVER_FREE_RAM_MB").isEmpty())
        {
            // The test pretends the free memory; count what the stopped server asked for.
            free += ModelStore::instance()->model(victim).minRamMb;
            continue;
        }
        // The memory of a finished process comes back to the OS within moments.
        for (int i = 0; i < 30; ++i)
        {
            free = freeMemoryMb();
            if (free >= need)
                break;
            QEventLoop loop;
            QTimer::singleShot(100, &loop, SLOT(quit()));
            loop.exec();
        }
    }
    if (free >= need)
        return true;
    const QString text =
        tr("Not enough free memory to start the local model %1: it needs about %2 MB "
           "(%3 MB for the model plus %4 MB of reserve) and only %5 MB are free. "
           "Close other programs or stop another local model and try again.")
            .arg(entry.name).arg(need).arg(entry.minRamMb).arg(margin)
            .arg(qMax<qint64>(0, free));
    qWarning("Unique: %s", qPrintable(text));
    if (error)
        *error = text;
    return false;
}

//----------------------------------------------

QString LocalServer::serverBinary() const
{
    // Next to the program, not in the Qt directories: the package puts the
    // 64-bit server into <app dir>/llm even when Unique itself is 32-bit.
    const QString dir = QDir::cleanPath(QCoreApplication::applicationDirPath()
                                        + QString::fromUtf8("/llm"));
#if defined(Q_OS_WIN)
    return dir + QString::fromUtf8("/llama-server.exe");
#else
    return dir + QString::fromUtf8("/llama-server");
#endif
}

bool LocalServer::binaryAvailable() const
{
    const QFileInfo info(serverBinary());
    return info.exists() && info.isFile();
}

//----------------------------------------------

QString LocalServer::gpuServerDir() const
{
    // The GPU build is a folder of its own: its ggml-vulkan.dll has the same name
    // as files of the CPU build, so the two builds never share one directory.
    return QDir::cleanPath(QCoreApplication::applicationDirPath()
                           + QString::fromUtf8("/llm/vulkan"));
}

QString LocalServer::gpuServerBinary() const
{
    // Test knob: the unit test points the GPU binary at another file.
    const QByteArray override = qgetenv("UNIQUE_LOCALSERVER_GPU_BINARY");
    if (!override.isEmpty())
        return QString::fromLocal8Bit(override);
#if defined(Q_OS_WIN)
    return gpuServerDir() + QString::fromUtf8("/llama-server.exe");
#else
    return gpuServerDir() + QString::fromUtf8("/llama-server");
#endif
}

bool LocalServer::gpuBinaryAvailable() const
{
    const QFileInfo info(gpuServerBinary());
    if (!info.exists() || !info.isFile())
        return false;
#if defined(Q_OS_WIN)
    if (qgetenv("UNIQUE_LOCALSERVER_GPU_BINARY").isEmpty())
    {
        // Without the Vulkan backend the server of the GPU build is just a CPU one.
        if (!QFileInfo(gpuServerDir() + QString::fromUtf8("/ggml-vulkan.dll")).exists())
            return false;
    }
#elif defined(Q_OS_LINUX)
    if (qgetenv("UNIQUE_LOCALSERVER_GPU_BINARY").isEmpty())
    {
        // Without the Vulkan backend the server of the GPU build is just a CPU one.
        if (!QFileInfo(gpuServerDir() + QString::fromUtf8("/libggml-vulkan.so")).exists())
            return false;
    }
#endif
    return true;
}

qint64 LocalServer::videoMemoryMb()
{
    // Test knob: pretend the video card has another amount of memory.
    const QByteArray override = qgetenv("UNIQUE_LOCALSERVER_VRAM_MB");
    if (!override.isEmpty())
        return override.toLongLong();
#if defined(Q_OS_WIN)
    // The display class of the device manager: one subkey per adapter, the value
    // HardwareInformation.qwMemorySize is its dedicated video memory in bytes.
    HKEY root;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                      L"SYSTEM\\CurrentControlSet\\Control\\Class\\"
                      L"{4d36e968-e325-11ce-bfc1-08002be10318}",
                      0, KEY_READ, &root) != ERROR_SUCCESS)
        return -1;
    qint64 best = -1;
    for (DWORD index = 0; ; ++index)
    {
        wchar_t name[256];
        DWORD len = 256;
        if (RegEnumKeyExW(root, index, name, &len, 0, 0, 0, 0) != ERROR_SUCCESS)
            break;
        bool numeric = name[0] != 0;
        for (const wchar_t *p = name; *p; ++p)
        {
            if (*p < L'0' || *p > L'9')
            {
                numeric = false;
                break;
            }
        }
        if (!numeric)
            continue;
        HKEY key;
        if (RegOpenKeyExW(root, name, 0, KEY_READ, &key) != ERROR_SUCCESS)
            continue;
        qint64 mb = -1;
        DWORD type = 0;
        DWORD bytes = sizeof(qint64);
        qint64 value = 0;
        if (RegQueryValueExW(key, L"HardwareInformation.qwMemorySize", 0, &type,
                             reinterpret_cast<BYTE *>(&value), &bytes) == ERROR_SUCCESS
            && (type == REG_QWORD || type == REG_BINARY) && value > 0)
            mb = qint64(value) / (1024 * 1024);
        else
        {
            DWORD bytes4 = sizeof(DWORD);
            DWORD value4 = 0;
            if (RegQueryValueExW(key, L"HardwareInformation.MemorySize", 0, &type,
                                 reinterpret_cast<BYTE *>(&value4), &bytes4) == ERROR_SUCCESS
                && type == REG_DWORD && value4 > 0)
                mb = qint64(value4) / (1024 * 1024);
        }
        RegCloseKey(key);
        if (mb > best)
            best = mb;
    }
    RegCloseKey(root);
    return best > 0 ? best : -1;
#elif defined(Q_OS_LINUX)
    // NVIDIA reports the size directly. The amdgpu driver publishes it in sysfs
    // as /sys/class/drm/card*/device/mem_info_vram_total in bytes. Other cards
    // (Intel and other integrated ones) have no dedicated memory value here;
    // then it stays unknown (-1) and the GPU build is tried on its own: shared
    // memory is not counted, so there is no number to compare with.
    qint64 best = -1;
    {
        QProcess smi;
        smi.start(QString::fromUtf8("nvidia-smi"),
                  QStringList() << QString::fromUtf8("--query-gpu=memory.total")
                                << QString::fromUtf8("--format=csv,noheader,nounits"));
        if (smi.waitForFinished(3000))
        {
            const QList<QByteArray> lines = smi.readAllStandardOutput().split('\n');
            for (int i = 0; i < lines.size(); ++i)
            {
                bool ok = false;
                const qint64 mb = lines.at(i).trimmed().toLongLong(&ok);
                if (ok && mb > best)
                    best = mb;
            }
        }
    }
    if (best > 0)
        return best;
    const QDir drm(QString::fromUtf8("/sys/class/drm"));
    const QStringList cards = drm.entryList(
        QStringList() << QString::fromUtf8("card*"),
        QDir::Dirs | QDir::NoDotAndDotDot | QDir::System);
    for (int i = 0; i < cards.size(); ++i)
    {
        if (cards.at(i).contains(QChar('-')))
            continue;                       // card0-HDMI-A-1: connectors, not cards
        QFile file(drm.absoluteFilePath(cards.at(i)
                      + QString::fromUtf8("/device/mem_info_vram_total")));
        if (!file.open(QIODevice::ReadOnly))
            continue;
        bool ok = false;
        const qint64 bytes = QString::fromLatin1(file.readAll()).trimmed().toLongLong(&ok);
        if (ok && bytes > 0)
        {
            const qint64 mb = bytes / (1024 * 1024);
            if (mb > best)
                best = mb;
        }
    }
    return best > 0 ? best : -1;
#else
    return -1;
#endif
}

int LocalServer::probeVulkanDevice(qint64 *vramMb) const
{
    if (vramMb)
        *vramMb = -1;
    QProcess probe;
    probe.setProcessChannelMode(QProcess::MergedChannels);
    const QString dir = gpuServerDir();
    if (QFileInfo(dir).isDir())
        probe.setWorkingDirectory(dir);
    // The output stays in memory: this is a check, not a server start, and the
    // log of the model must not get the device list of every probe.
    probe.start(gpuServerBinary(), QStringList() << QString::fromUtf8("--list-devices"));
    if (!probe.waitForStarted(1500))
        return -1;
    bool finished = probe.waitForFinished(5000);
    const QByteArray raw = probe.readAllStandardOutput();
    if (!finished)
    {
        probe.kill();
        probe.waitForFinished(500);
    }
    const QString text = QString::fromLocal8Bit(raw);
    const QStringList lines = text.split(QRegularExpression(QString::fromUtf8("[\\r\\n]+")),
                                         QString::SkipEmptyParts);
    bool found = false;
    qint64 best = -1;
    for (int i = 0; i < lines.size(); ++i)
    {
        const QString line = lines.at(i).trimmed();
        if (line.isEmpty() || line.contains(QString::fromUtf8("(none)")))
            continue;
        // llama.cpp lists the devices as "Vulkan0: <name> (VRAM: N MiB)" or
        // "(N MiB, M MiB free)"; older builds log "ggml_vulkan: Found N devices".
        const bool deviceLine = QRegularExpression(QString::fromUtf8("Vulkan\\d"),
                                                   QRegularExpression::CaseInsensitiveOption)
                                    .match(line).hasMatch();
        const bool ggmlLine = line.contains(QString::fromUtf8("ggml_vulkan"),
                                            Qt::CaseInsensitive)
                              && !line.contains(QString::fromUtf8("Found 0"))
                              && !line.contains(QString::fromUtf8("No "),
                                                Qt::CaseInsensitive);
        if (!deviceLine && !ggmlLine)
            continue;
        found = true;
        QRegularExpressionMatch match =
            QRegularExpression(QString::fromUtf8("VRAM:\\s*(\\d+)\\s*MiB"),
                               QRegularExpression::CaseInsensitiveOption).match(line);
        if (!match.hasMatch())
            match = QRegularExpression(QString::fromUtf8("\\((\\d+)\\s*MiB"),
                                       QRegularExpression::CaseInsensitiveOption).match(line);
        if (match.hasMatch())
        {
            const qint64 mb = match.captured(1).toLongLong();
            if (mb > best)
                best = mb;
        }
    }
    if (found && vramMb && best > 0)
        *vramMb = best;
    if (found)
        return 1;
    return finished ? 0 : -1;
}

//----------------------------------------------

qint64 LocalServer::effectiveVideoMemoryMb() const
{
    const qint64 have = videoMemoryMb();
    if (have > 0)
        return have;
    // A laptop with an integrated video card often has no dedicated memory value
    // in the registry. The Vulkan build lists its own VRAM in --list-devices.
    if (qgetenv("UNIQUE_LOCALSERVER_GPU") == QByteArray("1"))
        return have;
    qint64 probed = -1;
    if (probeVulkanDevice(&probed) == 1 && probed > 0)
        return probed;
    return have < 0 ? -1 : have;
}

//----------------------------------------------

bool LocalServer::gpuUsable() const
{
    if (!gpuBinaryAvailable())
        return false;
    // Test knobs: 0 pretends there is no video card, 1 pretends there is one and
    // skips the Vulkan check.
    const QByteArray present = qgetenv("UNIQUE_LOCALSERVER_GPU");
    if (present == QByteArray("0"))
        return false;
    if (present == QByteArray("1"))
        return true;
    {
#if defined(Q_OS_WIN)
        // The Vulkan loader is installed with the video driver: without it the GPU
        // build has nothing to run on and silently uses the processor.
        const QString root = QString::fromLocal8Bit(qgetenv("SystemRoot"));
        const QString loader = (root.isEmpty() ? QString::fromUtf8("C:\\Windows") : root)
                               + QString::fromUtf8("\\System32\\vulkan-1.dll");
        if (!QFileInfo(loader).exists()
            && !QFileInfo(QCoreApplication::applicationDirPath()
                          + QString::fromUtf8("/vulkan-1.dll")).exists())
            return false;
#elif defined(Q_OS_LINUX)
        // The Vulkan loader comes with the video driver package: libvulkan.so.1.
        // Without it the GPU build silently runs on the processor.
        bool loader = false;
        const QStringList dirs = QStringList()
            << QString::fromUtf8("/usr/lib/x86_64-linux-gnu")
            << QString::fromUtf8("/lib/x86_64-linux-gnu")
            << QString::fromUtf8("/usr/lib64") << QString::fromUtf8("/lib64")
            << QString::fromUtf8("/usr/lib") << QString::fromUtf8("/lib")
            << QString::fromUtf8("/usr/local/lib");
        for (int i = 0; i < dirs.size() && !loader; ++i)
            loader = QFileInfo(dirs.at(i) + QString::fromUtf8("/libvulkan.so.1")).exists();
        if (!loader)
        {
            QProcess ldconfig;
            ldconfig.start(QString::fromUtf8("ldconfig"), QStringList() << QString::fromUtf8("-p"));
            if (ldconfig.waitForFinished(3000))
                loader = ldconfig.readAllStandardOutput().contains("libvulkan.so.1");
        }
        if (!loader)
            return false;
#endif
    }
    // The Vulkan loader alone does not mean a usable card: ask the GPU build which
    // devices it sees. A laptop iGPU without a registry VRAM value still has a
    // Vulkan device, and llama.cpp keeps what does not fit on the CPU itself.
    const int probe = probeVulkanDevice(0);
    if (probe == 1)
        return true;
    if (probe < 0)
        return videoMemoryMb() > 0;         // could not ask: fall back to the registry
    return false;
}

//----------------------------------------------

QStringList LocalServer::serverArgs(const LocalModel &entry, bool gpu) const
{
    QStringList args;
    args << QString::fromUtf8("-m")
         << ModelStore::instance()->weightsPath(entry.id)
         << QString::fromUtf8("--host") << QString::fromUtf8("127.0.0.1")
         << QString::fromUtf8("--port") << QString::number(entry.port)
         << QString::fromUtf8("--ctx-size") << QString::number(entry.ctx)
         << QString::fromUtf8("-fa") << QString::fromUtf8("1")
         // One slot: the prompt cache of the slot keeps the system message and the
         // typed part between the autocomplete requests, so only the new tokens
         // are evaluated. With the automatic four slots every request went to
         // the least used slot and the whole prompt was computed again: measured
         // 135 tokens at 23 tokens/s, about 6 s per keystroke with LFM2.5-230M.
         << QString::fromUtf8("-np") << QString::fromUtf8("1")
         << QString::fromUtf8("--alias") << entry.alias
         << QString::fromUtf8("--jinja");
    if (gpu)
        // All layers go to the GPU; llama.cpp keeps what does not fit on the CPU.
        args << QString::fromUtf8("-ngl") << QString::fromUtf8("999");
    return args;
}

//----------------------------------------------

bool LocalServer::launchPlan(const QString &modelId, QString *kind, QString *binary,
                             QString *workDir, QStringList *args, QString *error)
{
    const LocalModel entry = ModelStore::instance()->model(modelId);
    if (entry.id.isEmpty())
    {
        if (error)
            *error = tr("Unknown local model: %1").arg(modelId);
        return false;
    }
    const QString mode = AppSettings::instance()->localLaunchMode();
    int margin = 256;
    const QByteArray marginEnv = qgetenv("UNIQUE_LOCALSERVER_VRAM_MARGIN_MB");
    if (!marginEnv.isEmpty())
        margin = marginEnv.toInt();
    const qint64 need = qint64(entry.minRamMb) + qint64(margin);
    const bool gpuReady = gpuBinaryAvailable() && gpuUsable() && !_gpuBroken.contains(modelId);
    bool gpu = false;
    if (mode == QString::fromUtf8("gpu"))
    {
        // GPU only: a missing card or build falls back to the CPU with a notice,
        // but a model that does not fit into the video memory is not started.
        if (gpuReady)
        {
            const qint64 have = effectiveVideoMemoryMb();
            if (have >= 0 && have < need)
            {
                const QString text =
                    tr("Not enough video memory to start the local model %1 on the GPU: "
                       "it needs about %2 MB and only %3 MB are available. Choose Auto or "
                       "Processor only in Settings - Local models.")
                        .arg(entry.name).arg(need).arg(have);
                qWarning("Unique: %s", qPrintable(text));
                if (error)
                    *error = text;
                return false;
            }
            gpu = true;
        }
    }
    else if (mode == QString::fromUtf8("auto") || mode.isEmpty())
    {
        if (gpuReady)
        {
            const qint64 have = effectiveVideoMemoryMb();
            gpu = (have < 0 || have >= need);
        }
    }

    LaunchPlan plan;
    plan.gpu = gpu;
    plan.kind = gpu ? QString::fromUtf8("gpu") : QString::fromUtf8("cpu");
    plan.binary = gpu ? gpuServerBinary() : serverBinary();
    plan.workDir = gpu ? gpuServerDir()
                       : QDir::cleanPath(QCoreApplication::applicationDirPath()
                                         + QString::fromUtf8("/llm"));
    plan.args = serverArgs(entry, gpu);
    if (kind)
        *kind = plan.kind;
    if (binary)
        *binary = plan.binary;
    if (workDir)
        *workDir = plan.workDir;
    if (args)
        *args = plan.args;
    return true;
}

//----------------------------------------------

void LocalServer::notify(const QString &text)
{
    if (text.isEmpty())
        return;
    qWarning("Unique: %s", qPrintable(text));
    emit notice(text);
}

//----------------------------------------------

void LocalServer::explainCpu(const LocalModel &entry)
{
    const QString mode = AppSettings::instance()->localLaunchMode();
    if (mode == QString::fromUtf8("cpu"))
        return;
    if (!gpuBinaryAvailable())
    {
        notify(tr("The GPU build of llama.cpp is not installed (%1): the local model %2 "
                  "is started on the CPU. Run %3 to add it.")
                   .arg(gpuServerBinary(), entry.name, fetchLlamaScript()));
        return;
    }
    if (!gpuUsable())
    {
        notify(tr("No video card usable by the Vulkan build of llama.cpp was found: "
                  "the local model %1 is started on the CPU.").arg(entry.name));
        return;
    }
    int margin = 256;
    const QByteArray marginEnv = qgetenv("UNIQUE_LOCALSERVER_VRAM_MARGIN_MB");
    if (!marginEnv.isEmpty())
        margin = marginEnv.toInt();
    notify(tr("Not enough video memory for the local model %1 (%2 MB needed, %3 MB "
              "available): it is started on the CPU.")
               .arg(entry.name).arg(qint64(entry.minRamMb) + margin)
               .arg(effectiveVideoMemoryMb()));
}

//----------------------------------------------

QString LocalServer::runningMode(const QString &modelId) const
{
    QHash<QString, Entry>::const_iterator it = _servers.constFind(modelId);
    if (it == _servers.constEnd())
        return QString();
    if (!it->process || it->process->state() == QProcess::NotRunning)
        return QString();
    return it->mode;
}

//----------------------------------------------

QProcess *LocalServer::spawnAndWait(const LaunchPlan &plan, const LocalModel &entry,
                                    bool wait, QString *error)
{
    QFile::remove(logPath(entry.id));
    QProcess *process = new QProcess(this);
    process->setWorkingDirectory(plan.workDir);
    process->setStandardOutputFile(logPath(entry.id), QIODevice::Append);
    process->setStandardErrorFile(logPath(entry.id), QIODevice::Append);
    qWarning("Unique: starting local server %s on port %d (%s): %s %s",
             qPrintable(entry.id), entry.port, qPrintable(plan.kind),
             qPrintable(plan.binary),
             qPrintable(plan.args.join(QString::fromUtf8(" "))));
    process->start(plan.binary, plan.args);
    if (!process->waitForStarted(10000))
    {
        const QString text = tr("Cannot start the local server %1: %2")
                                 .arg(plan.binary, process->errorString());
        qWarning("Unique: %s", qPrintable(text));
        delete process;
        if (error)
            *error = text;
        return 0;
    }
    if (!wait)
        return process;
    // Wait for the endpoint, but give up at once when the process is gone: a GPU
    // build that dies on start must fall back to the CPU within a second.
    const qint64 started = QDateTime::currentMSecsSinceEpoch();
    bool ready = false;
    while (QDateTime::currentMSecsSinceEpoch() - started < kStartTimeoutMs)
    {
        if (process->state() == QProcess::NotRunning)
            break;
        if (endpointOk(entry.port, 1000))
        {
            ready = true;
            break;
        }
        QEventLoop loop;
        QTimer::singleShot(400, &loop, SLOT(quit()));
        loop.exec();
    }
    if (ready)
        return process;
    {
        QString text = tr("The local server of %1 did not answer on port %2 within %3 seconds.")
                           .arg(entry.name).arg(entry.port).arg(kStartTimeoutMs / 1000);
        if (process->state() == QProcess::NotRunning)
            text += QString::fromUtf8(" ")
                    + tr("The process has ended: %1").arg(process->errorString());
        text += QString::fromUtf8(" ") + tr("See the log %1.").arg(logPath(entry.id));
        qWarning("Unique: %s", qPrintable(text));
        process->kill();
        process->waitForFinished(3000);
        delete process;
        if (error)
            *error = text;
        return 0;
    }
    return process;
}

//----------------------------------------------

QString LocalServer::baseUrl(const QString &modelId) const
{
    const LocalModel entry = ModelStore::instance()->model(modelId);
    if (entry.id.isEmpty())
        return QString();
    return QString::fromUtf8("http://127.0.0.1:%1/v1").arg(entry.port);
}

QString LocalServer::logPath(const QString &modelId) const
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty())
        base = QDir::homePath() + QString::fromUtf8("/.unique");
    const QString dir = QDir::cleanPath(base + QString::fromUtf8("/logs"));
    QDir().mkpath(dir);
    return QDir::cleanPath(dir + QString::fromUtf8("/llama-") + modelId + QString::fromUtf8(".log"));
}

//----------------------------------------------

bool LocalServer::endpointOk(int port, int timeoutMs) const
{
    // A cheap HTTP probe: GET /v1/models must answer 200.
    QNetworkAccessManager net;
    QNetworkRequest request(QUrl(QString::fromUtf8("http://127.0.0.1:%1/v1/models").arg(port)));
    QNetworkReply *reply = net.get(request);
    QEventLoop loop;
    QTimer timer;
    timer.setSingleShot(true);
    connect(&timer, SIGNAL(timeout()), &loop, SLOT(quit()));
    connect(reply, SIGNAL(finished()), &loop, SLOT(quit()));
    timer.start(timeoutMs);
    loop.exec();
    bool ok = false;
    if (reply->isFinished() && reply->error() == QNetworkReply::NoError)
    {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        ok = (status == 200);
    }
    if (!reply->isFinished())
        reply->abort();
    reply->deleteLater();
    return ok;
}

//----------------------------------------------

bool LocalServer::portBusy(int port) const
{
    QTcpSocket socket;
    socket.connectToHost(QString::fromUtf8("127.0.0.1"), quint16(port));
    const bool ok = socket.waitForConnected(400);
    socket.abort();
    return ok;
}

//----------------------------------------------

bool LocalServer::waitForServer(int port, int timeoutMs)
{
    const qint64 started = QDateTime::currentMSecsSinceEpoch();
    while (QDateTime::currentMSecsSinceEpoch() - started < timeoutMs)
    {
        if (endpointOk(port, 1000))
            return true;
        QEventLoop loop;
        QTimer::singleShot(500, &loop, SLOT(quit()));
        loop.exec();
    }
    return false;
}

//----------------------------------------------

bool LocalServer::ensureRunning(const QString &modelId, QString *error)
{
    const LocalModel entry = ModelStore::instance()->model(modelId);
    if (entry.id.isEmpty())
    {
        if (error)
            *error = tr("Unknown local model: %1").arg(modelId);
        return false;
    }
    if (endpointOk(entry.port))
    {
        // Already answering: a server started earlier, or one the user runs.
        touch(modelId);
        return true;
    }
    const QHash<QString, Entry>::const_iterator known = _servers.constFind(modelId);
    if (known != _servers.constEnd() && known->process
        && known->process->state() != QProcess::NotRunning)
    {
        // The server is starting (autocomplete or an earlier request): wait for it.
        if (waitForServer(entry.port, kStartTimeoutMs))
        {
            touch(modelId);
            return true;
        }
        if (error)
            *error = tr("The local model %1 is still loading.").arg(entry.name);
        return false;
    }
    if (portBusy(entry.port))
    {
        const QString text = tr("Port %1 of the local model %2 is taken by another program. "
                                "Free the port or change it in config/models.ini.")
                                 .arg(entry.port).arg(entry.name);
        qWarning("Unique: %s", qPrintable(text));
        if (error)
            *error = text;
        return false;
    }
    if (!ModelStore::instance()->installed(modelId))
    {
        const QString text = tr("The local model %1 is not downloaded. Download it in "
                                "Settings - Local models.").arg(entry.name);
        qWarning("Unique: %s", qPrintable(text));
        if (error)
            *error = text;
        return false;
    }
    if (!binaryAvailable())
    {
        const QString text = tr("The llama.cpp server is missing: %1. "
                                "Run %2 to download it.")
                                 .arg(serverBinary(), fetchLlamaScript());
        qWarning("Unique: %s", qPrintable(text));
        if (error)
            *error = text;
        return false;
    }
    if (!ensureMemory(entry, error))
        return false;

    LaunchPlan plan;
    {
        QString kind, binary, workDir;
        QStringList args;
        if (!launchPlan(modelId, &kind, &binary, &workDir, &args, error))
            return false;
        plan.gpu = (kind == QString::fromUtf8("gpu"));
        plan.kind = kind;
        plan.binary = binary;
        plan.workDir = workDir;
        plan.args = args;
    }
    QProcess *process = spawnAndWait(plan, entry, true, error);
    if (!process && plan.gpu)
    {
        // The GPU build failed to come up: the model still has to answer, so the
        // same model is started with the CPU build and the user is told about it.
        const QString failure = error ? *error : QString();
        notify(tr("The local model %1 did not start on the GPU (%2): it is started "
                  "on the CPU.").arg(entry.name, failure));
        _gpuBroken.insert(modelId);
        if (error)
            error->clear();
        plan.gpu = false;
        plan.kind = QString::fromUtf8("cpu");
        plan.binary = serverBinary();
        plan.workDir = QDir::cleanPath(QCoreApplication::applicationDirPath()
                                       + QString::fromUtf8("/llm"));
        plan.args = serverArgs(entry, false);
        process = spawnAndWait(plan, entry, true, error);
    }
    if (!process)
        return false;
    if (!plan.gpu)
        explainCpu(entry);

    Entry state;
    state.process = process;
    state.lastUsed = QDateTime::currentMSecsSinceEpoch();
    state.mode = plan.kind;
    _servers.insert(modelId, state);
    connect(process, SIGNAL(finished(int,QProcess::ExitStatus)), this, SLOT(sltIdleCheck()));
    emit serverStateChanged(modelId, true);
    qWarning("Unique: local server %s is ready on port %d (%s)",
             qPrintable(modelId), entry.port, qPrintable(plan.kind));
    return true;
}

//----------------------------------------------

bool LocalServer::ensureRunningAsync(const QString &modelId, QString *error)
{
    const LocalModel entry = ModelStore::instance()->model(modelId);
    if (entry.id.isEmpty())
    {
        if (error)
            *error = tr("Unknown local model: %1").arg(modelId);
        return false;
    }
    if (endpointOk(entry.port))
    {
        touch(modelId);
        return true;
    }
    const QHash<QString, Entry>::const_iterator known = _servers.constFind(modelId);
    if (known != _servers.constEnd() && known->process
        && known->process->state() != QProcess::NotRunning)
    {
        // Started earlier: the weights are loading right now.
        if (error)
            *error = tr("The local model %1 is still loading.").arg(entry.name);
        return false;
    }
    if (portBusy(entry.port))
    {
        const QString text = tr("Port %1 of the local model %2 is taken by another program.")
                                 .arg(entry.port).arg(entry.name);
        qWarning("Unique: %s", qPrintable(text));
        if (error)
            *error = text;
        return false;
    }
    if (!ModelStore::instance()->installed(modelId))
    {
        const QString text = tr("The local model %1 is not downloaded.").arg(entry.name);
        qWarning("Unique: %s", qPrintable(text));
        if (error)
            *error = text;
        return false;
    }
    if (!binaryAvailable())
    {
        const QString text = tr("The llama.cpp server is missing: %1.").arg(serverBinary());
        qWarning("Unique: %s", qPrintable(text));
        if (error)
            *error = text;
        return false;
    }
    if (!ensureMemory(entry, error))
        return false;

    LaunchPlan plan;
    {
        QString kind, binary, workDir;
        QStringList args;
        if (!launchPlan(modelId, &kind, &binary, &workDir, &args, error))
            return false;
        plan.gpu = (kind == QString::fromUtf8("gpu"));
        plan.kind = kind;
        plan.binary = binary;
        plan.workDir = workDir;
        plan.args = args;
    }
    QProcess *process = spawnAndWait(plan, entry, false, error);
    if (!process)
        return false;
    if (!plan.gpu)
        explainCpu(entry);
    Entry state;
    state.process = process;
    state.lastUsed = QDateTime::currentMSecsSinceEpoch();
    state.mode = plan.kind;
    _servers.insert(modelId, state);
    connect(process, SIGNAL(finished(int,QProcess::ExitStatus)), this, SLOT(sltIdleCheck()));
    if (error)
        *error = tr("The local model %1 is starting.").arg(entry.name);
    return false;
}

//----------------------------------------------

void LocalServer::touch(const QString &modelId)
{
    QHash<QString, Entry>::iterator it = _servers.find(modelId);
    if (it != _servers.end())
        it->lastUsed = QDateTime::currentMSecsSinceEpoch();
}

void LocalServer::beginRequest(const QString &modelId)
{
    QHash<QString, Entry>::iterator it = _servers.find(modelId);
    if (it == _servers.end())
        return;
    ++it->active;
    it->lastUsed = QDateTime::currentMSecsSinceEpoch();
}

void LocalServer::endRequest(const QString &modelId)
{
    QHash<QString, Entry>::iterator it = _servers.find(modelId);
    if (it == _servers.end())
        return;
    if (it->active > 0)
        --it->active;
    it->lastUsed = QDateTime::currentMSecsSinceEpoch();
}

int LocalServer::activeRequests(const QString &modelId) const
{
    QHash<QString, Entry>::const_iterator it = _servers.constFind(modelId);
    if (it == _servers.constEnd())
        return 0;
    return it->active;
}

bool LocalServer::running(const QString &modelId) const
{
    QHash<QString, Entry>::const_iterator it = _servers.constFind(modelId);
    return it != _servers.constEnd() && it->process
           && it->process->state() != QProcess::NotRunning;
}

//----------------------------------------------

void LocalServer::stop(const QString &modelId, bool quiet)
{
    Entry state = _servers.take(modelId);
    if (!state.process)
        return;
    if (state.process->state() != QProcess::NotRunning)
    {
        state.process->terminate();
        if (!state.process->waitForFinished(3000))
        {
            state.process->kill();
            state.process->waitForFinished(2000);
        }
    }
    state.process->deleteLater();
    if (!quiet)
    {
        qWarning("Unique: local server %s stopped", qPrintable(modelId));
        emit serverStateChanged(modelId, false);
    }
}

void LocalServer::stopAll()
{
    _stopping = true;
    const QStringList ids = _servers.keys();
    for (int i = 0; i < ids.size(); ++i)
        stop(ids.at(i), true);
    _stopping = false;
}

//----------------------------------------------

void LocalServer::sltIdleCheck()
{
    if (_stopping)
        return;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const QStringList ids = _servers.keys();
    for (int i = 0; i < ids.size(); ++i)
    {
        const Entry state = _servers.value(ids.at(i));
        if (!state.process)
            continue;
        if (state.process->state() == QProcess::NotRunning)
        {
            _servers.remove(ids.at(i));
            state.process->deleteLater();
            emit serverStateChanged(ids.at(i), false);
            continue;
        }
        if (state.active > 0)
        {
            // A request is in flight: the model is working, not idle.
            _servers[ids.at(i)].lastUsed = now;
            continue;
        }
        if (now - state.lastUsed >= _idleLimitMs)
        {
            qWarning("Unique: local server %s is idle for %lld s and stops",
                     qPrintable(ids.at(i)), (now - state.lastUsed) / 1000);
            stop(ids.at(i));
        }
    }
}

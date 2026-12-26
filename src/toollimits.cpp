#include "toollimits.h"
//----------------------------------------------
#include "appsettings.h"
//----------------------------------------------
#include <QDir>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QSettings>
#include <QVariant>

//----------------------------------------------

namespace
{
/**
 * @brief One line of tool_limits.ini: key, built-in default and the range a
 *        sane value may live in. A value outside the range is ignored.
 */
struct LimitRow
{
    const char *key;
    int defaultValue;
    int minimum;
    int maximum;
};

const LimitRow kRows[] = {
    { "read_file/chunkChars",                50000,      256,  1048576 },
    { "read_file/callChars",                120000,      256,  4194304 },
    { "read_file/maxFileBytes",            4194304,     1024, 268435456 },
    { "read_file/pathsMax",                     32,        1,      512 },
    { "write_file/maxBytes",               2097152,     1024, 268435456 },
    { "write_file/filesMax",                    16,        1,      256 },
    { "search_files/maxHitsDefault",            50,        1,    10000 },
    { "search_files/maxHitsMax",               200,        1,    10000 },
    { "search_files/patternsMax",                8,        1,       64 },
    { "search_files/contextMin",                 0,        0,       10 },
    { "search_files/contextMax",                 3,        0,       10 },
    { "search_files/scanBytes",            2097152,     1024, 268435456 },
    { "search_files/schemaFilesMax",             5,        1,      100 },
    { "search_files/schemaMaxChars",         20000,      100,  4000000 },
    { "find_in_files/maxHitsDefault",           50,        1,    10000 },
    { "find_in_files/maxHitsMax",              200,        1,    10000 },
    { "find_in_files/pathsMax",                 32,        1,      512 },
    { "find_in_files/contextMin",                0,        0,       10 },
    { "find_in_files/contextMax",                3,        0,       10 },
    { "find_in_files/patternChars",            200,        8,     4096 },
    { "list_directory/depthMin",                 1,        1,       10 },
    { "list_directory/depthMax",                 3,        1,       10 },
    { "list_directory/maxEntriesDefault",       60,        1,    10000 },
    { "list_directory/maxEntriesMax",          200,        1,    10000 },
    { "list_directory/entriesCap",            1000,        1,   100000 },
    { "read_pdf/limitDefault",               16000,      100,  1000000 },
    { "read_pdf/limitMax",                   80000,      100,  4000000 },
    { "read_pdf/maxBytes",                33554432,     1024, 536870912 },
    { "read_page/urlsMax",                      30,        1,      200 },
    { "read_page/limitDefault",              12000,      100,  1000000 },
    { "read_page/limitMax",                  40000,      100,  4000000 },
    { "read_page/batchChars",                90000,     1000,  4000000 },
    { "read_page/htmlMaxBytes",            2097152,     1024, 268435456 },
    { "pdf_page_image/dpiMin",                  36,        1,      600 },
    { "pdf_page_image/dpiMax",                 300,        1,     1200 },
    { "pdf_page_image/pagesMax",                12,        1,      100 },
    { "web_search/limitMin",                     1,        1,      100 },
    { "web_search/limitMax",                    30,        1,      200 },
    { "web_search/limitDefault",                10,        1,      200 },
    { "attach_image/maxBytes",            33554432,     1024, 536870912 },
    { "attach_image/lowSide",                  512,       16,     8192 },
    { "attach_image/originalSide",            2048,       16,     8192 },
    { "run_command/commandsMax",                 8,        1,       64 },
    { "run_command/timeoutMin",                  1,        1,     3600 },
    { "run_command/timeoutDefault",            300,        1,     3600 },
    { "run_command/timeoutMax",               1000,        1,     3600 },
    { "run_command/replyChars",              10000,      256,  1048576 },
    { "wait_for/intervalMin",                  100,        1,     600000 },
    { "wait_for/intervalDefault",              500,        1,    3600000 },
    { "wait_for/intervalMax",                10000,        1,    3600000 },
    { "wait_for/timeoutMin",                     1,        1,      86400 },
    { "wait_for/timeoutDefault",                60,        1,      86400 },
    { "wait_for/timeoutMax",                  1200,        1,      86400 },
    { "wait_for/replyChars",                 10000,       64,    1048576 },
    { "terminal_read/rowsMin",                   1,        1,     1000 },
    { "terminal_read/rowsDefault",              40,        1,     1000 },
    { "terminal_read/rowsMax",                 200,        1,     1000 },
    { "browser/widthMin",                      320,       64,     3840 },
    { "browser/widthMax",                     3840,       64,     7680 },
    { "browser/widthDefault",                 1280,       64,     7680 },
    { "browser/heightMin",                     240,       64,     2160 },
    { "browser/heightMax",                    2160,       64,     4320 },
    { "browser/heightDefault",                 800,       64,     4320 },
    { "browser/textMaxChars",                20000,      100,  1000000 },
    { "browser/consoleDefault",                 50,        1,    10000 },
    { "browser/consoleMax",                    300,        1,    10000 },
    { "browser/networkDefault",                 50,        1,    10000 },
    { "browser/networkMax",                    400,        1,    10000 },
    { "browser/clickWaitDefault",              300,        0,    60000 },
    { "browser/clickWaitMax",                 5000,        0,    60000 },
    { "browser/attachPortDefault",            9222,        1,    65535 },
    { "mcp/maxInstances",                        5,        1,       50 },
    { "file_schema/filesMax",                   10,        1,      100 },
};

const int kRowCount = int(sizeof(kRows) / sizeof(kRows[0]));

const LimitRow *findRow(const QString &key)
{
    for (int i = 0; i < kRowCount; ++i)
    {
        if (key == QString::fromUtf8(kRows[i].key))
            return &kRows[i];
    }
    return 0;
}

QFileSystemWatcher *g_watcher = 0;
}

//----------------------------------------------

ToolLimits::ToolLimits(QObject *parent)
    : QObject(parent)
{
    for (int i = 0; i < kRowCount; ++i)
        _values.insert(QString::fromUtf8(kRows[i].key), kRows[i].defaultValue);
}

//----------------------------------------------

ToolLimits *ToolLimits::instance()
{
    static ToolLimits *limits = 0;
    if (!limits)
    {
        limits = new ToolLimits(AppSettings::instance());
        limits->load();
        limits->watchFile();
    }
    return limits;
}

//----------------------------------------------

QString ToolLimits::filePath()
{
    return QDir::cleanPath(AppSettings::configDir()
                           + QString::fromUtf8("/tool_limits.ini"));
}

//----------------------------------------------

int ToolLimits::defaultValue(const QString &key)
{
    const LimitRow *row = findRow(key);
    return row ? row->defaultValue : 0;
}

//----------------------------------------------

void ToolLimits::load()
{
    // Start from the defaults every time: a key removed from the file goes back
    // to its built-in value instead of keeping the old one forever.
    QHash<QString, int> next;
    for (int i = 0; i < kRowCount; ++i)
        next.insert(QString::fromUtf8(kRows[i].key), kRows[i].defaultValue);

    const QString path = filePath();
    if (QFileInfo(path).isFile())
    {
        QSettings settings(path, QSettings::IniFormat);
        settings.setIniCodec("UTF-8");
        for (int i = 0; i < kRowCount; ++i)
        {
            const QString key = QString::fromUtf8(kRows[i].key);
            if (!settings.contains(key))
                continue;
            const QVariant raw = settings.value(key);
            bool ok = false;
            const int parsed = raw.toString().trimmed().toInt(&ok);
            if (!ok)
                continue;                       // not a number: keep the default
            if (parsed < kRows[i].minimum || parsed > kRows[i].maximum)
                continue;                       // out of range: keep the default
            next.insert(key, parsed);
        }
    }

    const bool changed = (next != _values);
    _values = next;
    if (changed)
        emit limitsChanged();
}

//----------------------------------------------

void ToolLimits::sltReload()
{
    load();
    watchFile();
}

//----------------------------------------------

void ToolLimits::watchFile()
{
    if (!g_watcher)
    {
        g_watcher = new QFileSystemWatcher(this);
        connect(g_watcher, SIGNAL(fileChanged(QString)), this, SLOT(sltReload()));
        connect(g_watcher, SIGNAL(directoryChanged(QString)), this, SLOT(sltReload()));
    }
    const QString path = filePath();
    // The watcher forgets a path after the file was replaced by an editor, so
    // the paths are added again on every reload.
    if (QFileInfo(path).isFile() && !g_watcher->files().contains(path))
        g_watcher->addPath(path);
    const QString dir = QFileInfo(path).absolutePath();
    if (QFileInfo(dir).isDir() && !g_watcher->directories().contains(dir))
        g_watcher->addPath(dir);
}

//----------------------------------------------

int ToolLimits::value(const QString &key) const
{
    const QHash<QString, int>::const_iterator it = _values.constFind(key);
    if (it != _values.constEnd())
        return it.value();
    return defaultValue(key);
}

//----------------------------------------------

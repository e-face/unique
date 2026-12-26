#include "mainwindow.h"
//----------------------------------------------
#include "applocale.h"
#include "appsettings.h"
#include "checkstyle.h"
#include "mcphub.h"
#include "windowchrome.h"
//----------------------------------------------
#include <QApplication>
#include <QFontDatabase>
#include <QIcon>
#include <QTimer>
#ifdef Q_OS_WIN
#include <shlobj.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <windows.h>
#include <exception>
#endif

//----------------------------------------------

#ifdef Q_OS_WIN
static bool uniqueCrashPath(wchar_t *path, int size)
{
    wchar_t appData[MAX_PATH];
    if (SHGetFolderPathW(0, CSIDL_APPDATA | CSIDL_FLAG_CREATE, 0, 0, appData) != S_OK)
        return false;
    wchar_t dir[MAX_PATH];
    _snwprintf(dir, MAX_PATH, L"%s\\Unique", appData);
    CreateDirectoryW(dir, 0);
    _snwprintf(dir, MAX_PATH, L"%s\\Unique\\Unique", appData);
    CreateDirectoryW(dir, 0);
    _snwprintf(path, size, L"%s\\Unique_crash.log", dir);
    return true;
}

/** Raw return addresses: the one thing that still works inside a dying process. */
static void uniqueCrashStack(FILE *file)
{
    typedef USHORT (WINAPI *CaptureFn)(ULONG, ULONG, PVOID *, PULONG);
    CaptureFn capture = (CaptureFn)GetProcAddress(
                GetModuleHandleW(L"kernel32.dll"), "RtlCaptureStackBackTrace");
    if (!capture)
        return;
    void *frames[32];
    const USHORT count = capture(2, 32, frames, 0);
    for (USHORT i = 0; i < count; ++i)
        fprintf(file, "stack[%u]=%p\n", (unsigned)i, frames[i]);
}

/**
 * The record is appended, never truncated: the log holds both the access violation
 * filter and abort()/std::terminate/qFatal, which the SEH filter cannot see.
 * reason=abort|terminate|qFatal|exception, msg=..., code=0x..., addr=...
 */
static void uniqueCrashAppend(const char *reason, const char *msg, unsigned long code, void *addr)
{
    wchar_t path[MAX_PATH];
    if (!uniqueCrashPath(path, MAX_PATH))
        return;
    FILE *file = _wfopen(path, L"a");
    if (!file)
        return;
    fprintf(file, "reason=%s\n", reason ? reason : "unknown");
    if (msg && *msg)
        fprintf(file, "msg=%s\n", msg);
    fprintf(file, "code=0x%08lX\n", code);
    fprintf(file, "addr=%p\n", addr);
    uniqueCrashStack(file);
    fflush(file);
    fclose(file);
}

static LONG WINAPI uniqueCrashFilter(EXCEPTION_POINTERS *info)
{
    if (info && info->ExceptionRecord)
        uniqueCrashAppend("exception", "", (unsigned long)info->ExceptionRecord->ExceptionCode,
                          info->ExceptionRecord->ExceptionAddress);
    return EXCEPTION_CONTINUE_SEARCH;
}

static void uniqueOnAbort(int)
{
    uniqueCrashAppend("abort", "SIGABRT", 0, 0);
    _exit(134);
}

static void uniqueOnTerminate()
{
    const char *msg = "std::terminate";
    try
    {
        std::rethrow_exception(std::current_exception());
    }
    catch (const std::exception &error)
    {
        msg = error.what();
    }
    catch (...)
    {
    }
    uniqueCrashAppend("terminate", msg, 0, 0);
    _exit(3);
}

static QtMessageHandler uniquePrevHandler = 0;

/** qFatal (Qt asserts and friends) leaves a record and still reaches the normal path. */
static void uniqueMessageHandler(QtMsgType type, const QMessageLogContext &context,
                                 const QString &message)
{
    if (type == QtFatalMsg)
    {
        const QByteArray text = message.toLocal8Bit();
        uniqueCrashAppend("qFatal", text.constData(), 0, 0);
    }
    if (uniquePrevHandler)
        uniquePrevHandler(type, context, message);
}
#endif

//----------------------------------------------

int main(int argc, char *argv[])
{
#ifdef Q_OS_WIN
    // abort(), std::terminate and qFatal never reach the exception filter above.
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(uniqueCrashFilter);
    // MinGW has no _set_abort_behavior: signal(SIGABRT) is the only hook there.
    signal(SIGABRT, uniqueOnAbort);
    std::set_terminate(uniqueOnTerminate);
    uniquePrevHandler = qInstallMessageHandler(uniqueMessageHandler);

    // One scale for the whole process. Without this the process is DPI-unaware,
    // Windows bitmap-stretches the window and the interface changes size when it
    // is opened on a monitor with another DPI. The manifest is not used: the
    // awareness is raised here, before any window exists.
    typedef HRESULT (WINAPI *SetProcessDpiAwarenessFn)(int);
    typedef HRESULT (WINAPI *GetDpiForMonitorFn)(HMONITOR, int, UINT *, UINT *);
    HMODULE shcore = LoadLibraryW(L"shcore.dll");
    if (shcore)
    {
        SetProcessDpiAwarenessFn setAwareness =
            (SetProcessDpiAwarenessFn)GetProcAddress(shcore, "SetProcessDpiAwareness");
        if (setAwareness)
            setAwareness(1); // PROCESS_SYSTEM_DPI_AWARE

        // The scale comes from the system DPI once, at startup, and Qt does not
        // recompute it while the window moves from one monitor to another.
        if (qEnvironmentVariableIsEmpty("QT_SCALE_FACTOR")
            && qEnvironmentVariableIsEmpty("QT_AUTO_SCREEN_SCALE_FACTOR"))
        {
            GetDpiForMonitorFn dpiForMonitor =
                (GetDpiForMonitorFn)GetProcAddress(shcore, "GetDpiForMonitor");
            UINT dpiX = 96;
            UINT dpiY = 96;
            const POINT origin = { 0, 0 };
            HMONITOR primary = MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY);
            if (dpiForMonitor && primary
                && SUCCEEDED(dpiForMonitor(primary, 0 /* MDT_EFFECTIVE_DPI */,
                                           &dpiX, &dpiY))
                && dpiY > 0)
            {
                if (dpiY != 96)
                    qputenv("QT_SCALE_FACTOR", QByteArray::number(dpiY / 96.0, 'f', 3));
            }
        }
    }
#endif
    // Crisp icons on a scaled screen. AA_EnableHighDpiScaling is deliberately
    // off: in Qt 5.9 it recomputes the factor for every screen, which is exactly
    // the scale jump this code removes.
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps, true);

    QApplication app(argc, argv);
    // One checkbox look for every widget, including the composer boxes
    // (src/checkstyle.h); the base style stays the application default.
    app.setStyle(new CheckStyle());
    WindowChrome::install();
    app.setOrganizationName(QString::fromUtf8("Unique"));
    app.setApplicationName(QString::fromUtf8("Unique"));
    app.setWindowIcon(QIcon(QString::fromUtf8(":/icons/unique.png")));

    // The shipped fonts live in assets/defaults/font and are compiled into the
    // executable through fonts.qrc, so every distribution carries them.
    QString fontFamily;
    const QStringList fontFiles = QStringList()
        << QString::fromUtf8(":/font/DejaVuSansMono.ttf")
        << QString::fromUtf8(":/font/DejaVuSansMono-Bold.ttf")
        << QString::fromUtf8(":/font/DejaVuSansMono-Oblique.ttf")
        << QString::fromUtf8(":/font/DejaVuSansMono-BoldOblique.ttf");
    foreach (const QString &path, fontFiles)
    {
        const int id = QFontDatabase::addApplicationFont(path);
        if (id < 0 || !fontFamily.isEmpty())
            continue;
        const QStringList families = QFontDatabase::applicationFontFamilies(id);
        if (!families.isEmpty())
            fontFamily = families.first();
    }
    QFont appFont = app.font();
    if (!fontFamily.isEmpty())
        appFont.setFamily(fontFamily);
    // Smooth text rendering: keep the existing strategy bits and add explicit
    // antialiasing and quality preference, whether or not the font file was found.
    QFont::StyleStrategy strategy = appFont.styleStrategy();
    strategy = QFont::StyleStrategy(strategy | QFont::PreferAntialias | QFont::PreferQuality);
    appFont.setStyleStrategy(strategy);
    app.setFont(appFont);

    AppSettings::instance()->load();
    AppLocale::instance()->setLanguage(AppSettings::instance()->uiLanguage());

    MainWindow window;
    window.show();
    // MCP handshake can take a long time. The window is shown first;
    // the nested wait still processes events, so the UI stays usable.
    QTimer::singleShot(0, McpHub::instance(), SLOT(sltConnectAll()));
    return app.exec();
}

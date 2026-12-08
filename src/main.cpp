#include "mainwindow.h"
//----------------------------------------------
#include "applocale.h"
#include "appsettings.h"
#include "mcphub.h"
#include "windowchrome.h"
//----------------------------------------------
#include <QApplication>
#include <QFontDatabase>
#include <QIcon>
#include <QTimer>
#ifdef Q_OS_WIN
#include <shlobj.h>
#include <stdio.h>
#include <wchar.h>
#include <windows.h>
#endif

//----------------------------------------------

#ifdef Q_OS_WIN
static LONG WINAPI uniqueCrashFilter(EXCEPTION_POINTERS *info)
{
    wchar_t appData[MAX_PATH];
    wchar_t dir[MAX_PATH];
    wchar_t path[MAX_PATH];
    if (SHGetFolderPathW(0, CSIDL_APPDATA | CSIDL_FLAG_CREATE, 0, 0, appData) != S_OK)
        return EXCEPTION_CONTINUE_SEARCH;
    _snwprintf(dir, MAX_PATH, L"%s\\Unique", appData);
    CreateDirectoryW(dir, 0);
    _snwprintf(dir, MAX_PATH, L"%s\\Unique\\Unique", appData);
    CreateDirectoryW(dir, 0);
    _snwprintf(path, MAX_PATH, L"%s\\Unique_crash.log", dir);
    FILE *file = _wfopen(path, L"w");
    if (file && info && info->ExceptionRecord)
    {
        fprintf(file, "code=0x%08lX addr=%p\n",
                (unsigned long)info->ExceptionRecord->ExceptionCode,
                info->ExceptionRecord->ExceptionAddress);
        fclose(file);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
#endif

//----------------------------------------------

int main(int argc, char *argv[])
{
#ifdef Q_OS_WIN
    SetUnhandledExceptionFilter(uniqueCrashFilter);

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
    if (!fontFamily.isEmpty())
    {
        QFont appFont = app.font();
        appFont.setFamily(fontFamily);
        app.setFont(appFont);
    }

    AppSettings::instance()->load();
    AppLocale::instance()->setLanguage(AppSettings::instance()->uiLanguage());

    MainWindow window;
    window.show();
    // MCP handshake can take a long time. The window is shown first;
    // the nested wait still processes events, so the UI stays usable.
    QTimer::singleShot(0, McpHub::instance(), SLOT(sltConnectAll()));
    return app.exec();
}

#include "mainwindow.h"
#include "projectcontext.h"
#include "logoactivity.h"
//----------------------------------------------
#include "agent.h"
#include "toolcatalog.h"
#include "applocale.h"
#include "appicons.h"
#include "appsettings.h"
#include "autocomplete.h"
#include "appversion.h"
#include "aboutdialog.h"
#include "licensedialog.h"
#include "debugwindow.h"
#include "helpwindow.h"
#include "hotkeys.h"
#include "idgen.h"
#include "balancedialog.h"
#include "chatsession.h"
#include "checkstyle.h"
#include "composerinput.h"
#include "conversationwidget.h"
#include "docktitlebar.h"
#include "graphthumb.h"
#include "filechangestore.h"
#include "journalwidget.h"
#include "localserver.h"
#include "modelstore.h"
#include "knowledgestore.h"
#include "llmclient.h"
#include "modelcapabilities.h"
#include "openaicompatibleclient.h"
#include "projecttreedock.h"
#include "projectworkspace.h"
#include "recentprojects.h"
#include "blitzprojects.h"
#include "requesthistory.h"
#include "settingspage.h"
#include "shellwindow.h"
#include "teamschemaeditor.h"
#include "updatechecker.h"
#include "vcsrepo.h"
#include "usagestatswidget.h"
#include "worker.h"
#include "workergraphwidget.h"
#include "workermanager.h"
#include "workertypes.h"
//----------------------------------------------
#include <QAction>
#include <QApplication>
#include <QIcon>
#include <QStyle>
#include <QStyleOptionButton>
#include <QStyleOptionFrame>
#include <QtMath>
#include <QGuiApplication>
#include <QScreen>
#include <QCheckBox>
#include <QColor>
#include <QCloseEvent>
#include <QContextMenuEvent>
#include <QComboBox>
#include <QDateTime>
#include <QElapsedTimer>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDockWidget>
#include <QDir>
#include <QEvent>
#include <QEventLoop>
#include <QSplitter>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QInputDialog>
#include <QFileInfo>
#include <QFile>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMimeDatabase>
#include <QJsonObject>
#include <QImage>
#include <QPixmap>
#include <QBuffer>
#include <QKeySequence>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMouseEvent>
#include <QPalette>
#include <QMessageBox>
#include <QMetaObject>
#include <QKeyEvent>
#include <QPlainTextEdit>
#include <QPointer>
#include <QUrl>
#include <QTextCursor>
#include <QTemporaryFile>
#include <QProgressBar>
#include <QPushButton>
#include <QRegExp>
#include <QScrollArea>
#include <QSettings>
#include <QShowEvent>
#include <QSizePolicy>
#include <QSize>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QTimer>
#include <QThread>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>
#include <functional>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>
#ifdef Q_OS_WIN
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#endif
#ifndef Q_OS_WIN
#include <QDesktopWidget>
#endif

//----------------------------------------------

class BlitzDeleteButton : public QToolButton
{
public:
    explicit BlitzDeleteButton(QWidget *parent = 0)
        : QToolButton(parent)
    {
        setObjectName(QString::fromUtf8("blitzDeleteButton"));
        setFixedSize(18, 18);
        setAutoRaise(true);
        setFocusPolicy(Qt::NoFocus);
        setCursor(Qt::PointingHandCursor);
        setToolButtonStyle(Qt::ToolButtonIconOnly);
        setText(QString());
    }

protected:
    virtual void enterEvent(QEvent *event)
    {
        QToolButton::enterEvent(event);
        update();
    }
    virtual void leaveEvent(QEvent *event)
    {
        QToolButton::leaveEvent(event);
        update();
    }
    virtual void paintEvent(QPaintEvent *)
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        AppSettings *s = AppSettings::instance();
        const bool light = s->isLightTheme();
        QColor bg = underMouse() ? QColor(0xC4, 0x2B, 0x1C)
                                 : (light ? QColor(0x8C, 0x8C, 0x8C)
                                          : QColor(0x74, 0x7C, 0x86));
        p.setPen(Qt::NoPen);
        p.setBrush(bg);
        p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);
        p.setPen(QPen(Qt::white, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const qreal cx = width() / 2.0;
        const qreal cy = height() / 2.0;
        const qreal d = 3.4;
        p.drawLine(QPointF(cx - d, cy - d), QPointF(cx + d, cy + d));
        p.drawLine(QPointF(cx + d, cy - d), QPointF(cx - d, cy + d));
    }
};

//----------------------------------------------

class BlitzRowClickFilter : public QObject
{
public:
    explicit BlitzRowClickFilter(std::function<void()> onDoubleClick,
                                 std::function<void(const QPoint &)> onMenu = std::function<void(const QPoint &)>(),
                                 QObject *parent = 0)
        : QObject(parent)
        , _onDoubleClick(onDoubleClick)
        , _onMenu(onMenu)
    {
    }

protected:
    virtual bool eventFilter(QObject *, QEvent *event)
    {
        if (!event)
            return false;
        if (event->type() == QEvent::MouseButtonDblClick
            || event->type() == QEvent::MouseButtonRelease)
        {
            QMouseEvent *mouse = static_cast<QMouseEvent *>(event);
            if (event->type() == QEvent::MouseButtonRelease
                && mouse->button() != Qt::LeftButton)
                return false;
            if (_onDoubleClick)
                _onDoubleClick();
            return true;
        }
        if (event->type() == QEvent::ContextMenu && _onMenu)
        {
            QContextMenuEvent *menuEvent = static_cast<QContextMenuEvent *>(event);
            _onMenu(menuEvent->globalPos());
            return true;
        }
        return false;
    }

private:
    std::function<void()> _onDoubleClick;
    std::function<void(const QPoint &)> _onMenu;
};

class BlitzRenameKeyFilter : public QObject
{
public:
    explicit BlitzRenameKeyFilter(std::function<void()> onCancel,
                                  QObject *parent = 0)
        : QObject(parent)
        , _onCancel(onCancel)
    {
    }

protected:
    virtual bool eventFilter(QObject *watched, QEvent *event)
    {
        if (!event)
            return false;
        if (event->type() == QEvent::KeyPress)
        {
            QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
            if (keyEvent->key() == Qt::Key_Escape)
            {
                if (_onCancel)
                    _onCancel();
                return true;
            }
        }
        else if (event->type() == QEvent::FocusOut)
        {
            QWidget *widget = qobject_cast<QWidget *>(watched);
            if (widget && widget->property("blitzEditing").toBool())
            {
                if (_onCancel)
                    _onCancel();
            }
        }
        return false;
    }

private:
    std::function<void()> _onCancel;
};

class ProjectStoreTrashThread : public QThread
{
public:
    explicit ProjectStoreTrashThread(QString path, QObject *parent = 0)
        : QThread(parent)
        , _path(path)
    {
        setPriority(QThread::LowPriority);
        connect(this, SIGNAL(finished()), this, SLOT(deleteLater()));
    }

protected:
    virtual void run()
    {
        if (_path.isEmpty())
            return;
        QDir folder(_path);
        folder.removeRecursively();
    }

private:
    QString _path;
};

//----------------------------------------------

struct ChatSaveJob
{
    QList<ChatSnapshot> dirty;
    QList<ChatSnapshot> index;
    QString activeId;
    // Store folder of the project the job was built for. The job runs on a
    // worker thread while the user may already have switched to another
    // project; writing to the then active store deleted that project's chats.
    QString storeDir;
};

//----------------------------------------------

static void writeChatSaveJob(const ChatSaveJob &job)
{
    for (int i = 0; i < job.dirty.size(); ++i)
    {
        if (job.storeDir.isEmpty())
            ChatStore::saveChat(job.dirty.at(i));
        else
            ChatStore::saveChatInDir(job.storeDir, job.dirty.at(i));
    }
    if (job.storeDir.isEmpty())
        ChatStore::save(job.index, job.activeId);
    else
        ChatStore::saveInDir(job.storeDir, job.index, job.activeId);
}

//----------------------------------------------

class ChatSaveThread : public QThread
{
public:
    explicit ChatSaveThread(const ChatSaveJob &job, QObject *parent = 0)
        : QThread(parent)
        , _job(job)
    {
        setPriority(QThread::LowPriority);
    }

protected:
    virtual void run()
    {
        writeChatSaveJob(_job);
    }

private:
    ChatSaveJob _job;
};

//----------------------------------------------

/**
 * @brief Reads the chat store on a worker thread.
 *
 * Started as soon as the project root is known, so the chat files are parsed
 * while the rest of the window is still being built. The UI thread only waits
 * for the finished list and then creates the sessions from it.
 */
class ChatLoadThread : public QThread
{
public:
    explicit ChatLoadThread(QObject *parent = 0)
        : QThread(parent)
        , ok(false)
    {
    }

    bool                ok;
    QList<ChatSnapshot> shots;
    QString             activeId;

protected:
    virtual void run()
    {
        ok = ChatStore::load(&shots, &activeId);
    }
};

//----------------------------------------------

class SessionTabBar : public QTabBar
{
public:
    explicit SessionTabBar(QWidget *parent = 0)
        : QTabBar(parent)
        , _graphPage(0)
        , _journalPage(0)
        , _blinkOn(false)
    {
        setExpanding(false);
        setElideMode(Qt::ElideRight);
        setUsesScrollButtons(true);
    }

    void setGraphPage(QWidget *page)
    {
        _graphPage = page;
        update();
    }

    void setJournalPage(QWidget *page)
    {
        _journalPage = page;
        update();
    }

    void setBusyIndexes(const QList<int> &indexes)
    {
        if (_busy == indexes)
            return;
        _busy = indexes;
        update();
    }

    void setPermissionIndexes(const QList<int> &indexes)
    {
        if (_permission == indexes)
            return;
        _permission = indexes;
        for (int i = 0; i < count(); ++i)
        {
            if (_permission.contains(i))
                setTabTextColor(i, QColor(250, 250, 250));
            else
                setTabTextColor(i, AppSettings::instance()->textColor());
        }
        update();
    }

    void setBlinkOn(bool on)
    {
        if (_blinkOn == on)
            return;
        _blinkOn = on;
        if (!_busy.isEmpty())
            update();
    }

protected:
    virtual void paintEvent(QPaintEvent *event)
    {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        AppSettings *s = AppSettings::instance();
        const QColor border = s->borderColor();
        const QColor win = s->windowColor();
        const QColor panel = s->panelColor();
        const QColor textColor = s->textColor();
        const QColor muted = s->mutedTextColor();
        painter.fillRect(rect(), win);

        for (int i = 0; i < count(); ++i)
        {
            const QRect r = tabRect(i).adjusted(1, 2, -1, 0);
            const bool active = (i == currentIndex());
            QColor bg = active ? panel : win;
            if (_permission.contains(i))
                bg = QColor(199, 93, 66, 235);
            painter.setPen(QPen(border, 1));
            painter.setBrush(bg);
            painter.drawRoundedRect(r, 8, 8);

            const QRect textRect = tabRect(i).adjusted(10, 0, -24, 0);
            const QString shown = fontMetrics().elidedText(tabText(i), Qt::ElideRight,
                                                          qMax(8, textRect.width()));
            painter.setPen(_permission.contains(i)
                               ? QColor(250, 250, 250)
                               : (active ? textColor : muted));
            painter.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, shown);
        }

        if (_busy.isEmpty())
            return;
        const int alpha = _blinkOn ? 210 : 75;
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(34, 197, 94, alpha), 1.6));
        foreach (int index, _busy)
        {
            if (index < 0 || index >= count())
                continue;
            // The ring must stay inside the visible tab: intersect with the bar
            // rect so a short bar cannot clip the glow at its top edge.
            QRect r = tabRect(index).adjusted(3, 3, -3, -1);
            r = r.intersected(rect().adjusted(1, 1, -1, -1));
            if (r.width() < 6 || r.height() < 6)
                continue;
            painter.drawRoundedRect(r, 8, 8);
        }
    }

private:
    QWidget    *_graphPage;
    QWidget    *_journalPage;
    QList<int>  _busy;
    QList<int>  _permission;
    bool        _blinkOn;
};

//----------------------------------------------

class PillStatusBar : public QStatusBar
{
public:
    explicit PillStatusBar(QWidget *parent = 0)
        : QStatusBar(parent)
    {
    }

protected:
    virtual void paintEvent(QPaintEvent *event)
    {
        Q_UNUSED(event);
        AppSettings *s = AppSettings::instance();
        QPainter p(this);
        p.fillRect(rect(), s->windowColor());
        const QObjectList kids = children();
        for (int i = 0; i < kids.size(); ++i)
        {
            QWidget *w = qobject_cast<QWidget *>(kids.at(i));
            if (w && w->isVisible()
                && w->objectName() == QString::fromUtf8("statusLiveAction"))
                return;
        }

        const QString msg = currentMessage();
        if (msg.isEmpty())
            return;

        int right = width() - 8;
        for (int i = 0; i < kids.size(); ++i)
        {
            QWidget *w = qobject_cast<QWidget *>(kids.at(i));
            if (!w || !w->isVisible() || w->x() <= 2)
                continue;
            right = qMin(right, w->x() - 4);
        }
        const int maxW = right - 12;
        if (maxW < 32)
            return;

        p.setRenderHint(QPainter::Antialiasing, true);

        const QFontMetrics fm(font());
        const int padX = 8;
        const int pillW = qMin(maxW, qMax(32, fm.width(msg) + padX * 2));
        const int pillH = qMin(height() - 6, fm.height() + 6);
        const QRect pill(8, qMax(2, (height() - pillH) / 2), pillW, pillH);
        p.setPen(QPen(s->borderColor(), 1));
        p.setBrush(s->panelColor());
        p.drawRoundedRect(pill, 6, 6);
        p.setPen(s->textColor());
        const QString shown = fm.elidedText(msg, Qt::ElideRight, pill.width() - padX * 2);
        p.drawText(pill.adjusted(padX, 0, -padX, 0),
                   Qt::AlignVCenter | Qt::AlignLeft, shown);
    }
};

//----------------------------------------------

class SessionTabWidget : public QTabWidget
{
public:
    explicit SessionTabWidget(QWidget *parent = 0)
        : QTabWidget(parent)
        , _bar(new SessionTabBar(this))
    {
        setTabBar(_bar);
    }

    SessionTabBar *sessionBar() const
    {
        return _bar;
    }

private:
    SessionTabBar *_bar;
};

//----------------------------------------------

class CaptionButton : public QToolButton
{
public:
    enum Kind
    {
        Min,
        Max,
        Close
    };

    explicit CaptionButton(Kind kind, QWidget *parent = 0)
        : QToolButton(parent)
        , _kind(kind)
        , _maximized(false)
    {
        setAutoRaise(true);
        setFocusPolicy(Qt::NoFocus);
        setCursor(Qt::ArrowCursor);
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        setFixedWidth(46);
        setMinimumHeight(32);
    }

    void setMaximized(bool on)
    {
        if (_maximized == on)
            return;
        _maximized = on;
        update();
    }

protected:
    virtual void enterEvent(QEvent *event)
    {
        QToolButton::enterEvent(event);
        update();
    }

    virtual void leaveEvent(QEvent *event)
    {
        QToolButton::leaveEvent(event);
        update();
    }

    virtual void paintEvent(QPaintEvent *)
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);
        const bool hot = underMouse();
        if (hot)
        {
            if (_kind == Close)
                painter.fillRect(rect(), QColor(0xC4, 0x2B, 0x1C));
            else
            {
                const QColor wash = AppSettings::instance()->isLightTheme()
                                    ? QColor(0, 0, 0, 18)
                                    : QColor(255, 255, 255, 28);
                painter.fillRect(rect(), wash);
            }
        }
        QColor ink = AppSettings::instance()->textColor();
        if (_kind == Close && hot)
            ink = QColor(Qt::white);
        painter.setPen(QPen(ink, 1.15));
        const int cx = width() / 2;
        const int cy = height() / 2;
        const int s = 5;
        if (_kind == Min)
        {
            painter.drawLine(cx - s, cy, cx + s, cy);
            return;
        }
        if (_kind == Close)
        {
            painter.drawLine(cx - s, cy - s, cx + s, cy + s);
            painter.drawLine(cx - s, cy + s, cx + s, cy - s);
            return;
        }
        if (_maximized)
        {
            painter.drawRect(cx - s + 2, cy - s, 8, 8);
            painter.drawLine(cx - s, cy - s + 3, cx - s + 2, cy - s + 3);
            painter.drawLine(cx - s, cy - s + 3, cx - s, cy + s);
            painter.drawLine(cx - s, cy + s, cx + s - 2, cy + s);
            return;
        }
        painter.drawRect(cx - s, cy - s, s * 2, s * 2);
    }

private:
    Kind _kind;
    bool _maximized;
};

//----------------------------------------------

class CaptionIconButton : public QToolButton
{
public:
    explicit CaptionIconButton(QWidget *parent = 0)
        : QToolButton(parent)
    {
        setAutoRaise(true);
        setFocusPolicy(Qt::NoFocus);
        setCursor(Qt::ArrowCursor);
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        setFixedWidth(28);
        setMinimumHeight(32);
        setIcon(AppIcons::titleIcon());
        setIconSize(QSize(16, 16));
        setObjectName(QString::fromUtf8("captionIcon"));
    }

protected:
    virtual void mouseDoubleClickEvent(QMouseEvent *event)
    {
        if (event->button() == Qt::LeftButton && window())
        {
            window()->close();
            event->accept();
            return;
        }
        QToolButton::mouseDoubleClickEvent(event);
    }
};

//----------------------------------------------

class WindowCaptionBar : public QWidget
{
public:
    explicit WindowCaptionBar(QWidget *parent = 0)
        : QWidget(parent)
        , _drag(false)
        , _lastPressMs(0)
    {
        setAttribute(Qt::WA_StyledBackground, true);
        setObjectName(QString::fromUtf8("windowCaption"));
        setMinimumHeight(32);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setCursor(Qt::ArrowCursor);
    }

protected:
    virtual void mousePressEvent(QMouseEvent *event)
    {
#ifndef Q_OS_WIN
        if (event->button() == Qt::LeftButton && window() && !window()->isMaximized()
            && !window()->property("linuxMaximized").toBool())
        {
            _drag = true;
            _offset = event->globalPos() - window()->frameGeometry().topLeft();
            event->accept();
            return;
        }
#else
        if (event->button() == Qt::LeftButton && window())
        {
            const ulong now = event->timestamp();
            if (_lastPressMs && now - _lastPressMs < ulong(QApplication::doubleClickInterval()))
            {
                _lastPressMs = 0;
                QMetaObject::invokeMethod(window(), "sltCaptionMax");
                event->accept();
                return;
            }
            _lastPressMs = now;
            HWND hwnd = reinterpret_cast<HWND>(window()->winId());
            ReleaseCapture();
            SendMessage(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
            event->accept();
            return;
        }
#endif
        QWidget::mousePressEvent(event);
    }

    virtual void mouseMoveEvent(QMouseEvent *event)
    {
#ifndef Q_OS_WIN
        if (_drag && window() && (event->buttons() & Qt::LeftButton))
        {
            window()->move(event->globalPos() - _offset);
            event->accept();
            return;
        }
#else
        Q_UNUSED(event);
#endif
        QWidget::mouseMoveEvent(event);
    }

    virtual void mouseReleaseEvent(QMouseEvent *event)
    {
        _drag = false;
        QWidget::mouseReleaseEvent(event);
    }

    virtual void mouseDoubleClickEvent(QMouseEvent *event)
    {
#ifndef Q_OS_WIN
        if (event->button() == Qt::LeftButton && window())
        {
            QMetaObject::invokeMethod(window(), "sltCaptionMax");
            event->accept();
            return;
        }
#else
        Q_UNUSED(event);
#endif
        QWidget::mouseDoubleClickEvent(event);
    }

private:
    bool   _drag;
    QPoint _offset;
    ulong  _lastPressMs;
};

//----------------------------------------------

struct OpenProject
{
    OpenProject()
        : context(0)
        , workers(0)
        , tabs(0)
        , journal(0)
        , graph(0)
        , projectSettingsPage(0)
        , nextChatNumber(0)
        , storeEnabled(false)
        , graphDirty(true)
        , chatsLoaded(false)
    {
    }

    QString root;
    ProjectContext *context;
    WorkerManager *workers;
    SessionTabWidget *tabs;
    JournalWidget *journal;
    WorkerGraphWidget *graph;
    SettingsPage *projectSettingsPage;
    QList<ChatSession *> sessions;
    int nextChatNumber;
    QString pendingActiveId;
    QString composerDraft;
    bool storeEnabled;
    bool graphDirty;
    bool chatsLoaded;
};

//----------------------------------------------

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , _boundContext(0)
    , _activeProject(0)
    , _emptyWorkers(0)
    , _emptyTabs(0)
    , _emptyJournal(0)
    , _emptyGraph(0)
    , _emptyProjectSettingsPage(0)
    , _projectStack(0)
    , _projectListSeparator(0)
    , _closeProjectAction(0)
    , _workers(new WorkerManager(static_cast<ProjectContext *>(0), this))
    , _tabs(0)
    , _tabBar(0)
    , _tabBlinkTimer(0)
    , _saveChatsTimer(0)
    , _uiRefreshTimer(0)
    , _profilesApplyTimer(0)
    , _uiRefreshTree(false)
    , _graphDirty(true)
    , _tabBlinkOn(false)
    , _graph(0)
    , _journal(0)
    , _settingsPage(0)
    , _projectSettingsPage(0)
    , _projectDock(0)
    , _graphThumbDock(0)
    , _blitzDock(0)
    , _blitzList(0)
    , _blitzEmptyLabel(0)
    , _dockTabsPending(false)
    , _fileMenu(0)
    , _windowMenu(0)
    , _workerMenu(0)
    , _projectMenu(0)
    , _vcsMenu(0)
    , _helpMenu(0)
    , _recentMenu(0)
    , _balanceAction(0)
    , _quitAction(0)
    , _windowChatAction(0)
    , _windowShellAction(0)
    , _projectTreeAction(0)
    , _windowGraphAction(0)
    , _windowJournalAction(0)
    , _windowBlitzAction(0)
    , _windowSettingsAction(0)
    , _workerCompactAction(0)
    , _workerInterruptAction(0)
    , _helpStatsAction(0)
    , _helpGuideAction(0)
    , _helpUpdateAction(0)
    , _helpAboutAction(0)
    , _helpLicenseAction(0)
    , _openProjectAction(0)
    , _newProjectMenu(0)
    , _newProjectDirectoryAction(0)
    , _newProjectExistingAction(0)
    , _newBlitzProjectAction(0)
    , _openLastAction(0)
    , _fileClearAction(0)
    , _clearAction(0)
    , _showChatAction(0)
    , _showGraphAction(0)
    , _showJournalAction(0)
    , _prevConfirmAction(0)
    , _nextConfirmAction(0)
    , _projectSettingsAction(0)
    , _projectSchemaAction(0)
    , _projectMySchemaAction(0)
    , _vcsCommitAction(0)
    , _vcsPushAction(0)
    , _vcsPullAction(0)
    , _vcsNewBranchAction(0)
    , _vcsSwitchBranchAction(0)
    , _vcsAddAction(0)
    , _inspectRequestsCheck(0)
    , _inspectResponsesCheck(0)
    , _debugWindow(0)
    , _helpWindow(0)
    , _composerBar(0)
    , _composerSplitter(0)
    , _composerSplitterSaveTimer(0)
    , _composerSplitterUserMoved(false)
    , _composerSplitterAdjusting(false)
    , _graphThumb(0)
    , _thumbRefreshPending(false)
    , _composer(0)
    , _composerLiveAlpha(255)
    , _liveStatusLabel(0)
    , _progressBar(0)
    , _modelDownloadLabel(0)
    , _modelDownloadBar(0)
    , _modelDownloadHideTimer(0)
    , _modelDownloadNoticeActive(false)
    , _modelDownloadNoticeOk(false)
    , _workTimeLabel(0)
    , _changedFilesLabel(0)
    , _addedLinesLabel(0)
    , _removedLinesLabel(0)
    , _projectMeterTimer(0)
    , _chatSaveThread(0)
    , _lastPumpMs(0)
    , _uiBeatTimer(0)
    , _uiLastBeatMs(0)
    , _uiStepStartMs(0)
    , _uiEvtLastMs(0)
    , _uiEvtPrevType(0)
    , _uiEvtCount(0)
    , _uiEvtGapMs(0)
    , _progressDepth(0)
    , _nextChatNumber(0)
    , _chatsShown(false)
    , _closing(false)
    , _resetting(false)
    , _loadingProject(false)
    , _projectStoreEnabled(false)
    , _appWindowLayoutRestored(false)
    , _chatSavePending(false)
    , _pendingSwitchLoad(false)
    , _pendingSwitchTries(0)
    , _pendingBlitzFocus(false)
    , _updateChecker(new UpdateChecker(this))
    , _updateCheckScheduled(false)
    , _vcsBusy(false)
    , _captionBar(0)
    , _menuBar(0)
    , _captionMin(0)
    , _captionMax(0)
    , _captionClose(0)
    , _captionIcon(0)
    , _resizeEdge(0)
    , _hoverEdge(0)
    , _edgeCursorOn(false)
    , _linuxMaximized(false)
    , _winFrameReady(false)
{
#ifndef Q_OS_WIN
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
#endif
    setWindowTitle(QString::fromUtf8("%1 %2")
                       .arg(QString::fromUtf8(UNIQUE_APP_NAME),
                            QString::fromUtf8(UNIQUE_APP_VERSION)));
    setWindowIcon(AppIcons::appIcon());
    resize(960, 720);
    setStatusBar(new PillStatusBar(this));

    setupUi();
    _emptyWorkers = _workers;
    _emptyTabs = _tabs;
    _emptyJournal = _journal;
    _emptyGraph = _graph;
    _emptyProjectSettingsPage = _projectSettingsPage;
    setupCaption();
    setupMenus();
    applyHotkeys();
    connect(AppLocale::instance(), SIGNAL(languageChanged(QString)),
            this, SLOT(sltLocaleChanged(QString)));
    connect(AppSettings::instance(), SIGNAL(modelLanguageChanged(QString)),
            this, SLOT(sltModelLanguageChanged(QString)));
    connectWorkerManager(_workers);
    connect(AppSettings::instance(), SIGNAL(usageChanged()),
            this, SLOT(sltUsageChanged()));
    connect(ProjectContext::notifier(), SIGNAL(activeChanged(ProjectContext*)),
            this, SLOT(sltActiveProjectContextChanged(ProjectContext*)));
    sltActiveProjectContextChanged(ProjectContext::active());
    loadSettings();
    applyProjectDirectory();
    // Every downloaded local model has its profile: a missing one (for example
    // after a lost settings file) is created here, once per start. Profiles the
    // user deleted by hand are remembered and left alone.
    AppSettings::instance()->ensureLocalModelProfiles();

    sltBusyChanged(false);
    statusBar()->showMessage(tr("Open or create a project"));
#ifndef Q_OS_WIN
    qApp->installEventFilter(this);
#endif
}

//----------------------------------------------

MainWindow::~MainWindow()
{
    _closing = true;
    waitForChatLoad();
    saveAppWindowLayout();
    if (_activeProject)
    {
        saveOpenChats(true);
        sltSaveSettings();
    }
    shutdownOpenProjects();
}

//----------------------------------------------

void MainWindow::closeEvent(QCloseEvent *event)
{
    _closing = true;
    waitForChatLoad();
    if (statusBar())
        statusBar()->showMessage(tr("Saving…"));
    saveAppWindowLayout();
    if (_activeProject)
    {
        saveProjectUiState();
        saveOpenChats(true);
        sltSaveSettings();
    }
    shutdownOpenProjects();
    QMainWindow::closeEvent(event);
}

//----------------------------------------------

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
#ifdef Q_OS_WIN
    polishWindowsFrame();
#endif
    refreshBlitzList();
    configureDockTabBars();
    // One automatic check after the window is shown: in the constructor the window is not visible yet.
    if (!_updateCheckScheduled && _updateChecker)
    {
        _updateCheckScheduled = true;
        QTimer::singleShot(0, _updateChecker, SLOT(sltAutoCheck()));
    }
    if (_chatsShown)
        return;
    _chatsShown = true;
    restoreAppWindowLayout();
    if (!hasOpenProject())
    {
        updateComposerState();
        updateProjectActions();
        statusBar()->showMessage(tr("Open or create a project"));
        return;
    }
    beginStatusProgress(tr("Loading project"), 0);
    loadOpenChats();
    restoreProjectUiState(false);
    sltWorkerTreeChanged();
    resumeWorkers();
    endStatusProgress(tr("Done"));
    updateComposerState();
    updateProjectActions();
}

//----------------------------------------------

void MainWindow::syncComposerSplitterToHint()
{
    if (!_composerSplitter || !_composerBar || _composerSplitter->count() < 2)
        return;
    const QList<int> sizes = _composerSplitter->sizes();
    if (sizes.size() < 2)
        return;
    const int total = sizes.at(0) + sizes.at(1);
    if (total <= 0)
        return;
    int want = 0;
    if (_composerSplitterUserMoved)
    {
        // The user's handle position is kept; only the minimum heights that
        // would hide the tab area or the composer are enforced.
        const int minHeight = _composerBar->minimumSizeHint().height();
        const int minTop = qMax(60, _projectStack
                                         ? _projectStack->minimumSizeHint().height()
                                         : 0);
        if (sizes.at(1) >= minHeight && sizes.at(0) >= minTop)
            return;
        want = qMax(minHeight, total - minTop);
    }
    else
    {
        // Before the user drags the handle the composer grows and shrinks by
        // its content, as it did in the plain vertical layout.
        want = _composerBar->sizeHint().height();
    }
    want = qBound(0, want, total);
    if (sizes.at(1) == want)
        return;
    QList<int> next;
    next << total - want << want;
    _composerSplitterAdjusting = true;
    _composerSplitter->setSizes(next);
    _composerSplitterAdjusting = false;
}

//----------------------------------------------

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (_uiBeatTimer)
    {
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        if (_uiEvtLastMs > 0)
        {
            const qint64 gap = now - _uiEvtLastMs;
            ++_uiEvtCount;
            _uiEvtGapMs += gap;
            // The heartbeat fires every 50 ms while the loop is free, so an old
            // beat means the gap was a real block, not idle time.
            const bool blocked = (_uiLastBeatMs > 0 && now - _uiLastBeatMs >= 150);
            if (gap >= 80 && blocked)
                uiLogLine(QString::fromUtf8("SLOW %1 ms after event=%2 on=%3\n")
                              .arg(gap)
                              .arg(_uiEvtPrevType)
                              .arg(_uiEvtPrevClass));
        }
        _uiEvtLastMs = now;
        _uiEvtPrevType = event ? int(event->type()) : 0;
        _uiEvtPrevClass = watched ? QString::fromLatin1(watched->metaObject()->className())
                                  : QString::fromUtf8("?");
    }
    if (watched == _composerBar && event && event->type() == QEvent::LayoutRequest
        && _composerSplitter && !_composerSplitterAdjusting)
    {
        syncComposerSplitterToHint();
    }
    if (watched == _blitzDock && event && event->type() == QEvent::Show && _blitzList)
    {
        // Blitz folders are created outside the program too: refresh the list
        // every time the dock is shown again.
        refreshBlitzList();
    }
    if (watched == this && event && event->type() == QEvent::WindowActivate
        && _blitzList && !_closing)
    {
        // Returning to the window is the second moment the disk may hold new
        // blitz projects; the active blitz row is selected again as well.
        refreshBlitzList();
    }
    if ((watched == this || watched == _projectDock || watched == _graphThumbDock
         || watched == _blitzDock)
        && event
        && (event->type() == QEvent::LayoutRequest || event->type() == QEvent::Show
            || event->type() == QEvent::Hide || event->type() == QEvent::WindowTitleChange
            || event->type() == QEvent::Polish || event->type() == QEvent::ParentChange
            || event->type() == QEvent::ChildAdded || event->type() == QEvent::ChildRemoved))
    {
        scheduleDockTabBars();
    }
    if (QTabBar *bar = qobject_cast<QTabBar *>(watched))
    {
        // Qt's dock group window shows its tab bar again on every layout pass.
        // Cancel the show event and leave the bar in the hidden state without
        // calling hide() here: hide() triggers another layout pass and may
        // destroy the group window while its event is still being delivered.
        if (event && event->type() == QEvent::Show && bar != _tabBar
            && !qobject_cast<QTabWidget *>(bar->parentWidget()))
        {
            bar->setAttribute(Qt::WA_WState_Hidden, true);
            bar->setAttribute(Qt::WA_WState_Visible, false);
            scheduleDockTabBars();
            return true;
        }
        if (event
            && (event->type() == QEvent::LayoutRequest || event->type() == QEvent::Hide
                || event->type() == QEvent::Resize || event->type() == QEvent::ParentChange
                || event->type() == QEvent::StyleChange || event->type() == QEvent::FontChange
                || event->type() == QEvent::PaletteChange || event->type() == QEvent::Polish))
        {
            scheduleDockTabBars();
        }
    }
    if (watched == _blitzList && event && event->type() == QEvent::KeyPress)
    {
        QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::Key_F2 && _blitzList->currentItem())
        {
            startBlitzRename(_blitzList->currentItem()->data(Qt::UserRole).toString());
            return true;
        }
    }
    if (watched == _composer && event && event->type() == QEvent::KeyPress)
    {
        QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter)
        {
            // The shown list of the sent requests takes the Enter itself: it
            // substitutes the highlighted request instead of sending.
            if (_composerBar && _composerBar->isHistoryListShown())
                return QMainWindow::eventFilter(watched, event);
            if (!(keyEvent->modifiers() & Qt::ShiftModifier)
                && _composerBar && _composerBar->isSendEnabled())
            {
                sltComposerSend();
                return true;
            }
        }
        return QMainWindow::eventFilter(watched, event);
    }

#ifndef Q_OS_WIN
    if (event && handleLinuxFrameEvent(watched, event))
        return true;
#endif
    return QMainWindow::eventFilter(watched, event);
}

//----------------------------------------------

void MainWindow::sltClear()
{
    if (_resetting || !hasOpenProject())
        return;

    QMessageBox box(this);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle(tr("Clear all"));
    box.setText(tr("Clear the project to a freshly created state?\n"
                   "Chats, workers, session log, knowledge base, "
                   "token statistics, and project settings in ___project___\n"
                   "will be deleted (presets and permissions will be taken again\n"
                   "from the program settings). The working folder sources and\n"
                   "API keys will not change."));
    box.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    box.setDefaultButton(QMessageBox::No);
    box.setButtonText(QMessageBox::Yes, tr("Clear"));
    box.setButtonText(QMessageBox::No, tr("Cancel"));
    AppSettings *s = AppSettings::instance();
    box.setStyleSheet(QString::fromUtf8(
                          "QMessageBox { background:%1; color:%2; }"
                          "QMessageBox QLabel { color:%2; background:transparent; }"
                          "QPushButton { background:%3; color:%2; border:1px solid %4;"
                          "  border-radius:4px; padding:5px 12px; }")
                          .arg(s->panelColor().name(),
                               s->textColor().name(),
                               s->inputColor().name(),
                               s->borderColor().name()));
    if (box.exec() != QMessageBox::Yes)
        return;

    _resetting = true;
    foreach (ChatSession *session, _sessions)
    {
        if (session && session->agent())
            session->agent()->abort();
    }
    if (_workers)
    {
        foreach (Worker *worker, _workers->workers())
        {
            if (worker)
                worker->quitBlockingLoops();
        }
    }
    QMetaObject::invokeMethod(this, "sltResetWorkspace", Qt::QueuedConnection);
}

//----------------------------------------------

void MainWindow::sltResetWorkspace()
{
    _resetting = true;
    if (!hasOpenProject())
    {
        discardSessionUi();
        if (_journal)
            _journal->clearMessages();
        sltShowGraph();
        _resetting = false;
        updateComposerState();
        updateProjectActions();
        statusBar()->showMessage(tr("Open or create a project"));
        return;
    }

    const QString root = projectWorkspace()->root();
    const QString store = AppSettings::projectStoreDir(root);

    discardSessionUi();
    if (_journal)
        _journal->clearMessages();

    FileChangeStore::instance()->forget();
    KnowledgeStore::instance()->invalidate();
    if (_projectDock)
        _projectDock->releaseFileModel();

    // As when creating a project: remove ___project___ and bring it up again.
    if (!retireProjectStore(store))
    {
        QMessageBox box(this);
        box.setIcon(QMessageBox::Warning);
        box.setWindowTitle(tr("Clear all"));
        box.setText(tr("Could not remove the ___project___ folder.\n"
                       "Close programs that are holding the project files and try again."));
        box.setStandardButtons(QMessageBox::Ok);
        box.setButtonText(QMessageBox::Ok, tr("OK"));
        AppSettings *s = AppSettings::instance();
        box.setStyleSheet(QString::fromUtf8(
                              "QMessageBox { background:%1; color:%2; }"
                              "QMessageBox QLabel { color:%2; background:transparent; }"
                              "QPushButton { background:%3; color:%2; border:1px solid %4;"
                              "  border-radius:4px; padding:5px 12px; }")
                              .arg(s->panelColor().name(),
                                   s->textColor().name(),
                                   s->inputColor().name(),
                                   s->borderColor().name()));
        box.exec();
        // A partial UI reset is already done; bring up an empty session without a wipe.
        AppSettings::instance()->reseedOpenProject();
        AppSettings::instance()->resetUsage();
    }
    else
    {
        AppSettings::instance()->reseedOpenProject();
        ensureProjectStore();
        FileChangeStore::instance()->setRoot(root, false);
    }

    if (_projectSettingsPage)
    {
        _projectSettingsPage->setProjectPath(root);
        _projectSettingsPage->reloadAll();
    }
    if (_projectDock)
        _projectDock->setProjectRoot(root);

    sltNewChat();
    restoreProjectUiState(true);
    _resetting = false;
    if (rootSession() && rootSession()->agent())
        rootSession()->agent()->refreshContextUsage();
    saveOpenChats();
    sltBusyChanged(false);
    updateComposerState();
    updateProjectActions();
    statusBar()->showMessage(tr("Project cleared — just like a freshly created one."));
}

//----------------------------------------------

//----------------------------------------------

int MainWindow::askStyledQuestion(QString title, QString text, QString yesText, QString noText)
{
    QMessageBox box(this);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle(title);
    box.setText(text);
    box.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
    box.setDefaultButton(QMessageBox::No);
    box.setButtonText(QMessageBox::Yes, yesText);
    box.setButtonText(QMessageBox::No, noText);
    AppSettings *s = AppSettings::instance();
    box.setStyleSheet(QString::fromUtf8(
                          "QMessageBox { background:%1; color:%2; }"
                          "QMessageBox QLabel { color:%2; background:transparent; }"
                          "QPushButton { background:%3; color:%2; border:1px solid %4;"
                          "  border-radius:4px; padding:5px 12px; }")
                          .arg(s->panelColor().name(),
                               s->textColor().name(),
                               s->inputColor().name(),
                               s->borderColor().name()));
    return box.exec();
}

//----------------------------------------------

QString MainWindow::workspaceRootFromSelection(QString selected) const
{
    const QString path = QDir::cleanPath(selected.trimmed());
    if (path.isEmpty())
        return QString();
    const QFileInfo info(path);
    if (!info.exists() || !info.isDir())
        return QString();
    if (info.fileName() == QString::fromUtf8("___project___"))
        return QDir::cleanPath(info.absolutePath());
    if (QDir(AppSettings::projectStoreDir(path)).exists())
        return path;
    return QString();
}

//----------------------------------------------

void MainWindow::sltActiveProjectContextChanged(ProjectContext *context)
{
    if (_boundContext)
    {
        disconnect(_boundContext, 0, this, 0);
        _boundContext = 0;
    }
    _boundContext = context;
    if (_boundContext)
    {
        connect(_boundContext, SIGNAL(fileChangeLoadProgress(int,int,QString)),
                this, SLOT(sltFileChangeLoadProgress(int,int,QString)));
        connect(_boundContext, SIGNAL(fileChangesChanged()),
                this, SLOT(sltRefreshProjectMeters()));
    }
}

//----------------------------------------------

ProjectWorkspace *MainWindow::projectWorkspace() const
{
    ProjectContext *context = ProjectContext::active();
    return context ? context->workspace() : 0;
}

//----------------------------------------------

void MainWindow::persistAndStopCurrentProject()
{
    foreach (ChatSession *session, _sessions)
    {
        if (session && session->agent())
            session->agent()->abort();
    }
    if (_workers)
    {
        _workers->stopAll();
        foreach (Worker *worker, _workers->workers())
        {
            if (worker)
                worker->quitBlockingLoops();
        }
    }
    foreach (ChatSession *session, _sessions)
    {
        if (session && session->widget())
            session->widget()->hidePermissionRequest();
    }
    if (_projectStoreEnabled)
        saveOpenChats(true);
    if (_journal)
        _journal->flushPersist();
    AppSettings::instance()->save();
}

//----------------------------------------------

void MainWindow::discardSessionUi()
{
    _resetting = true;
    if (_uiRefreshTimer)
        _uiRefreshTimer->stop();
    _uiRefreshTree = false;
    if (_graph)
        _graph->rebuild(0);
    foreach (ChatSession *session, _sessions)
    {
        if (!session)
            continue;
        if (_journal && session->agent())
            _journal->detachAgent(session->agent());
        if (session->agent())
        {
            session->agent()->abort();
            session->agent()->clearHistory();
        }
        if (session->widget())
            session->widget()->clearMessages();
    }
    if (_workers)
        _workers->clear();

    const QList<ChatSession *> sessions = _sessions;
    _sessions.clear();
    foreach (ChatSession *session, sessions)
    {
        if (!session)
            continue;
        ConversationWidget *widget = session->widget();
        session->setWidget(0);
        session->setWorker(0);
        if (_tabs && widget)
        {
            const int index = _tabs->indexOf(widget);
            if (index >= 0)
                _tabs->removeTab(index);
            delete widget;
        }
        delete session;
    }

    if (_tabs && _graph)
    {
        const int index = _tabs->indexOf(_graph);
        if (index >= 0)
            _tabs->removeTab(index);
    }

    _nextChatNumber = 0;
    _pendingActiveId.clear();
}

//----------------------------------------------

//----------------------------------------------

void MainWindow::showDebugWindow()
{
    if (!_debugWindow)
        _debugWindow = new DebugWindow(_workers, this);
    _debugWindow->refreshWorkers();
    _debugWindow->show();
    _debugWindow->raise();
    _debugWindow->activateWindow();
}

//----------------------------------------------
// The exact texts the chat answers itself (case-insensitive, spaces around are
// trimmed before the call): they never reach the worker and cost no tokens.

bool MainWindow::isHiddenRequest(const QString &text)
{
    const QString trimmed = text.trimmed();
    return trimmed.compare(QString::fromUtf8("#7.DEBUG.window"), Qt::CaseInsensitive) == 0
           || trimmed.compare(QString::fromUtf8("#7.DEBUG.tool.statistic"),
                              Qt::CaseInsensitive) == 0;
}

//----------------------------------------------
// #7.DEBUG.tool.statistic: the bubble with the call counters goes to the chat
// feed. The list of the tools is what the model can call here: the catalog
// (built-in tools and tool libraries of plugins/) plus the tools installed on
// the agent of the open chat (that includes the MCP tools of the session).

void MainWindow::showToolStatistics(ChatSession *session)
{
    QStringList known;
    ToolCatalog *catalog = ToolCatalog::instance();
    if (catalog)
    {
        catalog->ensureLoaded();
        const QList<ToolOffer> offers = catalog->offers();
        for (int i = 0; i < offers.size(); ++i)
            known << offers.at(i).id;
    }
    Agent *agent = session ? session->agent() : 0;
    if (agent)
        known << agent->toolNames();
    const QString text = AppSettings::instance()->toolStatisticsText(known);
    // The statistics note belongs to the journal only. It is written straight
    // into the journal page and does not travel as Agent::notice: no chat page
    // (the main chat or the chat of any worker) shows it, no worker tab is
    // touched and no agent history or model request gets the text.
    createJournalWindow();
    if (!_journal)
        return;
    if (agent)
        _journal->addAgentNote(agent, text);
    else
        _journal->addTransient(JournalWidget::tr("Chat"), JournalWidget::tr("Note"), text,
                               QString::fromUtf8("noticeMsg"));
}

//----------------------------------------------

void MainWindow::announceProjectLoaded()
{
    if (!statusBar())
        return;
    // Several steps run after the load itself (tab restore, worker resume, the chat
    // feed) and each may write its own caption. The confirmation is therefore shown
    // now and refreshed twice, so the last writer cannot hide it.
    const QString text = tr("Project load finished");
    statusBar()->clearMessage();
    statusBar()->showMessage(text, 4000);
    QTimer::singleShot(900, this, [this, text]() {
        if (statusBar() && !_closing)
            statusBar()->showMessage(text, 3500);
    });
    QTimer::singleShot(1800, this, [this, text]() {
        if (statusBar() && !_closing)
            statusBar()->showMessage(text, 3000);
    });
}

//----------------------------------------------

SessionTabWidget *MainWindow::createSessionTabs(QWidget *parent)
{
    SessionTabWidget *tabs = new SessionTabWidget(parent);
    tabs->setDocumentMode(true);
    tabs->setTabsClosable(true);
    tabs->setMovable(true);
    tabs->setElideMode(Qt::ElideRight);
    tabs->setUsesScrollButtons(true);
    SessionTabBar *bar = tabs->sessionBar();
    connect(tabs, SIGNAL(tabCloseRequested(int)),
            this, SLOT(sltTabCloseRequested(int)));
    connect(tabs, SIGNAL(currentChanged(int)),
            this, SLOT(sltCurrentTabChanged(int)));
    connect(bar, SIGNAL(tabMoved(int,int)), this, SLOT(updateBusyTabs()));
    connect(bar, SIGNAL(tabMoved(int,int)), this, SLOT(sltFlushSaveChats()));
    return tabs;
}

//----------------------------------------------

WorkerGraphWidget *MainWindow::createGraphWidget()
{
    WorkerGraphWidget *graph = new WorkerGraphWidget();
    connect(graph, SIGNAL(workerActivated(QString)),
            this, SLOT(sltWorkerActivated(QString)));
    connect(graph, SIGNAL(toolRemoveRequested(QString)),
            this, SLOT(sltToolRemoveRequested(QString)));
    connect(graph, SIGNAL(workerRemoveRequested(QString)),
            this, SLOT(sltWorkerRemoveRequested(QString)));
    connect(graph, SIGNAL(workerInterruptRequested(QString)),
            this, SLOT(sltWorkerForceStopById(QString)));
    connect(graph, SIGNAL(reportToParentRequested(QString)),
            this, SLOT(sltWorkerForceReportById(QString)));
    connect(graph, SIGNAL(workerProfileChangeRequested(QString,QString)),
            this, SLOT(sltWorkerProfileChangeRequested(QString,QString)));
    return graph;
}

//----------------------------------------------

JournalWidget *MainWindow::createJournalWidget(const QString &storeDir)
{
    JournalWidget *journal = new JournalWidget();
    journal->setStoreDir(storeDir);
    connect(journal, SIGNAL(workerChatRequested(QString)),
            this, SLOT(sltJournalWorkerChatRequested(QString)));
    connect(journal, SIGNAL(liveStatusChanged(QString)),
            this, SLOT(sltComposerLiveStatus(QString)));
    connect(journal, SIGNAL(liveFadeChanged(int)),
            this, SLOT(sltComposerLiveFade(int)));
    return journal;
}

//----------------------------------------------

void MainWindow::connectWorkerManager(WorkerManager *manager)
{
    if (!manager)
        return;
    connect(manager, SIGNAL(workerCreated(Worker*)),
            this, SLOT(sltWorkerCreated(Worker*)));
    connect(manager, SIGNAL(workerAboutToBeRemoved(Worker*)),
            this, SLOT(sltWorkerAboutToBeRemoved(Worker*)));
    connect(manager, SIGNAL(treeChanged()),
            this, SLOT(sltWorkerTreeChanged()));
}

//----------------------------------------------

OpenProject *MainWindow::bundleForContext(ProjectContext *context) const
{
    if (!context)
        return 0;
    for (int i = 0; i < _openProjects.size(); ++i)
    {
        OpenProject *bundle = _openProjects.at(i);
        if (bundle && bundle->context == context)
            return bundle;
    }
    return 0;
}

//----------------------------------------------

OpenProject *MainWindow::bundleForRoot(const QString &root) const
{
    const QString clean = QDir::cleanPath(root.trimmed());
    if (clean.isEmpty())
        return 0;
    for (int i = 0; i < _openProjects.size(); ++i)
    {
        OpenProject *bundle = _openProjects.at(i);
        if (bundle && bundle->root.compare(clean, Qt::CaseInsensitive) == 0)
            return bundle;
    }
    return 0;
}

//----------------------------------------------

OpenProject *MainWindow::bundleForManager(WorkerManager *manager) const
{
    if (!manager)
        return 0;
    for (int i = 0; i < _openProjects.size(); ++i)
    {
        OpenProject *bundle = _openProjects.at(i);
        if (bundle && bundle->workers == manager)
            return bundle;
    }
    return 0;
}

//----------------------------------------------

OpenProject *MainWindow::bundleForWorker(Worker *worker) const
{
    if (!worker)
        return 0;
    return bundleForManager(qobject_cast<WorkerManager *>(worker->parent()));
}

//----------------------------------------------

OpenProject *MainWindow::bundleForAgent(QObject *agent) const
{
    if (!agent)
        return 0;
    for (int i = 0; i < _openProjects.size(); ++i)
    {
        OpenProject *bundle = _openProjects.at(i);
        if (!bundle)
            continue;
        for (int s = 0; s < bundle->sessions.size(); ++s)
        {
            ChatSession *session = bundle->sessions.at(s);
            if (session && session->agent() == agent)
                return bundle;
        }
    }
    return 0;
}

//----------------------------------------------

OpenProject *MainWindow::createProjectBundle(const QString &root)
{
    OpenProject *bundle = new OpenProject();
    bundle->root = QDir::cleanPath(root.trimmed());
    bundle->context = new ProjectContext(bundle->root, 0);
    bundle->workers = new WorkerManager(bundle->context, this);
    connectWorkerManager(bundle->workers);
    bundle->tabs = createSessionTabs(_projectStack);
    bundle->tabs->hide();
    _projectStack->addWidget(bundle->tabs);
    bundle->journal = createJournalWidget(bundle->context->storeDir());
    bundle->graph = createGraphWidget();
    bundle->projectSettingsPage = new SettingsPage(SettingsKindProject, this);
    bundle->projectSettingsPage->setWorkerManager(bundle->workers);
    bundle->storeEnabled = QDir(AppSettings::projectStoreDir(bundle->root)).exists();
    _openProjects.append(bundle);
    return bundle;
}

//----------------------------------------------

void MainWindow::storeActiveBundleState()
{
    if (!_activeProject)
        return;
    if (_composerBar)
        _activeProject->composerDraft = _composerBar->text();
    _activeProject->sessions = _sessions;
    _activeProject->nextChatNumber = _nextChatNumber;
    _activeProject->pendingActiveId = _pendingActiveId;
    _activeProject->storeEnabled = _projectStoreEnabled;
    _activeProject->graphDirty = _graphDirty;
}

//----------------------------------------------

void MainWindow::applyBundleToWindow(OpenProject *bundle)
{
    // The field of the previous project keeps its text for the next return;
    // the new active project shows its own draft (empty for a fresh project).
    OpenProject *previous = _activeProject;
    if (previous && previous != bundle && _composerBar)
        previous->composerDraft = _composerBar->text();
    _activeProject = bundle;
    if (!bundle)
    {
        if (_composerBar)
            _composerBar->setDraftText(QString());
        return;
    }
    _workers = bundle->workers;
    _tabs = bundle->tabs;
    _tabBar = static_cast<SessionTabWidget *>(_tabs)->sessionBar();
    _projectStack->setCurrentWidget(_tabs);
    _tabs->show();
    _journal = bundle->journal;
    _graph = bundle->graph;
    _projectSettingsPage = bundle->projectSettingsPage;
    _sessions = bundle->sessions;
    _nextChatNumber = bundle->nextChatNumber;
    _pendingActiveId = bundle->pendingActiveId;
    _projectStoreEnabled = bundle->storeEnabled;
    _graphDirty = bundle->graphDirty;
    if (_composerBar)
        _composerBar->setDraftText(bundle->composerDraft);
    if (_tabBar)
    {
        _tabBar->setGraphPage(_graph);
        _tabBar->setJournalPage(_journal);
    }
}

//----------------------------------------------

void MainWindow::activateEmptyProjectState()
{
    _activeProject = 0;
    _workers = _emptyWorkers ? _emptyWorkers : _workers;
    _tabs = _emptyTabs ? _emptyTabs : _tabs;
    _tabBar = static_cast<SessionTabWidget *>(_tabs)->sessionBar();
    _projectStack->setCurrentWidget(_tabs);
    _journal = _emptyJournal ? _emptyJournal : _journal;
    _graph = _emptyGraph ? _emptyGraph : _graph;
    _projectSettingsPage = _emptyProjectSettingsPage ? _emptyProjectSettingsPage
                                                     : _projectSettingsPage;
    if (_tabBar)
    {
        _tabBar->setGraphPage(_graph);
        _tabBar->setJournalPage(_journal);
    }
    _sessions.clear();
    _nextChatNumber = 0;
    _pendingActiveId.clear();
    _projectStoreEnabled = false;
    _graphDirty = true;
    if (_composerBar)
        _composerBar->setDraftText(QString());
    if (_journal)
        _journal->clearMessages();
    if (_graph)
        _graph->rebuild(_workers);
    if (_projectDock)
        _projectDock->setProjectRoot(QString());
    if (_projectSettingsPage)
    {
        _projectSettingsPage->setProjectPath(QString());
        _projectSettingsPage->reloadAll();
    }
    updateWindowTitle();
    updateComposerState();
    updateProjectActions();
    updateGraphThumb();
}

//----------------------------------------------

void MainWindow::updateBundleUiAfterActivation()
{
    if (!_activeProject)
        return;
    const QString root = _activeProject->root;
    if (_projectSettingsPage)
    {
        _projectSettingsPage->setProjectPath(root);
        _projectSettingsPage->reloadAll();
    }
    if (_projectDock)
        _projectDock->setProjectRoot(root);
    applyHotkeys();
    if (_settingsPage)
        _settingsPage->refreshPermissionsList();
    updateWindowTitle();
    rebuildOpenProjectsMenu();
    if (_tabs)
        sltCurrentTabChanged(_tabs->currentIndex());
    if (rootSession() && rootSession()->agent())
        rootSession()->agent()->refreshContextUsage();
    refreshContextMeter();
    updateComposerState();
    updateProjectActions();
    updateGraphThumb();
    rebuildGraphIfVisible();
}

//----------------------------------------------

void MainWindow::activateOpenProject(OpenProject *bundle)
{
    if (!bundle || bundle == _activeProject || !bundle->context)
        return;
    if (_resetting || _closing)
        return;
    persistActiveProjectForSwitch();
    storeActiveBundleState();
    AppSettings::instance()->flushPersist();
    bundle->context->activate();
    applyBundleToWindow(bundle);
    rememberOrdinaryProjectDir(bundle->root);
    AppSettings::instance()->notifyProjectActivated();
    syncBlitzNameForBundle(bundle);
    updateBundleUiAfterActivation();
    // Keep every page of the project in the current theme even if its widgets
    // were created before a theme change.
    applyAppStyle();
    refreshBlitzList();
    if (hasOpenProject() && projectWorkspace())
    {
        const QString active = projectWorkspace()->root();
        if (!BlitzProjects::isBlitzRoot(active) && _projectDock
            && _projectDock->toggleViewAction()->isChecked())
            showProjectTreeDock();
    }
    updateWindowDockActions();
}

//----------------------------------------------

void MainWindow::persistActiveProjectForSwitch()
{
    if (!_activeProject || !_activeProject->context)
        return;
    waitForChatLoad();
    if (_projectStoreEnabled)
        saveOpenChats(true);
    if (_journal)
        _journal->flushPersist();
    AppSettings::instance()->flushPersist();
    AppSettings::instance()->save();
}

//----------------------------------------------

void MainWindow::saveBundleChats(OpenProject *bundle, bool wait)
{
    if (!bundle || !bundle->context || !bundle->storeEnabled)
        return;
    ChatSaveJob job;
    job.storeDir = bundle->context->storeDir();
    QWidget *current = bundle->tabs ? bundle->tabs->currentWidget() : 0;
    if (current)
    {
        foreach (ChatSession *session, bundle->sessions)
        {
            if (session && session->widget() == current)
            {
                job.activeId = session->id();
                break;
            }
        }
    }
    foreach (ChatSession *session, bundle->sessions)
    {
        if (!session)
            continue;
        job.index.append(session->snapshot(_closing));
        const bool missing = !ChatStore::hasChatFile(session->id());
        if (session->contentLoaded()
            && (session->contentDirty() || missing || _closing || wait))
        {
            job.dirty.append(session->snapshot(_closing));
            session->clearContentDirty();
        }
    }
    writeChatSaveJob(job);
    if (bundle->tabs)
    {
        ProjectUiState ui;
        for (int i = 0; i < bundle->tabs->count(); ++i)
        {
            QWidget *page = bundle->tabs->widget(i);
            QString key;
            if (page == bundle->journal)
                key = QString::fromUtf8("journal");
            else if (page == bundle->graph)
                key = QString::fromUtf8("graph");
            else if (page == bundle->projectSettingsPage)
                key = QString::fromUtf8("projectSettings");
            else if (page == _settingsPage)
                key = QString::fromUtf8("settings");
            else
            {
                foreach (ChatSession *session, bundle->sessions)
                {
                    if (session && session->widget() == page)
                    {
                        key = QString::fromUtf8("chat:") + session->id();
                        break;
                    }
                }
            }
            if (!key.isEmpty())
                ui.openTabs.append(key);
            if (page == current)
                ui.activePage = key;
        }
        if (ui.activePage.isEmpty() && !bundle->pendingActiveId.isEmpty())
            ui.activePage = QString::fromUtf8("chat:") + bundle->pendingActiveId;
        ChatStore::saveUiState(ui);
    }
    Q_UNUSED(wait);
}

//----------------------------------------------

void MainWindow::persistBundleForClose(OpenProject *bundle)
{
    if (!bundle || !bundle->context)
        return;
    ProjectContext *previous = ProjectContext::active();
    if (previous != bundle->context)
    {
        AppSettings::instance()->flushPersist();
        bundle->context->activate();
    }
    foreach (ChatSession *session, bundle->sessions)
    {
        if (session && session->agent())
            session->agent()->abort();
        if (session && session->widget())
            session->widget()->hidePermissionRequest();
    }
    if (bundle->workers)
    {
        bundle->workers->stopAll();
        foreach (Worker *worker, bundle->workers->workers())
        {
            if (worker)
                worker->quitBlockingLoops();
        }
    }
    bundle->storeEnabled = QDir(AppSettings::projectStoreDir(bundle->root)).exists();
    saveBundleChats(bundle, true);
    if (bundle->journal)
        bundle->journal->flushPersist();
    AppSettings::instance()->flushPersist();
    AppSettings::instance()->save();
    if (previous && previous != bundle->context)
        ProjectContext::setActive(previous);
}

//----------------------------------------------

void MainWindow::destroyProjectBundle(OpenProject *bundle, bool stopWorkers)
{
    if (!bundle)
        return;
    const bool wasResetting = _resetting;
    _resetting = true;
    if (bundle->workers)
    {
        if (stopWorkers)
            bundle->workers->stopAll();
        bundle->workers->clear();
        bundle->workers->disconnect();
        delete bundle->workers;
        bundle->workers = 0;
    }
    foreach (ChatSession *session, bundle->sessions)
    {
        if (!session)
            continue;
        if (bundle->journal && session->agent())
            bundle->journal->detachAgent(session->agent());
        session->setWorker(0);
        session->setWidget(0);
    }
    QList<QWidget *> pages;
    if (bundle->tabs)
    {
        while (bundle->tabs->count() > 0)
        {
            QWidget *page = bundle->tabs->widget(0);
            bundle->tabs->removeTab(0);
            pages.append(page);
        }
        if (_projectStack)
            _projectStack->removeWidget(bundle->tabs);
    }
    foreach (QWidget *page, pages)
    {
        if (!page)
            continue;
        if (page == _settingsPage)
        {
            page->setParent(0);
            continue;
        }
        if (page == bundle->journal)
            bundle->journal = 0;
        else if (page == bundle->graph)
            bundle->graph = 0;
        else if (page == bundle->projectSettingsPage)
            bundle->projectSettingsPage = 0;
        page->deleteLater();
    }
    if (bundle->journal)
    {
        bundle->journal->deleteLater();
        bundle->journal = 0;
    }
    if (bundle->graph)
    {
        bundle->graph->deleteLater();
        bundle->graph = 0;
    }
    if (bundle->projectSettingsPage)
    {
        bundle->projectSettingsPage->deleteLater();
        bundle->projectSettingsPage = 0;
    }
    foreach (ChatSession *session, bundle->sessions)
    {
        if (session)
            session->deleteLater();
    }
    bundle->sessions.clear();
    if (bundle->tabs)
    {
        bundle->tabs->deleteLater();
        bundle->tabs = 0;
    }
    if (bundle->context)
    {
        delete bundle->context;
        bundle->context = 0;
    }
    delete bundle;
    _resetting = wasResetting;
}

//----------------------------------------------

void MainWindow::closeProjectBundle(OpenProject *bundle)
{
    if (!bundle || !_openProjects.contains(bundle))
        return;
    if (bundle == _activeProject)
        storeActiveBundleState();
    persistBundleForClose(bundle);
    if (bundle == _activeProject)
    {
        const int index = _openProjects.indexOf(bundle);
        OpenProject *next = 0;
        if (_openProjects.size() > 1)
            next = _openProjects.at((index + 1) % _openProjects.size());
        _openProjects.removeAll(bundle);
        if (next)
        {
            AppSettings::instance()->flushPersist();
            next->context->activate();
            applyBundleToWindow(next);
            AppSettings::instance()->notifyProjectActivated();
            destroyProjectBundle(bundle, false);
            updateBundleUiAfterActivation();
        }
        else
        {
            ProjectContext::setActive(0);
            activateEmptyProjectState();
            destroyProjectBundle(bundle, false);
            rebuildOpenProjectsMenu();
            updateProjectActions();
            if (statusBar())
                statusBar()->showMessage(tr("Open or create a project"));
        }
    }
    else
    {
        _openProjects.removeAll(bundle);
        destroyProjectBundle(bundle, false);
        rebuildOpenProjectsMenu();
        updateProjectActions();
    }
}

//----------------------------------------------

void MainWindow::shutdownOpenProjects()
{
    if (_openProjects.isEmpty())
    {
        if (ProjectContext::active())
            ProjectContext::setActive(0);
        return;
    }
    storeActiveBundleState();
    const QList<OpenProject *> bundles = _openProjects;
    foreach (OpenProject *bundle, bundles)
        persistBundleForClose(bundle);
    _activeProject = 0;
    _sessions.clear();
    _workers = _emptyWorkers;
    _tabs = _emptyTabs;
    _tabBar = _tabs ? static_cast<SessionTabWidget *>(_tabs)->sessionBar() : 0;
    _journal = _emptyJournal;
    _graph = _emptyGraph;
    _projectSettingsPage = _emptyProjectSettingsPage;
    _openProjects.clear();
    if (_projectStack && _emptyTabs)
        _projectStack->setCurrentWidget(_emptyTabs);
    ProjectContext::setActive(0);
    foreach (OpenProject *bundle, bundles)
        destroyProjectBundle(bundle, false);
}

//----------------------------------------------

ChatSession *MainWindow::createSessionForBundle(OpenProject *bundle, QString id, QString title)
{
    if (!bundle || !bundle->context)
        return 0;
    ChatSession *session = new ChatSession(this);
    session->setStoreDir(bundle->context->storeDir());
    session->agent()->setProjectContext(bundle->context);
    if (!id.trimmed().isEmpty())
        session->setId(id);
    else
    {
        QStringList taken;
        foreach (ChatSession *existing, bundle->sessions)
        {
            if (existing)
                taken.append(existing->id());
        }
        session->setId(uniqueNewId(taken));
    }
    if (title.isEmpty())
    {
        ++bundle->nextChatNumber;
        session->setTitle(tr("Chat %1").arg(bundle->nextChatNumber));
    }
    else
        session->setTitle(title);
    rememberChatNumber(session->title());
    bundle->nextChatNumber = qMax(bundle->nextChatNumber, _nextChatNumber);
    attachSessionUi(session);
    applyClientToSession(session);
    session->agent()->setProjectDirectory(bundle->context->root());
    session->agent()->setInspectIo(
        _inspectRequestsCheck && _inspectRequestsCheck->isChecked(),
        _inspectResponsesCheck && _inspectResponsesCheck->isChecked());
    bundle->sessions.append(session);
    return session;
}

//----------------------------------------------

bool MainWindow::activateSessionTab(ChatSession *session, bool makeCurrent)
{
    if (!session || !_tabs)
        return false;
    if (!session->widget())
        attachSessionUi(session);
    if (!session->widget())
        return false;
    int index = _tabs->indexOf(session->widget());
    if (index < 0)
    {
        const QString title = session->worker()
                ? workerWindowTitle(session->worker()) : session->title();
        index = _tabs->addTab(session->widget(), iconForSession(session), title);
    }
    if (makeCurrent)
        _tabs->setCurrentIndex(index);
    return index >= 0;
}

//----------------------------------------------

void MainWindow::switchToProject(QString workspaceRoot, bool loadExisting)
{
    const QString clean = QDir::cleanPath(workspaceRoot.trimmed());
    if (clean.isEmpty())
        return;
    OpenProject *existing = bundleForRoot(clean);
    if (existing && existing->context && existing->context->isOpen())
    {
        activateOpenProject(existing);
        return;
    }

    beginStatusProgress(tr("Opening project"), 0);
    pumpUi(true);
    if (_activeProject)
    {
        persistActiveProjectForSwitch();
        storeActiveBundleState();
    }
    _loadingProject = true;
    waitForChatLoad();

    OpenProject *bundle = createProjectBundle(clean);
    applyBundleToWindow(bundle);
    applyProjectDirectory(loadExisting, false);
    if (!loadExisting)
    {
        ensureProjectStore();
        AppSettings::instance()->resetUsage();
    }
    rememberRecentProject(hasOpenProject() ? projectWorkspace()->root() : clean);
    sltSaveSettings();
    pumpUi(true);

    if (loadExisting)
    {
        loadOpenChats();
        bundle->chatsLoaded = true;
    }
    else
    {
        sltNewChat();
        bundle->chatsLoaded = true;
    }
    if (_journal)
    {
        if (loadExisting)
            _journal->loadPersisted();
        else
            _journal->clearMessages();
    }
    updateStatusProgress(0, 0, tr("File tree"));
    if (_projectDock)
        _projectDock->setProjectRoot(hasOpenProject() ? projectWorkspace()->root() : QString());
    pumpUi(true);
    updateStatusProgress(0, 0, tr("Restoring workers"));
    if (loadExisting)
        restoreProjectUiState(false);
    else
    {
        restoreProjectUiState(true);
        createJournalWindow();
        ensureTabVisible(_journal, tr("Journal"), AppIcons::journal());
        saveProjectUiState();
    }
    _loadingProject = false;
    storeActiveBundleState();
    if (_tabs)
        sltCurrentTabChanged(_tabs->currentIndex());
    if (rootSession() && rootSession()->agent())
        rootSession()->agent()->refreshContextUsage();
    if (_chatsShown)
        resumeWorkers();
    AppSettings::instance()->notifyProjectActivated();
    sltBusyChanged(false);
    updateComposerState();
    syncBlitzNameForBundle(bundle);
    updateProjectActions();
    rebuildOpenProjectsMenu();
    refreshBlitzList();
    applyAppStyle();
    forceTeamDockRepaint();
    if (!BlitzProjects::isBlitzRoot(clean) && _projectDock
        && _projectDock->toggleViewAction()->isChecked())
        showProjectTreeDock();
    updateWindowDockActions();
    QTimer::singleShot(0, this, SLOT(forceTeamDockRepaint()));
    endStatusProgress();
    announceProjectLoaded();
}

//----------------------------------------------

void MainWindow::forceTeamDockRepaint()
{
    if (!_graphThumbDock)
        return;
    if (QWidget *content = _graphThumbDock->widget())
    {
        if (QLayout *layout = content->layout())
            layout->activate();
        content->updateGeometry();
        content->update();
        content->repaint();
    }
    if (_graphThumb)
    {
        _graphThumb->updateGeometry();
        _graphThumb->update();
        _graphThumb->repaint();
    }
    _graphThumbDock->update();
    _graphThumbDock->repaint();
}

//----------------------------------------------

void MainWindow::openProjectAt(QString workspace)
{
    const QString path = QDir::cleanPath(workspace.trimmed());
    if (path.isEmpty())
        return;

    if (!QDir(path).exists()
        || !QDir(AppSettings::projectStoreDir(path)).exists())
    {
        QMessageBox box(this);
        box.setIcon(QMessageBox::Warning);
        box.setWindowTitle(tr("Open project"));
        box.setText(tr("The project is no longer available:\n%1\n"
                       "The folder was deleted or has no ___project___.")
                        .arg(QDir::toNativeSeparators(path)));
        box.setStandardButtons(QMessageBox::Ok);
        box.setButtonText(QMessageBox::Ok, tr("OK"));
        AppSettings *s = AppSettings::instance();
        box.setStyleSheet(QString::fromUtf8(
                              "QMessageBox { background:%1; color:%2; }"
                              "QMessageBox QLabel { color:%2; background:transparent; }"
                              "QPushButton { background:%3; color:%2; border:1px solid %4;"
                              "  border-radius:4px; padding:5px 12px; }")
                              .arg(s->panelColor().name(),
                                   s->textColor().name(),
                                   s->inputColor().name(),
                                   s->borderColor().name()));
        box.exec();
        forgetRecentProject(path);
        rebuildRecentProjectsMenu();
        updateProjectActions();
        sltSaveSettings();
        return;
    }

    if (OpenProject *existing = bundleForRoot(path))
    {
        if (existing != _activeProject)
            activateOpenProject(existing);
        return;
    }
    if (hasOpenProject()
        && QDir::cleanPath(projectWorkspace()->root()).compare(path, Qt::CaseInsensitive) == 0)
        return;

    requestProjectSwitch(path, true, QString());
}

//----------------------------------------------

//----------------------------------------------
// Native dialogs are disabled app-wide (see windowchrome.cpp), and a Qt dialog
// does not inherit the chat stylesheet: without this it stays light in the dark
// theme. The colours come from the current theme, exactly like the message boxes.
static void applyFileDialogTheme(QFileDialog *dialog)
{
    if (!dialog)
        return;
    AppSettings *s = AppSettings::instance();
    const QColor accentColor = s->accentColor();
    const QString accentText = accentColor.lightness() >= 128
                               ? QString::fromUtf8("#101418")
                               : QString::fromUtf8("#ffffff");
    dialog->setStyleSheet(QString::fromUtf8(
        "QFileDialog, QFileDialog QWidget { background:%1; color:%4; }"
        "QFileDialog QHeaderView::section { background:%2; color:%5; border:none;"
        " border-right:1px solid %6; border-bottom:1px solid %6; padding:4px 6px; }"
        "QFileDialog QTreeView, QFileDialog QListView { background:%2; color:%4;"
        " alternate-background-color:%1; border:1px solid %6; }"
        "QFileDialog QTreeView::item:selected, QFileDialog QListView::item:selected {"
        " background:%7; color:%8; }"
        "QFileDialog QLineEdit, QFileDialog QComboBox { background:%3; color:%4;"
        " border:1px solid %6; border-radius:4px; padding:3px 6px;"
        " selection-background-color:%7; selection-color:%8; }"
        "QFileDialog QComboBox QAbstractItemView { background:%3; color:%4;"
        " selection-background-color:%7; selection-color:%8; }"
        "QFileDialog QPushButton { background:%2; color:%4; border:1px solid %6;"
        " border-radius:6px; padding:5px 14px; }"
        "QFileDialog QPushButton:hover { background:%7; color:%8; }"
        "QFileDialog QToolButton { background:transparent; border:none; }"
        "QFileDialog QLabel { color:%4; background:transparent; }"
        "QFileDialog QSplitter::handle { background:%6; }")
        .arg(s->windowColor().name(), s->panelColor().name(), s->inputColor().name(),
             s->textColor().name(), s->mutedTextColor().name(), s->borderColor().name(),
             s->accentColor().name(), accentText));
}

//----------------------------------------------

void MainWindow::sltOpenProjectFromMenu()
{
    sltOpenProject();
}

//----------------------------------------------

void MainWindow::sltCloseProject()
{
    if (_activeProject)
        closeProjectBundle(_activeProject);
}

//----------------------------------------------

static QIcon projectCheckboxIcon(bool checked)
{
    const int side = CheckStyle::indicatorSide();
    QPixmap pixmap(side, side);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    QStyleOptionButton option;
    option.rect = QRect(0, 0, side, side);
    option.state = QStyle::State_Enabled
            | (checked ? QStyle::State_On : QStyle::State_Off);
    QApplication::style()->drawPrimitive(QStyle::PE_IndicatorCheckBox,
                                         &option, &painter);
    painter.end();
    return QIcon(pixmap);
}

//----------------------------------------------

void MainWindow::rebuildOpenProjectsMenu()
{
    if (!_projectMenu)
        return;
    foreach (QAction *action, _openProjectActions)
    {
        _projectMenu->removeAction(action);
        action->deleteLater();
    }
    _openProjectActions.clear();
    for (int i = 0; i < _openProjects.size(); ++i)
    {
        OpenProject *bundle = _openProjects.at(i);
        if (!bundle)
            continue;
        const QString name = BlitzProjects::isBlitzRoot(bundle->root)
                ? BlitzProjects::nameForRoot(bundle->root)
                : (QFileInfo(bundle->root).fileName().isEmpty()
                   ? bundle->root : QFileInfo(bundle->root).fileName());
        const QString title = name + QString::fromUtf8(" — ")
                + QDir::toNativeSeparators(bundle->root);
        QAction *action = new QAction(title, _projectMenu);
        action->setIcon(projectCheckboxIcon(bundle == _activeProject));
        const QString root = bundle->root;
        connect(action, &QAction::triggered, this, [this, root]() {
            OpenProject *target = bundleForRoot(root);
            if (target && target != _activeProject)
                activateOpenProject(target);
            else
            {
                rebuildOpenProjectsMenu();
                refreshBlitzList();
            }
        });
        if (_projectListSeparator)
            _projectMenu->insertAction(_projectListSeparator, action);
        else
            _projectMenu->addAction(action);
        _openProjectActions.append(action);
    }
    if (_closeProjectAction)
        _closeProjectAction->setEnabled(_activeProject != 0);
}

//----------------------------------------------

void MainWindow::sltOpenProject()
{
    QFileDialog dialog(this, tr("Open project — ___project___ folder"),
                       projectDialogStartPath());
    dialog.setFileMode(QFileDialog::Directory);
    dialog.setOption(QFileDialog::ShowDirsOnly, true);
    applyFileDialogTheme(&dialog);
    const QString selected = dialog.exec() == QDialog::Accepted
                             && !dialog.selectedFiles().isEmpty()
                             ? dialog.selectedFiles().first() : QString();
    if (selected.isEmpty())
        return;

    const QString workspace = workspaceRootFromSelection(selected);
    if (workspace.isEmpty())
    {
        QMessageBox box(this);
        box.setIcon(QMessageBox::Warning);
        box.setWindowTitle(tr("Open project"));
        box.setText(tr("Choose the ___project___ folder or a directory that already contains it."));
        box.setStandardButtons(QMessageBox::Ok);
        box.setButtonText(QMessageBox::Ok, tr("OK"));
        AppSettings *s = AppSettings::instance();
        box.setStyleSheet(QString::fromUtf8(
                              "QMessageBox { background:%1; color:%2; }"
                              "QMessageBox QLabel { color:%2; background:transparent; }"
                              "QPushButton { background:%3; color:%2; border:1px solid %4;"
                              "  border-radius:4px; padding:5px 12px; }")
                              .arg(s->panelColor().name(),
                                   s->textColor().name(),
                                   s->inputColor().name(),
                                   s->borderColor().name()));
        box.exec();
        return;
    }

    openProjectAt(workspace);
}

//----------------------------------------------

static bool invalidProjectFolderName(const QString &name)
{
    if (name.isEmpty() || name == QString::fromUtf8(".") || name == QString::fromUtf8(".."))
        return true;
    if (name == QString::fromUtf8("___project___"))
        return true;
    const QString bad = QString::fromUtf8("\\/:*?\"<>|");
    for (int i = 0; i < name.size(); ++i)
    {
        if (bad.contains(name.at(i)))
            return true;
    }
    return false;
}

//----------------------------------------------

void MainWindow::sltNewProjectDirectory()
{
    QFileDialog picker(this, tr("New directory — where to create"),
                       projectDialogStartPath());
    picker.setFileMode(QFileDialog::Directory);
    picker.setOption(QFileDialog::ShowDirsOnly, true);
    applyFileDialogTheme(&picker);
    const QString parent = picker.exec() == QDialog::Accepted
                           && !picker.selectedFiles().isEmpty()
                           ? picker.selectedFiles().first() : QString();
    if (parent.isEmpty())
        return;

    QInputDialog dialog(this);
    dialog.setWindowTitle(tr("New directory"));
    dialog.setLabelText(tr("Folder name:"));
    dialog.setInputMode(QInputDialog::TextInput);
    dialog.setOkButtonText(tr("Create"));
    dialog.setCancelButtonText(tr("Cancel"));
    AppSettings *s = AppSettings::instance();
    dialog.setStyleSheet(QString::fromUtf8(
                             "QInputDialog { background:%1; color:%2; }"
                             "QInputDialog QLabel { color:%2; background:transparent; }"
                             "QLineEdit { background:%3; color:%2; border:1px solid %4;"
                             "  border-radius:4px; padding:4px; }"
                             "QPushButton { background:%3; color:%2; border:1px solid %4;"
                             "  border-radius:4px; padding:5px 12px; }")
                             .arg(s->panelColor().name(),
                                  s->textColor().name(),
                                  s->inputColor().name(),
                                  s->borderColor().name()));
    if (dialog.exec() != QDialog::Accepted)
        return;

    const QString name = dialog.textValue().trimmed();
    if (invalidProjectFolderName(name))
    {
        QMessageBox box(this);
        box.setIcon(QMessageBox::Warning);
        box.setWindowTitle(tr("New directory"));
        box.setText(tr("Invalid folder name."));
        box.setStandardButtons(QMessageBox::Ok);
        box.setButtonText(QMessageBox::Ok, tr("OK"));
        box.setStyleSheet(dialog.styleSheet());
        box.exec();
        return;
    }

    const QString workspace = QDir::cleanPath(parent + QString::fromUtf8("/") + name);
    if (!QDir(workspace).exists())
    {
        if (!QDir(parent).mkdir(name))
        {
            QMessageBox box(this);
            box.setIcon(QMessageBox::Warning);
            box.setWindowTitle(tr("New directory"));
            box.setText(tr("Failed to create the folder."));
            box.setStandardButtons(QMessageBox::Ok);
            box.setButtonText(QMessageBox::Ok, tr("OK"));
            box.setStyleSheet(dialog.styleSheet());
            box.exec();
            return;
        }
    }

    beginNewProject(workspace);
}

//----------------------------------------------

void MainWindow::sltNewProjectExisting()
{
    QFileDialog dialog(this, tr("New project — working folder"),
                       projectDialogStartPath());
    dialog.setFileMode(QFileDialog::Directory);
    dialog.setOption(QFileDialog::ShowDirsOnly, true);
    applyFileDialogTheme(&dialog);
    QString selected = dialog.exec() == QDialog::Accepted
                       && !dialog.selectedFiles().isEmpty()
                       ? dialog.selectedFiles().first() : QString();
    if (selected.isEmpty())
        return;

    QString workspace = QDir::cleanPath(selected);
    const QFileInfo info(workspace);
    if (info.fileName() == QString::fromUtf8("___project___"))
        workspace = QDir::cleanPath(info.absolutePath());

    beginNewProject(workspace);
}

//----------------------------------------------

void MainWindow::beginNewProject(QString workspace)
{
    const QString store = AppSettings::projectStoreDir(workspace);
    QString retire;
    if (QDir(store).exists())
    {
        const int answer = askStyledQuestion(
            tr("New project"),
            tr("This folder already has a project (___project___).\n"
               "Delete it and start over? Chats and project settings will be lost."),
            tr("Delete"),
            tr("Cancel"));
        if (answer != QMessageBox::Yes)
            return;
        retire = store;
    }
    requestProjectSwitch(workspace, false, retire);
}

//----------------------------------------------

void MainWindow::sltNewBlitzProject()
{
    QString error;
    const QString root = BlitzProjects::createRoot(&error);
    if (root.isEmpty())
    {
        QMessageBox box(this);
        box.setIcon(QMessageBox::Warning);
        box.setWindowTitle(tr("New blitz project"));
        box.setText(tr("Could not create a blitz project.\n%1").arg(error));
        box.setStandardButtons(QMessageBox::Ok);
        box.setButtonText(QMessageBox::Ok, tr("OK"));
        AppSettings *s = AppSettings::instance();
        box.setStyleSheet(QString::fromUtf8(
                              "QMessageBox { background:%1; color:%2; }"
                              "QMessageBox QLabel { color:%2; background:transparent; }"
                              "QPushButton { background:%3; color:%2; border:1px solid %4;"
                              "  border-radius:4px; padding:5px 12px; }")
                              .arg(s->panelColor().name(),
                                   s->textColor().name(),
                                   s->inputColor().name(),
                                   s->borderColor().name()));
        box.exec();
        return;
    }
    _pendingBlitzFocus = true;
    requestProjectSwitch(root, false, QString());
    if (_pendingBlitzFocus)
    {
        // The switch may be deferred while a worker is inside a tool call.
        refreshBlitzList();
    }
}

//----------------------------------------------

void MainWindow::openBlitzProject(const QString &root)
{
    const QString clean = QDir::cleanPath(root.trimmed());
    if (clean.isEmpty())
        return;
    if (!QDir(clean).exists()
            || !QDir(AppSettings::projectStoreDir(clean)).exists())
    {
        refreshBlitzList();
        return;
    }
    OpenProject *existing = bundleForRoot(clean);
    if (existing)
    {
        if (existing != _activeProject)
            activateOpenProject(existing);
        if (_composer && _composer->isEnabled())
            _composer->setFocus(Qt::OtherFocusReason);
        return;
    }
    openProjectAt(clean);
    QTimer::singleShot(0, this, [this, clean]() {
        if (!hasOpenProject() || !projectWorkspace())
            return;
        if (QDir::cleanPath(projectWorkspace()->root()).compare(clean, Qt::CaseInsensitive) != 0)
            return;
        if (_composer && _composer->isEnabled())
            _composer->setFocus(Qt::OtherFocusReason);
    });
}

//----------------------------------------------

void MainWindow::deleteBlitzProject(const QString &root)
{
    const QString clean = QDir::cleanPath(root.trimmed());
    if (clean.isEmpty() || !BlitzProjects::isInsideRootDir(clean))
        return;
    const QString name = BlitzProjects::nameForRoot(clean);
    const int answer = askStyledQuestion(
        tr("Delete blitz project"),
        tr("Delete the blitz project \"%1\"?\n"
           "Its folder and all files will be removed.").arg(name),
        tr("Delete"),
        tr("Cancel"));
    if (answer != QMessageBox::Yes)
        return;
    OpenProject *bundle = bundleForRoot(clean);
    if (bundle)
    {
        closeProjectBundle(bundle);
        waitForChatSave();
        QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    }
    QString error;
    bool removed = false;
    for (int attempt = 0; attempt < 12; ++attempt)
    {
        error.clear();
        removed = BlitzProjects::removeRoot(clean, &error);
        if (removed || !QDir(clean).exists())
        {
            removed = true;
            break;
        }
        QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        QThread::msleep(80);
    }
    forgetRecentProject(clean);
    pruneRecentProjects();
    rebuildRecentProjectsMenu();
    refreshBlitzList();
    updateProjectActions();
    sltSaveSettings();
    if (!removed && QDir(clean).exists())
    {
        QMessageBox box(this);
        box.setIcon(QMessageBox::Warning);
        box.setWindowTitle(tr("Delete blitz project"));
        box.setText(tr("Could not delete the blitz project folder.\n%1").arg(error));
        box.setStandardButtons(QMessageBox::Ok);
        box.setButtonText(QMessageBox::Ok, tr("OK"));
        AppSettings *s = AppSettings::instance();
        box.setStyleSheet(QString::fromUtf8(
                              "QMessageBox { background:%1; color:%2; }"
                              "QMessageBox QLabel { color:%2; background:transparent; }"
                              "QPushButton { background:%3; color:%2; border:1px solid %4;"
                              "  border-radius:4px; padding:5px 12px; }")
                              .arg(s->panelColor().name(),
                                   s->textColor().name(),
                                   s->inputColor().name(),
                                   s->borderColor().name()));
        box.exec();
        return;
    }
    statusBar()->showMessage(tr("Blitz project deleted: %1").arg(name));
}

//----------------------------------------------

static QIcon blitzDeleteIcon(const QColor &color)
{
    QPixmap pm(16, 16);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color, 1.8);
    pen.setCapStyle(Qt::RoundCap);
    p.setPen(pen);
    p.drawLine(QPointF(4.5, 4.5), QPointF(11.5, 11.5));
    p.drawLine(QPointF(11.5, 4.5), QPointF(4.5, 11.5));
    p.end();
    return QIcon(pm);
}

// Actual width and height needed by the inline blitz rename field: text in the
// field's own font plus the QLineEdit frame/text margins/padding, cursor and a
// small safety gap. The height must also cover the stylesheet padding, otherwise
// a fixed 24 px field clips the text vertically.
static QSize blitzEditMetrics(QLineEdit *edit, const QString &text)
{
    if (!edit)
        return QSize(120, 32);
    edit->ensurePolished();
    const QFontMetricsF fm(edit->font());
    const qreal textW = qMax(fm.width(text), fm.boundingRect(text).width());
    QStyleOptionFrame opt;
    opt.initFrom(edit);
    opt.lineWidth = edit->style()->pixelMetric(QStyle::PM_DefaultFrameWidth, &opt, edit);
    opt.midLineWidth = 0;
    opt.rect = QRect(0, 0, 2000, 2000);
    const QRect content = edit->style()->subElementRect(
                QStyle::SE_LineEditContents, &opt, edit);
    int chromeW = 2000 - content.width();
    int chromeH = 2000 - content.height();
    const QMargins tm = edit->textMargins();
    const int frame = qMax(0, opt.lineWidth);
    const int cursor = qMax(2, edit->style()->pixelMetric(
                                      QStyle::PM_TextCursorWidth, 0, edit) + 2);
    // The theme sets padding 6px 8px and a 1px border; keep that minimum even
    // if a style does not subtract stylesheet padding in subElementRect().
    chromeW = qMax(chromeW, 2 * frame + tm.left() + tm.right() + 20);
    chromeH = qMax(chromeH, 2 * frame + tm.top() + tm.bottom() + 12);
    const int editW = qMax(120, qCeil(textW) + chromeW + cursor + 8);
    const int textH = qCeil(qMax(fm.height(), fm.boundingRect(text).height()));
    const int editH = qMax(28, textH + chromeH + 2);
    return QSize(editW, editH);
}

// Keeps the rename field, its row and the list item in sync. While editing the
// field keeps at least the full text width; the row grows with it so the delete
// button stays to the right of the field and is never covered by it.
static void fitBlitzRow(QListWidgetItem *item, QWidget *row, QLabel *label,
                        QLineEdit *edit, QToolButton *del, QListWidget *list,
                        const QString &text)
{
    if (!item || !row || !edit)
        return;
    const bool editing = edit->property("blitzEditing").toBool() || edit->isVisible();
    const QSize metrics = blitzEditMetrics(edit, text);
    const int delW = del ? qMax(18, del->width()) : 18;
    const int margins = 4 + 2 + 6;
    edit->setFixedHeight(metrics.height());
    if (editing)
    {
        edit->setMinimumWidth(metrics.width());
        row->setMinimumWidth(metrics.width() + margins + delW);
        item->setSizeHint(QSize(metrics.width() + margins + delW,
                                qMax(38, metrics.height() + 4)));
    }
    else
    {
        const QFontMetrics fm(label ? label->font() : edit->font());
        const int labelW = fm.width(text);
        const int fieldW = qMax(120, labelW + 32);
        edit->setMinimumWidth(fieldW);
        row->setMinimumWidth(0);
        item->setSizeHint(QSize(qMax(fieldW, labelW + 8) + margins + delW, 34));
    }
    row->updateGeometry();
    if (list)
        list->doItemsLayout();
}

void MainWindow::refreshBlitzList()
{
    if (!_blitzList)
        return;
    const QString active = (hasOpenProject() && projectWorkspace())
            ? QDir::cleanPath(projectWorkspace()->root()) : QString();
    const bool activeIsBlitz = !active.isEmpty() && BlitzProjects::isBlitzRoot(active);
    _blitzList->clear();
    const QList<BlitzProjectInfo> items = BlitzProjects::list();
    for (int i = 0; i < items.size(); ++i)
    {
        const BlitzProjectInfo &info = items.at(i);
        QListWidgetItem *item = new QListWidgetItem(_blitzList);
        item->setData(Qt::UserRole, info.root);
        item->setData(Qt::UserRole + 1, info.name);
        item->setToolTip(QDir::toNativeSeparators(info.root));
        QWidget *row = new QWidget(_blitzList);
        row->setObjectName(QString::fromUtf8("blitzRow"));
        QHBoxLayout *lay = new QHBoxLayout(row);
        lay->setContentsMargins(4, 2, 2, 2);
        lay->setSpacing(6);
        QLabel *label = new QLabel(info.name, row);
        label->setObjectName(QString::fromUtf8("blitzNameLabel"));
        label->setToolTip(QDir::toNativeSeparators(info.root));
        label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        lay->addWidget(label, 1);
        QLineEdit *edit = new QLineEdit(info.name, row);
        edit->setObjectName(QString::fromUtf8("blitzNameEdit"));
        edit->setProperty("blitzEditing", false);
        edit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        edit->setFixedHeight(blitzEditMetrics(edit, info.name).height());
        edit->hide();
        lay->addWidget(edit, 1);
        BlitzDeleteButton *del = new BlitzDeleteButton(row);
        del->setProperty("blitzRoot", info.root);
        del->setToolTip(tr("Delete blitz project"));
        del->setAccessibleName(tr("Delete blitz project"));
        lay->addWidget(del, 0, Qt::AlignVCenter);
        const QString root = info.root;
        connect(del, &QToolButton::clicked, this, [this, root]() {
            deleteBlitzProject(root);
        });

        auto fitRow = [this, item, row, label, edit, del](const QString &text) {
            fitBlitzRow(item, row, label, edit, del, _blitzList, text);
        };
        fitRow(info.name);
        connect(edit, &QLineEdit::textChanged, edit, [fitRow](const QString &text) {
            fitRow(text);
        });

        QPointer<QLineEdit> editPtr(edit);
        QPointer<QLabel> labelPtr(label);
        QPointer<QToolButton> delPtr(del);
        QListWidgetItem *itemPtr = item;
        std::function<void()> commitRename = [this, root, editPtr, labelPtr, itemPtr, delPtr]() {
            if (!editPtr || !labelPtr)
                return;
            if (!editPtr->property("blitzEditing").toBool())
                return;
            const QString text = editPtr->text().simplified();
            if (text.isEmpty())
            {
                editPtr->setFocus(Qt::OtherFocusReason);
                editPtr->selectAll();
                return;
            }
            QString error;
            if (!BlitzProjects::setFixedName(root, text, &error))
            {
                editPtr->setFocus(Qt::OtherFocusReason);
                editPtr->selectAll();
                return;
            }
            editPtr->setProperty("blitzEditing", false);
            editPtr->hide();
            labelPtr->setText(text);
            labelPtr->show();
            if (itemPtr && _blitzList
                && _blitzList->row(itemPtr) >= 0)
            {
                itemPtr->setData(Qt::UserRole + 1, text);
                QWidget *rowWidget = editPtr ? editPtr->parentWidget() : 0;
                fitBlitzRow(itemPtr, rowWidget, labelPtr, editPtr, delPtr, _blitzList, text);
            }
            rebuildOpenProjectsMenu();
            if (_projectDock)
                _projectDock->refreshTitle();
            foreach (OpenProject *bundle, _openProjects)
            {
                if (!bundle)
                    continue;
                if (QDir::cleanPath(bundle->root).compare(QDir::cleanPath(root),
                                                         Qt::CaseInsensitive) != 0)
                    continue;
                foreach (ChatSession *session, bundle->sessions)
                {
                    if (session && session->worker() && session->worker()->isRoot())
                        updateSessionTabTitle(session);
                }
            }
            if (_blitzList)
                _blitzList->setFocus(Qt::OtherFocusReason);
        };
        std::function<void()> cancelRename = [this, editPtr, labelPtr, itemPtr, delPtr]() {
            if (!editPtr || !labelPtr)
                return;
            if (!editPtr->property("blitzEditing").toBool())
                return;
            editPtr->setProperty("blitzEditing", false);
            editPtr->setText(labelPtr->text());
            editPtr->hide();
            labelPtr->show();
            if (itemPtr && _blitzList && _blitzList->row(itemPtr) >= 0)
                fitBlitzRow(itemPtr, editPtr->parentWidget(), labelPtr, editPtr,
                            delPtr, _blitzList, labelPtr->text());
        };
        connect(edit, &QLineEdit::returnPressed, this, [commitRename]() {
            commitRename();
        });
        BlitzRenameKeyFilter *keyFilter = new BlitzRenameKeyFilter(cancelRename, edit);
        edit->installEventFilter(keyFilter);

        std::function<void(const QPoint &)> showMenu =
                [this, root, item](const QPoint &globalPos) {
            if (_blitzList && item)
                _blitzList->setCurrentItem(item);
            QMenu menu(this);
            QAction *renameAction = menu.addAction(tr("Rename"));
            QAction *chosen = menu.exec(globalPos);
            if (chosen == renameAction)
                startBlitzRename(root);
        };
        BlitzRowClickFilter *filter = new BlitzRowClickFilter(
            [this, root]() { openBlitzProject(root); }, showMenu, row);
        row->installEventFilter(filter);
        label->installEventFilter(filter);
        _blitzList->setItemWidget(item, row);
    }
    _blitzList->clearSelection();
    _blitzList->setCurrentRow(-1);
    if (activeIsBlitz)
    {
        for (int i = 0; i < _blitzList->count(); ++i)
        {
            QListWidgetItem *item = _blitzList->item(i);
            if (!item)
                continue;
            const QString itemRoot = QDir::cleanPath(item->data(Qt::UserRole).toString());
#if defined(Q_OS_WIN)
            const bool same = itemRoot.compare(active, Qt::CaseInsensitive) == 0;
#else
            const bool same = itemRoot == active;
#endif
            if (same)
            {
                _blitzList->setCurrentItem(item);
                item->setSelected(true);
                break;
            }
        }
    }
    const bool empty = items.isEmpty();
    _blitzList->setVisible(!empty);
    if (_blitzEmptyLabel)
        _blitzEmptyLabel->setVisible(empty);
}

//----------------------------------------------

void MainWindow::startBlitzRename(const QString &root)
{
    if (!_blitzList)
        return;
    const QString clean = QDir::cleanPath(root.trimmed());
    if (clean.isEmpty())
        return;
    const QList<QLineEdit *> edits = _blitzList->findChildren<QLineEdit *>(
                QString::fromUtf8("blitzNameEdit"));
    foreach (QLineEdit *other, edits)
    {
        if (!other || !other->property("blitzEditing").toBool())
            continue;
        QWidget *otherRow = other->parentWidget();
        QLabel *otherLabel = otherRow
                ? otherRow->findChild<QLabel *>(QString::fromUtf8("blitzNameLabel")) : 0;
        other->setProperty("blitzEditing", false);
        other->hide();
        if (otherLabel)
        {
            other->setText(otherLabel->text());
            otherLabel->show();
        }
    }
    for (int i = 0; i < _blitzList->count(); ++i)
    {
        QListWidgetItem *item = _blitzList->item(i);
        if (!item)
            continue;
        const QString itemRoot = QDir::cleanPath(item->data(Qt::UserRole).toString());
#if defined(Q_OS_WIN)
        if (itemRoot.compare(clean, Qt::CaseInsensitive) != 0)
            continue;
#else
        if (itemRoot != clean)
            continue;
#endif
        QWidget *row = _blitzList->itemWidget(item);
        if (!row)
            return;
        QLabel *label = row->findChild<QLabel *>(QString::fromUtf8("blitzNameLabel"));
        QLineEdit *edit = row->findChild<QLineEdit *>(QString::fromUtf8("blitzNameEdit"));
        if (!label || !edit)
            return;
        _blitzList->setCurrentItem(item);
        _blitzList->scrollToItem(item);
        QToolButton *del = row->findChild<QToolButton *>(
                    QString::fromUtf8("blitzDeleteButton"));
        edit->setProperty("blitzEditing", true);
        label->setVisible(false);
        edit->setVisible(true);
        edit->setText(label->text());
        fitBlitzRow(item, row, label, edit, del, _blitzList, label->text());
        edit->setFocus(Qt::OtherFocusReason);
        edit->selectAll();
        if (edit->cursorPosition() != edit->text().size())
            edit->setCursorPosition(edit->text().size());
        return;
    }
}

//----------------------------------------------

void MainWindow::syncBlitzNameForBundle(OpenProject *bundle)
{
    if (!bundle)
        return;
    const QString clean = QDir::cleanPath(bundle->root.trimmed());
    if (clean.isEmpty() || !BlitzProjects::isBlitzRoot(clean))
        return;
    QString workerTitle;
    if (bundle->workers)
    {
        const QList<Worker *> roots = bundle->workers->roots();
        for (int i = 0; i < roots.size(); ++i)
        {
            Worker *worker = roots.at(i);
            if (worker && worker->isRoot())
            {
                workerTitle = worker->title();
                break;
            }
        }
        if (workerTitle.isEmpty() && !roots.isEmpty() && roots.first())
            workerTitle = roots.first()->title();
    }
    const QString before = BlitzProjects::nameForRoot(clean);
    bool changed = false;
    const QString after = BlitzProjects::syncName(clean, workerTitle, &changed);
    if (!changed && before == after)
        return;
    refreshBlitzList();
    rebuildOpenProjectsMenu();
    if (_projectDock)
        _projectDock->refreshTitle();
    foreach (ChatSession *session, bundle->sessions)
    {
        if (session && session->worker() && session->worker()->isRoot())
            updateSessionTabTitle(session);
    }
}

//----------------------------------------------

void MainWindow::scheduleDockTabBars()
{
    if (_dockTabsPending || _closing)
        return;
    _dockTabsPending = true;
    QTimer::singleShot(0, this, [this]() {
        _dockTabsPending = false;
        if (!_closing)
            configureDockTabBars();
    });
}

//----------------------------------------------

void MainWindow::configureDockTabBar(QTabBar *bar)
{
    if (!bar || bar == _tabBar || _closing)
        return;
    if (qobject_cast<QTabWidget *>(bar->parentWidget()))
        return;
    if (bar->objectName() != QString::fromUtf8("dockTabBar"))
        bar->setObjectName(QString::fromUtf8("dockTabBar"));
    if (!bar->property("dockTabBarWatched").toBool())
    {
        bar->setProperty("dockTabBarWatched", true);
        bar->installEventFilter(this);
    }
    const bool needCollapse = bar->isVisible()
            || bar->minimumHeight() != 0 || bar->maximumHeight() != 0
            || bar->sizePolicy().verticalPolicy() != QSizePolicy::Ignored;
    if (needCollapse && !bar->property("dockTabHidePending").toBool())
    {
        // Hide and collapse on the next event-loop turn, never synchronously
        // inside a layout or show event of the tab bar or its dock group
        // window: Qt may destroy or reparent the group window right after
        // such an event. QDockAreaLayout reserves space from
        // tabBar->sizeHint(), ignoring maximumHeight; the application QSS
        // (QTabBar::tab padding/min-height) makes that hint 38 px, leaving an
        // empty strip. A bar-local stylesheet zeroes the tab size hint, so
        // the layout reserves nothing while tabText/currentIndex still work
        // for the panel menu.
        bar->setProperty("dockTabHidePending", true);
        QPointer<QTabBar> guard(bar);
        QTimer::singleShot(0, this, [guard]() {
            if (!guard)
                return;
            guard->setProperty("dockTabHidePending", false);
            const QString collapsedQss = QString::fromLatin1(
                        "QTabBar { max-height: 0px; min-height: 0px; font-size: 0px; }"
                        "QTabBar::tab { padding: 0px; margin: 0px; min-height: 0px;"
                        " max-height: 0px; min-width: 0px; max-width: 0px;"
                        " border: none; font-size: 0px; }");
            if (guard->styleSheet() != collapsedQss)
                guard->setStyleSheet(collapsedQss);
            guard->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
            guard->setMinimumHeight(0);
            guard->setMaximumHeight(0);
            guard->setFixedHeight(0);
            if (guard->isVisible())
                guard->hide();
        });
    }
}

//----------------------------------------------

QList<QDockWidget *> MainWindow::stackedDocksInOrder(QDockWidget *dock) const
{
    QList<QDockWidget *> docks;
    if (!dock)
        return docks;
    const QList<QDockWidget *> tabbed = tabifiedDockWidgets(dock);
    docks << dock;
    for (int i = 0; i < tabbed.size(); ++i)
        if (tabbed.at(i) && !docks.contains(tabbed.at(i)))
            docks << tabbed.at(i);
    if (docks.size() < 2)
        return docks;
    // Qt's hidden QTabBar of the dock group keeps the real tab order.
    QWidget *groupWindow = dock->window();
    const QList<QTabBar *> bars = groupWindow ? groupWindow->findChildren<QTabBar *>()
                                              : QList<QTabBar *>();
    for (int b = 0; b < bars.size(); ++b)
    {
        QTabBar *bar = bars.at(b);
        if (!bar || bar == _tabBar || bar->count() != docks.size())
            continue;
        QList<QDockWidget *> ordered;
        bool ok = true;
        for (int i = 0; i < bar->count(); ++i)
        {
            const QString title = bar->tabText(i);
            QDockWidget *match = 0;
            for (int d = 0; d < docks.size(); ++d)
                if (docks.at(d) && !ordered.contains(docks.at(d))
                    && docks.at(d)->windowTitle() == title)
                {
                    match = docks.at(d);
                    break;
                }
            if (!match)
            {
                ok = false;
                break;
            }
            ordered << match;
        }
        if (ok && ordered.size() == docks.size())
            return ordered;
    }
    return docks;
}

//----------------------------------------------

void MainWindow::showDockPanelsMenu(DockTitleBar *bar, QDockWidget *dock)
{
    if (!bar || !dock)
        return;
    const QList<QDockWidget *> docks = stackedDocksInOrder(dock);
    if (docks.size() < 2)
        return;
    QDockWidget *current = dock;
    QString currentTitle;
    QWidget *groupWindow = dock->window();
    if (groupWindow)
    {
        const QList<QTabBar *> bars = groupWindow->findChildren<QTabBar *>();
        for (int b = 0; b < bars.size(); ++b)
        {
            QTabBar *bar = bars.at(b);
            if (!bar || bar == _tabBar || bar->count() != docks.size()
                || bar->currentIndex() < 0)
                continue;
            currentTitle = bar->tabText(bar->currentIndex());
            break;
        }
    }
    if (!currentTitle.isEmpty())
    {
        for (int i = 0; i < docks.size(); ++i)
            if (docks.at(i) && docks.at(i)->windowTitle() == currentTitle)
            {
                current = docks.at(i);
                break;
            }
    }
    QMenu *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose, true);
    menu->setToolTipsVisible(true);
    CheckStyle::styleCheckboxMenu(menu);
    for (int i = 0; i < docks.size(); ++i)
    {
        QDockWidget *target = docks.at(i);
        if (!target)
            continue;
        const QString title = target->windowTitle();
        QAction *action = menu->addAction(title);
        action->setIcon(projectCheckboxIcon(target == current));
        action->setToolTip(title);
        QPointer<QDockWidget> targetGuard(target);
        QPointer<QDockWidget> currentGuard(current);
        connect(action, &QAction::triggered, this, [this, targetGuard, currentGuard]() {
            QDockWidget *t = targetGuard.data();
            if (!t)
                return;
            if (t != currentGuard.data())
            {
                t->show();
                t->raise();
            }
            scheduleDockTabBars();
        });
    }
    const QSize hint = menu->sizeHint();
    const QPoint anchor = bar->panelsMenuAnchor();
    const QRect winGlobal(mapToGlobal(QPoint(0, 0)), size());
    int x = anchor.x() - hint.width();
    if (x < winGlobal.left())
        x = winGlobal.left();
    if (x + hint.width() > winGlobal.right() + 1)
        x = winGlobal.right() + 1 - hint.width();
    int y = anchor.y() + 2;
    if (y + hint.height() > winGlobal.bottom() + 1)
        y = anchor.y() - hint.height() - 2;
    menu->popup(QPoint(x, y));
}

//----------------------------------------------

void MainWindow::configureDockTabBars()
{
    if (_closing)
        return;
    QList<QPointer<QTabBar> > bars;
    QList<QTabBar *> seen;
    foreach (QTabBar *bar, findChildren<QTabBar *>())
    {
        if (!bar || bar == _tabBar || seen.contains(bar))
            continue;
        seen << bar;
        bars << bar;
    }
    // Qt keeps the tab bar of grouped (tabified) docks in a helper window
    // created by the main window layout; watch it too when it is not a child.
    const QWidgetList widgets = QApplication::allWidgets();
    for (int i = 0; i < widgets.size(); ++i)
    {
        QTabBar *bar = qobject_cast<QTabBar *>(widgets.at(i));
        if (!bar || seen.contains(bar) || bar == _tabBar)
            continue;
        QWidget *parent = bar->parentWidget();
        if (!parent)
            continue;
        const QString cls = QString::fromLatin1(parent->metaObject()->className());
        if (!cls.contains(QString::fromUtf8("DockWidgetGroupWindow")))
            continue;
        QWidget *top = parent->window();
        if (top == this || parent->parentWidget() == this
            || top->parentWidget() == this || isAncestorOf(parent))
        {
            seen << bar;
            bars << bar;
        }
    }
    for (int i = 0; i < bars.size(); ++i)
    {
        QTabBar *bar = bars.at(i).data();
        if (bar)
            configureDockTabBar(bar);
    }
    QList<QDockWidget *> docks;
    if (_projectDock)
        docks << _projectDock;
    if (_graphThumbDock)
        docks << _graphThumbDock;
    if (_blitzDock)
        docks << _blitzDock;
    for (int i = 0; i < docks.size(); ++i)
    {
        QDockWidget *dock = docks.at(i);
        DockTitleBar *title = qobject_cast<DockTitleBar *>(dock->titleBarWidget());
        if (!title)
            continue;
        title->setListEnabled(!tabifiedDockWidgets(dock).isEmpty());
    }
}

//----------------------------------------------

bool MainWindow::anyAgentInsideToolCall() const
{
    foreach (ChatSession *session, _sessions)
    {
        if (session && session->agent() && session->agent()->isInsideToolCall())
            return true;
    }
    return false;
}

//----------------------------------------------

void MainWindow::requestProjectSwitch(QString root, bool loadExisting, QString retireStore)
{
    _pendingSwitchRoot = root;
    _pendingSwitchLoad = loadExisting;
    _pendingRetireStore = retireStore;
    _pendingSwitchTries = 0;
    performProjectSwitch();
}

//----------------------------------------------

void MainWindow::sltResumeProjectSwitch()
{
    if (_closing || _pendingSwitchRoot.isEmpty())
        return;
    if (anyAgentInsideToolCall() && ++_pendingSwitchTries < 200)
    {
        QTimer::singleShot(50, this, SLOT(sltResumeProjectSwitch()));
        return;
    }
    performProjectSwitch();
}

//----------------------------------------------

void MainWindow::performProjectSwitch()
{
    const QString workspace = _pendingSwitchRoot;
    const bool loadExisting = _pendingSwitchLoad;
    const QString store = _pendingRetireStore;
    _pendingSwitchRoot.clear();
    _pendingRetireStore.clear();
    if (workspace.isEmpty())
        return;

    if (!store.isEmpty() && QDir(store).exists())
    {
        OpenProject *existing = bundleForRoot(workspace);
        if (existing)
            closeProjectBundle(existing);
        QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        if (!retireProjectStore(store))
        {
            QMessageBox box(this);
            box.setIcon(QMessageBox::Warning);
            box.setWindowTitle(tr("New project"));
            box.setText(tr("Failed to remove the ___project___ folder.\n"
                           "Close programs that hold the project files, then try again."));
            box.setStandardButtons(QMessageBox::Ok);
            box.setButtonText(QMessageBox::Ok, tr("OK"));
            AppSettings *s = AppSettings::instance();
            box.setStyleSheet(QString::fromUtf8(
                                  "QMessageBox { background:%1; color:%2; }"
                                  "QMessageBox QLabel { color:%2; background:transparent; }"
                                  "QPushButton { background:%3; color:%2; border:1px solid %4;"
                                  "  border-radius:4px; padding:5px 12px; }")
                                  .arg(s->panelColor().name(),
                                       s->textColor().name(),
                                       s->inputColor().name(),
                                       s->borderColor().name()));
            box.exec();
            return;
        }
    }

    switchToProject(workspace, loadExisting);
    refreshBlitzList();
    if (_pendingBlitzFocus)
    {
        _pendingBlitzFocus = false;
        if (hasOpenProject())
        {
            const QString active = projectWorkspace() ? projectWorkspace()->root() : QString();
            if (BlitzProjects::isBlitzRoot(active) && _blitzDock
                && _blitzDock->toggleViewAction()->isChecked())
            {
                _blitzDock->show();
                _blitzDock->raise();
                scheduleDockTabBars();
                updateWindowDockActions();
            }
            sltShowChat();
            if (_composer)
            {
                _composer->setFocus();
                QTimer::singleShot(0, _composer, [this]() {
                    if (_composer)
                        _composer->setFocus();
                });
            }
        }
    }
}

//----------------------------------------------

void MainWindow::sltOpenLastProject()
{
    pruneRecentProjects();
    rebuildRecentProjectsMenu();
    if (_recentProjects.isEmpty())
        return;
    openProjectAt(_recentProjects.first());
}

//----------------------------------------------

void MainWindow::sltOpenRecentProject()
{
    QAction *action = qobject_cast<QAction *>(sender());
    if (!action)
        return;
    openProjectAt(action->data().toString());
}

//----------------------------------------------

void MainWindow::sltRebuildRecentMenu()
{
    pruneRecentProjects();
    rebuildRecentProjectsMenu();
    updateProjectActions();
}

//----------------------------------------------

bool MainWindow::retireProjectStore(QString storeDir)
{
    const QString path = QDir::cleanPath(storeDir);
    if (path.isEmpty() || !QDir(path).exists())
        return true;

    const QString parent = QFileInfo(path).absolutePath();
    for (int attempt = 0; attempt < 40; ++attempt)
    {
        const QString trash = parent
            + QString::fromUtf8("/___project___.trash-%1")
                  .arg(QDateTime::currentMSecsSinceEpoch() + attempt);
        if (QDir(trash).exists() || QFileInfo(trash).exists())
            continue;

        bool renamed = false;
#ifdef Q_OS_WIN
        const QString fromNative = QDir::toNativeSeparators(path);
        const QString toNative = QDir::toNativeSeparators(trash);
        renamed = MoveFileW(reinterpret_cast<LPCWSTR>(fromNative.utf16()),
                            reinterpret_cast<LPCWSTR>(toNative.utf16())) != 0;
#endif
        if (!renamed)
            renamed = QDir().rename(path, trash);
        if (renamed)
        {
            ProjectStoreTrashThread *worker = new ProjectStoreTrashThread(trash);
            worker->start();
            return true;
        }
        QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
        QThread::msleep(50);
    }
    return !QDir(path).exists();
}

//----------------------------------------------

void MainWindow::ensureProjectStore()
{
    if (!projectWorkspace() || !projectWorkspace()->isSet())
        return;
    const QString dir = AppSettings::projectStoreDir(projectWorkspace()->root());
    if (dir.isEmpty())
        return;
    if (!QDir(dir).exists() && !QDir().mkpath(dir))
        return;
    QDir().mkpath(dir + QString::fromUtf8("/tmp"));
    _projectStoreEnabled = true;
    AppSettings::instance()->save();
    saveOpenChats();
}

//----------------------------------------------

void MainWindow::sltSendRequested(const QString &text)
{
    sendRootComposerMessage(text);
}

//----------------------------------------------

bool MainWindow::rootWorkInProgress() const
{
    ChatSession *session = rootSession();
    if (!session)
        return false;
    if (session->agent() && session->agent()->isBusy())
        return true;
    Worker *worker = session->worker();
    if (!worker)
        return false;
    // A finished task keeps its text, so the text alone never means "work is going".
    const WorkerState state = worker->state();
    return state == WorkerStateRunning || state == WorkerStateWaitingChildren
           || state == WorkerStateWaitingApproval
           || state == WorkerStateWaitingContinuation;
}

//----------------------------------------------

void MainWindow::sendRootComposerMessage(QString text, QJsonArray contentParts)
{
    if (!hasOpenProject())
        return;
    ChatSession *session = rootSession();
    if (!session)
    {
        session = createSession(QString(), nextChatTitle());
        if (!session)
            return;
        _workers->createRoot(session);
    }
    if (session->worker() && !session->worker()->isRoot())
        return;

    // Service commands are handled before anything else: while the agent is busy the
    // text would otherwise become a clarification and reach the model.
    // Hidden requests are answered here: the text never becomes a worker task.
    if (isHiddenRequest(text.trimmed()))
    {
        const QString trimmed = text.trimmed();
        if (trimmed.compare(QString::fromUtf8("#7.DEBUG.window"),
                            Qt::CaseInsensitive) == 0)
            showDebugWindow();
        else
            showToolStatistics(session);
        return;
    }
    // The agent is busy: the text is a clarification, not a new task. It only
    // joins the queue here. The feed shows it exactly once, when the worker
    // flushes the queue between two requests (Worker::sltFlushClarifications):
    // that path marks it as a clarification and puts it in the right place.
    // Showing it here as well would add a second, premature user message.
    // Anything typed while the worker already has a task is a clarification, not a new
    // task: the queue is the only safe path, whatever the agent and worker state are.
    // A clarification exists only while work is really going. The task text stays after
    // a task is finished, so it is the run state that decides, not the text.
    if (rootWorkInProgress() && contentParts.isEmpty())
    {
        Worker *target = session->worker();
        // More than one worker in the tree: the user picks who gets the clarification.
        if (_workers && _workers->workers().size() > 1)
        {
            QList<Worker *> order = _workers->roots();
            foreach (Worker *candidate, _workers->workers())
            {
                if (!order.contains(candidate))
                    order.append(candidate);
            }
            QMenu menu(this);
            AppSettings *appSettings = AppSettings::instance();
            const QColor accentColor = appSettings->accentColor();
            const QString accentText = accentColor.lightness() >= 128
                                       ? QString::fromUtf8("#101418")
                                       : QString::fromUtf8("#ffffff");
            menu.setStyleSheet(QString::fromUtf8(
                "QMenu { background: %1; color: %2; border: 1px solid %3; }"
                "QMenu::item:selected { background: %4; color: %5; }")
                                   .arg(appSettings->inputColor().name(),
                                        appSettings->textColor().name(),
                                        appSettings->borderColor().name(),
                                        accentColor.name(), accentText));
            foreach (Worker *candidate, order)
            {
                if (!candidate)
                    continue;
                const QString stateText = candidate->state() == WorkerStateRunning
                                              ? tr("working") : tr("idle");
                const QString typeText = candidate->isRoot() ? tr("root") : tr("child");
                QAction *item = menu.addAction(
                    QString::fromUtf8("%1 — %2 (%3)")
                        .arg(candidate->title(), typeText, stateText));
                item->setData(candidate->id());
            }
            QAction *chosen = menu.exec(QCursor::pos());
            if (!chosen)
                return;                       // cancelled: nothing sent, field kept
            target = _workers->workerById(chosen->data().toString());
            if (!target)
                return;
        }
        target->queueUserClarification(text);
        updateComposerState();
        return;
    }

    if (_settingsPage)
        _settingsPage->commitCurrentProfile();
    if (_projectSettingsPage)
        _projectSettingsPage->commitCurrentProfile();
    applyClientToAllSessions();
    sltSaveSettings();
    applyClientToSession(session);
    if (_tabs && _tabs->count() == 0)
    {
        createJournalWindow();
        ensureTabVisible(_journal, tr("Journal"), AppIcons::journal());
    }
    if (session->worker() && session->worker()->isRoot())
    {
        const QString stopped = _workers ? _workers->interruptedToolsNote() : QString();
        const bool resume = !stopped.isEmpty()
                            && !session->worker()->task().trimmed().isEmpty();
        session->worker()->clearWorkPlan();
        if (!resume)
            session->worker()->setTask(text);
        // The full map and lesson index are delivered at creation, reset and after
        // compaction; an ordinary user message carries only change notes.
        if (resume)
            session->agent()->injectContext(stopped);
    }
    // A real user request starts here: it is the clock of the knowledge base.
    // A blitz project never maintains the map or knowledge base.
    const QString activeRoot = projectWorkspace() ? projectWorkspace()->root() : QString();
    if (activeRoot.isEmpty() || !BlitzProjects::isBlitzRoot(activeRoot))
        KnowledgeStore::instance()->bumpRequests();
    if (!contentParts.isEmpty())
    {
        session->agent()->setTurnAuthor(tr("User"));
        session->agent()->sendUserMultimodal(text, contentParts);
    }
    else
    {
        session->agent()->setTurnAuthor(tr("User"));
        session->agent()->sendUserMessage(text);
    }
    updateAutocompleteContext();
    updateComposerState();
}

//----------------------------------------------

void MainWindow::sltSessionContextUsage(int, int)
{
    Agent *agent = qobject_cast<Agent *>(sender());
    ChatSession *visible = _tabs ? sessionByTabWidget(_tabs->currentWidget()) : 0;
    if (!visible)
        visible = rootSession();
    if (!agent || !visible || visible->agent() != agent)
        return;
    refreshContextMeter();
}

//----------------------------------------------

void MainWindow::updateWorkerMenu()
{
    ChatSession *session = _tabs ? sessionByTabWidget(_tabs->currentWidget()) : 0;
    if (!session)
        session = rootSession();
    Agent *agent = session ? session->agent() : 0;
    Worker *worker = session ? session->worker() : 0;
    const bool busy = agent && agent->isBusy();
    if (_workerCompactAction)
    {
        _workerCompactAction->setEnabled(agent && agent->tracksContext()
                                         && !busy && !_resetting);
    }
    if (_workerInterruptAction)
        _workerInterruptAction->setEnabled(anyWorkActive() && worker && !_resetting);
}

//----------------------------------------------

/**
 * The autocomplete context of every profile: the previous user request sent to
 * the main (root) worker in this chat and the whole text of its last report
 * (see acMainReportFromHistory). Both go into the system message as they are.
 */
void MainWindow::updateAutocompleteContext()
{
    if (!_composerBar)
        return;
    ChatSession *rootTab = rootSession();
    Agent *rootAgent = rootTab ? rootTab->agent() : 0;
    AutocompleteProvider *provider = AutocompleteProvider::instance();
    provider->setMainReport(rootAgent ? acMainReportFromHistory(rootAgent->history())
                                      : QString());
    // The last user message that went to the model of the main worker. A hidden
    // user note is service context, and the note about the answered child
    // workers ("All child workers have answered...") is not a request of the user.
    QString previousRequest;
    if (rootAgent)
    {
        const QList<LlmMessage> history = rootAgent->history();
        for (int i = history.size() - 1; i >= 0; --i)
        {
            const LlmMessage &message = history.at(i);
            if (message.role != LlmRoleUser || message.hideInUi)
                continue;
            const QString text = message.content.trimmed();
            if (text.isEmpty())
                continue;
            if (text.startsWith(QString::fromUtf8("All child workers have answered")))
                continue;
            previousRequest = text;
            break;
        }
    }
    provider->setPreviousRequest(previousRequest);
    ChatSession *session = _tabs ? sessionByTabWidget(_tabs->currentWidget()) : 0;
    if (!session)
        session = rootSession();
    Agent *agent = session ? session->agent() : 0;
    if (!agent)
    {
        _composerBar->setAutocompleteContext(QString());
        return;
    }
    // The talk of the main worker in chronological order: the lines of the user
    // and the answers. The autocomplete no longer puts this tail into the system
    // message (it takes the previous request and the report instead); the text
    // stays as the composer context of the current chat.
    const QList<LlmMessage> history = agent->history();
    QStringList lines;
    int total = 0;
    for (int i = history.size() - 1; i >= 0; --i)
    {
        const LlmMessage &message = history.at(i);
        if (message.hideInUi)
            continue;
        if (message.role != LlmRoleUser && message.role != LlmRoleAssistant)
            continue;
        const QString text = message.content.trimmed();
        if (text.isEmpty())
            continue;
        QString line = (message.role == LlmRoleUser ? QString::fromUtf8("User: ")
                                                    : QString::fromUtf8("Assistant: "));
        line += text;
        lines.prepend(line);
        total += line.size() + 1;
        if (total > 20000)      // the largest value of the setting
            break;
    }
    _composerBar->setAutocompleteContext(lines.join(QString::fromUtf8("\n")));
}

void MainWindow::refreshContextMeter()
{
    updateAutocompleteContext();
    if (!_composerBar)
        return;
    ChatSession *session = _tabs ? sessionByTabWidget(_tabs->currentWidget()) : 0;
    if (!session)
        session = rootSession();
    Agent *agent = session ? session->agent() : 0;
    if (!agent || !agent->tracksContext())
    {
        _composerBar->setContextUsage(0, 0, false);
        return;
    }
    _composerBar->setContextUsage(agent->estimatedPromptTokens(),
                                  agent->contextLimit(), true);
}

//----------------------------------------------

void MainWindow::sltCompactRequested()
{
    ConversationWidget *widget = qobject_cast<ConversationWidget *>(sender());
    ChatSession *session = sessionByWidget(widget);
    if (!session)
        session = currentSession();
    if (!session)
        return;

    if (_settingsPage)
        _settingsPage->commitCurrentProfile();
    if (_projectSettingsPage)
        _projectSettingsPage->commitCurrentProfile();
    applyClientToSession(session);
    session->agent()->compactContext();
}

//----------------------------------------------

void MainWindow::sltBusyChanged(bool)
{
    if (sender())
    {
        OpenProject *bundle = bundleForAgent(sender());
        if (bundle && bundle != _activeProject)
            return;
    }
    const bool busy = anySessionBusy();
    updateProjectActions();
    if (busy)
        statusBar()->showMessage(tr("Request to the model..."));
    else if (statusBar()->currentMessage() == tr("Request to the model..."))
        statusBar()->showMessage(tr("Done"));

    if (!busy && !_closing && !_resetting && _chatsShown)
        scheduleSaveOpenChats();
    updateComposerState();
    updateBusyTabs();
}

//----------------------------------------------

void MainWindow::sltUsageUpdated(int promptTokens, int completionTokens, int totalTokens,
                                 int cachedPromptTokens)
{
    // Breakdown by role: it shows where tokens are spent
    // (managers versus executors) and whether the provider's prefix cache is working.
    QString role = QString::fromUtf8("other");
    OpenProject *usageBundle = bundleForAgent(sender());
    ChatSession *session = sessionByAgent(sender());
    if (!session && usageBundle)
    {
        foreach (ChatSession *candidate, usageBundle->sessions)
        {
            if (candidate && candidate->agent() == sender())
            {
                session = candidate;
                break;
            }
        }
    }
    if (session && session->worker())
    {
        Worker *worker = session->worker();
        role = worker->isRoot() ? QString::fromUtf8("root")
                                : workerTypeToString(worker->type());
    }
    ProjectContext *usageContext = usageBundle ? usageBundle->context : ProjectContext::active();
    AppSettings::instance()->addUsageFor(usageContext, promptTokens, completionTokens,
                                         totalTokens, cachedPromptTokens, role);
    if (usageBundle && usageBundle != _activeProject)
        return;
    QString message = tr("Response tokens: prompt %1, completion %2, total %3")
                          .arg(promptTokens)
                          .arg(completionTokens)
                          .arg(totalTokens);
    if (cachedPromptTokens > 0)
        message += tr(" (from cache %1)").arg(cachedPromptTokens);
    statusBar()->showMessage(message);
}

//----------------------------------------------

void MainWindow::sltResetStatistics()
{
    if (!hasOpenProject())
        return;
    const int answer = askStyledQuestion(tr("Statistics"),
                                         tr("Reset the token, request, and work-time counters of this project?\n"
                                            "The overall app statistics will not change."),
                                         tr("Reset"), tr("Cancel"));
    if (answer != QMessageBox::Yes)
        return;
    AppSettings::instance()->resetUsage();
}

//----------------------------------------------

void MainWindow::sltResetGlobalStatistics()
{
    const int answer = askStyledQuestion(tr("Statistics"),
                                         tr("Reset the overall statistics across all projects, including work time?\n"
                                            "The counters of the open project will not change."),
                                         tr("Reset"), tr("Cancel"));
    if (answer != QMessageBox::Yes)
        return;
    AppSettings::instance()->resetGlobalUsage();
}

//----------------------------------------------

void MainWindow::sltUsageChanged()
{
    sltRefreshProjectMeters();
    AppSettings *s = AppSettings::instance();
    if (hasOpenProject())
    {
        const UsageStats u = s->projectUsage();
        if (u.requestCount <= 0)
        {
            statusBar()->showMessage(tr("Project statistics reset"));
            return;
        }
        statusBar()->showMessage(tr("Project: %1 requests, prompt %2, completion %3, total %4")
                                     .arg(u.requestCount)
                                     .arg(u.promptTokens)
                                     .arg(u.completionTokens)
                                     .arg(u.totalTokens));
        return;
    }
    const UsageStats u = s->globalUsage();
    if (u.requestCount <= 0)
    {
        statusBar()->showMessage(tr("Overall statistics reset"));
        return;
    }
    statusBar()->showMessage(tr("Total: %1 requests, prompt %2, completion %3, total %4")
                                 .arg(u.requestCount)
                                 .arg(u.promptTokens)
                                 .arg(u.completionTokens)
                                 .arg(u.totalTokens));
}

//----------------------------------------------

void MainWindow::sltSaveSettings()
{
    // The layout must not depend on one particular exit path: every settings
    // write also stores the window geometry, dock state and split sizes.
    saveAppWindowLayout();
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    QString projectDir;
    if (hasOpenProject()
            && !BlitzProjects::isBlitzRoot(projectWorkspace()->root()))
        projectDir = QDir::cleanPath(projectWorkspace()->root());
    else
        projectDir = lastOrdinaryProjectDir();
    if (projectDir.isEmpty())
    {
        for (int i = 0; i < _recentProjects.size(); ++i)
        {
            const QString recent = QDir::cleanPath(_recentProjects.at(i));
            if (!recent.isEmpty() && !BlitzProjects::isBlitzRoot(recent))
            {
                projectDir = recent;
                break;
            }
        }
    }
    if (!projectDir.isEmpty() && !BlitzProjects::isBlitzRoot(projectDir))
        settings.setValue(QString::fromUtf8("projectDir"),
                          QDir::toNativeSeparators(projectDir));
    settings.setValue(QString::fromUtf8("recentProjects"), _recentProjects);
    settings.setValue(QString::fromUtf8("inspectRequests"),
                      _inspectRequestsCheck && _inspectRequestsCheck->isChecked());
    settings.setValue(QString::fromUtf8("inspectResponses"),
                      _inspectResponsesCheck && _inspectResponsesCheck->isChecked());
}

//----------------------------------------------

void MainWindow::sltShowChat()
{
    if (!hasOpenProject())
        return;
    ChatSession *root = 0;
    foreach (ChatSession *session, _sessions)
    {
        if (session && session->worker() && session->worker()->isRoot())
            root = session;
    }
    if (!root)
    {
        sltNewChat();
        return;
    }
    ensureSessionVisible(root);
}

//----------------------------------------------

void MainWindow::sltNewChat()
{
    if (!hasOpenProject())
        return;
    ChatSession *session = createSession(QString(), nextChatTitle());
    if (!session)
        return;
    _workers->createRoot(session);
    if (_chatsShown && !_loadingProject && !_resetting)
    {
        ensureSessionVisible(session);
        saveOpenChats();
    }
}

//----------------------------------------------

void MainWindow::sltTabCloseRequested(int index)
{
    if (!_tabs || index < 0 || index >= _tabs->count())
        return;
    QWidget *page = _tabs->widget(index);
    _tabs->removeTab(index);
    if (page == _graph || page == _settingsPage || page == _projectSettingsPage
        || page == _journal)
    {
        scheduleSaveOpenChats();
        return;
    }
    if (page)
        page->hide();
    scheduleSaveOpenChats();
}

//----------------------------------------------

void MainWindow::sltCurrentTabChanged(int index)
{
    if (_resetting || _loadingProject || !_tabs || index < 0)
        return;
    QWidget *page = _tabs->widget(index);
    if (page && page == _graph)
    {
        if (_graphDirty)
            rebuildGraphIfVisible();
        updateWorkerMenu();
        refreshContextMeter();
        scheduleSaveOpenChats();
        return;
    }
    ChatSession *session = sessionByTabWidget(page);
    if (session)
    {
        restoreSessionContent(session);
        if (session->widget())
            session->widget()->syncRunningState();
    }
    refreshBusyTabs();
    updateComposerState();
    updateWorkerMenu();
    refreshContextMeter();
    scheduleSaveOpenChats();
}

//----------------------------------------------

void MainWindow::sltChatUserMessage(const QString &text)
{
    ChatSession *session = sessionByAgent(sender());
    if (!session || !session->autoTitle())
        return;
    if (session->worker() && !session->worker()->isRoot())
        return;
    Agent *agent = qobject_cast<Agent *>(sender());
    if (agent && agent->lastUserIngress() != AgentUserIngressHuman)
        return;

    QString title = Worker::shortLabelFromTask(text);
    if (title.isEmpty())
        return;
    if (title.size() > 48)
        title = title.left(45) + QString::fromUtf8("…");
    session->setTitle(title);
    session->setAutoTitle(false);
    updateSessionTabTitle(session);
}

//----------------------------------------------

void MainWindow::sltInspectToggled(bool)
{
    applyInspectToAllSessions();
    sltSaveSettings();
}

//----------------------------------------------

void MainWindow::sltInspectRequested(const QString &title, const QString &text, bool isResponse)
{
    // Requests and responses go to the debug window: no modal dialog, and the agent
    // only waits when the user asked for confirmation in that window.
    if (!_debugWindow)
        _debugWindow = new DebugWindow(_workers, this);
    _debugWindow->showInspect(title, text,
                              isResponse ? DebugWindow::WorkerResponse
                                         : DebugWindow::WorkerRequest);
}

//----------------------------------------------

void MainWindow::sltAutoInspectRequest(const QString &text)
{
    // The autocomplete has its own switches: without them nothing is shown and
    // the window is not even created for this.
    if (!AppSettings::instance()->inspectAutoRequests())
        return;
    if (!_debugWindow)
        _debugWindow = new DebugWindow(_workers, this);
    _debugWindow->showInspect(tr("Autocomplete request"), text, DebugWindow::AutoRequest);
}

//----------------------------------------------

void MainWindow::sltAutoInspectResponse(const QString &text)
{
    if (!AppSettings::instance()->inspectAutoResponses())
        return;
    if (!_debugWindow)
        _debugWindow = new DebugWindow(_workers, this);
    _debugWindow->showInspect(tr("Autocomplete response"), text, DebugWindow::AutoResponse);
}

//----------------------------------------------

void MainWindow::sltForwardedContext(const QString &title, const QString &text)
{
    // Nothing to show without the debug window: the chat must stay clean, and forcing
    // the window open for a forwarded text is not wanted.
    if (!_debugWindow)
        return;
    _debugWindow->showInspect(title, text, DebugWindow::ForwardedContext);
}

//----------------------------------------------

void MainWindow::createGraphWindow()
{
    if (_graph)
        return;
    _graph = new WorkerGraphWidget();
    connect(_graph, SIGNAL(workerActivated(QString)),
            this, SLOT(sltWorkerActivated(QString)));
    connect(_graph, SIGNAL(toolRemoveRequested(QString)),
            this, SLOT(sltToolRemoveRequested(QString)));
    connect(_graph, SIGNAL(workerRemoveRequested(QString)),
            this, SLOT(sltWorkerRemoveRequested(QString)));
    connect(_graph, SIGNAL(workerInterruptRequested(QString)),
            this, SLOT(sltWorkerForceStopById(QString)));
    connect(_graph, SIGNAL(reportToParentRequested(QString)),
            this, SLOT(sltWorkerForceReportById(QString)));
    connect(_graph, SIGNAL(workerProfileChangeRequested(QString,QString)),
            this, SLOT(sltWorkerProfileChangeRequested(QString,QString)));
    if (_tabBar)
        _tabBar->setGraphPage(_graph);
}

//----------------------------------------------

void MainWindow::createJournalWindow()
{
    if (_journal)
        return;
    _journal = new JournalWidget();
    connect(_journal, SIGNAL(workerChatRequested(QString)),
            this, SLOT(sltJournalWorkerChatRequested(QString)));
    connect(_journal, SIGNAL(liveStatusChanged(QString)),
            this, SLOT(sltComposerLiveStatus(QString)));
    connect(_journal, SIGNAL(liveFadeChanged(int)),
            this, SLOT(sltComposerLiveFade(int)));
    if (_tabBar)
        _tabBar->setJournalPage(_journal);
}

//----------------------------------------------

void MainWindow::sltComposerLiveStatus(const QString &text)
{
    const QString next = text.trimmed();
    if (_composerLiveStatus == next)
        return;
    _composerLiveStatus = next;
    refreshLiveStatusBar();
}

//----------------------------------------------

void MainWindow::sltComposerLiveFade(int alpha)
{
    if (_composerLiveAlpha == alpha)
        return;
    _composerLiveAlpha = alpha;
    if (!_composerLiveStatus.isEmpty())
        refreshLiveStatusBar();
}

//----------------------------------------------

void MainWindow::sltJournalWorkerChatRequested(const QString &workerId)
{
    if (!_workers || workerId.trimmed().isEmpty())
        return;
    Worker *worker = _workers->workerById(workerId.trimmed());
    if (worker)
        focusWorkerSession(worker);
}

//----------------------------------------------

void MainWindow::sltShowJournal()
{
    createJournalWindow();
    ensureTabVisible(_journal, tr("Journal"), AppIcons::journal());
}

//----------------------------------------------

QString MainWindow::workerWindowTitle(Worker *worker) const
{
    if (!worker)
        return tr("Chat");
    QString role;
    if (worker->isTool())
    {
        if (!worker->toolName().isEmpty())
            return tr("Tool: %1").arg(worker->toolName());
        role = tr("Tool");
    }
    else if (worker->isRoot())
    {
        const QString root = (worker->session() && worker->session()->agent())
                ? worker->session()->agent()->projectDirectory() : QString();
        if (!root.isEmpty() && BlitzProjects::isBlitzRoot(root))
            return BlitzProjects::nameForRoot(root);
        if (worker->personName().isEmpty())
            return worker->session() ? worker->session()->title() : tr("Main chat");
        role = tr("Executor");
    }
    else
        role = tr("Executor");
    if (worker->isGroupInterlocutor())
        role += tr(" · interlocutor");
    else if (worker->isGroupChief())
        role += tr(" · group leader");

    QString name = worker->personName();
    QString task = worker->title();
    if (task.isEmpty())
        task = Worker::shortLabelFromTask(worker->task());
    if (task.size() > 40)
        task = task.left(37) + QString::fromUtf8("…");

    if (!name.isEmpty() && !task.isEmpty())
        return name + QString::fromUtf8(" · ") + role + QString::fromUtf8(" — ") + task;
    if (!name.isEmpty())
        return name + QString::fromUtf8(" · ") + role;
    if (!task.isEmpty())
        return role + QString::fromUtf8(" — ") + task;
    return role;
}

//----------------------------------------------

void MainWindow::applyWorkerUi(Worker *worker)
{
    if (!worker || !worker->session() || !worker->session()->widget())
        return;
    const bool root = worker->isRoot();
    worker->session()->widget()->setUserInputEnabled(root);
    worker->session()->widget()->setReportToParentVisible(!root);
    updateWorkerMenu();
    refreshContextMeter();
    // Name the main chat the way the model titled the assignment in plan_work:
    // that is more accurate than the first 48 characters of the user query.
    if (root && !worker->title().isEmpty()
        && worker->session()->title() != worker->title())
    {
        worker->session()->setTitle(worker->title());
        worker->session()->setAutoTitle(false);
        updateSessionTabTitle(worker->session());
    }
    // Pauses the agent does not know about: the user sees exactly what the chat is waiting for.
    QString external;
    switch (worker->state())
    {
    case WorkerStateWaitingChildren:
        external = tr("Waiting for child workers");
        break;
    case WorkerStateWaitingApproval:
        external = tr("Waiting for user permission");
        break;
    case WorkerStateWaitingContinuation:
        external = tr("Waiting for user decision");
        break;
    case WorkerStateQueued:
        external = tr("Queued: all worker slots are busy");
        break;
    default:
        break;
    }
    worker->session()->widget()->setExternalActivity(external);
    updateSessionTabTitle(worker->session());
    // The author caption in chat matches the journal (a unique color by name).
    worker->session()->widget()->setAuthorLabels(
        tr("You"), workerWindowTitle(worker));
    if (_journal && worker->session()->agent())
    {
        _journal->setAgentLabel(worker->session()->agent(), workerWindowTitle(worker));
        QString replyTo = tr("User");
        if (worker->parentWorker())
            replyTo = worker->parentWorker()->shortName();
        worker->session()->agent()->setJournalReplyTo(replyTo);
        foreach (Worker *child, worker->children())
        {
            if (!child || !child->session() || !child->session()->agent())
                continue;
            child->session()->agent()->setJournalReplyTo(worker->shortName());
        }
    }
    if (root)
        updateComposerState();
}

//----------------------------------------------

void MainWindow::sltWorkerCreated(Worker *worker)
{
    if (!worker)
        return;
    OpenProject *bundle = bundleForManager(qobject_cast<WorkerManager *>(sender()));
    if (!bundle)
        bundle = bundleForWorker(worker);
    if (!bundle)
        bundle = _activeProject;
    const bool isActive = (!bundle || bundle == _activeProject);

    if (!worker->session())
    {
        ChatSession *session = (bundle && bundle != _activeProject)
                ? createSessionForBundle(bundle, worker->id(), workerWindowTitle(worker))
                : createSession(worker->id(), workerWindowTitle(worker));
        if (!session)
            return;
        worker->setId(session->id());
        worker->setSession(session);
        session->setWorker(worker);
    }

    WorkerManager *manager = bundle && bundle->workers ? bundle->workers : _workers;
    if (manager)
        manager->installTools(worker);
    applyClientToSession(worker->session());
    if (worker->session() && worker->session()->agent())
    {
        if (bundle && bundle->context)
        {
            worker->session()->agent()->setProjectContext(bundle->context);
            worker->session()->agent()->setProjectDirectory(bundle->context->root());
        }
        else
            worker->session()->agent()->setProjectDirectory(projectWorkspace()->root());
        worker->session()->agent()->setInspectIo(
            _inspectRequestsCheck && _inspectRequestsCheck->isChecked(),
            _inspectResponsesCheck && _inspectResponsesCheck->isChecked());
    }

    connect(worker, SIGNAL(stateChanged()),
            this, SLOT(sltWorkerTreeChanged()));
    connect(worker, SIGNAL(permissionRequested(QString)),
            this, SLOT(sltPermissionRequested(QString)));
    connect(worker, SIGNAL(consoleInputRequested(QString)),
            this, SLOT(sltConsoleInputRequested(QString)));
    connect(worker, SIGNAL(subtreeBudgetRequested(QString)),
            this, SLOT(sltSubtreeBudgetRequested(QString)));
    connect(worker, SIGNAL(continuationRequested(QString)),
            this, SLOT(sltContinuationRequested(QString)));
    connect(worker, SIGNAL(finished()),
            this, SLOT(sltWorkerFinished()));
    if (worker->session() && worker->session()->agent())
    {
        connect(worker->session()->agent(), SIGNAL(toolBudgetExhausted(int)),
                this, SLOT(sltToolBudgetExhausted(int)));
        connect(worker->session()->agent(), SIGNAL(interruptionQuestion(QString)),
                this, SLOT(sltInterruptionRaised(QString)));
    }

    if (isActive)
    {
        applyWorkerUi(worker);
        if (_journal && worker->session() && worker->session()->agent())
        {
            _journal->attachAgent(worker->session()->agent(), workerWindowTitle(worker),
                                  worker->id());
            QString replyTo = tr("User");
            if (worker->parentWorker())
                replyTo = worker->parentWorker()->shortName();
            worker->session()->agent()->setJournalReplyTo(replyTo);
            if (!_resetting && !_loadingProject && !worker->isRoot())
                _journal->addTransient(workerWindowTitle(worker), tr("Created"),
                                       worker->task().isEmpty() ? tr("New worker") : worker->task(),
                                       QString::fromUtf8("noticeMsg"), worker->id());
        }
        sltWorkerTreeChanged();
    }
}

//----------------------------------------------

void MainWindow::sltWorkerFinished()
{
    if (_resetting || _closing)
        return;
    Worker *worker = qobject_cast<Worker *>(sender());
    Q_UNUSED(worker);
}

//----------------------------------------------

void MainWindow::sltWorkerTreeChanged()
{
    if (sender())
    {
        QObject *parent = sender()->parent();
        WorkerManager *manager = qobject_cast<WorkerManager *>(parent);
        Worker *worker = qobject_cast<Worker *>(sender());
        OpenProject *bundle = worker ? bundleForWorker(worker)
                                     : bundleForManager(manager);
        if (bundle && worker && worker->isRoot())
            syncBlitzNameForBundle(bundle);
        if (bundle && bundle != _activeProject)
            return;
    }
    // State changes arrive in batches from dozens of workers;
    // the heavy redraw runs once per event-loop iteration.
    _uiRefreshTree = true;
    _graphDirty = true;
    scheduleUiRefresh();
    if (!_closing && !_resetting && !_loadingProject && _chatsShown)
        scheduleSaveOpenChats();
}

//----------------------------------------------

void MainWindow::scheduleUiRefresh()
{
    if (_closing || _resetting)
        return;
    if (!_uiRefreshTimer)
    {
        _uiRefreshTimer = new QTimer(this);
        _uiRefreshTimer->setSingleShot(true);
        _uiRefreshTimer->setInterval(40);
        connect(_uiRefreshTimer, SIGNAL(timeout()), this, SLOT(sltRefreshWorkerUi()));
    }
    if (!_uiRefreshTimer->isActive())
        _uiRefreshTimer->start();
}

//----------------------------------------------

void MainWindow::sltRefreshWorkerUi()
{
    if (_closing || _resetting)
        return;
    if (_uiRefreshTree)
    {
        _uiRefreshTree = false;
        rebuildGraphIfVisible();
        updateGraphThumb();
        if (_workers)
        {
            foreach (Worker *worker, _workers->workers())
                applyWorkerUi(worker);
        }
        updateComposerState();
    }
    refreshBusyTabs();
}

//----------------------------------------------

void MainWindow::rebuildGraphIfVisible()
{
    // Keep the scene current for both the tab and the thumbnail by the composer.
    createGraphWindow();
    if (!_graph || !_graphDirty)
        return;
    _graph->rebuild(_workers);
    _graphDirty = false;
}

//----------------------------------------------

void MainWindow::updateGraphThumb()
{
    if (!_graphThumb)
        return;
    rebuildGraphIfVisible();
    if (!_graph)
    {
        _graphThumb->setOverview(QPixmap());
        return;
    }
    if (_graphDirty)
    {
        _graph->rebuild(_workers);
        _graphDirty = false;
    }
    QSize thumbSize(240, 180);
    if (_graphThumb->width() > 40 && _graphThumb->height() > 40)
        thumbSize = QSize(_graphThumb->width() * 2, _graphThumb->height() * 2);
    // A dock that is still being laid out reports a tiny size: keep the render
    // big enough and asked for again after the layout settles.
    thumbSize.setWidth(qBound(240, thumbSize.width(), 1600));
    thumbSize.setHeight(qBound(180, thumbSize.height(), 1200));
    _graphThumb->setOverview(_graph->overviewPixmap(thumbSize));
    if (!_thumbRefreshPending)
    {
        _thumbRefreshPending = true;
        QTimer::singleShot(250, this, SLOT(sltRefreshGraphThumb()));
    }
}

//----------------------------------------------

void MainWindow::sltRefreshGraphThumb()
{
    // The scene and the dock size are final now: render the thumbnail again so a
    // partially laid out dock cannot leave a clipped or upscaled picture.
    _thumbRefreshPending = false;
    updateGraphThumb();
}

//----------------------------------------------

void MainWindow::sltWorkerAboutToBeRemoved(Worker *worker)
{
    if (!worker || _resetting)
        return;
    OpenProject *bundle = bundleForWorker(worker);

    ChatSession *session = worker->session();
    worker->setSession(0);
    if (!session)
        return;

    session->setWorker(0);
    if (bundle && bundle != _activeProject)
    {
        if (bundle->journal)
            bundle->journal->detachAgent(session->agent());
        ConversationWidget *widget = session->widget();
        session->setWidget(0);
        bundle->sessions.removeAll(session);
        if (widget)
        {
            widget->setAgent(0);
            if (bundle->tabs)
            {
                const int index = bundle->tabs->indexOf(widget);
                if (index >= 0)
                    bundle->tabs->removeTab(index);
            }
            widget->deleteLater();
        }
        session->deleteLater();
        return;
    }

    if (_journal)
        _journal->detachAgent(session->agent());
    ConversationWidget *widget = session->widget();
    session->setWidget(0);
    _sessions.removeAll(session);
    if (_activeProject)
        _activeProject->sessions = _sessions;
    if (widget)
    {
        widget->setAgent(0);
        if (_tabs)
        {
            const int index = _tabs->indexOf(widget);
            if (index >= 0)
                _tabs->removeTab(index);
        }
        widget->deleteLater();
    }
    session->deleteLater();
}

//----------------------------------------------

void MainWindow::sltWorkerActivated(const QString &id)
{
    OpenProject *bundle = 0;
    Worker *worker = _workers ? _workers->workerById(id) : 0;
    if (worker)
        bundle = bundleForWorker(worker);
    if (!worker)
    {
        foreach (OpenProject *candidate, _openProjects)
        {
            if (!candidate || !candidate->workers)
                continue;
            worker = candidate->workers->workerById(id);
            if (worker)
            {
                bundle = candidate;
                break;
            }
        }
    }
    if (!worker || !worker->session())
        return;
    if (bundle && bundle != _activeProject)
        activateOpenProject(bundle);
    ensureSessionVisible(worker->session());
}

//----------------------------------------------

void MainWindow::sltWorkerForceStop()
{
    ChatSession *session = currentSession();
    if (session && session->worker())
        sltWorkerForceStopById(session->worker()->id());
}

//----------------------------------------------

void MainWindow::sltWorkerForceReport()
{
    ChatSession *session = currentSession();
    if (session && session->worker())
        sltWorkerForceReportById(session->worker()->id());
}

//----------------------------------------------

void MainWindow::sltWorkerForceStopById(const QString &id)
{
    Worker *worker = _workers ? _workers->workerById(id) : 0;
    if (!worker)
        return;
    worker->forceStop();
    if (statusBar())
        statusBar()->showMessage(tr("Worker stopped: %1").arg(workerWindowTitle(worker)));
}

//----------------------------------------------

void MainWindow::sltWorkerForceReportById(const QString &id)
{
    Worker *worker = _workers ? _workers->workerById(id) : 0;
    if (!worker || worker->isRoot())
        return;
    worker->forceReportToParent();
    if (statusBar())
        statusBar()->showMessage(tr("Report sent to parent: %1")
                                 .arg(workerWindowTitle(worker)));
}

//----------------------------------------------

void MainWindow::sltWorkerProfileChangeRequested(const QString &workerId,
                                                 const QString &profileId)
{
    Worker *worker = _workers ? _workers->workerById(workerId) : 0;
    if (!worker)
        return;
    const LlmProfile profile = AppSettings::instance()->profileById(profileId);
    if (profile.id.isEmpty())
    {
        if (statusBar())
            statusBar()->showMessage(tr("Model profile not found"));
        return;
    }
    worker->setLlmProfileId(profile.id);
    if (worker->session())
    {
        applyClientToSession(worker->session());
        // Tools depend on the profile modality; reinstall them after a model change.
        if (_workers)
            _workers->installTools(worker);
        applyWorkerUi(worker);
    }
    // Detect model inputs again (OpenRouter /images/models and similar).
    const ModelCapabilities caps =
        ModelCapabilityService::instance()->capabilitiesFor(profile, true);
    if (_graph)
        _graph->rebuild(_workers);
    _composerAttachments.clear();
    updateComposerAttachmentsUi();
    updateComposerState();
    if (!_closing && !_resetting)
        scheduleSaveOpenChats();
    QString title = profile.name.trimmed();
    if (title.isEmpty())
        title = profile.model.trimmed();
    if (title.isEmpty())
        title = profile.id;
    if (statusBar())
    {
        statusBar()->showMessage(
            tr("Model profile: %1 → %2 (%3)")
                .arg(workerWindowTitle(worker), title, caps.summary()));
    }
}

//----------------------------------------------

void MainWindow::sltToolRemoveRequested(const QString &id)
{
    Worker *tool = _workers ? _workers->workerById(id) : 0;
    if (!tool || !tool->isTool())
        return;
    QString text = tr("Delete tool \"%1\"?").arg(tool->toolName());
    if (_workers->toolBusy(tool) || _workers->toolQueueLength(tool) > 0)
        text += tr("\n\nThe tool is currently busy or has a queue: "
                   "waiting workers will be rejected.");
    const int answer = askStyledQuestion(tr("Delete tool"), text,
                                         tr("Delete"), tr("Cancel"));
    if (answer != QMessageBox::Yes)
        return;
    if (_journal)
        _journal->addTransient(workerWindowTitle(tool), tr("Deleted"),
                               tr("Tool deleted by the user"),
                               QString::fromUtf8("noticeMsg"), tool->id());
    _workers->destroyTool(id);
    if (!_closing && !_resetting)
        scheduleSaveOpenChats();
}

//----------------------------------------------

void MainWindow::sltWorkerRemoveRequested(const QString &id)
{
    Worker *worker = _workers ? _workers->workerById(id) : 0;
    if (!worker || worker->isRoot())
        return;
    QString title = workerWindowTitle(worker);
    QString text = tr("Remove worker \"%1\" from the graph?\n"
                      "Child workers will be removed and the chat will close.")
                       .arg(title);
    const int answer = askStyledQuestion(tr("Delete worker"), text,
                                         tr("Delete"), tr("Cancel"));
    if (answer != QMessageBox::Yes)
        return;
    QString error;
    if (!_workers->forceRemoveFinished(worker, &error))
    {
        if (statusBar())
            statusBar()->showMessage(error);
        return;
    }
    if (_journal)
        _journal->addTransient(title, tr("Deleted"),
                               tr("Worker removed from the graph by the user"),
                               QString::fromUtf8("noticeMsg"), id);
    if (!_closing && !_resetting)
        scheduleSaveOpenChats();
}

//----------------------------------------------

void MainWindow::sltPermissionRequested(const QString &action)
{
    Worker *worker = qobject_cast<Worker *>(sender());
    if (!worker || !worker->session())
        return;
    OpenProject *bundle = bundleForWorker(worker);
    if (bundle && bundle != _activeProject)
        return;
    focusWorkerSession(worker);
    if (worker->session()->widget())
        worker->session()->widget()->showPermissionRequest(
            action, worker->permissionOfferAlways());
    if (_journal)
        _journal->addTransient(workerWindowTitle(worker), tr("Confirmation request"),
                               action, QString::fromUtf8("noticeMsg"), worker->id());
}

//----------------------------------------------

void MainWindow::sltPermissionAnswered(bool approved, bool always, const QString &comment)
{
    ConversationWidget *widget = qobject_cast<ConversationWidget *>(sender());
    ChatSession *session = sessionByWidget(widget);
    if (!session || !session->worker())
        return;
    session->worker()->resolvePermission(approved, always, comment);
    updatePermissionHighlights();
    QTimer::singleShot(0, this, SLOT(sltAdvanceConfirmation()));
}

//----------------------------------------------

void MainWindow::sltConsoleInputRequested(const QString &transcript)
{
    Worker *worker = qobject_cast<Worker *>(sender());
    if (!worker || !worker->session())
        return;
    OpenProject *bundle = bundleForWorker(worker);
    if (bundle && bundle != _activeProject)
        return;
    focusWorkerSession(worker);
    const bool askingUser = worker->isAskingUser();
    if (worker->session()->widget())
    {
        if (askingUser)
            worker->session()->widget()->showUserQuestion(transcript);
        else
            worker->session()->widget()->showConsoleInput(transcript);
    }
    QString journalText = transcript;
    if (journalText.size() > 500)
        journalText = journalText.right(500);
    if (_journal)
        _journal->addTransient(workerWindowTitle(worker),
                               askingUser ? tr("Clarification") : tr("Command waiting for input"),
                               journalText, QString::fromUtf8("noticeMsg"), worker->id());
}

//----------------------------------------------

void MainWindow::sltConsoleInputAnswered(const QString &line, bool sent)
{
    ConversationWidget *widget = qobject_cast<ConversationWidget *>(sender());
    ChatSession *session = sessionByWidget(widget);
    if (!session || !session->worker())
        return;
    session->worker()->resolveConsoleInput(sent, line);
    updatePermissionHighlights();
}

//----------------------------------------------

void MainWindow::sltSubtreeBudgetRequested(const QString &text)
{
    Worker *worker = qobject_cast<Worker *>(sender());
    if (!worker || !worker->session())
        return;
    OpenProject *bundle = bundleForWorker(worker);
    if (bundle && bundle != _activeProject)
        return;
    focusWorkerSession(worker);
    if (worker->session()->widget())
        worker->session()->widget()->showSubtreeBudgetRequest(text);
    if (_journal)
        _journal->addTransient(workerWindowTitle(worker), tr("Subtree budget"),
                               text, QString::fromUtf8("noticeMsg"), worker->id());
}

//----------------------------------------------

void MainWindow::sltSubtreeBudgetAnswered(bool granted)
{
    ConversationWidget *widget = qobject_cast<ConversationWidget *>(sender());
    ChatSession *session = sessionByWidget(widget);
    if (!session || !session->worker())
        return;
    session->worker()->resolveSubtreeBudget(granted);
    updatePermissionHighlights();
    QTimer::singleShot(0, this, SLOT(sltAdvanceConfirmation()));
}

//----------------------------------------------

void MainWindow::sltToolBudgetExhausted(int chunk)
{
    Agent *agent = qobject_cast<Agent *>(sender());
    if (!agent)
        return;
    OpenProject *budgetBundle = bundleForAgent(agent);
    if (budgetBundle && budgetBundle != _activeProject)
        return;
    foreach (ChatSession *session, _sessions)
    {
        if (!session || session->agent() != agent || !session->worker())
            continue;
        focusWorkerSession(session->worker());
        // The question must reach the chat of that worker even when its widget was
        // bound later than the signal: "reset the limits and continue, or finish".
        if (session->widget())
            session->widget()->showToolBudgetRequest(chunk);
        if (_journal)
            _journal->addTransient(workerWindowTitle(session->worker()),
                                   tr("Function budget"),
                                   tr("Function call limit exhausted. A decision is needed."),
                                   QString::fromUtf8("noticeMsg"),
                                   session->worker()->id());
        break;
    }
}

//----------------------------------------------

void MainWindow::sltContinuationRequested(const QString &error)
{
    Worker *worker = qobject_cast<Worker *>(sender());
    if (!worker || !worker->session())
        return;
    OpenProject *bundle = bundleForWorker(worker);
    if (bundle && bundle != _activeProject)
        return;
    focusWorkerSession(worker);
    if (worker->session()->widget())
        worker->session()->widget()->showContinuationRequest(error);
}

//----------------------------------------------

void MainWindow::sltContinuationAnswered(bool retry)
{
    ConversationWidget *widget = qobject_cast<ConversationWidget *>(sender());
    ChatSession *session = sessionForPromptWidget(widget);
    if (!session || !session->worker())
    {
        notePromptAnswerLost(tr("The continuation answer was not applied: "
                                "the chat was not found."));
        return;
    }
    if (!retry && _workers)
    {
        // Finish stops the whole task, not just this worker: a child that reports
        // FAILED to its parent lets the parent go on and the task never ends.
        if (widget)
            widget->hidePermissionRequest();
        session->answerInterruption(false, _workers);
    }
    else
        session->worker()->resolveContinuation(retry);
    updatePermissionHighlights();
    QTimer::singleShot(0, this, SLOT(sltAdvanceConfirmation()));
}

//----------------------------------------------

void MainWindow::sltInterruptionRaised(const QString &reason)
{
    Agent *agent = qobject_cast<Agent *>(sender());
    if (!agent)
        return;
    OpenProject *interruptBundle = bundleForAgent(agent);
    if (interruptBundle && interruptBundle != _activeProject)
        return;
    foreach (ChatSession *session, _sessions)
    {
        if (!session || session->agent() != agent || !session->worker())
            continue;
        // The interruption must be visible at once, in the chat of that worker.
        focusWorkerSession(session->worker());
        if (session->widget())
            session->widget()->showInterruptionQuestion(reason);
        break;
    }
}

//----------------------------------------------

void MainWindow::sltInterruptionAnswered(bool continueWork)
{
    ConversationWidget *widget = qobject_cast<ConversationWidget *>(sender());
    ChatSession *session = sessionForPromptWidget(widget);
    // The question is raised both by a worker session and by the main chat.
    if (!session || !session->agent())
    {
        notePromptAnswerLost(tr("The answer to the interruption was not applied: "
                                "the chat was not found."));
        return;
    }
    // The question goes away first: the click must be visible at once and a second
    // click must not answer it twice.
    if (widget)
        widget->hidePermissionRequest();
    session->answerInterruption(continueWork, _workers);
    updatePermissionHighlights();
    QTimer::singleShot(0, this, SLOT(sltAdvanceConfirmation()));
}

//----------------------------------------------

void MainWindow::sltShowGraph()
{
    createGraphWindow();
    ensureTabVisible(_graph, tr("Team"), AppIcons::workerGraph());
    if (_graph)
    {
        _graph->rebuild(_workers);
        _graphDirty = false;
        updateGraphThumb();
    }
}

//----------------------------------------------

void MainWindow::sltShowSettings()
{
    if (!_settingsPage)
        return;
    _settingsPage->reloadAll();
    ensureTabVisible(_settingsPage, tr("Settings"));
}

//----------------------------------------------

void MainWindow::sltShowProjectSettings()
{
    if (!_projectSettingsPage || !hasOpenProject())
        return;
    _projectSettingsPage->setProjectPath(projectWorkspace()->root());
    _projectSettingsPage->reloadAll();
    ensureTabVisible(_projectSettingsPage, tr("Project settings"));
}

//----------------------------------------------

QString MainWindow::teamSchemaPath() const
{
    if (!hasOpenProject() || !projectWorkspace() || activeProjectIsBlitz())
        return QString();
    const QString dir = AppSettings::projectStoreDir(projectWorkspace()->root());
    if (dir.isEmpty())
        return QString();
    return dir + QString::fromUtf8("/team-schema.json");
}

//----------------------------------------------

QString MainWindow::teamSchemaRelativePath() const
{
    return QString::fromUtf8("___project___/team-schema.txt");
}

//----------------------------------------------

void MainWindow::writeTeamSchemaText(const QString &text)
{
    const QString jsonPath = teamSchemaPath();
    if (jsonPath.isEmpty())
        return;
    const QString txtPath = QFileInfo(jsonPath).dir().filePath(
        QString::fromUtf8("team-schema.txt"));
    const QString body = text.trimmed();
    if (body.isEmpty())
    {
        QFile::remove(txtPath);
        if (_composerAttachments.removeAll(teamSchemaRelativePath()) > 0)
            updateComposerAttachmentsUi();
        return;
    }
    QString fileBody = body;
    const QString lead = QString::fromUtf8(
        "Team schema file. These rules bind every worker in the tree, "
        "not only the root. Each worker follows its own node.\n\n");
    if (!fileBody.startsWith(QString::fromUtf8("Team schema file.")))
        fileBody = lead + fileBody;
    QFile file(txtPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return;
    file.write(fileBody.toUtf8());
    file.close();
}

//----------------------------------------------

void MainWindow::attachSavedTeamSchema()
{
    if (!hasSavedTeamSchema() || !_composer)
        return;
    const QString jsonPath = teamSchemaPath();
    const QString txtPath = QFileInfo(jsonPath).dir().filePath(
        QString::fromUtf8("team-schema.txt"));
    if (!QFileInfo(txtPath).isFile() || QFileInfo(txtPath).size() < 2)
    {
        TeamSchemaDialog dialog(this);
        if (!dialog.loadFromFile(jsonPath))
            return;
        writeTeamSchemaText(dialog.instructionText());
    }
    if (!QFileInfo(txtPath).isFile() || QFileInfo(txtPath).size() < 2)
        return;
    const QString rel = teamSchemaRelativePath();
    if (!_composerAttachments.contains(rel))
        _composerAttachments.append(rel);
    updateComposerAttachmentsUi();
}

//----------------------------------------------

bool MainWindow::hasSavedTeamSchema() const
{
    const QString path = teamSchemaPath();
    return !path.isEmpty() && QFileInfo(path).isFile() && QFileInfo(path).size() > 2;
}

//----------------------------------------------

void MainWindow::storeTeamSchema(TeamSchemaDialog &dialog, bool insertIntoQuery)
{
    dialog.commitPlacement();
    const QString path = teamSchemaPath();
    if (!path.isEmpty())
        dialog.saveToFile(path);
    const QString block = dialog.instructionText().trimmed();
    writeTeamSchemaText(block);
    if (insertIntoQuery && _composer && projectAwaitingFirstQuery())
    {
        _composer->setPlainText(
            TeamSchemaDialog::stripFromQuery(_composer->toPlainText()).trimmed());
        if (!block.isEmpty())
            attachSavedTeamSchema();
        _composer->setFocus();
    }
    updateProjectActions();
}

//----------------------------------------------

void MainWindow::sltCreateTeamSchema()
{
    if (!hasOpenProject() || activeProjectIsBlitz() || !_composer
        || !projectAwaitingFirstQuery())
        return;
    TeamSchemaDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    storeTeamSchema(dialog, true);
}

//----------------------------------------------

void MainWindow::sltShowMySchema()
{
    if (!hasOpenProject() || activeProjectIsBlitz() || !hasSavedTeamSchema())
        return;
    TeamSchemaDialog dialog(this);
    dialog.setReviewMode(true);
    if (!dialog.loadFromFile(teamSchemaPath()))
        return;
    if (dialog.exec() != QDialog::Accepted)
        return;
    storeTeamSchema(dialog, true);
}

//----------------------------------------------

//----------------------------------------------

void MainWindow::sltShowBalance()
{
    BalanceDialog dialog(this);
    dialog.exec();
}

//----------------------------------------------

void MainWindow::sltShowLicense()
{
    LicenseDialog dialog(this);
    dialog.exec();
}

//----------------------------------------------

void MainWindow::sltShowAbout()
{
    AboutDialog dialog(this);
    dialog.exec();
}

//----------------------------------------------

void MainWindow::sltShowHelp()
{
    showHelpPage(QString());
}

//----------------------------------------------

void MainWindow::showHelpPage(const QString &pageId)
{
    if (!_helpWindow)
    {
        _helpWindow = new HelpWindow(this);
        connect(_helpWindow, SIGNAL(requestOpenPage(QString)),
                this, SLOT(sltHelpOpenPage(QString)));
        connect(_helpWindow, SIGNAL(requestOpenDialog(QString,QString)),
                this, SLOT(sltHelpOpenDialog(QString,QString)));
        connect(_helpWindow, SIGNAL(requestOpenMenu(QString,QString)),
                this, SLOT(sltHelpOpenMenu(QString,QString)));
    }
    _helpWindow->applyTheme();
    _helpWindow->showHelp(pageId);
}

//----------------------------------------------

bool MainWindow::openHelpTarget(const QString &kind, const QString &target,
                                const QString &arg, QString *reason)
{
    // Three kinds of links: a page switch (unique://page/<id>), a dialog link
    // (unique://dialog/<id>[/<arg>]) and a menu (unique://menu/<menu>[/<item>]).
    if (kind == QString::fromUtf8("menu"))
        return openHelpMenu(target, arg, reason);
    const QString what = target.trimmed().toLower();
    const QString section = arg.trimmed().toLower();

    if (what == QString::fromUtf8("journal"))
    {
        sltShowJournal();
        return focusMainWindow(_journal);
    }
    if (what == QString::fromUtf8("project-tree"))
    {
        // The project tree is a dock of the main window and has no slot of its
        // own: it is part of the layout and takes its content from the open
        // project. So it can be shown only while a project is open.
        if (!_projectDock)
            return false;
        if (!hasOpenProject())
        {
            if (reason)
                *reason = QCoreApplication::translate(
                              "HelpWindow", "No project is open: open a project first.");
            return false;
        }
        showProjectTreeDock();
        focusMainWindow(0);
        const bool shown = _projectDock->isVisible()
                           && (_projectDock->isFloating() || _projectDock->width() >= 80);
        if (!shown && reason)
            *reason = QCoreApplication::translate(
                          "HelpWindow",
                          "The project tree panel could not be shown: check the window layout.");
        return shown;
    }
    if (what == QString::fromUtf8("workers") || what == QString::fromUtf8("team"))
    {
        sltShowGraph();
        return focusMainWindow(_graph);
    }
    if (what == QString::fromUtf8("debug"))
    {
        // The debug window is a window of its own: raising the main window now
        // would put it behind, so only the dialog's own visibility counts.
        showDebugWindow();
        return _debugWindow && _debugWindow->isVisible();
    }
    if (what == QString::fromUtf8("chat"))
    {
        if (!hasOpenProject())
        {
            if (reason)
                *reason = QCoreApplication::translate(
                              "HelpWindow", "No project is open: open a project first.");
            return false;
        }
        sltShowChat();
        QWidget *page = _tabs ? _tabs->currentWidget() : 0;
        // A chat page is a session widget, not one of the fixed pages.
        const bool chatShown = page && page != _graph && page != _settingsPage
                               && page != _projectSettingsPage && page != _journal;
        return chatShown && focusMainWindow(page);
    }
    if (what == QString::fromUtf8("settings"))
    {
        if (!_settingsPage)
            return false;
        // The project section lives on the project settings page; every other
        // section is on the defaults page.
        SettingsPage *page = _settingsPage;
        if (section == QString::fromUtf8("project"))
        {
            if (!_projectSettingsPage || !hasOpenProject())
            {
                if (reason)
                    *reason = QCoreApplication::translate(
                                  "HelpWindow",
                                  "No project is open: open a project first.");
                return false;
            }
            _projectSettingsPage->setProjectPath(projectWorkspace()->root());
            _projectSettingsPage->reloadAll();
            page = _projectSettingsPage;
        }
        ensureTabVisible(page, page == _projectSettingsPage ? tr("Project settings")
                                                            : tr("Settings"));
        const bool shown = focusMainWindow(page);
        if (!section.isEmpty() && !page->scrollToSection(section) && reason)
        {
            // The settings page is open, only the named section is unknown.
            *reason = QCoreApplication::translate(
                          "HelpWindow", "The settings section is not known: %1")
                          .arg(arg);
        }
        return shown;
    }
    if (what == QString::fromUtf8("project-settings"))
    {
        if (!hasOpenProject())
        {
            if (reason)
                *reason = QCoreApplication::translate(
                              "HelpWindow", "No project is open: open a project first.");
            return false;
        }
        sltShowProjectSettings();
        return focusMainWindow(_projectSettingsPage);
    }
    if (what == QString::fromUtf8("balance"))
    {
        // A modal dialog brings itself to the front, so the main window stays
        // where it is.
        sltShowBalance();
        return true;
    }
    if (reason)
        *reason = QCoreApplication::translate("HelpWindow", "No such target: %1").arg(target);
    return false;
}

//----------------------------------------------

bool MainWindow::openHelpMenu(const QString &menuCode, const QString &itemCode,
                              QString *reason)
{
    const QString code = menuCode.trimmed().toLower();
    const QString item = itemCode.trimmed().toLower();
    QMenu *menu = 0;
    if (code == QString::fromUtf8("file"))
        menu = _fileMenu;
    else if (code == QString::fromUtf8("window"))
        menu = _windowMenu;
    else if (code == QString::fromUtf8("worker"))
        menu = _workerMenu;
    else if (code == QString::fromUtf8("project"))
        menu = _projectMenu;
    else if (code == QString::fromUtf8("vcs"))
        menu = _vcsMenu;
    else if (code == QString::fromUtf8("help"))
        menu = _helpMenu;
    if (!menu || !_menuBar)
    {
        if (reason)
            *reason = QCoreApplication::translate("HelpWindow", "Unknown menu: %1")
                          .arg(menuCode);
        return false;
    }

    // The code may name an entry of the menu or a submenu of it (file/new,
    // file/recent). The entry is only highlighted, never triggered.
    QAction *entry = 0;
    if (!item.isEmpty())
    {
        if (code == QString::fromUtf8("file"))
        {
            if (item == QString::fromUtf8("new"))
                entry = _newProjectMenu ? _newProjectMenu->menuAction() : 0;
            else if (item == QString::fromUtf8("recent"))
                entry = _recentMenu ? _recentMenu->menuAction() : 0;
            else if (item == QString::fromUtf8("open"))
                entry = _openProjectAction;
            else if (item == QString::fromUtf8("last"))
                entry = _openLastAction;
            else if (item == QString::fromUtf8("clear"))
                entry = _fileClearAction;
            else if (item == QString::fromUtf8("balance"))
                entry = _balanceAction;
            else if (item == QString::fromUtf8("settings"))
                entry = _windowSettingsAction;
            else if (item == QString::fromUtf8("exit"))
                entry = _quitAction;
        }
        else if (code == QString::fromUtf8("window"))
        {
            if (item == QString::fromUtf8("chat"))
                entry = _windowChatAction;
            else if (item == QString::fromUtf8("team"))
                entry = _windowGraphAction;
            else if (item == QString::fromUtf8("journal"))
                entry = _windowJournalAction;
            else if (item == QString::fromUtf8("shell"))
                entry = _windowShellAction;
        }
        else if (code == QString::fromUtf8("worker"))
        {
            if (item == QString::fromUtf8("compact"))
                entry = _workerCompactAction;
            else if (item == QString::fromUtf8("abort"))
                entry = _workerInterruptAction;
            else if (item == QString::fromUtf8("report"))
                entry = _workerReportAction;
        }
        else if (code == QString::fromUtf8("project"))
        {
            if (item == QString::fromUtf8("schema"))
                entry = _projectSchemaAction;
            else if (item == QString::fromUtf8("my-schema"))
                entry = _projectMySchemaAction;
            else if (item == QString::fromUtf8("settings"))
                entry = _projectSettingsAction;
        }
        else if (code == QString::fromUtf8("vcs"))
        {
            if (item == QString::fromUtf8("commit"))
                entry = _vcsCommitAction;
            else if (item == QString::fromUtf8("push"))
                entry = _vcsPushAction;
            else if (item == QString::fromUtf8("pull"))
                entry = _vcsPullAction;
            else if (item == QString::fromUtf8("branch"))
                entry = _vcsNewBranchAction;
            else if (item == QString::fromUtf8("switch"))
                entry = _vcsSwitchBranchAction;
            else if (item == QString::fromUtf8("add"))
                entry = _vcsAddAction;
        }
        else if (code == QString::fromUtf8("help"))
        {
            if (item == QString::fromUtf8("guide"))
                entry = _helpGuideAction;
            else if (item == QString::fromUtf8("stats"))
                entry = _helpStatsAction;
            else if (item == QString::fromUtf8("update"))
                entry = _helpUpdateAction;
            else if (item == QString::fromUtf8("license"))
                entry = _helpLicenseAction;
            else if (item == QString::fromUtf8("about"))
                entry = _helpAboutAction;
        }
        if (!entry)
        {
            if (reason)
                *reason = QCoreApplication::translate("HelpWindow", "Unknown menu item: %1")
                              .arg(itemCode);
            return false;
        }
    }

    // The window comes forward first, then the menu pops up under its own button
    // of the menu bar: the geometry of the action gives the global position.
    focusMainWindow(0);
    const QRect geo = _menuBar->actionGeometry(menu->menuAction());
    menu->popup(_menuBar->mapToGlobal(QPoint(geo.left(), geo.bottom() + 1)));
    if (!entry)
        return true;

    if (entry->menu())
    {
        // A submenu opens next to its entry of the parent menu, once the parent
        // menu has been laid out.
        QMenu *parent = menu;
        QAction *sub = entry;
        QTimer::singleShot(0, this, [parent, sub]() {
            if (!parent->isVisible() || !sub->menu())
                return;
            const QRect r = parent->actionGeometry(sub);
            sub->menu()->popup(parent->mapToGlobal(QPoint(r.right() - 8, r.top())));
        });
    }
    else
        menu->setActiveAction(entry);
    return true;
}

//----------------------------------------------

bool MainWindow::focusMainWindow(QWidget *expected)
{
    // A page switch is only real when the tab is in front and the main window
    // is not behind the help window or minimized: the help window is a window
    // of its own, so the reader sees the change only after the raise.
    if (expected && _tabs)
    {
        if (_tabs->indexOf(expected) < 0 || _tabs->currentWidget() != expected)
            return false;
    }
    if (isMinimized())
        showNormal();
    if (!isVisible())
        show();
    raise();
    activateWindow();
    return true;
}

//----------------------------------------------

void MainWindow::showProjectTreeDock()
{
    if (!_projectDock)
        return;
    // A floating dock can end up outside every screen after the layout was
    // restored: bring it back into the left area of the main window.
    if (_projectDock->isFloating())
    {
        const QRect frame = _projectDock->frameGeometry();
        bool onScreen = false;
        const QList<QScreen *> screens = QGuiApplication::screens();
        foreach (QScreen *screen, screens)
        {
            if (screen && screen->availableGeometry().intersects(frame))
            {
                onScreen = true;
                break;
            }
        }
        if (!onScreen)
        {
            _projectDock->setFloating(false);
            addDockWidget(Qt::LeftDockWidgetArea, _projectDock);
            if (_graphThumbDock && _graphThumbDock->isVisible())
                splitDockWidget(_projectDock, _graphThumbDock, Qt::Vertical);
        }
    }
    _projectDock->show();
    _projectDock->raise();
    // As after opening a project: the tree must be bound to the open project.
    if (hasOpenProject())
        _projectDock->setProjectRoot(projectWorkspace()->root());
    // A closed dock is restored with almost no width: give it the same default
    // width the layout uses.
    if (!_projectDock->isFloating() && _projectDock->width() < 80)
    {
        QList<QDockWidget *> docks;
        docks << _projectDock;
        QList<int> sizes;
        sizes << 260;
        resizeDocks(docks, sizes, Qt::Horizontal);
    }
    updateWindowDockActions();
}

//----------------------------------------------

void MainWindow::sltHelpOpenPage(const QString &target)
{
    QString reason;
    if (openHelpTarget(QString::fromUtf8("page"), target, QString(), &reason))
    {
        if (_helpWindow)
            _helpWindow->hide();
        return;
    }
    // An unknown or unreachable target must not break anything: the help page
    // stays open and the reader gets a plain message.
    if (reason.isEmpty())
        reason = QCoreApplication::translate(
                     "HelpWindow", "The target window could not be brought to the front: %1")
                     .arg(target);
    QMessageBox::information(this, QCoreApplication::translate("HelpWindow", "Help"),
                             reason);
}

//----------------------------------------------

void MainWindow::sltHelpOpenDialog(const QString &dialog, const QString &arg)
{
    QString reason;
    if (openHelpTarget(QString::fromUtf8("dialog"), dialog, arg, &reason))
    {
        if (!reason.isEmpty())
            QMessageBox::information(this, QCoreApplication::translate("HelpWindow", "Help"),
                                     reason);
        return;
    }
    QMessageBox::information(this, QCoreApplication::translate("HelpWindow", "Help"),
                             reason);
}

//----------------------------------------------

void MainWindow::sltHelpOpenMenu(const QString &menu, const QString &item)
{
    QString reason;
    // The help window stays open: the menu pops up over it.
    if (openHelpTarget(QString::fromUtf8("menu"), menu, item, &reason))
        return;
    if (reason.isEmpty())
        reason = QCoreApplication::translate("HelpWindow", "Unknown menu: %1").arg(menu);
    QMessageBox::information(this, QCoreApplication::translate("HelpWindow", "Help"),
                             reason);
}

//----------------------------------------------

void MainWindow::sltCheckUpdates()
{
    if (_updateChecker)
        _updateChecker->check(true);
}

//----------------------------------------------

static QString formatWorkClock(qint64 ms)
{
    if (ms < 0)
        ms = 0;
    const qint64 total = ms / 1000;
    const qint64 hours = total / 3600;
    const int minutes = int((total % 3600) / 60);
    const int seconds = int(total % 60);
    if (hours > 0)
    {
        return QString::fromUtf8("%1:%2:%3")
            .arg(hours)
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'));
    }
    return QString::fromUtf8("%1:%2")
        .arg(minutes, 2, 10, QChar('0'))
        .arg(seconds, 2, 10, QChar('0'));
}

//----------------------------------------------

static QString formatWorkLong(qint64 ms)
{
    if (ms < 0)
        ms = 0;
    const qint64 total = ms / 1000;
    const qint64 hours = total / 3600;
    const int minutes = int((total % 3600) / 60);
    const int seconds = int(total % 60);
    if (hours > 0)
        return QObject::tr("%1 h %2 min %3 s").arg(hours).arg(minutes).arg(seconds);
    if (minutes > 0)
        return QObject::tr("%1 min %2 s").arg(minutes).arg(seconds);
    return QObject::tr("%1 s").arg(seconds);
}

//----------------------------------------------

void MainWindow::sltShowStatistics()
{
    AppSettings *s = AppSettings::instance();
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Statistics"));
    dialog.resize(640, 720);

    QWidget *content = new QWidget(&dialog);
    content->setObjectName(QString::fromUtf8("statsHost"));
    content->setAttribute(Qt::WA_StyledBackground, true);
    QVBoxLayout *contentLay = new QVBoxLayout(content);
    contentLay->setContentsMargins(0, 0, 0, 0);

    QGroupBox *globalBox = new QGroupBox(tr("Total"), content);
    QVBoxLayout *globalLay = new QVBoxLayout(globalBox);
    UsageStatsWidget *globalView = new UsageStatsWidget(globalBox);
    globalView->setStats(s->globalUsage());
    globalView->setExtraRows(
        QStringList() << tr("Work time"),
        QStringList() << formatWorkLong(s->liveWorkMs(false)));
    globalView->setMinimumHeight(globalView->sizeHint().height());
    globalLay->addWidget(globalView);
    contentLay->addWidget(globalBox);

    QGroupBox *projectBox = new QGroupBox(tr("Current project"), content);
    QVBoxLayout *projectLay = new QVBoxLayout(projectBox);
    if (hasOpenProject())
    {
        UsageStatsWidget *projectView = new UsageStatsWidget(projectBox);
        projectView->setStats(s->projectUsage());
        const int workers = _workers ? _workers->workers().size() : 0;
        const FileLineDelta delta = FileChangeStore::instance()->totals();
        const int changedFiles = FileChangeStore::instance()->changedFileCount();
        projectView->setExtraRows(
            QStringList()
                << tr("Work time")
                << tr("Files changed")
                << tr("Lines added")
                << tr("Lines removed")
                << tr("Open chats")
                << tr("Workers")
                << tr("Programs in \"always\""),
            QStringList()
                << formatWorkLong(s->liveWorkMs(true))
                << QString::number(changedFiles)
                << QString::fromUtf8("+%1").arg(delta.added)
                << QString::fromUtf8("−%1").arg(delta.removed)
                << QString::number(_sessions.size())
                << QString::number(workers)
                << QString::number(s->alwaysAllowedCommands(SettingsKindProject).size()));
        projectView->setMinimumHeight(projectView->sizeHint().height());
        projectLay->addWidget(projectView);
    }
    else
    {
        QLabel *empty = new QLabel(tr("No project open"), projectBox);
        empty->setWordWrap(true);
        projectLay->addWidget(empty);
    }
    contentLay->addWidget(projectBox);
    contentLay->addStretch(1);

    QScrollArea *scroll = new QScrollArea(&dialog);
    scroll->setObjectName(QString::fromUtf8("statsScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(content);
    if (QWidget *vp = scroll->viewport())
    {
        const QColor chatColor = s->chatBackgroundColor();
        vp->setAutoFillBackground(true);
        QPalette pal = vp->palette();
        pal.setColor(QPalette::Window, chatColor);
        pal.setColor(QPalette::Base, chatColor);
        vp->setPalette(pal);
    }

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok, &dialog);
    if (QPushButton *ok = buttons->button(QDialogButtonBox::Ok))
        ok->setText(tr("Close"));
    QPushButton *resetProject = buttons->addButton(tr("Reset project"),
                                                   QDialogButtonBox::ResetRole);
    QPushButton *resetGlobal = buttons->addButton(tr("Reset overall"),
                                                  QDialogButtonBox::ResetRole);
    resetProject->setEnabled(hasOpenProject());
    connect(buttons, SIGNAL(accepted()), &dialog, SLOT(accept()));
    connect(resetProject, SIGNAL(clicked()), this, SLOT(sltResetStatistics()));
    connect(resetProject, SIGNAL(clicked()), &dialog, SLOT(reject()));
    connect(resetGlobal, SIGNAL(clicked()), this, SLOT(sltResetGlobalStatistics()));
    connect(resetGlobal, SIGNAL(clicked()), &dialog, SLOT(reject()));

    QVBoxLayout *root = new QVBoxLayout(&dialog);
    root->addWidget(scroll, 1);
    root->addWidget(buttons);
    dialog.exec();
}

//----------------------------------------------

void MainWindow::sltAppearanceApplied()
{
    applyAppStyle();
    rebuildOpenProjectsMenu();
    if (_graph)
        _graph->applyTheme();
    if (_journal)
        _journal->applyTheme();
    if (_helpWindow)
        _helpWindow->applyTheme();
    if (_debugWindow)
        _debugWindow->applyTheme();
    _graphDirty = true;
    rebuildGraphIfVisible();
    // A new palette leaves stale pixels in widgets that keep their own cached
    // background, so repaint every window tree completely.
    const QWidgetList tops = QApplication::topLevelWidgets();
    for (int i = 0; i < tops.size(); ++i)
    {
        QWidget *top = tops.at(i);
        if (!top)
            continue;
        top->update();
        if (ShellWindow *terminal = qobject_cast<ShellWindow *>(top))
            terminal->applyTheme();
        const QList<QWidget *> children = top->findChildren<QWidget *>();
        for (int j = 0; j < children.size(); ++j)
            children.at(j)->update();
    }
}

//----------------------------------------------

void MainWindow::sltProfilesChanged()
{
    if (!_profilesApplyTimer)
    {
        _profilesApplyTimer = new QTimer(this);
        _profilesApplyTimer->setSingleShot(true);
        connect(_profilesApplyTimer, SIGNAL(timeout()),
                this, SLOT(sltApplyClientsFromProfiles()));
    }
    _profilesApplyTimer->start(350);
}

//----------------------------------------------

void MainWindow::sltDefaultProfilesChanged()
{
    sltProfilesChanged();
}

//----------------------------------------------

void MainWindow::sltApplyClientsFromProfiles()
{
    applyClientToAllSessions();
}

//----------------------------------------------

void MainWindow::sltRemoveWorkersForProfile(const QString &profileId)
{
    if (!_workers || profileId.trimmed().isEmpty())
        return;
    _workers->removeWorkersUsingProfile(profileId);
    if (!_closing && !_resetting)
        scheduleSaveOpenChats();
}

//----------------------------------------------

void MainWindow::sltPrevConfirmation()
{
    cycleConfirmation(-1);
}

//----------------------------------------------

void MainWindow::sltNextConfirmation()
{
    cycleConfirmation(1);
}

//----------------------------------------------

void MainWindow::sltComposerSend()
{
    if (!_composer || !_composerBar || !_composerBar->isSendEnabled())
        return;
    _composerBar->commitSpeech();
    // The history keeps the request as the user made it: the text of the field
    // and the files attached to it, before anything of it is taken apart.
    const QString historyText = _composer->toPlainText().trimmed();
    const QStringList historyAttachments = _composerAttachments;
    QString text = _composer->toPlainText();
    const LlmProfile profile = profileForComposerTarget();
    const ModelCapabilities caps =
        ModelCapabilityService::instance()->capabilitiesFor(profile);
    if (projectAwaitingFirstQuery() && hasSavedTeamSchema()
        && !workerTaskKindIsMediaExecutor(profile.modality))
    {
        text = TeamSchemaDialog::stripFromQuery(text);
        attachSavedTeamSchema();
    }
    text = text.trimmed();
    if (text.isEmpty() && _composerAttachments.isEmpty())
        return;
    if (text.isEmpty())
    {
        bool onlySchema = true;
        foreach (const QString &path, _composerAttachments)
        {
            if (path != teamSchemaRelativePath())
            {
                onlySchema = false;
                break;
            }
        }
        if (onlySchema)
            return;
    }

    // The request goes out: it becomes the newest entry of the project history.
    RequestHistory::add(historyText, historyAttachments);

    if (workerTaskKindIsMediaExecutor(profile.modality))
    {
        const QStringList accepted = referenceCategoriesFor(profile.modality, caps);
        QJsonObject task;
        if (!text.isEmpty())
            task.insert(QString::fromUtf8("prompt"), text);
        QStringList images;
        QStringList audios;
        QStringList videos;
        foreach (const QString &path, _composerAttachments)
        {
            if (path == teamSchemaRelativePath())
                continue;
            QString category;
            const QString lower = path.toLower();
            const bool webm = lower.endsWith(QString::fromUtf8(".webm"));
            if (isImageAttachmentPath(path))
                category = QString::fromUtf8("image");
            else if (isAudioAttachmentPath(path)
                     && !(webm && accepted.contains(QString::fromUtf8("video"))
                          && !accepted.contains(QString::fromUtf8("audio"))))
                category = QString::fromUtf8("audio");
            else if (lower.endsWith(QString::fromUtf8(".mp4"))
                     || webm
                     || lower.endsWith(QString::fromUtf8(".mov"))
                     || lower.endsWith(QString::fromUtf8(".mkv"))
                     || lower.endsWith(QString::fromUtf8(".avi")))
                category = QString::fromUtf8("video");
            if (category.isEmpty() || !accepted.contains(category))
            {
                if (statusBar())
                {
                    statusBar()->showMessage(
                        tr("File is not suitable as a reference for this model: %1").arg(path));
                }
                continue;
            }
            if (category == QString::fromUtf8("image"))
                images << path;
            else if (category == QString::fromUtf8("audio"))
                audios << path;
            else
                videos << path;
        }
        if (images.size() == 1)
            task.insert(QString::fromUtf8("reference_image"), images.first());
        else if (images.size() > 1)
            task.insert(QString::fromUtf8("reference_images"), QJsonArray::fromStringList(images));
        if (audios.size() == 1)
            task.insert(QString::fromUtf8("reference_audio"), audios.first());
        else if (audios.size() > 1)
            task.insert(QString::fromUtf8("reference_audios"), QJsonArray::fromStringList(audios));
        if (videos.size() == 1)
            task.insert(QString::fromUtf8("reference_video"), videos.first());
        else if (videos.size() > 1)
            task.insert(QString::fromUtf8("reference_videos"), QJsonArray::fromStringList(videos));
        if (task.isEmpty())
            return;
        _composer->clear();
        _composerAttachments.clear();
        updateComposerAttachmentsUi();
        sendRootComposerMessage(
            QString::fromUtf8(QJsonDocument(task).toJson(QJsonDocument::Compact)));
        return;
    }

    // LLM chat: images become image_url, audio becomes input_audio, text stays text,
    // PDF and file become file, otherwise a path is left for the tools.
    QString message = text;
    QJsonArray mediaParts;
    QStringList pathOnly;
    QStringList embeddedImages;
    QStringList embeddedAudio;
    QStringList embeddedFiles;
    QStringList embeddedTexts;
    // A 32-bit process holds the request body plus QByteArray and QString copies; keep a margin.
    const int kMaxInlineBody = 8 * 1024 * 1024;
    const int kMaxTextBytes = ProjectWorkspace::maxReadBytes();
    const QString baseUrlLower = profile.baseUrl.toLower();
    const bool qwenStyleAudio =
        baseUrlLower.contains(QString::fromUtf8("dashscope"))
        || baseUrlLower.contains(QString::fromUtf8("qwen"))
        || profile.model.toLower().contains(QString::fromUtf8("qwen"));

    foreach (const QString &path, _composerAttachments)
    {
        if (caps.acceptsImage() && isImageAttachmentPath(path))
        {
            QString encodeError;
            const QString dataUrl = encodeProjectImageDataUrl(path, &encodeError);
            if (dataUrl.isEmpty())
            {
                if (statusBar())
                    statusBar()->showMessage(encodeError);
                pathOnly.append(path);
                continue;
            }
            if (dataUrl.size() > kMaxInlineBody)
            {
                if (statusBar())
                    statusBar()->showMessage(
                        tr("Image too large for inline: %1 — path only.")
                            .arg(path));
                pathOnly.append(path);
                continue;
            }
            embeddedImages.append(path);
            QJsonObject imageUrl;
            imageUrl.insert(QString::fromUtf8("url"), dataUrl);
            // Kept across chat save (the base64 url is replaced with a short marker).
            imageUrl.insert(QString::fromUtf8("source_path"), path);
            QJsonObject part;
            part.insert(QString::fromUtf8("type"), QString::fromUtf8("image_url"));
            part.insert(QString::fromUtf8("image_url"), imageUrl);
            mediaParts.append(part);
            continue;
        }

        if (caps.acceptsAudio() && isAudioAttachmentPath(path))
        {
            QString fmt;
            QString encodeError;
            const QString b64 = encodeProjectAudioBase64(path, &fmt, &encodeError);
            if (b64.isEmpty())
            {
                if (statusBar())
                    statusBar()->showMessage(encodeError);
                pathOnly.append(path);
                continue;
            }
            if (b64.size() > kMaxInlineBody)
            {
                if (statusBar())
                    statusBar()->showMessage(
                        tr("Audio too large for inline: %1 — path only.")
                            .arg(path));
                pathOnly.append(path);
                continue;
            }
            embeddedAudio.append(path);
            // OpenAI: raw base64; Qwen OpenAI-compat: data:;base64,...
            const QString dataField = qwenStyleAudio
                ? QString::fromUtf8("data:;base64,%1").arg(b64)
                : b64;
            QJsonObject inputAudio;
            inputAudio.insert(QString::fromUtf8("data"), dataField);
            inputAudio.insert(QString::fromUtf8("format"), fmt);
            QJsonObject part;
            part.insert(QString::fromUtf8("type"), QString::fromUtf8("input_audio"));
            part.insert(QString::fromUtf8("input_audio"), inputAudio);
            mediaParts.append(part);
            continue;
        }

        if (isPdfAttachmentPath(path))
        {
            QString encodeError;
            const QString dataUrl = encodeProjectFileDataUrl(path, &encodeError);
            if (!dataUrl.isEmpty() && dataUrl.size() <= kMaxInlineBody)
            {
                embeddedFiles.append(path);
                QJsonObject fileObj;
                fileObj.insert(QString::fromUtf8("filename"), QFileInfo(path).fileName());
                fileObj.insert(QString::fromUtf8("file_data"), dataUrl);
                QJsonObject part;
                part.insert(QString::fromUtf8("type"), QString::fromUtf8("file"));
                part.insert(QString::fromUtf8("file"), fileObj);
                mediaParts.append(part);
                continue;
            }
            if (statusBar() && !encodeError.isEmpty())
                statusBar()->showMessage(encodeError);
            pathOnly.append(path);
            continue;
        }

        // Text and code are inlined into content (works on any chat API).
        {
            QString readError;
            const QString body = readProjectTextAttachment(path, kMaxTextBytes, &readError);
            if (!body.isEmpty())
            {
                embeddedTexts.append(path);
                QJsonObject part;
                part.insert(QString::fromUtf8("type"), QString::fromUtf8("text"));
                QString shown = path;
                if (path == teamSchemaRelativePath())
                    shown = QString::fromUtf8("team-schema.txt");
                part.insert(QString::fromUtf8("text"),
                            QString::fromUtf8("### Attached file: %1\n```\n%2\n```")
                                .arg(shown, body));
                mediaParts.append(part);
                continue;
            }
            // If the text did not come out (binary or an error), try a file part below.
            if (statusBar() && !readError.isEmpty() && isTextLikeAttachmentPath(path))
                statusBar()->showMessage(readError);
        }

        // Other binary: a file part if the model accepts file, otherwise a path.
        if (caps.acceptsFile())
        {
            QString encodeError;
            const QString dataUrl = encodeProjectFileDataUrl(path, &encodeError);
            if (!dataUrl.isEmpty() && dataUrl.size() <= kMaxInlineBody)
            {
                embeddedFiles.append(path);
                QJsonObject fileObj;
                fileObj.insert(QString::fromUtf8("filename"), QFileInfo(path).fileName());
                fileObj.insert(QString::fromUtf8("file_data"), dataUrl);
                QJsonObject part;
                part.insert(QString::fromUtf8("type"), QString::fromUtf8("file"));
                part.insert(QString::fromUtf8("file"), fileObj);
                mediaParts.append(part);
                continue;
            }
        }
        pathOnly.append(path);
    }

    if (!pathOnly.isEmpty())
    {
        message += QString::fromUtf8(
            "\n\nAttached files (paths — use tools if content was not inlined):\n");
        foreach (const QString &path, pathOnly)
            message += QString::fromUtf8("- %1\n").arg(path);
    }
    if (!embeddedImages.isEmpty())
    {
        message += QString::fromUtf8("\n\nAttached images (embedded for the model):\n");
        foreach (const QString &path, embeddedImages)
            message += QString::fromUtf8("- %1\n").arg(path);
    }
    if (!embeddedAudio.isEmpty())
    {
        message += QString::fromUtf8("\n\nAttached audio (embedded for the model):\n");
        foreach (const QString &path, embeddedAudio)
            message += QString::fromUtf8("- %1\n").arg(path);
    }
    if (!embeddedTexts.isEmpty())
    {
        message += QString::fromUtf8("\n\nAttached text files (content inlined):\n");
        foreach (const QString &path, embeddedTexts)
        {
            const QString shown = (path == teamSchemaRelativePath())
                                  ? QString::fromUtf8("team-schema.txt")
                                  : path;
            message += QString::fromUtf8("- %1\n").arg(shown);
        }
    }
    if (!embeddedFiles.isEmpty())
    {
        message += QString::fromUtf8("\n\nAttached files (embedded for the model):\n");
        foreach (const QString &path, embeddedFiles)
            message += QString::fromUtf8("- %1\n").arg(path);
    }

    if (message.trimmed().isEmpty() && mediaParts.isEmpty())
        return;

    if (!mediaParts.isEmpty() || !embeddedTexts.isEmpty())
    {
        QString prompt = text.trimmed();
        if (prompt.isEmpty())
        {
            if (!embeddedAudio.isEmpty() && embeddedImages.isEmpty()
                && embeddedTexts.isEmpty() && embeddedFiles.isEmpty())
                prompt = tr("Analyze the attached audio and complete the task.");
            else if (!embeddedImages.isEmpty() && embeddedTexts.isEmpty()
                     && embeddedFiles.isEmpty() && embeddedAudio.isEmpty())
                prompt = tr("Analyze the attached image and complete the task.");
            else
                prompt = tr("Consider the contents of the attached files and complete the task.");
        }
        if (!pathOnly.isEmpty())
        {
            prompt += QString::fromUtf8(
                "\n\nAlso attached (paths for tools; content not inlined):\n");
            foreach (const QString &path, pathOnly)
                prompt += QString::fromUtf8("- %1\n").arg(path);
        }
        QJsonArray parts;
        QJsonObject textPart;
        textPart.insert(QString::fromUtf8("type"), QString::fromUtf8("text"));
        textPart.insert(QString::fromUtf8("text"), prompt);
        parts.append(textPart);
        for (int i = 0; i < mediaParts.size(); ++i)
            parts.append(mediaParts.at(i));
        if (message.trimmed().isEmpty())
            message = prompt;
        _composer->clear();
        _composerAttachments.clear();
        updateComposerAttachmentsUi();
        sendRootComposerMessage(message, parts);
        return;
    }

    _composer->clear();
    _composerAttachments.clear();
    updateComposerAttachmentsUi();
    sendRootComposerMessage(message);
}

//----------------------------------------------

void MainWindow::sltComposerAttachPlus()
{
    if (!hasOpenProject())
        return;

    const LlmProfile profile = profileForComposerTarget();
    const ModelCapabilities caps =
        ModelCapabilityService::instance()->cachedOrHeuristic(profile);
    QStringList filters;
    if (workerTaskKindIsMediaExecutor(profile.modality))
    {
        const QStringList accepted = referenceCategoriesFor(profile.modality, caps);
        if (accepted.isEmpty())
        {
            if (statusBar())
                statusBar()->showMessage(tr("This model does not accept reference files."));
            return;
        }
        if (accepted.contains(QString::fromUtf8("image")))
            filters << tr("Images (*.png *.jpg *.jpeg *.webp *.gif *.bmp)");
        if (accepted.contains(QString::fromUtf8("audio")))
            filters << tr("Audio (*.wav *.mp3 *.m4a *.ogg *.flac *.aac *.webm)");
        if (accepted.contains(QString::fromUtf8("video")))
            filters << tr("Video (*.mp4 *.webm *.mov *.mkv *.avi)");
    }
    else
    {
        if (caps.acceptsImage() || caps.allowsImageReference()
            || profile.modality == WorkerTaskKindImageGeneration
            || profile.modality == WorkerTaskKindVideoGeneration)
            filters << tr("Images (*.png *.jpg *.jpeg *.webp *.gif *.bmp)");
        if (caps.acceptsAudio() || profile.modality == WorkerTaskKindSpeech
            || profile.modality == WorkerTaskKindAudioGeneration)
            filters << tr("Audio (*.wav *.mp3 *.m4a *.ogg *.flac *.aac *.webm)");
        if (caps.acceptsVideo() || profile.modality == WorkerTaskKindVideoGeneration)
            filters << tr("Video (*.mp4 *.webm *.mov *.mkv *.avi)");
        filters << tr("All files (*.*)");
    }
    if (filters.isEmpty())
        filters << tr("All files (*.*)");

    const QStringList files = pickComposerAttachments(
        filters.join(QString::fromUtf8(";;")),
        tr("Attach files"));
    foreach (const QString &f, files)
    {
        if (!_composerAttachments.contains(f))
            _composerAttachments.append(f);
    }
    updateComposerAttachmentsUi();
}

//----------------------------------------------

void MainWindow::sltComposerAttachImage()
{
    sltComposerAttachPlus();
}

//----------------------------------------------

void MainWindow::sltComposerAttachAudio()
{
    sltComposerAttachPlus();
}

//----------------------------------------------

void MainWindow::sltComposerAttachVideo()
{
    sltComposerAttachPlus();
}

//----------------------------------------------

void MainWindow::sltComposerAttachFile()
{
    sltComposerAttachPlus();
}

//----------------------------------------------

void MainWindow::sltComposerClearAttachments()
{
    _composerAttachments.clear();
    updateComposerAttachmentsUi();
}

//----------------------------------------------

void MainWindow::sltComposerRemoveAttachment(int index)
{
    if (index < 0 || index >= _composerAttachments.size())
        return;
    _composerAttachments.removeAt(index);
    updateComposerAttachmentsUi();
}

//----------------------------------------------

void MainWindow::sltComposerHistoryAttachments(QStringList relativePaths)
{
    // The files of the chosen request replace the attached ones, exactly as they
    // were when it was sent; a file that has left the project is dropped.
    QStringList kept;
    if (projectWorkspace() && projectWorkspace()->isSet())
    {
        foreach (const QString &path, relativePaths)
        {
            QString abs;
            QString error;
            if (!projectWorkspace()->resolvePath(path, true, false, &abs, &error)
                || abs.isEmpty() || !QFileInfo(abs).exists())
                continue;
            if (!kept.contains(path))
                kept.append(path);
        }
    }
    _composerAttachments = kept;
    updateComposerAttachmentsUi();
}

//----------------------------------------------

void MainWindow::sltComposerOpenAttachment(QString relativePath)
{
    if (!projectWorkspace() || !projectWorkspace()->isSet())
    {
        if (statusBar())
            statusBar()->showMessage(tr("No project is open."));
        return;
    }
    QString abs;
    QString error;
    if (!projectWorkspace()->resolvePath(relativePath, true, false, &abs, &error) || abs.isEmpty())
    {
        if (statusBar())
        {
            statusBar()->showMessage(error.isEmpty()
                                     ? tr("File not found: %1").arg(relativePath)
                                     : error);
        }
        return;
    }
    const QFileInfo info(abs);
    if (!info.exists() || info.isDir())
    {
        if (statusBar())
            statusBar()->showMessage(tr("File not found: %1").arg(relativePath));
        return;
    }
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(info.absoluteFilePath()))
        && statusBar())
        statusBar()->showMessage(tr("Failed to open file: %1").arg(info.fileName()));
}

//----------------------------------------------

namespace
{
int gComposerAttachAdded = 0;
}

//----------------------------------------------

void MainWindow::sltComposerFilesDropped(const QStringList &absolutePaths)
{
    addComposerAbsoluteFiles(absolutePaths);
}

//----------------------------------------------

void MainWindow::sltComposerPasteHint(QString text, bool force)
{
    if (!force && gComposerAttachAdded <= 0)
        return;
    if (statusBar() && !text.trimmed().isEmpty())
        statusBar()->showMessage(text);
}

//----------------------------------------------

int MainWindow::addComposerAbsoluteFiles(const QStringList &absolutePaths)
{
    gComposerAttachAdded = 0;
    if (!hasOpenProject() || !projectWorkspace())
    {
        if (statusBar() && !absolutePaths.isEmpty())
            statusBar()->showMessage(tr("No project is open."));
        return 0;
    }
    int added = 0;
    bool failed = false;
    foreach (const QString &abs, absolutePaths)
    {
        QString error;
        const QString rel = importAttachmentIntoProject(abs, &error);
        if (rel.isEmpty())
        {
            failed = true;
            if (statusBar() && !error.isEmpty())
                statusBar()->showMessage(error);
            continue;
        }
        if (!_composerAttachments.contains(rel))
            _composerAttachments.append(rel);
        ++added;
    }
    updateComposerAttachmentsUi();
    if (!failed)
        gComposerAttachAdded = added;
    return added;
}

//----------------------------------------------

bool MainWindow::isImageAttachmentPath(QString path)
{
    const QString lower = path.toLower();
    return lower.endsWith(QString::fromUtf8(".png"))
           || lower.endsWith(QString::fromUtf8(".jpg"))
           || lower.endsWith(QString::fromUtf8(".jpeg"))
           || lower.endsWith(QString::fromUtf8(".webp"))
           || lower.endsWith(QString::fromUtf8(".gif"))
           || lower.endsWith(QString::fromUtf8(".bmp"));
}

//----------------------------------------------

bool MainWindow::isAudioAttachmentPath(QString path)
{
    const QString lower = path.toLower();
    return lower.endsWith(QString::fromUtf8(".wav"))
           || lower.endsWith(QString::fromUtf8(".mp3"))
           || lower.endsWith(QString::fromUtf8(".mpeg"))
           || lower.endsWith(QString::fromUtf8(".mpga"))
           || lower.endsWith(QString::fromUtf8(".m4a"))
           || lower.endsWith(QString::fromUtf8(".ogg"))
           || lower.endsWith(QString::fromUtf8(".flac"))
           || lower.endsWith(QString::fromUtf8(".aac"))
           || lower.endsWith(QString::fromUtf8(".webm"))
           || lower.endsWith(QString::fromUtf8(".opus"));
}

//----------------------------------------------

QString MainWindow::audioFormatForPath(QString path)
{
    const QString lower = path.toLower();
    if (lower.endsWith(QString::fromUtf8(".wav")))
        return QString::fromUtf8("wav");
    if (lower.endsWith(QString::fromUtf8(".mp3"))
        || lower.endsWith(QString::fromUtf8(".mpeg"))
        || lower.endsWith(QString::fromUtf8(".mpga")))
        return QString::fromUtf8("mp3");
    if (lower.endsWith(QString::fromUtf8(".m4a")))
        return QString::fromUtf8("m4a");
    if (lower.endsWith(QString::fromUtf8(".ogg")))
        return QString::fromUtf8("ogg");
    if (lower.endsWith(QString::fromUtf8(".flac")))
        return QString::fromUtf8("flac");
    if (lower.endsWith(QString::fromUtf8(".aac")))
        return QString::fromUtf8("aac");
    if (lower.endsWith(QString::fromUtf8(".webm")))
        return QString::fromUtf8("webm");
    if (lower.endsWith(QString::fromUtf8(".opus")))
        return QString::fromUtf8("opus");
    return QString::fromUtf8("wav");
}

//----------------------------------------------

QString MainWindow::encodeProjectAudioBase64(QString relativePath, QString *formatOut,
                                            QString *error) const
{
    if (formatOut)
        *formatOut = audioFormatForPath(relativePath);
    if (!projectWorkspace() || !projectWorkspace()->isSet())
    {
        if (error)
            *error = tr("No project is open.");
        return QString();
    }
    QString abs;
    QString resolveError;
    if (!projectWorkspace()->resolvePath(relativePath, true, false, &abs, &resolveError)
        || abs.isEmpty())
    {
        if (error)
            *error = resolveError.isEmpty()
                ? tr("File not found: %1").arg(relativePath)
                : resolveError;
        return QString();
    }
    QFile file(abs);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (error)
            *error = tr("Failed to read %1: %2")
                         .arg(relativePath, file.errorString());
        return QString();
    }
    const QByteArray bytes = file.readAll();
    file.close();
    if (bytes.isEmpty())
    {
        if (error)
            *error = tr("Empty audio file: %1").arg(relativePath);
        return QString();
    }
    return QString::fromLatin1(bytes.toBase64());
}

//----------------------------------------------

bool MainWindow::isPdfAttachmentPath(QString path)
{
    return path.toLower().endsWith(QString::fromUtf8(".pdf"));
}

//----------------------------------------------

bool MainWindow::isTextLikeAttachmentPath(QString path)
{
    const QString lower = path.toLower();
    static const char *kExt[] = {
        ".txt", ".md", ".markdown", ".json", ".jsonl", ".csv", ".tsv",
        ".xml", ".yaml", ".yml", ".toml", ".ini", ".cfg", ".conf",
        ".log", ".py", ".pyw", ".js", ".ts", ".tsx", ".jsx", ".mjs", ".cjs",
        ".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".cs", ".java",
        ".go", ".rs", ".rb", ".php", ".swift", ".kt", ".kts", ".scala",
        ".sql", ".html", ".htm", ".css", ".scss", ".less", ".vue", ".svelte",
        ".sh", ".bash", ".zsh", ".ps1", ".bat", ".cmd", ".cmake", ".make",
        ".mk", ".gradle", ".properties", ".env", ".gitignore", ".dockerfile",
        ".pro", ".pri", ".qml", ".qrc", ".ui", ".svg", ".tex", ".rst",
        ".diff", ".patch", ".r", ".m", ".mm", 0
    };
    for (int i = 0; kExt[i]; ++i)
    {
        if (lower.endsWith(QString::fromUtf8(kExt[i])))
            return true;
    }
    // Files with no extension or a rare extension are judged by a text/* MIME type.
    return false;
}

//----------------------------------------------

QString MainWindow::readProjectTextAttachment(QString relativePath, int maxBytes,
                                             QString *error) const
{
    if (!projectWorkspace() || !projectWorkspace()->isSet())
    {
        if (error)
            *error = tr("No project is open.");
        return QString();
    }
    QString abs;
    QString resolveError;
    if (!projectWorkspace()->resolvePath(relativePath, true, false, &abs, &resolveError)
        || abs.isEmpty())
    {
        if (error)
            *error = resolveError.isEmpty()
                ? tr("File not found: %1").arg(relativePath)
                : resolveError;
        return QString();
    }
    QFile file(abs);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (error)
            *error = tr("Failed to read %1: %2")
                         .arg(relativePath, file.errorString());
        return QString();
    }
    QByteArray bytes = file.read(qMax(1, maxBytes) + 1);
    file.close();
    if (bytes.isEmpty())
    {
        if (error)
            *error = tr("Empty file: %1").arg(relativePath);
        return QString();
    }
    const bool truncated = bytes.size() > maxBytes;
    if (truncated)
        bytes = bytes.left(maxBytes);
    // Binary junk (zero bytes) is not inlined as text.
    if (bytes.contains('\0'))
    {
        if (error)
            *error = tr("Binary file, cannot be embedded as text: %1").arg(relativePath);
        return QString();
    }
    QString text = ProjectWorkspace::decodeText(bytes);
    if (truncated)
        text += QString::fromUtf8("\n\n…[truncated]…");
    return text;
}

//----------------------------------------------

QString MainWindow::encodeProjectFileDataUrl(QString relativePath, QString *error) const
{
    if (!projectWorkspace() || !projectWorkspace()->isSet())
    {
        if (error)
            *error = tr("No project is open.");
        return QString();
    }
    QString abs;
    QString resolveError;
    if (!projectWorkspace()->resolvePath(relativePath, true, false, &abs, &resolveError)
        || abs.isEmpty())
    {
        if (error)
            *error = resolveError.isEmpty()
                ? tr("File not found: %1").arg(relativePath)
                : resolveError;
        return QString();
    }
    QFile file(abs);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (error)
            *error = tr("Failed to read %1: %2")
                         .arg(relativePath, file.errorString());
        return QString();
    }
    const QByteArray bytes = file.readAll();
    file.close();
    if (bytes.isEmpty())
    {
        if (error)
            *error = tr("Empty file: %1").arg(relativePath);
        return QString();
    }
    QMimeDatabase mimeDb;
    QString mime = mimeDb.mimeTypeForFile(abs).name();
    if (mime.isEmpty() || mime == QString::fromUtf8("application/octet-stream"))
    {
        if (isPdfAttachmentPath(relativePath))
            mime = QString::fromUtf8("application/pdf");
        else if (isImageAttachmentPath(relativePath))
            mime = QString::fromUtf8("image/png");
        else
            mime = QString::fromUtf8("application/octet-stream");
    }
    return QString::fromUtf8("data:%1;base64,%2")
        .arg(mime, QString::fromLatin1(bytes.toBase64()));
}

//----------------------------------------------

static QString chatImageMime(QString mime)
{
    mime = mime.trimmed().toLower();
    if (mime == QString::fromUtf8("image/jpg")
        || mime == QString::fromUtf8("image/pjpeg"))
        mime = QString::fromUtf8("image/jpeg");
    if (mime == QString::fromUtf8("image/x-png"))
        mime = QString::fromUtf8("image/png");
    if (mime == QString::fromUtf8("image/jpeg")
        || mime == QString::fromUtf8("image/png")
        || mime == QString::fromUtf8("image/gif")
        || mime == QString::fromUtf8("image/webp"))
        return mime;
    return QString();
}

//----------------------------------------------

QString MainWindow::encodeProjectImageDataUrl(QString relativePath, QString *error) const
{
    if (!projectWorkspace() || !projectWorkspace()->isSet())
    {
        if (error)
            *error = tr("No project is open.");
        return QString();
    }
    QString abs;
    QString resolveError;
    if (!projectWorkspace()->resolvePath(relativePath, true, false, &abs, &resolveError)
        || abs.isEmpty())
    {
        if (error)
            *error = resolveError.isEmpty()
                ? tr("File not found: %1").arg(relativePath)
                : resolveError;
        return QString();
    }
    QFile file(abs);
    if (!file.open(QIODevice::ReadOnly))
    {
        if (error)
            *error = tr("Failed to read %1: %2")
                         .arg(relativePath, file.errorString());
        return QString();
    }
    QByteArray bytes = file.readAll();
    file.close();
    if (bytes.isEmpty())
    {
        if (error)
            *error = tr("Empty image: %1").arg(relativePath);
        return QString();
    }

    QString mime = QString::fromUtf8("image/jpeg");
    // Compress large frames; otherwise base64 plus body copies kill the process on 32-bit.
    QImage image;
    if (image.loadFromData(bytes))
    {
        const int kMaxSide = 2048;
        if (image.width() > kMaxSide || image.height() > kMaxSide)
            image = image.scaled(kMaxSide, kMaxSide, Qt::KeepAspectRatio,
                                 Qt::SmoothTransformation);
        QImage rgb = image.convertToFormat(QImage::Format_RGB32);
        QByteArray encoded;
        QBuffer buffer(&encoded);
        buffer.open(QIODevice::WriteOnly);
        int quality = 85;
        if (!rgb.save(&buffer, "JPEG", quality))
        {
            buffer.close();
            encoded.clear();
            buffer.open(QIODevice::WriteOnly);
            if (image.convertToFormat(QImage::Format_ARGB32).save(&buffer, "PNG"))
                mime = QString::fromUtf8("image/png");
        }
        buffer.close();
        if (!encoded.isEmpty())
            bytes = encoded;
        else
        {
            QMimeDatabase mimeDb;
            mime = chatImageMime(mimeDb.mimeTypeForFile(abs).name());
        }
    }
    else
    {
        QMimeDatabase mimeDb;
        mime = chatImageMime(mimeDb.mimeTypeForFile(abs).name());
    }

    if (chatImageMime(mime).isEmpty())
    {
        if (error)
            *error = tr("Image format is not supported: %1").arg(relativePath);
        return QString();
    }
    mime = chatImageMime(mime);

    return QString::fromUtf8("data:%1;base64,%2")
        .arg(mime, QString::fromLatin1(bytes.toBase64()));
}

//----------------------------------------------

QStringList MainWindow::pickComposerAttachments(QString filter, QString title)
{
    QStringList result;
    if (!hasOpenProject() || !projectWorkspace())
        return result;
    QFileDialog picker(this, title, QString(), filter);
    picker.setFileMode(QFileDialog::ExistingFiles);
    applyFileDialogTheme(&picker);
    const QStringList selected = picker.exec() == QDialog::Accepted
                                 ? picker.selectedFiles() : QStringList();
    foreach (const QString &abs, selected)
    {
        QString error;
        const QString rel = importAttachmentIntoProject(abs, &error);
        if (rel.isEmpty())
        {
            if (statusBar())
                statusBar()->showMessage(error);
            continue;
        }
        result.append(rel);
    }
    return result;
}

//----------------------------------------------

QString MainWindow::importAttachmentIntoProject(QString absolutePath, QString *error)
{
    if (!projectWorkspace() || !projectWorkspace()->isSet())
    {
        if (error)
            *error = tr("No project is open.");
        return QString();
    }
    const QString abs = QFileInfo(absolutePath).absoluteFilePath();
    if (projectWorkspace()->contains(abs))
        return projectWorkspace()->toRelative(abs);

    if (!projectWorkspace()->ensureTempDir())
    {
        if (error)
            *error = tr("Failed to create the project tmp.");
        return QString();
    }
    const QString uploads = projectWorkspace()->tempDir() + QString::fromUtf8("/uploads");
    QDir().mkpath(uploads);
    const QString destName = QFileInfo(abs).fileName();
    QString dest = uploads + QChar('/') + destName;
    int n = 1;
    while (QFileInfo::exists(dest))
    {
        dest = uploads + QChar('/') + QFileInfo(abs).completeBaseName()
               + QString::fromUtf8("_%1.").arg(n++) + QFileInfo(abs).suffix();
    }
    if (!QFile::copy(abs, dest))
    {
        if (error)
            *error = tr("Failed to copy the file into the project.");
        return QString();
    }
    return projectWorkspace()->toRelative(dest);
}

//----------------------------------------------

LlmProfile MainWindow::profileForComposerTarget() const
{
    LlmProfile profile;
    ChatSession *session = rootSession();
    Worker *worker = session ? session->worker() : 0;
    if (worker && !worker->llmProfileId().trimmed().isEmpty())
        profile = AppSettings::instance()->profileById(worker->llmProfileId());
    if (profile.id.isEmpty() && worker)
        profile = AppSettings::instance()->profileForWorkerType(worker->type());
    if (profile.id.isEmpty())
        profile = AppSettings::instance()->profileForWorkerType(WorkerTypeExecutor);
    return profile;
}

//----------------------------------------------

QPixmap MainWindow::composerThumbForPath(QString relativePath) const
{
    if (!projectWorkspace() || !projectWorkspace()->isSet() || !isImageAttachmentPath(relativePath))
        return QPixmap();
    QString abs;
    QString error;
    if (!projectWorkspace()->resolvePath(relativePath, true, false, &abs, &error) || abs.isEmpty())
        return QPixmap();
    QPixmap pix;
    if (!pix.load(abs))
        return QPixmap();
    return pix;
}

//----------------------------------------------

void MainWindow::updateComposerAttachmentsUi()
{
    if (!_composerBar)
        return;
    QList<QPixmap> thumbs;
    thumbs.reserve(_composerAttachments.size());
    foreach (const QString &path, _composerAttachments)
        thumbs.append(composerThumbForPath(path));
    _composerBar->setAttachments(_composerAttachments, thumbs);
}

//----------------------------------------------

void MainWindow::sltComposerStop()
{
    stopAllWork();
}

//----------------------------------------------

void MainWindow::sltStopAll()
{
    stopAllWork();
}

//----------------------------------------------

void MainWindow::sltTabBlink()
{
    _tabBlinkOn = !_tabBlinkOn;
    if (_tabBar)
        _tabBar->setBlinkOn(_tabBlinkOn);
}

//----------------------------------------------

void MainWindow::setupUi()
{
    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    _settingsPage = new SettingsPage(SettingsKindDefaults, this);
    _projectSettingsPage = new SettingsPage(SettingsKindProject, this);
    _settingsPage->setWorkerManager(_workers);
    _projectSettingsPage->setWorkerManager(_workers);
    if (!_debugWindow)
        _debugWindow = new DebugWindow(_workers, this);
    _inspectRequestsCheck = _debugWindow->requestsCheck();
    _inspectResponsesCheck = _debugWindow->responsesCheck();

    if (_inspectRequestsCheck)
        connect(_inspectRequestsCheck, SIGNAL(toggled(bool)),
                this, SLOT(sltInspectToggled(bool)));
    if (_inspectResponsesCheck)
        connect(_inspectResponsesCheck, SIGNAL(toggled(bool)),
                this, SLOT(sltInspectToggled(bool)));
    // The autocomplete switches are stored in AppSettings by the debug window
    // itself; the provider asks the settings before it builds or shows anything.
    connect(AutocompleteProvider::instance(), SIGNAL(inspectRequest(QString)),
            this, SLOT(sltAutoInspectRequest(QString)), Qt::UniqueConnection);
    connect(AutocompleteProvider::instance(), SIGNAL(inspectResponse(QString)),
            this, SLOT(sltAutoInspectResponse(QString)), Qt::UniqueConnection);
    connect(_settingsPage, SIGNAL(appearanceApplied()),
            this, SLOT(sltAppearanceApplied()));
    connect(_settingsPage, SIGNAL(hotkeysChanged()),
            this, SLOT(sltHotkeysChanged()));
    connect(_settingsPage, SIGNAL(removeWorkersForProfile(QString)),
            this, SLOT(sltRemoveWorkersForProfile(QString)));
    // One channel: AppSettings already debounces profilesChanged.
    connect(AppSettings::instance(), SIGNAL(profilesChanged()),
            this, SLOT(sltProfilesChanged()));
    // The bundled llama.cpp server tells here why a model runs on the CPU: the
    // user must see it, not only the program log.
    connect(LocalServer::instance(), SIGNAL(notice(QString)),
            this, SLOT(sltLocalServerNotice(QString)));

    QToolBar *toolbar = addToolBar(tr("Panel"));
    toolbar->setObjectName(QString::fromUtf8("mainToolBar"));
    toolbar->setMovable(false);
    toolbar->setIconSize(QSize(24, 24));
    toolbar->setToolButtonStyle(Qt::ToolButtonIconOnly);

    _clearAction = toolbar->addAction(AppIcons::clearAll(), tr("Clear all"));
    _clearAction->setToolTip(tr("Reset the project to a freshly created state: chats, workers, journal, knowledge, and ___project___ settings."));
    connect(_clearAction, SIGNAL(triggered()), this, SLOT(sltClear()));

    _showChatAction = toolbar->addAction(AppIcons::mainChat(), tr("Main chat"));
    _showChatAction->setToolTip(tr("Open main chat"));
    connect(_showChatAction, SIGNAL(triggered()), this, SLOT(sltShowChat()));

    _showGraphAction = toolbar->addAction(AppIcons::workerGraph(), tr("Team"));
    _showGraphAction->setToolTip(tr("Open command diagram"));
    connect(_showGraphAction, SIGNAL(triggered()), this, SLOT(sltShowGraph()));

    _showJournalAction = toolbar->addAction(AppIcons::journal(), tr("Journal"));
    _showJournalAction->setToolTip(tr("Open the journal: a summary feed of the project's chats (the last 100 entries are kept)"));
    connect(_showJournalAction, SIGNAL(triggered()), this, SLOT(sltShowJournal()));

    toolbar->addSeparator();

    _prevConfirmAction = toolbar->addAction(AppIcons::prevConfirm(),
                                            tr("Previous confirmation"));
    _prevConfirmAction->setToolTip(tr("Go to the previous confirmation request"));
    _prevConfirmAction->setEnabled(false);
    connect(_prevConfirmAction, SIGNAL(triggered()), this, SLOT(sltPrevConfirmation()));

    _nextConfirmAction = toolbar->addAction(AppIcons::nextConfirm(),
                                            tr("Next confirmation"));
    _nextConfirmAction->setToolTip(tr("Go to the next confirmation request"));
    _nextConfirmAction->setEnabled(false);
    connect(_nextConfirmAction, SIGNAL(triggered()), this, SLOT(sltNextConfirmation()));

    _projectStack = new QStackedWidget(central);
    _tabs = createSessionTabs(_projectStack);
    _tabBar = static_cast<SessionTabWidget *>(_tabs)->sessionBar();
    _projectStack->addWidget(_tabs);

    _tabBlinkTimer = new QTimer(this);
    _tabBlinkTimer->setInterval(480);
    connect(_tabBlinkTimer, SIGNAL(timeout()), this, SLOT(sltTabBlink()));

    _composerBar = new ComposerInput(central);
    _composer = _composerBar->editor();
    if (_composer)
        _composer->installEventFilter(this);
    _composerBar->setPlaceholder(tr("Message to the main chat…  Enter — send, Shift+Enter — new line"));
    connect(_composerBar, SIGNAL(sendClicked()), this, SLOT(sltComposerSend()));
    connect(_composerBar, SIGNAL(stopClicked()), this, SLOT(sltComposerStop()));
    connect(_composerBar, SIGNAL(plusClicked()), this, SLOT(sltComposerAttachPlus()));
    connect(_composerBar, SIGNAL(schemaClicked()), this, SLOT(sltCreateTeamSchema()));
    connect(_composerBar, SIGNAL(vcsActionRequested(QString)),
            this, SLOT(sltComposerVcsAction(QString)));
    connect(_composerBar, SIGNAL(removeAttachmentRequested(int)),
            this, SLOT(sltComposerRemoveAttachment(int)));
    connect(_composerBar, SIGNAL(attachmentOpenRequested(QString)),
            this, SLOT(sltComposerOpenAttachment(QString)));
    connect(_composerBar, SIGNAL(historyAttachmentsChosen(QStringList)),
            this, SLOT(sltComposerHistoryAttachments(QStringList)));
    connect(_composerBar, SIGNAL(filesDropped(QStringList)),
            this, SLOT(sltComposerFilesDropped(QStringList)));
    connect(_composerBar, SIGNAL(pasteHint(QString,bool)),
            this, SLOT(sltComposerPasteHint(QString,bool)));

    QSplitter *composerSplitter = new QSplitter(Qt::Vertical, central);
    composerSplitter->setObjectName(QString::fromUtf8("composerSplitter"));
    composerSplitter->setHandleWidth(2);
    composerSplitter->setChildrenCollapsible(false);
    composerSplitter->addWidget(_projectStack);
    composerSplitter->addWidget(_composerBar);
    composerSplitter->setStretchFactor(0, 1);
    composerSplitter->setStretchFactor(1, 0);
    _composerSplitter = composerSplitter;
    _composerSplitterSaveTimer = new QTimer(this);
    _composerSplitterSaveTimer->setSingleShot(true);
    _composerSplitterSaveTimer->setInterval(200);
    connect(_composerSplitterSaveTimer, &QTimer::timeout, this, [this]() {
        saveAppWindowLayout();
    });
    const QByteArray savedSplitter = AppSettings::instance()->composerSplitterState();
    if (!savedSplitter.isEmpty()) {
        const bool restored = composerSplitter->restoreState(savedSplitter);
        const QList<int> restoredSizes = composerSplitter->sizes();
        if (!restored || restoredSizes.size() < 2
                || restoredSizes.at(0) <= 0 || restoredSizes.at(1) <= 0) {
            composerSplitter->setSizes(QList<int>() << 600 << 180);
            _composerSplitterUserMoved = false;
        } else {
            _composerSplitterUserMoved = true;
        }
    }
    connect(composerSplitter, &QSplitter::splitterMoved, this, [this](int, int) {
        if (!_composerSplitterAdjusting)
        {
            _composerSplitterUserMoved = true;
            if (_composerSplitterSaveTimer)
                _composerSplitterSaveTimer->start();
        }
    });
    _composerBar->installEventFilter(this);

    QVBoxLayout *root = new QVBoxLayout(central);
    // Inset of the central area from docks and window edges: 2 px on every side.
    root->setContentsMargins(2, 2, 2, 2);
    // The gap between the tab area and the composer is the splitter handle (2 px).
    root->setSpacing(2);
    root->addWidget(_composerSplitter, 1);

    _projectDock = new ProjectTreeDock(this);
    DockPanel::configureFrame(_projectDock);
    if (DockTitleBar *projectTitle = qobject_cast<DockTitleBar *>(
            _projectDock->titleBarWidget()))
    {
        projectTitle->setHelpEnabled(true);
        connect(projectTitle, &DockTitleBar::helpRequested, this, [this]() {
            showHelpPage(QString::fromUtf8("project-tree"));
        });
        connect(projectTitle, &DockTitleBar::panelsRequested, this,
                [this, projectTitle]() {
            showDockPanelsMenu(projectTitle,
                               qobject_cast<QDockWidget *>(projectTitle->parentWidget()));
        });
    }
    addDockWidget(Qt::LeftDockWidgetArea, _projectDock);

    _graphThumbDock = new QDockWidget(tr("Team"), this);
    _graphThumbDock->setObjectName(QString::fromUtf8("graphThumbDock"));
    _graphThumbDock->setContentsMargins(2, 0, 0, 2);
    DockPanel::configureFrame(_graphThumbDock);
    _graphThumbDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    _graphThumbDock->setFeatures(QDockWidget::DockWidgetMovable
                                 | QDockWidget::DockWidgetFloatable);
    DockTitleBar *graphTitle = new DockTitleBar(tr("Team"), _graphThumbDock);
    graphTitle->setObjectName(QString::fromUtf8("graphThumbTitleBar"));
    graphTitle->setHelpEnabled(true);
    connect(graphTitle, &DockTitleBar::helpRequested, this, [this]() {
        showHelpPage(QString::fromUtf8("workers"));
    });
    connect(graphTitle, &DockTitleBar::panelsRequested, this, [this, graphTitle]() {
        showDockPanelsMenu(graphTitle,
                           qobject_cast<QDockWidget *>(graphTitle->parentWidget()));
    });
    _graphThumbDock->setTitleBarWidget(graphTitle);
    DockContentHost *graphHost = new DockContentHost(_graphThumbDock);
    graphHost->setObjectName(QString::fromUtf8("graphThumbDockContent"));
    Q_UNUSED(graphHost);
    _graphThumb = new GraphThumb(graphHost);
    QVBoxLayout *graphLay = graphHost->contentLayout();


    graphLay->addWidget(_graphThumb, 1);
    _graphThumbDock->setWidget(graphHost);
    connect(_graphThumb, SIGNAL(clicked()), this, SLOT(sltShowGraph()));
    addDockWidget(Qt::LeftDockWidgetArea, _graphThumbDock);
    // By default, under the file tree.
    splitDockWidget(_projectDock, _graphThumbDock, Qt::Vertical);

    _blitzDock = new QDockWidget(tr("Blitz list"), this);
    _blitzDock->setObjectName(QString::fromUtf8("blitzDock"));
    _blitzDock->setContentsMargins(2, 0, 0, 2);
    DockPanel::configureFrame(_blitzDock);
    _blitzDock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    _blitzDock->setFeatures(QDockWidget::DockWidgetMovable
                            | QDockWidget::DockWidgetFloatable);
    DockTitleBar *blitzTitle = new DockTitleBar(tr("Blitz list"), _blitzDock);
    blitzTitle->setObjectName(QString::fromUtf8("blitzTitleBar"));
    connect(blitzTitle, &DockTitleBar::panelsRequested, this, [this, blitzTitle]() {
        showDockPanelsMenu(blitzTitle,
                           qobject_cast<QDockWidget *>(blitzTitle->parentWidget()));
    });
    _blitzDock->setTitleBarWidget(blitzTitle);
    DockContentHost *blitzHost = new DockContentHost(_blitzDock);
    blitzHost->setObjectName(QString::fromUtf8("blitzDockContent"));
    Q_UNUSED(blitzHost);
    QVBoxLayout *blitzLay = blitzHost->contentLayout();


    _blitzEmptyLabel = new QLabel(tr("No blitz projects yet"), blitzHost);
    _blitzEmptyLabel->setObjectName(QString::fromUtf8("blitzEmptyLabel"));
    _blitzEmptyLabel->setAlignment(Qt::AlignCenter);
    _blitzEmptyLabel->setWordWrap(true);
    blitzLay->addWidget(_blitzEmptyLabel, 1);
    _blitzList = new QListWidget(blitzHost);
    _blitzList->setObjectName(QString::fromUtf8("blitzList"));
    _blitzList->setSelectionMode(QAbstractItemView::SingleSelection);
    _blitzList->setFrameShape(QFrame::NoFrame);
    _blitzList->setAttribute(Qt::WA_MacShowFocusRect, false);
    _blitzList->setMouseTracking(true);
    _blitzList->setUniformItemSizes(false);
    _blitzList->installEventFilter(this);
    blitzLay->addWidget(_blitzList, 1);
    connect(_blitzList, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *item) {
        if (item)
            openBlitzProject(item->data(Qt::UserRole).toString());
    });
    connect(_blitzList, &QListWidget::itemClicked, this,
            [this](QListWidgetItem *item) {
        if (item)
            openBlitzProject(item->data(Qt::UserRole).toString());
    });
    _blitzDock->setWidget(blitzHost);
    addDockWidget(Qt::LeftDockWidgetArea, _blitzDock);
    splitDockWidget(_graphThumbDock, _blitzDock, Qt::Vertical);
    connect(_projectDock, &QDockWidget::visibilityChanged, this,
            [this](bool) { updateWindowDockActions(); });
    connect(_blitzDock, &QDockWidget::visibilityChanged, this,
            [this](bool) { updateWindowDockActions(); });
    refreshBlitzList();
    installEventFilter(this);
    if (_projectDock)
        _projectDock->installEventFilter(this);
    if (_graphThumbDock)
        _graphThumbDock->installEventFilter(this);
    if (_blitzDock)
        _blitzDock->installEventFilter(this);
    // Default sizes only when nothing is saved in settings yet.
    {
        AppSettings *settings = AppSettings::instance();
        const bool haveSplit = settings->leftDockWidth() > 0
                               || (settings->projectDockHeight() > 0
                                   && settings->graphThumbDockHeight() > 0);
        if (settings->mainWindowState().isEmpty() && !haveSplit)
        {
            QList<QDockWidget *> docks;
            docks << _projectDock << _graphThumbDock << _blitzDock;
            QList<int> sizes;
            sizes << 260 << 120 << 140;
            resizeDocks(docks, sizes, Qt::Vertical);
        }
    }

    createGraphWindow();
    createJournalWindow();
    applyAppStyle();
    updateComposerState();
    updateGraphThumb();

    _progressBar = new QProgressBar(this);
    _progressBar->setMaximumWidth(220);
    _progressBar->setMaximumHeight(14);
    _progressBar->setTextVisible(true);
    _progressBar->setRange(0, 100);
    _progressBar->setValue(0);
    _progressBar->hide();
    statusBar()->addPermanentWidget(_progressBar);

    _modelDownloadLabel = new QLabel(statusBar());
    _modelDownloadLabel->setObjectName(QString::fromUtf8("statusModelDownload"));
    _modelDownloadLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    _modelDownloadLabel->hide();
    statusBar()->addPermanentWidget(_modelDownloadLabel);

    _modelDownloadBar = new QProgressBar(statusBar());
    _modelDownloadBar->setObjectName(QString::fromUtf8("statusModelDownloadBar"));
    _modelDownloadBar->setRange(0, 100);
    _modelDownloadBar->setValue(0);
    _modelDownloadBar->setTextVisible(false);
    _modelDownloadBar->setFixedWidth(140);
    _modelDownloadBar->setMaximumHeight(14);
    _modelDownloadBar->hide();
    statusBar()->addPermanentWidget(_modelDownloadBar);

    _modelDownloadHideTimer = new QTimer(this);
    _modelDownloadHideTimer->setSingleShot(true);
    connect(_modelDownloadHideTimer, SIGNAL(timeout()),
            this, SLOT(sltHideModelDownloadStatus()));
    connect(ModelStore::instance(), SIGNAL(downloadStarted(QString)),
            this, SLOT(sltModelDownloadStarted(QString)));
    connect(ModelStore::instance(), SIGNAL(progressChanged(QString,int)),
            this, SLOT(sltModelDownloadProgress(QString,int)));
    connect(ModelStore::instance(), SIGNAL(downloadFinished(QString,bool,QString)),
            this, SLOT(sltModelDownloadFinished(QString,bool,QString)));

    _liveStatusLabel = new QLabel(statusBar());
    _liveStatusLabel->setObjectName(QString::fromUtf8("statusLiveAction"));
    _liveStatusLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    _liveStatusLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    _liveStatusLabel->hide();
    statusBar()->addWidget(_liveStatusLabel, 1);

    _workTimeLabel = new QLabel(statusBar());
    _changedFilesLabel = new QLabel(statusBar());
    _addedLinesLabel = new QLabel(statusBar());
    _removedLinesLabel = new QLabel(statusBar());
    _workTimeLabel->setAlignment(Qt::AlignCenter);
    _changedFilesLabel->setAlignment(Qt::AlignCenter);
    _addedLinesLabel->setAlignment(Qt::AlignCenter);
    _removedLinesLabel->setAlignment(Qt::AlignCenter);
    statusBar()->addPermanentWidget(_workTimeLabel);
    statusBar()->addPermanentWidget(_changedFilesLabel);
    statusBar()->addPermanentWidget(_addedLinesLabel);
    statusBar()->addPermanentWidget(_removedLinesLabel);

    _projectMeterTimer = new QTimer(this);
    _projectMeterTimer->setInterval(1000);
    connect(_projectMeterTimer, SIGNAL(timeout()),
            this, SLOT(sltRefreshProjectMeters()));
    _projectMeterTimer->start();
    styleStatusPills();
    sltRefreshProjectMeters();
}

//----------------------------------------------

void MainWindow::setupCaption()
{
    _captionBar = new WindowCaptionBar(this);
    _menuBar = new QMenuBar(_captionBar);
    _menuBar->setNativeMenuBar(false);
    _menuBar->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);

    _captionMin = new CaptionButton(CaptionButton::Min, _captionBar);
    _captionMax = new CaptionButton(CaptionButton::Max, _captionBar);
    _captionClose = new CaptionButton(CaptionButton::Close, _captionBar);
    _captionIcon = new CaptionIconButton(_captionBar);
    _captionMin->setObjectName(QString::fromUtf8("captionMin"));
    _captionMax->setObjectName(QString::fromUtf8("captionMax"));
    _captionClose->setObjectName(QString::fromUtf8("captionClose"));
    _captionMin->setToolTip(tr("Minimize window"));
    _captionMax->setToolTip(tr("Maximize window"));
    _captionClose->setToolTip(tr("Close"));
    connect(_captionMin, SIGNAL(clicked()), this, SLOT(sltCaptionMin()));
    connect(_captionMax, SIGNAL(clicked()), this, SLOT(sltCaptionMax()));
    connect(_captionClose, SIGNAL(clicked()), this, SLOT(sltCaptionClose()));
    connect(_captionIcon, SIGNAL(clicked()), this, SLOT(sltCaptionIcon()));

    QHBoxLayout *layout = new QHBoxLayout(_captionBar);
    layout->setContentsMargins(8, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(_captionIcon);
    layout->addSpacing(2);
    layout->addWidget(_menuBar, 0, Qt::AlignVCenter);
    layout->addStretch(1);
    layout->addWidget(_captionMin);
    layout->addWidget(_captionMax);
    layout->addWidget(_captionClose);
    setMenuWidget(_captionBar);
    setMinimumSize(640, 420);
}

//----------------------------------------------

void MainWindow::updateCaptionButtons()
{
    const bool maxed = isMaximized() || _linuxMaximized;
    if (CaptionButton *button = static_cast<CaptionButton *>(_captionMax))
        button->setMaximized(maxed);
    if (_captionMax)
        _captionMax->setToolTip(maxed ? tr("Restore window") : tr("Maximize window"));
}

//----------------------------------------------

void MainWindow::sltCaptionMin()
{
    showMinimized();
}

//----------------------------------------------

void MainWindow::sltCaptionMax()
{
#ifdef Q_OS_WIN
    if (isMaximized())
        showNormal();
    else
        showMaximized();
#else
    if (_linuxMaximized)
    {
        _linuxMaximized = false;
        setProperty("linuxMaximized", false);
        setGeometry(_linuxRestore);
        updateCaptionButtons();
        return;
    }
    _linuxRestore = geometry();
    _linuxMaximized = true;
    setProperty("linuxMaximized", true);
    setGeometry(QApplication::desktop()->availableGeometry(this));
    updateCaptionButtons();
#endif
}

//----------------------------------------------

void MainWindow::sltCaptionClose()
{
    close();
}

//----------------------------------------------

void MainWindow::sltCaptionIcon()
{
    if (!_captionIcon)
        return;
    const QPoint pos = _captionIcon->mapToGlobal(QPoint(0, _captionIcon->height()));
#ifdef Q_OS_WIN
    HWND hwnd = reinterpret_cast<HWND>(winId());
    HMENU menu = GetSystemMenu(hwnd, FALSE);
    if (!menu)
        return;
    const bool maxed = IsZoomed(hwnd) || isMaximized();
    EnableMenuItem(menu, SC_RESTORE, MF_BYCOMMAND | (maxed ? MF_ENABLED : MF_GRAYED));
    EnableMenuItem(menu, SC_MOVE, MF_BYCOMMAND | (maxed ? MF_GRAYED : MF_ENABLED));
    EnableMenuItem(menu, SC_SIZE, MF_BYCOMMAND | (maxed ? MF_GRAYED : MF_ENABLED));
    EnableMenuItem(menu, SC_MAXIMIZE, MF_BYCOMMAND | (maxed ? MF_GRAYED : MF_ENABLED));
    EnableMenuItem(menu, SC_MINIMIZE, MF_BYCOMMAND | MF_ENABLED);
    SetForegroundWindow(hwnd);
    const int command = TrackPopupMenu(menu,
                                       TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN,
                                       pos.x(), pos.y(), 0, hwnd, 0);
    if (command)
        SendMessage(hwnd, WM_SYSCOMMAND, command, 0);
#else
    QMenu menu(this);
    menu.addAction(tr("Minimize window"), this, SLOT(sltCaptionMin()));
    menu.addAction(_linuxMaximized ? tr("Restore window") : tr("Maximize window"),
                   this, SLOT(sltCaptionMax()));
    menu.addSeparator();
    menu.addAction(tr("Close"), this, SLOT(sltCaptionClose()));
    menu.exec(pos);
#endif
}

//----------------------------------------------

void MainWindow::changeEvent(QEvent *event)
{
    if (event && event->type() == QEvent::WindowStateChange)
    {
        updateCaptionButtons();
        // Coming back from the minimized state, Windows does not always repaint
        // the client area: the window stays a flat fill until something else
        // forces a paint. Repaint explicitly on the transition out of minimized.
        QWindowStateChangeEvent *stateEvent =
            static_cast<QWindowStateChangeEvent *>(event);
        if (stateEvent && (stateEvent->oldState() & Qt::WindowMinimized)
            && !(windowState() & Qt::WindowMinimized))
        {
            if (centralWidget())
            {
                centralWidget()->updateGeometry();
                centralWidget()->update();
            }
            update();
#ifdef Q_OS_WIN
            // The client-area override in WM_NCCALCSIZE does not change the
            // window rectangle itself: a frameless window restored from the
            // minimized state keeps the monitor-sized rectangle and covers the
            // taskbar. Pin the HWND to the work area of its monitor once the
            // transition has settled.
            QTimer::singleShot(0, this, [this]() {
                if (!isMaximized())
                    return;
                HWND hwnd = reinterpret_cast<HWND>(winId());
                MONITORINFO info;
                info.cbSize = sizeof(info);
                if (!GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &info))
                    return;
                SetWindowPos(hwnd, 0,
                             info.rcWork.left, info.rcWork.top,
                             info.rcWork.right - info.rcWork.left,
                             info.rcWork.bottom - info.rcWork.top,
                             SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
            });
#endif
        }
    }
    QMainWindow::changeEvent(event);
}

//----------------------------------------------

/**
 * @brief True when a control that needs the mouse sits on the window border.
 *        The border band is a resize zone, so a scrollbar or a button placed
 *        there would lose the click to the resize.
 */
static bool controlOnBorder(const QWidget *window, const QPoint &globalPos)
{
    if (!window)
        return false;
    const QPoint local = window->mapFromGlobal(globalPos);
    for (QWidget *w = window->childAt(local); w && w != window; w = w->parentWidget())
    {
        if (w->inherits("QScrollBar") || w->inherits("QAbstractButton")
            || w->inherits("QLineEdit") || w->inherits("QComboBox")
            || w->inherits("QAbstractSpinBox") || w->inherits("QAbstractItemView")
            || w->inherits("QSlider")
            || w->property("edgeHot").toBool())
            return true;
    }
    return false;
}

//----------------------------------------------

#ifndef Q_OS_WIN

int MainWindow::frameEdgeAt(const QPoint &global) const
{
    if (isMaximized() || _linuxMaximized || isFullScreen())
        return 0;
    const int margin = 6;
    const int hardMargin = 2;
    const QRect frame = frameGeometry();
    if (!frame.adjusted(-margin, -margin, margin, margin).contains(global))
        return 0;
    const auto bits = [](const QRect &rect, const QPoint &pos, int band) -> int
    {
        int edge = 0;
        if (pos.x() <= rect.left() + band)
            edge |= 1;
        else if (pos.x() >= rect.right() - band)
            edge |= 2;
        if (pos.y() <= rect.top() + band)
            edge |= 4;
        else if (pos.y() >= rect.bottom() - band)
            edge |= 8;
        return edge;
    };
    const int edge = bits(frame, global, margin);
    if (edge && !controlOnBorder(this, global))
        return edge;
    return bits(frame, global, hardMargin);
}

//----------------------------------------------

void MainWindow::updateEdgeCursor(int edge)
{
    if (edge == _hoverEdge)
        return;
    if (_edgeCursorOn)
    {
        QApplication::restoreOverrideCursor();
        _edgeCursorOn = false;
    }
    _hoverEdge = edge;
    if (!edge)
        return;
    Qt::CursorShape shape = Qt::ArrowCursor;
    if (edge == (1 | 4) || edge == (2 | 8))
        shape = Qt::SizeFDiagCursor;
    else if (edge == (2 | 4) || edge == (1 | 8))
        shape = Qt::SizeBDiagCursor;
    else if (edge == 1 || edge == 2)
        shape = Qt::SizeHorCursor;
    else
        shape = Qt::SizeVerCursor;
    QApplication::setOverrideCursor(shape);
    _edgeCursorOn = true;
}

//----------------------------------------------

void MainWindow::applyEdgeResize(const QPoint &global)
{
    const QPoint delta = global - _edgeAnchor;
    QRect next = _edgeGeom;
    const int minW = 640;
    const int minH = 420;
    if (_resizeEdge & 1)
    {
        const int right = next.right();
        int left = next.left() + delta.x();
        if (right - left + 1 < minW)
            left = right - minW + 1;
        next.setLeft(left);
    }
    if (_resizeEdge & 2)
    {
        int right = next.right() + delta.x();
        if (right - next.left() + 1 < minW)
            right = next.left() + minW - 1;
        next.setRight(right);
    }
    if (_resizeEdge & 4)
    {
        const int bottom = next.bottom();
        int top = next.top() + delta.y();
        if (bottom - top + 1 < minH)
            top = bottom - minH + 1;
        next.setTop(top);
    }
    if (_resizeEdge & 8)
    {
        int bottom = next.bottom() + delta.y();
        if (bottom - next.top() + 1 < minH)
            bottom = next.top() + minH - 1;
        next.setBottom(bottom);
    }
    setGeometry(next);
}

//----------------------------------------------

bool MainWindow::handleLinuxFrameEvent(QObject *watched, QEvent *event)
{
    const QEvent::Type type = event->type();
    if (type != QEvent::MouseMove && type != QEvent::MouseButtonPress
        && type != QEvent::MouseButtonRelease && type != QEvent::Leave)
        return false;
    if (QApplication::activePopupWidget())
        return false;
    QWidget *widget = qobject_cast<QWidget *>(watched);
    if (!widget)
        return false;
    if (widget != this && !isAncestorOf(widget))
        return false;

    if (type == QEvent::Leave)
    {
        if (widget == this && !_resizeEdge)
            updateEdgeCursor(0);
        return false;
    }

    QMouseEvent *mouse = static_cast<QMouseEvent *>(event);
    if (_resizeEdge)
    {
        if (type == QEvent::MouseMove)
        {
            applyEdgeResize(mouse->globalPos());
            return true;
        }
        if (type == QEvent::MouseButtonRelease && mouse->button() == Qt::LeftButton)
        {
            _resizeEdge = 0;
            releaseMouse();
            updateEdgeCursor(frameEdgeAt(mouse->globalPos()));
            return true;
        }
        return false;
    }

    const int edge = frameEdgeAt(mouse->globalPos());
    if (type == QEvent::MouseMove)
    {
        updateEdgeCursor(edge);
        return false;
    }
    if (type == QEvent::MouseButtonPress && edge && mouse->button() == Qt::LeftButton)
    {
        _resizeEdge = edge;
        _edgeAnchor = mouse->globalPos();
        _edgeGeom = geometry();
        updateEdgeCursor(edge);
        grabMouse();
        return true;
    }
    return false;
}

#endif

//----------------------------------------------

#ifdef Q_OS_WIN

void MainWindow::polishWindowsFrame()
{
    // A hung window otherwise gets a native title drawn over the custom caption.
    DisableProcessWindowsGhosting();
    if (_winFrameReady)
        return;
    HWND hwnd = reinterpret_cast<HWND>(winId());
    if (!hwnd)
        return;
    LONG style = GetWindowLong(hwnd, GWL_STYLE);
    style |= WS_THICKFRAME | WS_CAPTION | WS_MAXIMIZEBOX | WS_MINIMIZEBOX | WS_SYSMENU;
    SetWindowLong(hwnd, GWL_STYLE, style);
    const MARGINS margins = {0, 0, 0, 1};
    DwmExtendFrameIntoClientArea(hwnd, &margins);
    SetWindowPos(hwnd, 0, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    _winFrameReady = true;
}

//----------------------------------------------

int MainWindow::captionHitTest(int x, int y) const
{
    HWND hwnd = reinterpret_cast<HWND>(winId());
    RECT bounds;
    if (!GetWindowRect(hwnd, &bounds))
        return HTCLIENT;

    const bool zoomed = IsZoomed(hwnd) || isMaximized();
    int border = GetSystemMetrics(SM_CXSIZEFRAME);
    if (border < 4)
        border = 4;
#ifndef SM_CXPADDEDBORDER
#define SM_CXPADDEDBORDER 92
#endif
    if (const int pad = GetSystemMetrics(SM_CXPADDEDBORDER))
        border += pad;

    // The feed, the docks and the composer reach the window border, so a band
    // as wide as the system frame takes the mouse from their scrollbars and
    // buttons. The outermost pixels always resize; the rest of the band does
    // it only when no control sits under the cursor.
    const qreal ratio = devicePixelRatioF() > 0.0 ? devicePixelRatioF() : 1.0;
    const int hardSide = qBound(4, qRound(4 * ratio), 8);
    const int softSide = qMax(hardSide + 2, qMax(border, qRound(8 * ratio)));
    const bool leftHard = x >= bounds.left && x < bounds.left + hardSide;
    const bool rightHard = x < bounds.right && x >= bounds.right - hardSide;
    const bool topHard = y >= bounds.top && y < bounds.top + hardSide;
    const bool bottomHard = y < bounds.bottom && y >= bounds.bottom - hardSide;
    const bool leftSoft = x >= bounds.left && x < bounds.left + softSide;
    const bool rightSoft = x < bounds.right && x >= bounds.right - softSide;
    const bool bottomSoft = y < bounds.bottom && y >= bounds.bottom - softSide;

    const auto edgeOf = [](bool left, bool right, bool top, bool bottom) -> int
    {
        if (top && left)
            return HTTOPLEFT;
        if (top && right)
            return HTTOPRIGHT;
        if (bottom && left)
            return HTBOTTOMLEFT;
        if (bottom && right)
            return HTBOTTOMRIGHT;
        if (left)
            return HTLEFT;
        if (right)
            return HTRIGHT;
        if (top)
            return HTTOP;
        if (bottom)
            return HTBOTTOM;
        return HTCLIENT;
    };

    if (!zoomed)
    {
        // Every border resizes in its narrow band; the wider band does it only
        // where no control sits under the cursor. The top band stays narrow so
        // the caption under it keeps the drag.
        int hit = edgeOf(leftHard, rightHard, topHard, bottomHard);
        if (!hit && !controlOnBorder(this, QPoint(x, y)))
            hit = edgeOf(leftSoft, rightSoft, false, bottomSoft);
        if (hit)
            return hit;
    }

    // The caption bar starts the system move loop itself (see
    // WindowCaptionBar::mousePressEvent), so the press must reach Qt as a
    // client click.
    return HTCLIENT;
}

//----------------------------------------------

bool MainWindow::nativeEvent(const QByteArray &eventType, void *message, long *result)
{
    if (eventType != QByteArrayLiteral("windows_generic_MSG") || !message)
        return QMainWindow::nativeEvent(eventType, message, result);
    MSG *msg = static_cast<MSG *>(message);
    if (msg->message == WM_NCCALCSIZE && msg->wParam)
    {
        NCCALCSIZE_PARAMS *params = reinterpret_cast<NCCALCSIZE_PARAMS *>(msg->lParam);
        // Only a genuine maximize sizing pass may be replaced by the work area.
        // While coming back from the minimized state Windows sends another
        // WM_NCCALCSIZE with an intermediate rectangle; overriding it there left
        // the client area disagreeing with the window and the whole window was
        // painted as a flat fill.
        if (params && IsZoomed(msg->hwnd) && !IsIconic(msg->hwnd))
        {
            MONITORINFO info;
            info.cbSize = sizeof(info);
            if (GetMonitorInfo(MonitorFromWindow(msg->hwnd, MONITOR_DEFAULTTONEAREST), &info))
            {
                const RECT proposed = params->rgrc[0];
                // A real maximized sizing pass proposes at least the whole work
                // area (usually the whole monitor). During the transition back
                // from the minimized state the proposed rectangle is still the
                // small one, so it is left alone there.
                const bool coversWork = proposed.left <= info.rcWork.left
                        && proposed.top <= info.rcWork.top
                        && proposed.right >= info.rcWork.right
                        && proposed.bottom >= info.rcWork.bottom;
                if (coversWork)
                    params->rgrc[0] = info.rcWork;
            }
        }
        if (result)
            *result = 0;
        return true;
    }
    if (msg->message == WM_NCHITTEST)
    {
        const int hit = captionHitTest(GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam));
        if (result)
            *result = hit;
        return true;
    }
    return QMainWindow::nativeEvent(eventType, message, result);
}

#endif

//----------------------------------------------

void MainWindow::sltOpenShell()
{
    ProjectContext *context = ProjectContext::active();
    QString root = context ? context->root() : QString();
    if (root.isEmpty())
        root = QDir::currentPath();
    // A closed terminal only hides: reopening returns the same live session
    // (the worker may also have created one hidden for an interactive tool).
    // Hidden terminals whose shell has finished are dropped by open(), and a
    // new window appears only when no live session is left.
    ShellWindow::open(root);
}

//----------------------------------------------

void MainWindow::setupMenus()
{
    _fileMenu = _menuBar->addMenu(tr("File"));

    _newProjectMenu = _fileMenu->addMenu(tr("New project"));
    _newProjectDirectoryAction = _newProjectMenu->addAction(tr("New directory"));
    connect(_newProjectDirectoryAction, SIGNAL(triggered()),
            this, SLOT(sltNewProjectDirectory()));
    _newProjectExistingAction = _newProjectMenu->addAction(tr("Existing directory"));
    connect(_newProjectExistingAction, SIGNAL(triggered()),
            this, SLOT(sltNewProjectExisting()));

    _newBlitzProjectAction = _fileMenu->addAction(tr("New blitz project"));
    connect(_newBlitzProjectAction, SIGNAL(triggered()),
            this, SLOT(sltNewBlitzProject()));

    _openProjectAction = _fileMenu->addAction(tr("Open…"));
    _openProjectAction->setShortcut(QKeySequence::Open);
    connect(_openProjectAction, SIGNAL(triggered()), this, SLOT(sltOpenProject()));

    _openLastAction = _fileMenu->addAction(tr("Open last project"));
    connect(_openLastAction, SIGNAL(triggered()), this, SLOT(sltOpenLastProject()));

    _recentMenu = _fileMenu->addMenu(tr("Recent projects"));
    connect(_recentMenu, SIGNAL(aboutToShow()), this, SLOT(sltRebuildRecentMenu()));
    rebuildRecentProjectsMenu();

    _fileMenu->addSeparator();

    _fileClearAction = _fileMenu->addAction(tr("Clear all"));
    connect(_fileClearAction, SIGNAL(triggered()), this, SLOT(sltClear()));

    _fileMenu->addSeparator();

    _balanceAction = _fileMenu->addAction(tr("Balance…"));
    connect(_balanceAction, SIGNAL(triggered()), this, SLOT(sltShowBalance()));

    _fileMenu->addSeparator();

    _windowSettingsAction = _fileMenu->addAction(tr("Settings"));
    connect(_windowSettingsAction, SIGNAL(triggered()), this, SLOT(sltShowSettings()));

    _fileMenu->addSeparator();

    _quitAction = _fileMenu->addAction(tr("Exit"));
    _quitAction->setShortcut(QKeySequence::Quit);
    connect(_quitAction, SIGNAL(triggered()), this, SLOT(close()));

    _windowMenu = _menuBar->addMenu(tr("Window"));
    // The dock toggles below draw their state as a checkbox icon, so the label
    // column must reserve room for it like the Project menu does.
    CheckStyle::styleCheckboxMenu(_windowMenu);

    _windowChatAction = _windowMenu->addAction(tr("Main chat"));
    connect(_windowChatAction, SIGNAL(triggered()), this, SLOT(sltShowChat()));

    _windowGraphAction = _windowMenu->addAction(tr("Team"));
    connect(_windowGraphAction, SIGNAL(triggered()), this, SLOT(sltShowGraph()));

    _windowJournalAction = _windowMenu->addAction(tr("Journal"));
    connect(_windowJournalAction, SIGNAL(triggered()), this, SLOT(sltShowJournal()));

    _windowShellAction = _windowMenu->addAction(tr("Terminal"));
    connect(_windowShellAction, SIGNAL(triggered()), this, SLOT(sltOpenShell()));

    // The project tree panel used to be reachable by the mouse only: it gets a
    // menu item of its own so that a key combination can be assigned to it.
    _windowMenu->addSeparator();
    _projectTreeAction = _windowMenu->addAction(tr("Project tree"));
    connect(_projectTreeAction, SIGNAL(triggered()), this, SLOT(sltToggleProjectTree()));
    if (_blitzDock)
    {
        _windowBlitzAction = _windowMenu->addAction(tr("Blitz list"));
        _windowBlitzAction->setEnabled(true);
        connect(_windowBlitzAction, &QAction::triggered, this, [this]() {
            sltToggleBlitzDock();
        });
    }

    updateWindowDockActions();

    _workerMenu = _menuBar->addMenu(tr("Worker"));
    _workerCompactAction = _workerMenu->addAction(tr("Compress context"));
    _workerCompactAction->setToolTip(
        tr("Condense the old history into a short summary, "
           "so the conversation can continue within the model window."));
    connect(_workerCompactAction, SIGNAL(triggered()),
            this, SLOT(sltCompactRequested()));
    _workerInterruptAction = _workerMenu->addAction(tr("Abort"));
    _workerInterruptAction->setToolTip(
        tr("Force-stop this worker, including a stuck command."));
    connect(_workerInterruptAction, SIGNAL(triggered()),
            this, SLOT(sltWorkerForceStop()));
    _workerReportAction = _workerMenu->addAction(tr("Report to parent"));
    _workerReportAction->setToolTip(
        tr("Abort the work and immediately send the current report to the parent."));
    connect(_workerReportAction, SIGNAL(triggered()),
            this, SLOT(sltWorkerForceReport()));
    updateWorkerMenu();

    _projectMenu = _menuBar->addMenu(tr("Project"));
    // The checkbox column of the project list is drawn as an icon, so every
    // item of this menu keeps the same label indent.
    CheckStyle::styleCheckboxMenu(_projectMenu);

    _projectListSeparator = _projectMenu->addSeparator();
    _closeProjectAction = _projectMenu->addAction(tr("Close project"));
    connect(_closeProjectAction, SIGNAL(triggered()), this, SLOT(sltCloseProject()));
    _projectMenu->addSeparator();

    _projectSchemaAction = _projectMenu->addAction(tr("Create diagram"));
    connect(_projectSchemaAction, SIGNAL(triggered()),
            this, SLOT(sltCreateTeamSchema()));

    _projectMySchemaAction = _projectMenu->addAction(tr("My diagram"));
    connect(_projectMySchemaAction, SIGNAL(triggered()),
            this, SLOT(sltShowMySchema()));

    _projectSettingsAction = _projectMenu->addAction(tr("Project settings…"));
    connect(_projectSettingsAction, SIGNAL(triggered()),
            this, SLOT(sltShowProjectSettings()));

    _vcsMenu = _menuBar->addMenu(tr("Version control"));
    _vcsCommitAction = _vcsMenu->addAction(tr("Commit…"));
    connect(_vcsCommitAction, SIGNAL(triggered()), this, SLOT(sltVcsCommit()));
    _vcsPushAction = _vcsMenu->addAction(tr("Push"));
    connect(_vcsPushAction, SIGNAL(triggered()), this, SLOT(sltVcsPush()));
    _vcsPullAction = _vcsMenu->addAction(tr("Pull"));
    connect(_vcsPullAction, SIGNAL(triggered()), this, SLOT(sltVcsPull()));
    _vcsNewBranchAction = _vcsMenu->addAction(tr("Create branch…"));
    connect(_vcsNewBranchAction, SIGNAL(triggered()), this, SLOT(sltVcsNewBranch()));
    _vcsSwitchBranchAction = _vcsMenu->addAction(tr("Switch branch…"));
    connect(_vcsSwitchBranchAction, SIGNAL(triggered()), this, SLOT(sltVcsSwitchBranch()));
    _vcsMenu->addSeparator();
    _vcsAddAction = _vcsMenu->addAction(tr("Add"));
    connect(_vcsAddAction, SIGNAL(triggered()), this, SLOT(sltVcsAdd()));

    _helpMenu = _menuBar->addMenu(tr("Help"));
    _helpGuideAction = _helpMenu->addAction(
        QCoreApplication::translate("HelpWindow", "User guide"));
    _helpGuideAction->setShortcut(QKeySequence(Qt::Key_F1));
    _helpGuideAction->setShortcutContext(Qt::ApplicationShortcut);
    connect(_helpGuideAction, SIGNAL(triggered()), this, SLOT(sltShowHelp()));
    _helpMenu->addSeparator();
    _helpStatsAction = _helpMenu->addAction(tr("Statistics"));
    connect(_helpStatsAction, SIGNAL(triggered()), this, SLOT(sltShowStatistics()));
    _helpMenu->addSeparator();
    _helpUpdateAction = _helpMenu->addAction(tr("Check for updates"));
    connect(_helpUpdateAction, SIGNAL(triggered()), this, SLOT(sltCheckUpdates()));
    _helpLicenseAction = _helpMenu->addAction(tr("License…"));
    connect(_helpLicenseAction, SIGNAL(triggered()), this, SLOT(sltShowLicense()));
    _helpAboutAction = _helpMenu->addAction(tr("About…"));
    connect(_helpAboutAction, SIGNAL(triggered()), this, SLOT(sltShowAbout()));
    refreshVersionControl();
    rebuildOpenProjectsMenu();
}

//----------------------------------------------

void MainWindow::applyHotkeys()
{
    Hotkeys *hotkeys = Hotkeys::instance();
    // The combinations are general program settings: the registry is read again
    // on every application (at the start, on opening a project, after a change).
    hotkeys->reload();
    const QList<HotkeyAction> entries = hotkeys->actions();
    for (int i = 0; i < entries.count(); ++i)
    {
        const HotkeyAction &entry = entries.at(i);
        const QList<QAction *> targets = hotkeyTargets(entry.id);
        const QKeySequence sequence(entry.key, QKeySequence::PortableText);
        for (int t = 0; t < targets.count(); ++t)
        {
            QAction *action = targets.at(t);
            if (!action)
                continue;
            // The combination from the settings replaces the default of the
            // action completely; an empty one leaves the action without keys.
            action->setShortcut(entry.key.isEmpty() ? QKeySequence() : sequence);
        }
    }
    // The user guide answers from any window of the program.
    if (_helpGuideAction)
        _helpGuideAction->setShortcutContext(Qt::ApplicationShortcut);
}

//----------------------------------------------

QList<QAction *> MainWindow::hotkeyTargets(const QString &id) const
{
    QList<QAction *> list;
    if (id == QLatin1String("file.newProjectDirectory"))
        list << _newProjectDirectoryAction;
    else if (id == QLatin1String("file.newProjectExisting"))
        list << _newProjectExistingAction;
    else if (id == QLatin1String("file.newBlitzProject"))
        list << _newBlitzProjectAction;
    else if (id == QLatin1String("file.openProject"))
        list << _openProjectAction;
    else if (id == QLatin1String("file.openLastProject"))
        list << _openLastAction;
    else if (id == QLatin1String("file.clearAll"))
        list << _fileClearAction;
    else if (id == QLatin1String("file.balance"))
        list << _balanceAction;
    else if (id == QLatin1String("file.settings"))
        list << _windowSettingsAction;
    else if (id == QLatin1String("file.quit"))
        list << _quitAction;
    else if (id == QLatin1String("window.chat"))
        list << _windowChatAction;
    else if (id == QLatin1String("window.graph"))
        list << _windowGraphAction;
    else if (id == QLatin1String("window.journal"))
        list << _windowJournalAction;
    else if (id == QLatin1String("window.shell"))
        list << _windowShellAction;
    else if (id == QLatin1String("window.prevConfirm"))
        list << _prevConfirmAction;
    else if (id == QLatin1String("window.nextConfirm"))
        list << _nextConfirmAction;
    else if (id == QLatin1String("window.projectTree"))
        list << _projectTreeAction;
    else if (id == QLatin1String("window.blitzList"))
        list << _windowBlitzAction;
    else if (id == QLatin1String("worker.compact"))
        list << _workerCompactAction;
    else if (id == QLatin1String("worker.interrupt"))
        list << _workerInterruptAction;
    else if (id == QLatin1String("worker.report"))
        list << _workerReportAction;
    else if (id == QLatin1String("project.closeProject"))
        list << _closeProjectAction;
    else if (id == QLatin1String("project.schema"))
        list << _projectSchemaAction;
    else if (id == QLatin1String("project.mySchema"))
        list << _projectMySchemaAction;
    else if (id == QLatin1String("project.settings"))
        list << _projectSettingsAction;
    else if (id == QLatin1String("vcs.commit"))
        list << _vcsCommitAction;
    else if (id == QLatin1String("vcs.push"))
        list << _vcsPushAction;
    else if (id == QLatin1String("vcs.pull"))
        list << _vcsPullAction;
    else if (id == QLatin1String("vcs.newBranch"))
        list << _vcsNewBranchAction;
    else if (id == QLatin1String("vcs.switchBranch"))
        list << _vcsSwitchBranchAction;
    else if (id == QLatin1String("vcs.add"))
        list << _vcsAddAction;
    else if (id == QLatin1String("help.guide"))
        list << _helpGuideAction;
    else if (id == QLatin1String("help.stats"))
        list << _helpStatsAction;
    else if (id == QLatin1String("help.update"))
        list << _helpUpdateAction;
    else if (id == QLatin1String("help.license"))
        list << _helpLicenseAction;
    else if (id == QLatin1String("help.about"))
        list << _helpAboutAction;
    return list;
}

//----------------------------------------------

void MainWindow::sltHotkeysChanged()
{
    applyHotkeys();
}

//----------------------------------------------

void MainWindow::sltToggleProjectTree()
{
    if (!_projectDock)
        return;
    if (_projectDock->isVisible() && !_projectDock->isFloating())
    {
        _projectDock->hide();
        updateWindowDockActions();
        return;
    }
    showProjectTreeDock();
    updateWindowDockActions();
}

//----------------------------------------------

void MainWindow::sltToggleBlitzDock()
{
    if (!_blitzDock)
        return;
    if (_blitzDock->toggleViewAction()->isChecked())
        _blitzDock->hide();
    else
    {
        _blitzDock->show();
        _blitzDock->raise();
    }
    scheduleDockTabBars();
    updateWindowDockActions();
}

//----------------------------------------------

void MainWindow::updateWindowDockActions()
{
    if (_projectTreeAction)
    {
        const bool shown = _projectDock
                && _projectDock->toggleViewAction()->isChecked();
        _projectTreeAction->setIcon(projectCheckboxIcon(shown));
    }
    if (_windowBlitzAction)
    {
        const bool shown = _blitzDock
                && _blitzDock->toggleViewAction()->isChecked();
        _windowBlitzAction->setEnabled(true);
        _windowBlitzAction->setIcon(projectCheckboxIcon(shown));
    }
}

//----------------------------------------------

QMenu *MainWindow::createPopupMenu()
{
    QMenu *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose, true);
    menu->setToolTipsVisible(true);
    CheckStyle::styleCheckboxMenu(menu);
    QToolBar *toolbar = findChild<QToolBar *>(QString::fromUtf8("mainToolBar"));
    if (toolbar)
    {
        const QString title = toolbar->windowTitle();
        QAction *action = menu->addAction(title);
        action->setToolTip(title);
        action->setIcon(projectCheckboxIcon(toolbar->isVisible()));
        QPointer<QToolBar> guard(toolbar);
        connect(action, &QAction::triggered, this, [this, guard]() {
            if (!guard)
                return;
            guard->setVisible(!guard->isVisible());
            scheduleDockTabBars();
        });
    }
    auto addDockToggle = [this, menu](const QString &title, QDockWidget *dock) {
        if (!dock)
            return;
        QAction *action = menu->addAction(title);
        action->setToolTip(title);
        action->setIcon(projectCheckboxIcon(dock->toggleViewAction()->isChecked()));
        QPointer<QDockWidget> guard(dock);
        connect(action, &QAction::triggered, this, [this, guard]() {
            QDockWidget *d = guard.data();
            if (!d)
                return;
            if (d->toggleViewAction()->isChecked())
                d->hide();
            else if (d == _projectDock)
                showProjectTreeDock();
            else
            {
                d->show();
                d->raise();
            }
            scheduleDockTabBars();
            updateWindowDockActions();
        });
    };
    addDockToggle(tr("Project tree"), _projectDock);
    addDockToggle(tr("Team"), _graphThumbDock);
    addDockToggle(tr("Blitz list"), _blitzDock);
    return menu;
}

//----------------------------------------------

void MainWindow::retranslateUi()
{
    if (_fileMenu)
        _fileMenu->setTitle(tr("File"));
    if (_openProjectAction)
        _openProjectAction->setText(tr("Open…"));
    if (_newProjectMenu)
        _newProjectMenu->setTitle(tr("New project"));
    if (_newProjectDirectoryAction)
        _newProjectDirectoryAction->setText(tr("New directory"));
    if (_newProjectExistingAction)
        _newProjectExistingAction->setText(tr("Existing directory"));
    if (_newBlitzProjectAction)
        _newBlitzProjectAction->setText(tr("New blitz project"));
    if (_openLastAction)
        _openLastAction->setText(tr("Open last project"));
    if (_recentMenu)
        _recentMenu->setTitle(tr("Recent projects"));
    if (_fileClearAction)
        _fileClearAction->setText(tr("Clear all"));
    if (_balanceAction)
        _balanceAction->setText(tr("Balance…"));
    if (_quitAction)
        _quitAction->setText(tr("Exit"));
    if (_windowMenu)
        _windowMenu->setTitle(tr("Window"));
    if (_windowChatAction)
        _windowChatAction->setText(tr("Main chat"));
    if (_windowGraphAction)
        _windowGraphAction->setText(tr("Team"));
    if (_windowJournalAction)
        _windowJournalAction->setText(tr("Journal"));
    if (_windowShellAction)
        _windowShellAction->setText(tr("Terminal"));
    if (_projectTreeAction)
        _projectTreeAction->setText(tr("Project tree"));
    if (_windowBlitzAction)
        _windowBlitzAction->setText(tr("Blitz list"));
    if (_workerMenu)
        _workerMenu->setTitle(tr("Worker"));
    if (_workerCompactAction)
    {
        _workerCompactAction->setText(tr("Compress context"));
        _workerCompactAction->setToolTip(
            tr("Condense the old history into a short summary, "
               "so the conversation can continue within the model window."));
    }
    if (_workerInterruptAction)
    {
        _workerInterruptAction->setText(tr("Abort"));
        _workerInterruptAction->setToolTip(
            tr("Force-stop this worker, including a stuck command."));
    }
    if (_workerReportAction)
    {
        _workerReportAction->setText(tr("Report to parent"));
        _workerReportAction->setToolTip(
            tr("Abort the work and immediately send the current report to the parent."));
    }
    if (_windowSettingsAction)
        _windowSettingsAction->setText(tr("Settings"));
    if (_projectMenu)
        _projectMenu->setTitle(tr("Project"));
    if (_closeProjectAction)
        _closeProjectAction->setText(tr("Close project"));
    if (_projectSchemaAction)
        _projectSchemaAction->setText(tr("Create diagram"));
    if (_projectMySchemaAction)
        _projectMySchemaAction->setText(tr("My diagram"));
    if (_projectSettingsAction)
        _projectSettingsAction->setText(tr("Project settings…"));
    if (_vcsMenu)
        _vcsMenu->setTitle(tr("Version control"));
    if (_vcsCommitAction)
        _vcsCommitAction->setText(tr("Commit…"));
    if (_vcsPushAction)
        _vcsPushAction->setText(tr("Push"));
    if (_vcsPullAction)
        _vcsPullAction->setText(tr("Pull"));
    if (_vcsNewBranchAction)
        _vcsNewBranchAction->setText(tr("Create branch…"));
    if (_vcsSwitchBranchAction)
        _vcsSwitchBranchAction->setText(tr("Switch branch…"));
    if (_vcsAddAction)
        _vcsAddAction->setText(tr("Add"));
    if (_helpMenu)
        _helpMenu->setTitle(tr("Help"));
    if (_helpStatsAction)
        _helpStatsAction->setText(tr("Statistics"));
    if (_helpUpdateAction)
        _helpUpdateAction->setText(tr("Check for updates"));
    if (_helpGuideAction)
        _helpGuideAction->setText(QCoreApplication::translate("HelpWindow", "User guide"));
    if (_helpLicenseAction)
        _helpLicenseAction->setText(tr("License…"));
    if (_helpAboutAction)
        _helpAboutAction->setText(tr("About…"));
    if (_clearAction)
    {
        _clearAction->setText(tr("Clear all"));
        _clearAction->setToolTip(tr("Reset the project to a freshly created state: chats, workers, journal, knowledge, and ___project___ settings."));
    }
    if (_showChatAction)
    {
        _showChatAction->setText(tr("Main chat"));
        _showChatAction->setToolTip(tr("Open main chat"));
    }
    if (_showGraphAction)
    {
        _showGraphAction->setText(tr("Team"));
        _showGraphAction->setToolTip(tr("Open command diagram"));
    }
    if (_showJournalAction)
    {
        _showJournalAction->setText(tr("Journal"));
        _showJournalAction->setToolTip(tr("Open the journal: a summary feed of the project's chats (the last 100 entries are kept)"));
    }
    if (_prevConfirmAction)
    {
        _prevConfirmAction->setText(tr("Previous confirmation"));
        _prevConfirmAction->setToolTip(tr("Go to the previous confirmation request"));
    }
    if (_nextConfirmAction)
    {
        _nextConfirmAction->setText(tr("Next confirmation"));
        _nextConfirmAction->setToolTip(tr("Go to the next confirmation request"));
    }
    if (_composerBar)
        _composerBar->retranslateUi();
    renderModelDownloadStatus();
    QToolBar *toolbar = findChild<QToolBar *>(QString::fromUtf8("mainToolBar"));
    if (toolbar)
        toolbar->setWindowTitle(tr("Panel"));
    if (_settingsPage)
        _settingsPage->retranslateUi();
    if (_projectSettingsPage)
        _projectSettingsPage->retranslateUi();
    if (_tabs)
    {
        if (_graph)
        {
            const int gi = _tabs->indexOf(_graph);
            if (gi >= 0)
                _tabs->setTabText(gi, tr("Team"));
        }
        if (_settingsPage)
        {
            const int si = _tabs->indexOf(_settingsPage);
            if (si >= 0)
                _tabs->setTabText(si, tr("Settings"));
        }
        if (_projectSettingsPage)
        {
            const int pi = _tabs->indexOf(_projectSettingsPage);
            if (pi >= 0)
                _tabs->setTabText(pi, tr("Project settings…"));
        }
    }
    foreach (ChatSession *session, _sessions)
    {
        if (!session || !session->widget())
            continue;
        Worker *worker = session->worker();
        if (worker)
        {
            session->widget()->setAuthorLabels(
                tr("You"), workerWindowTitle(worker));
            if (_journal && session->agent())
                _journal->setAgentLabel(session->agent(), workerWindowTitle(worker));
        }
        session->widget()->retranslateUi();
        updateSessionTabTitle(session);
    }
    if (_journal)
    {
        _journal->retranslateUi();
        if (_tabs)
        {
            const int ji = _tabs->indexOf(_journal);
            if (ji >= 0)
                _tabs->setTabText(ji, tr("Journal"));
        }
    }
    if (_projectDock)
        _projectDock->retranslateUi();
    if (_graphThumbDock)
    {
        _graphThumbDock->setWindowTitle(tr("Team"));
        DockTitleBar *title = qobject_cast<DockTitleBar *>(
            _graphThumbDock->titleBarWidget());
        if (title)
            title->setTitle(tr("Team"));
    }
    if (_blitzDock)
    {
        _blitzDock->setWindowTitle(tr("Blitz list"));
        DockTitleBar *title = qobject_cast<DockTitleBar *>(
            _blitzDock->titleBarWidget());
        if (title)
            title->setTitle(tr("Blitz list"));
    }
    if (_blitzEmptyLabel)
        _blitzEmptyLabel->setText(tr("No blitz projects yet"));
    refreshBlitzList();
    {
        QList<QDockWidget *> docks;
        if (_projectDock)
            docks << _projectDock;
        if (_graphThumbDock)
            docks << _graphThumbDock;
        if (_blitzDock)
            docks << _blitzDock;
        for (int i = 0; i < docks.size(); ++i)
        {
            DockTitleBar *title = qobject_cast<DockTitleBar *>(docks.at(i)->titleBarWidget());
            if (title)
                title->retranslateUi();
        }
    }
    configureDockTabBars();
    // Composer placeholder and buttons depend on the language and the session state.
    updateComposerState();
}

//----------------------------------------------

void MainWindow::sltLocaleChanged(const QString &code)
{
    Q_UNUSED(code);
    retranslateUi();
    // The hidden part of the model context is built from the same language
    // files, so the prompts of the living workers are rebuilt here.
    _workers->refreshPrompts();
    sltRefreshProjectMeters();
    if (_workers)
        _workers->refreshAllPrompts();
}

//----------------------------------------------

void MainWindow::sltModelLanguageChanged(const QString &code)
{
    Q_UNUSED(code);
    // The language order sits in the first message of the history: an open chat
    // keeps the old one until it is rewritten in place.
    for (int i = 0; i < _sessions.size(); ++i)
    {
        ChatSession *session = _sessions.at(i);
        if (session && session->agent())
            session->agent()->rewriteSystemPrompt();
    }
    if (_workers)
        _workers->refreshAllPrompts();
}

//----------------------------------------------

void MainWindow::styleStatusPills()
{
    if (!_workTimeLabel || !_changedFilesLabel || !_addedLinesLabel || !_removedLinesLabel)
        return;
    AppSettings *s = AppSettings::instance();
    const QString border = s->borderColor().name();
    const QString text = s->textColor().name();
    const QString bg = s->panelColor().name();
    const QString frame = QString::fromUtf8(
        "QLabel { color:%1; background:%2; border:1px solid %3;"
        " border-radius:6px; padding:2px 8px; }");
    _workTimeLabel->setStyleSheet(frame.arg(text, bg, border));
    _changedFilesLabel->setStyleSheet(frame.arg(text, bg, border));
    const QString added = s->isLightTheme()
                          ? QString::fromUtf8("#15803d")
                          : QString::fromUtf8("#6a9955");
    const QString removed = s->isLightTheme()
                            ? QString::fromUtf8("#b91c1c")
                            : QString::fromUtf8("#e07a5f");
    _addedLinesLabel->setStyleSheet(frame.arg(added, bg, border));
    _removedLinesLabel->setStyleSheet(frame.arg(removed, bg, border));
    refreshLiveStatusBar();
}

//----------------------------------------------

void MainWindow::refreshLiveStatusBar()
{
    if (!_liveStatusLabel)
        return;
    if (_composerLiveStatus.isEmpty())
    {
        _liveStatusLabel->hide();
        if (statusBar())
            statusBar()->update();
        return;
    }

    AppSettings *s = AppSettings::instance();
    QColor c = s->mutedTextColor();
    c.setAlpha(qBound(0, _composerLiveAlpha, 255));
    QFont font = _liveStatusLabel->font();
    font.setItalic(true);
    _liveStatusLabel->setFont(font);

    int maxW = 240;
    if (statusBar())
    {
        int right = statusBar()->width();
        const QObjectList kids = statusBar()->children();
        for (int i = 0; i < kids.size(); ++i)
        {
            QWidget *w = qobject_cast<QWidget *>(kids.at(i));
            if (!w || w == _liveStatusLabel || !w->isVisible() || w->x() <= 2)
                continue;
            right = qMin(right, w->x());
        }
        maxW = qMax(80, right - 16);
    }
    const QFontMetrics fm(font);
    _liveStatusLabel->setText(fm.elidedText(_composerLiveStatus, Qt::ElideRight, maxW));
    _liveStatusLabel->setToolTip(_composerLiveStatus);
    _liveStatusLabel->setStyleSheet(
        QString::fromUtf8(
            "QLabel#statusLiveAction { color:rgba(%1,%2,%3,%4); font-style:italic;"
            " background:transparent; border:none; padding:0 8px; }")
            .arg(c.red())
            .arg(c.green())
            .arg(c.blue())
            .arg(c.alpha()));
    _liveStatusLabel->hide();
    if (statusBar())
    {
        statusBar()->clearMessage();
        statusBar()->update();
    }
}

//----------------------------------------------

void MainWindow::sltRefreshProjectMeters()
{
    if (!_workTimeLabel || !_changedFilesLabel || !_addedLinesLabel || !_removedLinesLabel)
        return;
    const bool open = hasOpenProject();
    _workTimeLabel->setVisible(open);
    _changedFilesLabel->setVisible(open);
    _addedLinesLabel->setVisible(open);
    _removedLinesLabel->setVisible(open);
    if (!open)
    {
        refreshVersionControl();
        return;
    }

    const qint64 ms = AppSettings::instance()->liveWorkMs(true);
    _workTimeLabel->setText(formatWorkClock(ms));
    _workTimeLabel->setToolTip(
        tr("Project work time: model requests and function calls"));

    const FileLineDelta delta = FileChangeStore::instance()->totals();
    const int files = FileChangeStore::instance()->changedFileCount();
    _changedFilesLabel->setText(QString::number(files));
    _changedFilesLabel->setToolTip(tr("Files changed: %1").arg(files));
    _addedLinesLabel->setText(QString::fromUtf8("+%1").arg(delta.added));
    _addedLinesLabel->setToolTip(tr("Lines added: %1").arg(delta.added));
    _removedLinesLabel->setText(QString::fromUtf8("−%1").arg(delta.removed));
    _removedLinesLabel->setToolTip(tr("Lines removed: %1").arg(delta.removed));
    refreshVersionControl();
}

//----------------------------------------------

ChatSession *MainWindow::createSession(QString id, QString title)
{
    ChatSession *session = new ChatSession(this);
    if (!id.trimmed().isEmpty())
        session->setId(id);
    else
    {
        // No id given: make one that no open session uses.
        QStringList takenSessionIds;
        foreach (ChatSession *existingSession, _sessions)
        {
            if (existingSession)
                takenSessionIds.append(existingSession->id());
        }
        session->setId(uniqueNewId(takenSessionIds));
    }
    session->setTitle(title.isEmpty() ? nextChatTitle() : title);
    rememberChatNumber(session->title());
    ProjectContext *context = ProjectContext::active();
    if (context)
    {
        session->setStoreDir(context->storeDir());
        session->agent()->setProjectContext(context);
    }
    // Tokens are counted for every project session from the moment it exists: a
    // session whose chat tab is not open yet (a freshly created project, chats
    // restored from disk) still feeds the project statistics.
    if (session->agent())
    {
        connect(session->agent(), SIGNAL(usageUpdated(int,int,int,int)),
                this, SLOT(sltUsageUpdated(int,int,int,int)), Qt::UniqueConnection);
    }
    if (!_loadingProject)
        attachSessionUi(session);
    applyClientToSession(session);
    session->agent()->setProjectDirectory(projectWorkspace() ? projectWorkspace()->root() : QString());
    session->agent()->setInspectIo(
        _inspectRequestsCheck && _inspectRequestsCheck->isChecked(),
        _inspectResponsesCheck && _inspectResponsesCheck->isChecked());
    _sessions.append(session);
    if (_activeProject)
        _activeProject->sessions = _sessions;
    return session;
}

//----------------------------------------------

void MainWindow::attachSessionUi(ChatSession *session)
{
    if (!session)
        return;
    if (session->widget())
        return;

    ConversationWidget *chat = new ConversationWidget();
    chat->applyTheme();
    chat->setAgent(session->agent());
    // The captions are known before the feed is replayed: a widget built while
    // a project is loaded from disk has no applyWorkerUi() call behind it.
    if (session->worker())
        chat->setAuthorLabels(tr("You"), workerWindowTitle(session->worker()));
    connect(chat, SIGNAL(sendRequested(QString)),
            this, SLOT(sltSendRequested(QString)));
    connect(chat, SIGNAL(stopRequested()),
            this, SLOT(sltStopAll()));
    connect(chat, SIGNAL(workerInterruptRequested()),
            this, SLOT(sltWorkerForceStop()));
    connect(chat, SIGNAL(reportToParentRequested()),
            this, SLOT(sltWorkerForceReport()));
    connect(chat, SIGNAL(compactRequested()),
            this, SLOT(sltCompactRequested()));
    connect(chat, SIGNAL(forwardedContext(QString,QString)),
            this, SLOT(sltForwardedContext(QString,QString)), Qt::UniqueConnection);
    if (session->agent())
    {
        connect(session->agent(), SIGNAL(contextUsageChanged(int,int)),
                this, SLOT(sltSessionContextUsage(int,int)));
    }
    connect(session->agent(), SIGNAL(busyChanged(bool)),
            this, SLOT(sltBusyChanged(bool)), Qt::UniqueConnection);
    connect(session->agent(), SIGNAL(usageUpdated(int,int,int,int)),
            this, SLOT(sltUsageUpdated(int,int,int,int)), Qt::UniqueConnection);
    connect(session->agent(), SIGNAL(userMessage(QString)),
            this, SLOT(sltChatUserMessage(QString)), Qt::UniqueConnection);
    connect(session->agent(), SIGNAL(inspectRequested(QString,QString,bool)),
            this, SLOT(sltInspectRequested(QString,QString,bool)), Qt::UniqueConnection);
    connect(chat, SIGNAL(permissionAnswered(bool,bool,QString)),
            this, SLOT(sltPermissionAnswered(bool,bool,QString)));
    connect(chat, SIGNAL(consoleInputAnswered(QString,bool)),
            this, SLOT(sltConsoleInputAnswered(QString,bool)));
    connect(chat, SIGNAL(continuationAnswered(bool)),
            this, SLOT(sltContinuationAnswered(bool)));
    connect(chat, SIGNAL(interruptionAnswered(bool)),
            this, SLOT(sltInterruptionAnswered(bool)));
    connect(chat, SIGNAL(subtreeBudgetAnswered(bool)),
            this, SLOT(sltSubtreeBudgetAnswered(bool)));

    session->setWidget(chat);
}

//----------------------------------------------

void MainWindow::applyClientToSession(ChatSession *session)
{
    if (!session || !session->client() || !session->agent())
        return;

    WorkerType type = WorkerTypeExecutor;
    LlmProfile profile;
    if (session->worker())
    {
        type = session->worker()->type();
        if (!session->worker()->llmProfileId().isEmpty())
            profile = AppSettings::instance()->profileById(session->worker()->llmProfileId());
    }
    if (profile.id.isEmpty())
        profile = AppSettings::instance()->profileForWorkerType(type);

    OpenAiCompatibleClient *client = qobject_cast<OpenAiCompatibleClient *>(session->client());
    if (client)
        client->setIdentity(profile.id, profile.name);
    session->client()->setBaseUrl(profile.baseUrl);
    session->client()->setModel(profile.model);
    session->client()->setApiKey(profile.apiKey);
    if (OpenAiCompatibleClient *localClient = qobject_cast<OpenAiCompatibleClient *>(session->client()))
    {
        localClient->setLocalModelId(profile.localModelId);
        // A profile saved before the catalog was read correctly carries a broken
        // extraBody ({chat_template_kwargs:{...}} without quotes): the value of
        // the model in the catalog wins then.
        QString extraBody = profile.extraBody.trimmed();
        if (!profile.localModelId.trimmed().isEmpty()
            && !QJsonDocument::fromJson(extraBody.toUtf8()).isObject())
        {
            const QString fromCatalog =
                ModelStore::instance()->model(profile.localModelId).extraBody.trimmed();
            if (!fromCatalog.isEmpty())
                extraBody = fromCatalog;
        }
        localClient->setExtraBody(extraBody);
        localClient->setSupportsReasoning(profile.supportsReasoning);
    }
    session->agent()->applyProfileLimits(profile);

    if (session->agent()->isBusy())
    {
        session->agent()->refreshContextUsage();
        return;
    }

    session->agent()->setClient(session->client());
    session->agent()->refreshContextUsage();
}

//----------------------------------------------

void MainWindow::applyClientToAllSessions()
{
    foreach (ChatSession *session, _sessions)
        applyClientToSession(session);
}

//----------------------------------------------

void MainWindow::applyProjectToAllSessions()
{
    ProjectWorkspace *workspace = projectWorkspace();
    const QString root = workspace ? workspace->root() : QString();
    foreach (ChatSession *session, _sessions)
    {
        if (session && session->agent())
            session->agent()->setProjectDirectory(root);
    }
}

//----------------------------------------------

ChatSession *MainWindow::currentSession() const
{
    if (_tabs)
    {
        ChatSession *session = sessionByTabWidget(_tabs->currentWidget());
        if (session)
            return session;
    }
    for (int i = _sessions.size() - 1; i >= 0; --i)
    {
        ChatSession *session = _sessions.at(i);
        if (session->worker() && session->worker()->isRoot())
            return session;
    }
    if (_sessions.isEmpty())
        return 0;
    return _sessions.last();
}

//----------------------------------------------

ChatSession *MainWindow::rootSession() const
{
    foreach (ChatSession *session, _sessions)
    {
        if (session && session->worker() && session->worker()->isRoot())
            return session;
    }
    return 0;
}

//----------------------------------------------

ChatSession *MainWindow::sessionByWidget(ConversationWidget *widget) const
{
    if (!widget)
        return 0;
    foreach (ChatSession *session, _sessions)
    {
        if (session->widget() == widget)
            return session;
    }
    return 0;
}

//----------------------------------------------

ChatSession *MainWindow::sessionForPromptWidget(ConversationWidget *widget) const
{
    ChatSession *session = sessionByWidget(widget);
    if (session)
        return session;
    if (_tabs && widget)
    {
        session = sessionByTabWidget(widget);
        if (session)
            return session;
    }
    // The widget of the main chat is not always listed in _sessions: the answer of
    // the user must not get lost, so the current session is used as a fallback.
    return currentSession();
}

//----------------------------------------------

void MainWindow::sltLocalServerNotice(const QString &text)
{
    if (text.trimmed().isEmpty())
        return;
    // Shown in the status bar and in the journal: the message explains why the
    // local model runs on the CPU.
    if (statusBar())
        statusBar()->showMessage(text, 15000);
    if (_journal)
        _journal->addTransient(tr("Unique"), tr("Local models"), text,
                               QString::fromUtf8("noticeMsg"), QString());
}

void MainWindow::notePromptAnswerLost(const QString &text)
{
    if (text.isEmpty())
        return;
    if (statusBar())
        statusBar()->showMessage(text, 8000);
    if (_journal)
        _journal->addTransient(tr("Unique"), tr("Notice"), text,
                               QString::fromUtf8("noticeMsg"), QString());
}

//----------------------------------------------

ChatSession *MainWindow::sessionByAgent(QObject *agent) const
{
    if (!agent)
        return 0;
    foreach (ChatSession *session, _sessions)
    {
        if (session->agent() == agent)
            return session;
    }
    return 0;
}

//----------------------------------------------

ChatSession *MainWindow::sessionByTabWidget(QWidget *widget) const
{
    if (!widget)
        return 0;
    foreach (ChatSession *session, _sessions)
    {
        if (session->widget() == widget)
            return session;
    }
    return 0;
}

//----------------------------------------------

void MainWindow::loadOpenChats()
{
    if (!hasOpenProject())
        return;
    QList<ChatSnapshot> shots;
    QString activeId;
    bool loaded = false;
    // The store was read in a worker thread while the window was being built.
    if (ChatLoadThread *loader = static_cast<ChatLoadThread *>(_chatLoadThread))
    {
        _chatLoadThread = 0;   // taken: no other path can wait on it again
        if (loader->isRunning())
            loader->wait();
        shots = loader->shots;
        activeId = loader->activeId;
        loaded = loader->ok;
        delete loader;
    }
    else
        loaded = ChatStore::load(&shots, &activeId);
    if (!loaded || shots.isEmpty())
    {
        sltNewChat();
        return;
    }

    const bool wasLoading = _loadingProject;
    _loadingProject = true;
    _pendingActiveId = activeId;
    const int total = shots.size();
    beginStatusProgress(tr("Loading chats"), total);
    const WorkerPreset blitzPreset =
        (_workers && _workers->isBlitzProject())
            ? AppSettings::instance()->blitzWorkerPreset() : WorkerPreset();
    int i = 0;
    foreach (const ChatSnapshot &shot, shots)
    {
        ++i;
        ChatSession *session = createSession(shot.id, shot.title);
        const WorkerType type = workerTypeFromString(shot.workerType);
        QString llmProfileId = shot.llmProfileId;
        QString presetId = shot.presetId;
        if (!blitzPreset.id.isEmpty() && type != WorkerTypeTool
            && shot.parentId.trimmed().isEmpty())
        {
            llmProfileId = blitzPreset.profileId.trimmed();
            presetId = blitzPreset.id;
        }
        Worker *worker = _workers->createWorker(type, shot.id, session, 0, shot.task,
                                                llmProfileId);
        if (!presetId.isEmpty())
            worker->setPresetId(presetId);
        worker->setTitle(shot.workerTitle);
        if (!shot.personName.isEmpty())
            worker->setPersonName(shot.personName);
        if (!shot.groupId.isEmpty())
            worker->setGroupId(shot.groupId);
        if (!shot.groupRole.isEmpty())
            worker->setGroupRole(groupRoleFromString(shot.groupRole));
        if (type == WorkerTypeTool)
        {
            worker->setToolName(shot.toolName);
            worker->setToolPurpose(shot.toolPurpose);
            _workers->refreshPrompt(worker);
        }
        worker->applyPersistedState(workerStateFromString(shot.workerState),
                                    shot.result,
                                    shot.lastError,
                                    shot.lastAssistant,
                                    shot.permissionAction);
        worker->setAlwaysAllowedCommands(shot.alwaysCommands);
        worker->setChangedFiles(shot.changedFiles);
        applyWorkerUi(worker);
        const bool keepLoaded = activeId.isEmpty() ? (i == 1)
                                                   : (shot.id == activeId);
        const bool busy = session->agent() && session->agent()->isBusy();
        if (keepLoaded || busy)
            session->applySnapshot(shot);
        else
            session->applySnapshotMeta(shot);
        session->agent()->setProjectDirectory(projectWorkspace()->root());
        rememberChatNumber(session->title());
        updateStatusProgress(i, total, session->title());
    }
    foreach (const ChatSnapshot &shot, shots)
        _workers->linkParent(_workers->workerById(shot.id), shot.parentId);
    // groupId and role are set after createWorker then installTools; reinstall
    // the tools and raise the saved group dialogue.
    _workers->reinstallToolsAndResumeGroups();
    endStatusProgress();
    if (!wasLoading)
        _loadingProject = false;
    if (_tabs)
    {
        ChatSession *visible = sessionByTabWidget(_tabs->currentWidget());
        if (visible && !visible->contentLoaded())
            restoreSessionContent(visible);
    }
}

//----------------------------------------------

void MainWindow::resumeWorkers()
{
    if (!_workers)
        return;
    foreach (Worker *worker, _workers->workers())
    {
        if (worker)
            worker->resumeAfterRestore();
    }
}

//----------------------------------------------

void MainWindow::saveOpenChats(bool wait)
{
    if (!_projectStoreEnabled)
        return;
    // A pending save timer must not run while a project is loading: its sessions
    // do not exist yet and an empty list would delete that project's chat files.
    if (_loadingProject || _resetting)
        return;
    saveProjectUiState();
    if (_journal)
        _journal->flushPersist();
    if (wait)
        waitForChatSave();
    else if (_chatSaveThread && _chatSaveThread->isRunning())
    {
        _chatSavePending = true;
        return;
    }

    ChatSaveJob job;
    job.storeDir = ChatStore::storeDir();
    ChatSession *active = currentSession();
    if (active)
        job.activeId = active->id();
    foreach (ChatSession *session, _sessions)
    {
        if (!session)
            continue;
        job.index.append(session->snapshot(_closing));
        // A chat file is written only when its content is really loaded and has
        // changed, or when the file does not exist yet. Metadata alone must never
        // rewrite a file: that erased nine tool chats with empty feeds.
        const bool missing = !ChatStore::hasChatFile(session->id());
        if (session->contentLoaded()
            && (session->contentDirty() || missing || _closing || wait))
        {
            job.dirty.append(session->snapshot(_closing));
            session->clearContentDirty();
        }
    }

    if (wait || _closing)
    {
        if (statusBar())
            statusBar()->showMessage(tr("Saving…"));
        writeChatSaveJob(job);
        return;
    }

    _chatSavePending = false;
    _chatSaveThread = new ChatSaveThread(job, this);
    connect(_chatSaveThread, SIGNAL(finished()), this, SLOT(sltChatSaveFinished()));
    if (_progressDepth <= 0)
    {
        if (_progressBar)
        {
            _progressBar->setRange(0, 0);
            _progressBar->setFormat(QString::fromUtf8("%p%"));
            _progressBar->show();
        }
        if (statusBar())
            statusBar()->showMessage(tr("Saving…"));
    }
    _chatSaveThread->start();
}

//----------------------------------------------

void MainWindow::waitForChatLoad()
{
    ChatLoadThread *loader = static_cast<ChatLoadThread *>(_chatLoadThread);
    if (!loader)
        return;
    // Detach first, then wait: the pointer is clear, so no other path can take
    // this thread twice and the old project's result is never applied.
    _chatLoadThread = 0;
    if (loader->isRunning())
        loader->wait();
    delete loader;
}

//----------------------------------------------

void MainWindow::waitForChatSave()
{
    _chatSavePending = false;
    if (!_chatSaveThread)
        return;
    disconnect(_chatSaveThread, SIGNAL(finished()), this, SLOT(sltChatSaveFinished()));
    if (_chatSaveThread->isRunning())
        _chatSaveThread->wait();
    delete _chatSaveThread;
    _chatSaveThread = 0;
    if (_progressBar && _progressDepth <= 0)
        _progressBar->hide();
}

//----------------------------------------------

void MainWindow::sltChatSaveFinished()
{
    QThread *thread = qobject_cast<QThread *>(sender());
    if (thread == _chatSaveThread)
        _chatSaveThread = 0;
    if (thread)
        thread->deleteLater();
    if (_progressBar && _progressDepth <= 0)
        _progressBar->hide();
    if (_closing || _resetting)
        return;
    if (_chatSavePending)
    {
        _chatSavePending = false;
        saveOpenChats(false);
        return;
    }
    if (statusBar() && _progressDepth <= 0)
    {
        // A late progress end (the chat feed is built after the project is opened)
        // must not erase the project-load confirmation.
        if (statusBar()->currentMessage() != tr("Project load finished"))
            statusBar()->clearMessage();
    }
}

//----------------------------------------------

void MainWindow::scheduleSaveOpenChats()
{
    if (_closing || _resetting || _loadingProject || !_projectStoreEnabled)
        return;
    if (!_saveChatsTimer)
    {
        _saveChatsTimer = new QTimer(this);
        _saveChatsTimer->setSingleShot(true);
        connect(_saveChatsTimer, SIGNAL(timeout()), this, SLOT(sltFlushSaveChats()));
    }
    // Do not restart an active timer: a constant stream of events
    // would postpone the write forever or make it too frequent.
    if (!_saveChatsTimer->isActive())
        _saveChatsTimer->start(2500);
}

//----------------------------------------------

void MainWindow::sltFlushSaveChats()
{
    saveOpenChats();
}

//----------------------------------------------

void MainWindow::pumpUi(bool force)
{
    if (_resetting || _closing)
        return;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (!force && now - _lastPumpMs < 32)
        return;
    _lastPumpMs = now;
    if (_progressBar && _progressBar->isVisible())
        _progressBar->repaint();
    if (statusBar())
        statusBar()->repaint();
    const qint64 pumpStart = QDateTime::currentMSecsSinceEpoch();
    uiLogLine(QString::fromUtf8("pumpBegin step=\"%1\"\n").arg(_uiStep));
    _uiEvtCount = 0;
    _uiEvtGapMs = 0;
    QCoreApplication::sendPostedEvents(0, QEvent::DeferredDelete);
    const qint64 delMs = QDateTime::currentMSecsSinceEpoch() - pumpStart;
    QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
    const qint64 pumpMs = QDateTime::currentMSecsSinceEpoch() - pumpStart;
    if (pumpMs >= 80)
        uiLogLine(QString::fromUtf8("pump %1 ms (deletes %2, events %3, inEvents %4) step=\"%5\"\n")
                      .arg(pumpMs).arg(delMs).arg(_uiEvtCount).arg(_uiEvtGapMs).arg(_uiStep));
}

//----------------------------------------------

void MainWindow::uiLogLine(const QString &line)
{
    static bool firstRun = true;
    QString base;
    if (AppSettings::instance())
        base = AppSettings::instance()->projectRoot();
    if (base.isEmpty())
        base = QDir::currentPath();
    const QString wanted = base + QString::fromUtf8("/___project___/tmp/load_timing.log");
    if (_uiLogPath != wanted)
    {
        _uiLogPath = wanted;
        QDir().mkpath(base + QString::fromUtf8("/___project___/tmp"));
        if (firstRun)
        {
            QFile fresh(_uiLogPath);
            if (fresh.open(QIODevice::WriteOnly | QIODevice::Truncate))
                fresh.close();
            firstRun = false;
        }
    }
    QFile logFile(_uiLogPath);
    if (!logFile.open(QIODevice::WriteOnly | QIODevice::Append))
        return;
    logFile.write(line.toUtf8());
    logFile.close();
}

//----------------------------------------------

void MainWindow::uiMarkStep(const QString &step)
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (_uiStepStartMs > 0)
    {
        const qint64 delta = now - _uiStepStartMs;
        if (delta >= 50 || !_uiStep.isEmpty())
            uiLogLine(QString::fromUtf8("step=\"%1\" delta=%2\n").arg(_uiStep).arg(delta));
    }
    _uiStep = step;
    _uiStepStartMs = now;
}

//----------------------------------------------

void MainWindow::sltUiBeat()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const qint64 gap = now - _uiLastBeatMs;
    _uiLastBeatMs = now;
    if (gap < 150)
        return;
    uiLogLine(QString::fromUtf8("STALL %1 ms step=\"%2\"\n").arg(gap).arg(_uiStep));
}

//----------------------------------------------



//----------------------------------------------

QString MainWindow::modelDisplayName(const QString &id) const
{
    const LocalModel entry = ModelStore::instance()->model(id);
    const QString name = entry.name.trimmed();
    return name.isEmpty() ? id.trimmed() : name;
}

//----------------------------------------------

void MainWindow::renderModelDownloadStatus()
{
    if (!_modelDownloadLabel || !_modelDownloadBar)
        return;
    if (!_modelDownloads.isEmpty())
    {
        int sum = 0;
        QStringList parts;
        for (QMap<QString, int>::const_iterator it = _modelDownloads.constBegin();
             it != _modelDownloads.constEnd(); ++it)
        {
            const int pct = qBound(0, it.value(), 100);
            sum += pct;
            const QString name = modelDisplayName(it.key());
            if (_modelDownloads.size() == 1)
                parts << tr("Downloading model %1: %2%").arg(name).arg(pct);
            else
                parts << QString::fromUtf8("%1 %2%").arg(name).arg(pct);
        }
        const QString text = (_modelDownloads.size() == 1)
                ? parts.first()
                : tr("Downloading models: %1")
                      .arg(parts.join(QString::fromUtf8(", ")));
        _modelDownloadLabel->setText(text);
        _modelDownloadLabel->show();
        _modelDownloadBar->setValue(sum / _modelDownloads.size());
        _modelDownloadBar->show();
        return;
    }
    if (_modelDownloadNoticeActive)
    {
        const QString name = modelDisplayName(_modelDownloadNoticeId);
        QString text;
        if (_modelDownloadNoticeOk)
            text = tr("Model loaded: %1").arg(name);
        else if (_modelDownloadNoticeError.trimmed().isEmpty())
            text = tr("Model download failed: %1").arg(name);
        else
            text = tr("Model download failed: %1: %2")
                       .arg(name, _modelDownloadNoticeError.trimmed());
        _modelDownloadLabel->setText(text);
        _modelDownloadLabel->show();
        _modelDownloadBar->hide();
        return;
    }
    _modelDownloadLabel->hide();
    _modelDownloadBar->hide();
}

//----------------------------------------------

void MainWindow::sltModelDownloadStarted(const QString &id)
{
    if (id.trimmed().isEmpty())
        return;
    _modelDownloads.insert(id, 0);
    _modelDownloadNoticeActive = false;
    if (_modelDownloadHideTimer)
        _modelDownloadHideTimer->stop();
    renderModelDownloadStatus();
}

//----------------------------------------------

void MainWindow::sltModelDownloadProgress(const QString &id, int percent)
{
    if (id.trimmed().isEmpty())
        return;
    if (percent < 0)
        _modelDownloads.remove(id);
    else
    {
        _modelDownloads.insert(id, qBound(0, percent, 100));
        _modelDownloadNoticeActive = false;
    }
    if (_modelDownloadHideTimer)
        _modelDownloadHideTimer->stop();
    renderModelDownloadStatus();
}

//----------------------------------------------

void MainWindow::sltModelDownloadFinished(const QString &id, bool ok, const QString &error)
{
    _modelDownloads.remove(id);
    if (!_modelDownloads.isEmpty())
    {
        renderModelDownloadStatus();
        return;
    }
    _modelDownloadNoticeActive = true;
    _modelDownloadNoticeOk = ok;
    _modelDownloadNoticeId = id;
    _modelDownloadNoticeError = error;
    renderModelDownloadStatus();
    if (_modelDownloadHideTimer)
        _modelDownloadHideTimer->start(ok ? 5000 : 8000);
}

//----------------------------------------------

void MainWindow::sltHideModelDownloadStatus()
{
    if (!_modelDownloads.isEmpty())
    {
        renderModelDownloadStatus();
        return;
    }
    _modelDownloadNoticeActive = false;
    _modelDownloadNoticeId.clear();
    _modelDownloadNoticeError.clear();
    renderModelDownloadStatus();
}

//----------------------------------------------

void MainWindow::beginStatusProgress(QString title, int total)
{
    ++_progressDepth;
    _progressTitle = title;
    if (_progressBar)
    {
        if (total > 0)
        {
            _progressBar->setRange(0, total);
            _progressBar->setValue(0);
            _progressBar->setFormat(QString::fromUtf8("%p%"));
        }
        else
        {
            _progressBar->setRange(0, 0);
            _progressBar->setFormat(QString::fromUtf8("%p%"));
        }
        _progressBar->show();
    }
    if (statusBar())
        statusBar()->showMessage(title);
    pumpUi(true);
}

//----------------------------------------------

void MainWindow::updateStatusProgress(int current, int total, QString detail,
                                      bool showCounts)
{
    if (!_uiBeatTimer)
    {
        _uiStepStartMs = QDateTime::currentMSecsSinceEpoch();
        _uiLastBeatMs = _uiStepStartMs;
        _uiBeatTimer = new QTimer(this);
        _uiBeatTimer->setInterval(50);
        connect(_uiBeatTimer, SIGNAL(timeout()), this, SLOT(sltUiBeat()));
        _uiBeatTimer->start();
        if (qApp)
            qApp->installEventFilter(this);
    }
    uiMarkStep(detail);
    if (_progressBar)
    {
        if (total > 0)
        {
            _progressBar->setRange(0, total);
            _progressBar->setValue(qBound(0, current, total));
        }
        else
            _progressBar->setRange(0, 0);
        _progressBar->show();
    }
    QString msg = _progressTitle.isEmpty() ? tr("Loading") : _progressTitle;
    if (showCounts && total > 0)
        msg += QString::fromUtf8(" %1/%2").arg(current).arg(total);
    if (!detail.isEmpty())
        msg += QString::fromUtf8(" — ") + detail;
    if (statusBar())
        statusBar()->showMessage(msg);
    pumpUi(false);
}

//----------------------------------------------

void MainWindow::endStatusProgress(QString readyMessage)
{
    if (_progressDepth > 0)
        --_progressDepth;
    if (_progressDepth > 0)
        return;
    _progressTitle.clear();
    if (_progressBar)
    {
        _progressBar->setRange(0, 100);
        _progressBar->setValue(0);
        _progressBar->hide();
    }
    if (statusBar() && !readyMessage.isEmpty())
        statusBar()->showMessage(readyMessage);
    pumpUi(true);
}

//----------------------------------------------

void MainWindow::sltFileChangeLoadProgress(int current, int total, const QString &path)
{
    if (_progressDepth > 0)
    {
        updateStatusProgress(current, total, QFileInfo(path).fileName());
        return;
    }
    if (_progressBar)
    {
        if (total > 0)
        {
            _progressBar->setRange(0, total);
            _progressBar->setValue(qBound(0, current, total));
        }
        else
            _progressBar->setRange(0, 0);
        _progressBar->show();
    }
    QString msg = tr("Counting file changes");
    if (total > 0)
        msg += QString::fromUtf8(" %1/%2").arg(current).arg(total);
    if (!path.isEmpty())
        msg += QString::fromUtf8(" — ") + QFileInfo(path).fileName();
    if (statusBar())
        statusBar()->showMessage(msg);
    pumpUi();
    if (_progressBar && total > 0 && current >= total)
        _progressBar->hide();
}

//----------------------------------------------

void MainWindow::sltAdvanceConfirmation()
{
    updatePermissionHighlights();
    ConversationWidget *page = qobject_cast<ConversationWidget *>(
        _tabs ? _tabs->currentWidget() : 0);
    if (page && page->hasActivePrompt())
        return;
    if (!pendingConfirmationWorkers().isEmpty())
        cycleConfirmation(1);
}

//----------------------------------------------

void MainWindow::updateWindowTitle()
{
    const QString base = QString::fromUtf8("%1 %2")
                             .arg(QString::fromUtf8(UNIQUE_APP_NAME),
                                  QString::fromUtf8(UNIQUE_APP_VERSION));
    if (projectWorkspace() && projectWorkspace()->isSet())
        setWindowTitle(QString::fromUtf8("%1 — %2")
                           .arg(base, QDir::toNativeSeparators(projectWorkspace()->root())));
    else
        setWindowTitle(base);
}

//----------------------------------------------

void MainWindow::applySessionGeometries()
{
    sltShowGraph();
    pumpUi();
    ChatSession *active = 0;
    int i = 0;
    const int total = _sessions.size();
    foreach (ChatSession *session, _sessions)
    {
        ++i;
        const bool root = session->worker() && session->worker()->isRoot();
        if (!root)
            continue;
        ensureSessionVisible(session);
        updateStatusProgress(i, qMax(1, total), session->title());
        if (session->id() == _pendingActiveId)
            active = session;
        if (!active)
            active = session;
    }
    if (active)
        ensureSessionVisible(active);
}

//----------------------------------------------

QString MainWindow::tabKeyForWidget(QWidget *widget) const
{
    if (!widget)
        return QString();
    if (widget == _journal)
        return QString::fromUtf8("journal");
    if (widget == _graph)
        return QString::fromUtf8("graph");
    if (widget == _settingsPage)
        return QString::fromUtf8("settings");
    if (widget == _projectSettingsPage)
        return QString::fromUtf8("projectSettings");
    ChatSession *session = sessionByTabWidget(widget);
    if (session)
        return QString::fromUtf8("chat:") + session->id();
    return QString();
}

//----------------------------------------------

void MainWindow::openTabByKey(const QString &key, bool makeCurrent)
{
    const QString k = key.trimmed();
    if (k.isEmpty())
        return;
    if (k == QString::fromUtf8("journal"))
    {
        createJournalWindow();
        if (makeCurrent)
            ensureTabVisible(_journal, tr("Journal"), AppIcons::journal());
        else if (_tabs && _tabs->indexOf(_journal) < 0)
            _tabs->addTab(_journal, AppIcons::journal(), tr("Journal"));
        return;
    }
    if (k == QString::fromUtf8("graph"))
    {
        if (makeCurrent)
            ensureTabVisible(_graph, tr("Team"), AppIcons::workerGraph());
        else if (_tabs && _tabs->indexOf(_graph) < 0)
            _tabs->addTab(_graph, AppIcons::workerGraph(), tr("Team"));
        return;
    }
    if (k == QString::fromUtf8("settings"))
    {
        if (makeCurrent)
            ensureTabVisible(_settingsPage, tr("Settings"));
        else if (_tabs && _tabs->indexOf(_settingsPage) < 0)
            _tabs->addTab(_settingsPage, tr("Settings"));
        return;
    }
    if (k == QString::fromUtf8("projectSettings"))
    {
        if (makeCurrent)
            ensureTabVisible(_projectSettingsPage, tr("Project settings"));
        else if (_tabs && _tabs->indexOf(_projectSettingsPage) < 0)
            _tabs->addTab(_projectSettingsPage, tr("Project settings"));
        return;
    }
    if (k.startsWith(QString::fromUtf8("chat:")))
    {
        const QString id = k.mid(5);
        foreach (ChatSession *session, _sessions)
        {
            if (!session || session->id() != id || !_tabs)
                continue;
            if (!session->widget())
                attachSessionUi(session);
            if (!session->widget())
                continue;
            session->ensureContentLoaded();
            const QString title = session->worker()
                                  ? workerWindowTitle(session->worker())
                                  : session->title();
            int index = _tabs->indexOf(session->widget());
            if (index < 0)
                index = _tabs->addTab(session->widget(), iconForSession(session), title);
            if (makeCurrent)
                _tabs->setCurrentIndex(index);
            return;
        }
    }
}

//----------------------------------------------

void MainWindow::saveDockLayoutState()
{
    QList<QDockWidget *> docks;
    if (_projectDock)
        docks << _projectDock;
    if (_graphThumbDock)
        docks << _graphThumbDock;
    if (_blitzDock)
        docks << _blitzDock;
    QStringList groups;
    QString activeName;
    QList<QDockWidget *> seen;
    for (int i = 0; i < docks.size(); ++i)
    {
        QDockWidget *dock = docks.at(i);
        if (!dock || seen.contains(dock))
            continue;
        const QList<QDockWidget *> order = stackedDocksInOrder(dock);
        if (order.size() < 2)
        {
            seen << dock;
            continue;
        }
        QStringList names;
        for (int j = 0; j < order.size(); ++j)
        {
            QDockWidget *member = order.at(j);
            if (!member || !docks.contains(member) || seen.contains(member))
                continue;
            names << member->objectName();
            seen << member;
        }
        if (names.size() < 2)
            continue;
        groups << names.join(QString::fromUtf8("|"));
        // The hidden Qt tab bar keeps the real order and the active tab.
        QDockWidget *active = 0;
        QWidget *groupWindow = dock->window();
        const QList<QTabBar *> bars = groupWindow
                ? groupWindow->findChildren<QTabBar *>() : QList<QTabBar *>();
        for (int b = 0; b < bars.size() && !active; ++b)
        {
            QTabBar *bar = bars.at(b);
            if (!bar || bar == _tabBar || bar->count() != order.size()
                || bar->currentIndex() < 0)
                continue;
            const QString title = bar->tabText(bar->currentIndex());
            for (int k = 0; k < order.size(); ++k)
            {
                QDockWidget *member = order.at(k);
                if (member && member->windowTitle() == title)
                {
                    active = member;
                    break;
                }
            }
        }
        if (!active)
        {
            for (int k = 0; k < order.size(); ++k)
                if (order.at(k) && order.at(k)->isVisible())
                {
                    active = order.at(k);
                    break;
                }
        }
        if (active && active->isVisible())
            activeName = active->objectName();
    }
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    const QStringList oldGroups = settings.value(QString::fromUtf8("ui/dockStackGroups")).toStringList();
    const QString oldActive = settings.value(QString::fromUtf8("ui/dockActive")).toString();
    // During closing the docks are hidden and the active tab cannot be read
    // from the group window anymore: keep the tab stored while still visible.
    if (activeName.isEmpty() && (_closing || !isVisible())
        && !oldActive.isEmpty() && groups == oldGroups)
    {
        for (int i = 0; i < groups.size(); ++i)
            if (groups.at(i).split(QChar('|'), QString::SkipEmptyParts).contains(oldActive))
            {
                activeName = oldActive;
                break;
            }
    }
    settings.setValue(QString::fromUtf8("ui/dockStackGroups"), groups);
    settings.setValue(QString::fromUtf8("ui/dockActive"), activeName);
    settings.sync();
}

//----------------------------------------------

void MainWindow::restoreDockLayoutState()
{
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    if (!settings.contains(QString::fromUtf8("ui/dockStackGroups"))
        && !settings.contains(QString::fromUtf8("ui/dockActive")))
        return;
    QList<QDockWidget *> docks;
    if (_projectDock)
        docks << _projectDock;
    if (_graphThumbDock)
        docks << _graphThumbDock;
    if (_blitzDock)
        docks << _blitzDock;
    for (int i = 0; i < docks.size(); ++i)
    {
        QDockWidget *dock = docks.at(i);
        if (!dock || dock->isFloating())
            continue;
        if (dockWidgetArea(dock) != Qt::NoDockWidgetArea)
            continue;
        // A state written by an older version may not mention a dock that was
        // added later: put it back into the layout instead of leaving it out.
        addDockWidget(Qt::LeftDockWidgetArea, dock);
        if (dock == _blitzDock && _graphThumbDock)
            splitDockWidget(_graphThumbDock, dock, Qt::Vertical);
        else if (dock == _graphThumbDock && _projectDock)
            splitDockWidget(_projectDock, dock, Qt::Vertical);
    }
    const QStringList groups = settings.value(QString::fromUtf8("ui/dockStackGroups")).toStringList();
    for (int i = 0; i < groups.size(); ++i)
    {
        const QStringList names = groups.at(i).split(QChar('|'), QString::SkipEmptyParts);
        QList<QDockWidget *> members;
        for (int j = 0; j < names.size(); ++j)
            for (int d = 0; d < docks.size(); ++d)
                if (docks.at(d) && docks.at(d)->objectName() == names.at(j)
                    && !members.contains(docks.at(d)))
                    members << docks.at(d);
        if (members.size() < 2)
            continue;
        QDockWidget *base = members.first();
        for (int j = 1; j < members.size(); ++j)
        {
            QDockWidget *member = members.at(j);
            if (!tabifiedDockWidgets(base).contains(member))
                tabifyDockWidget(base, member);
        }
    }
    QDockWidget *active = 0;
    const QString activeName = settings.value(QString::fromUtf8("ui/dockActive")).toString();
    for (int i = 0; i < docks.size(); ++i)
        if (docks.at(i) && docks.at(i)->objectName() == activeName)
            active = docks.at(i);
    if (active && !tabifiedDockWidgets(active).isEmpty())
    {
        active->show();
        active->raise();
    }
    scheduleDockTabBars();
}

//----------------------------------------------

void MainWindow::saveAppWindowLayout()
{
    // A construction-time or hidden-state call must not overwrite the stored
    // layout with a zero-size window.
    if (width() < 200 || height() < 150)
        return;
    AppSettings *settings = AppSettings::instance();
    settings->setMainWindowLayout(saveGeometry(), saveState());
    saveDockLayoutState();
    if (_projectDock && _graphThumbDock)
    {
        settings->setMainWindowDockSplit(_projectDock->width(),
                                         _projectDock->height(),
                                         _graphThumbDock->height());
    }
    if (_composerSplitter)
        settings->setComposerSplitterState(_composerSplitter->saveState());
}

//----------------------------------------------

void MainWindow::restoreAppWindowLayout()
{
    if (_appWindowLayoutRestored)
        return;
    AppSettings *settings = AppSettings::instance();
    QByteArray geometry = settings->mainWindowGeometry();
    QByteArray state = settings->mainWindowState();
    // Migration: old projects stored geometry in ___project___/ui.json.
    if (geometry.isEmpty() || state.isEmpty())
    {
        ProjectUiState legacy;
        if (ChatStore::loadUiState(&legacy))
        {
            if (geometry.isEmpty())
                geometry = legacy.geometry;
            if (state.isEmpty())
                state = legacy.windowState;
            if (!geometry.isEmpty() || !state.isEmpty())
                settings->setMainWindowLayout(geometry, state);
        }
    }
    if (!geometry.isEmpty())
        restoreGeometry(geometry);
    if (!state.isEmpty())
        restoreState(state);
    restoreDockLayoutState();

    // A dock that appears after the window is shown gets its size from the
    // layout, not from the restored state. Apply the stored layout once more on
    // the next turn, when the docks are visible and laid out.
    const QByteArray storedState = state;
    const QByteArray storedGeometry = geometry;
    QTimer::singleShot(0, this, [this, storedState, storedGeometry]() {
        if (width() < 200 || height() < 150)
            return;
        if (!storedGeometry.isEmpty())
            restoreGeometry(storedGeometry);
        if (!storedState.isEmpty())
            restoreState(storedState);
        restoreDockLayoutState();
        applySavedDockSizes();
    });

    // The project loads after the window is shown and can lay the docks out
    // again: repeat the stored sizes a little later, when that has settled.
    QTimer::singleShot(250, this, [this]() {
        if (width() < 200 || height() < 150)
            return;
        applySavedDockSizes();
    });

    applySavedDockSizes();
    // A call before the docks exist cannot apply their sizes: leave the flag
    // clear so the next call after construction still restores them.
    _appWindowLayoutRestored = (_projectDock != 0);
}

//----------------------------------------------

void MainWindow::applySavedDockSizes()
{
    if (!_projectDock)
        return;
    AppSettings *settings = AppSettings::instance();
    const int leftW = settings->leftDockWidth();
    if (leftW > 40)
    {
        QList<QDockWidget *> docks;
        docks << _projectDock;
        QList<int> sizes;
        sizes << leftW;
        resizeDocks(docks, sizes, Qt::Horizontal);
    }
    if (_graphThumbDock)
    {
        const int projH = settings->projectDockHeight();
        const int graphH = settings->graphThumbDockHeight();
        if (projH > 40 && graphH > 40)
        {
            QList<QDockWidget *> docks;
            docks << _projectDock << _graphThumbDock;
            QList<int> sizes;
            sizes << projH << graphH;
            resizeDocks(docks, sizes, Qt::Vertical);
        }
    }
}

//----------------------------------------------

void MainWindow::saveProjectUiState()
{
    saveAppWindowLayout();
    if (!hasOpenProject() || !_projectStoreEnabled)
        return;
    ProjectUiState ui;
    // Window geometry and docks live in program settings; the project stores only tabs.
    if (_tabs)
    {
        for (int i = 0; i < _tabs->count(); ++i)
        {
            const QString key = tabKeyForWidget(_tabs->widget(i));
            if (!key.isEmpty())
                ui.openTabs.append(key);
        }
        ui.activePage = tabKeyForWidget(_tabs->currentWidget());
    }
    if (ui.activePage.isEmpty() && !_pendingActiveId.isEmpty())
        ui.activePage = QString::fromUtf8("chat:") + _pendingActiveId;
    ChatStore::saveUiState(ui);
}

//----------------------------------------------

void MainWindow::restoreProjectUiState(bool preferJournalIfEmpty)
{
    restoreAppWindowLayout();

    ProjectUiState ui;
    const bool haveUi = ChatStore::loadUiState(&ui);

    if (!haveUi || (ui.openTabs.isEmpty() && ui.activePage.isEmpty()))
    {
        if (preferJournalIfEmpty)
        {
            createJournalWindow();
            ensureTabVisible(_journal, tr("Journal"), AppIcons::journal());
        }
        else
            applySessionGeometries();
        return;
    }

    // Open the saved tabs first, without forcing focus.
    foreach (const QString &key, ui.openTabs)
        openTabByKey(key, false);

    QString active = ui.activePage;
    if (active.isEmpty() && !_pendingActiveId.isEmpty())
        active = QString::fromUtf8("chat:") + _pendingActiveId;
    if (active.isEmpty() && preferJournalIfEmpty)
        active = QString::fromUtf8("journal");
    if (!active.isEmpty())
        openTabByKey(active, true);
    else if (_tabs && _tabs->count() > 0)
        _tabs->setCurrentIndex(0);
}

//----------------------------------------------

void MainWindow::rememberChatNumber(QString title)
{
    QRegExp re(QString::fromUtf8("^Чат\\s+(\\d+)$"));
    if (re.exactMatch(title))
        _nextChatNumber = qMax(_nextChatNumber, re.cap(1).toInt());
}

//----------------------------------------------

QString MainWindow::nextChatTitle()
{
    ++_nextChatNumber;
    return tr("Chat %1").arg(_nextChatNumber);
}

//----------------------------------------------

void MainWindow::loadSettings()
{
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    _recentProjects = settings.value(QString::fromUtf8("recentProjects")).toStringList();
    if (_recentProjects.isEmpty())
    {
        const QString legacy = settings.value(QString::fromUtf8("projectDir")).toString().trimmed();
        if (!legacy.isEmpty())
            _recentProjects.append(QDir::cleanPath(legacy));
    }
    pruneRecentProjects();
    rebuildRecentProjectsMenu();

    {
        const bool legacy = settings.value(QString::fromUtf8("inspectIo"), false).toBool();
        const bool requests = settings.value(QString::fromUtf8("inspectRequests"), legacy).toBool();
        const bool responses = settings.value(QString::fromUtf8("inspectResponses"), legacy).toBool();
        if (_inspectRequestsCheck)
        {
            const QSignalBlocker blocker(_inspectRequestsCheck);
            _inspectRequestsCheck->setChecked(requests);
        }
        if (_inspectResponsesCheck)
        {
            const QSignalBlocker blocker(_inspectResponsesCheck);
            _inspectResponsesCheck->setChecked(responses);
        }
    }
    applyInspectToAllSessions();
    updateProjectActions();
}

//----------------------------------------------

void MainWindow::applyProjectDirectory(bool loadFileChanges, bool bindTree)
{
    // A reader started for the previous project must finish before the store root
    // changes below, otherwise its result would land in the new project.
    waitForChatLoad();
    ProjectContext *context = ProjectContext::active();
    const QString root = (context && context->isOpen()) ? context->root() : QString();
    ChatStore::setProjectRoot(root);
    // The chat files are read on a worker thread from here on, in parallel with the
    // rest of the window construction. The UI thread only waits for the result.
    if (!root.isEmpty() && !_chatLoadThread)
    {
        ChatLoadThread *loader = new ChatLoadThread(this);
        loader->setPriority(QThread::LowPriority);
        _chatLoadThread = loader;
        loader->start();
    }
    AppSettings::instance()->setProjectRoot(root);
    // The combinations are general settings, but they are applied again here so
    // that a window whose state changed with the project keeps its keys.
    applyHotkeys();
    FileChangeStore::instance()->setRoot(root, loadFileChanges);
    if (root.isEmpty())
        _projectStoreEnabled = false;
    else
        _projectStoreEnabled = QDir(AppSettings::projectStoreDir(root)).exists();
    applyProjectToAllSessions();
    if (bindTree && _projectDock)
        _projectDock->setProjectRoot(root);
    updateWindowTitle();
    if (_settingsPage)
        _settingsPage->refreshPermissionsList();
    if (_projectSettingsPage)
    {
        _projectSettingsPage->setProjectPath(root);
        _projectSettingsPage->reloadAll();
    }
    if (root.isEmpty())
    {
        if (_progressDepth <= 0)
            statusBar()->showMessage(tr("Open or create a project"));
        updateProjectActions();
        return;
    }
    updateProjectActions();
}

//----------------------------------------------

bool MainWindow::hasOpenProject() const
{
    ProjectContext *context = ProjectContext::active();
    return context && context->isOpen() && context->workspace() && context->workspace()->isSet();
}

//----------------------------------------------

QString MainWindow::lastOrdinaryProjectDir() const
{
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    const QString stored =
            QDir::cleanPath(settings.value(QString::fromUtf8("projectDir")).toString().trimmed());
    // A value that points into the blitz folder is never used for ordinary projects.
    if (!stored.isEmpty() && !BlitzProjects::isBlitzRoot(stored) && QDir(stored).exists())
        return stored;
    return QString();
}

//----------------------------------------------

void MainWindow::rememberOrdinaryProjectDir(const QString &root)
{
    const QString path = QDir::cleanPath(root.trimmed());
    if (path.isEmpty() || !QDir(path).exists() || BlitzProjects::isBlitzRoot(path))
        return;
    QSettings settings(AppSettings::settingsFilePath(), QSettings::IniFormat);
    settings.setValue(QString::fromUtf8("projectDir"), QDir::toNativeSeparators(path));
    settings.sync();
}

//----------------------------------------------

QString MainWindow::projectDialogStartPath() const
{
    // An open ordinary project is the reference; a blitz project lives in the
    // profile folder and must not pull ordinary project dialogs into it.
    if (hasOpenProject())
    {
        const QString root = QDir::cleanPath(projectWorkspace()->root());
        if (!BlitzProjects::isBlitzRoot(root))
            return root;
    }
    const QString last = lastOrdinaryProjectDir();
    if (!last.isEmpty())
        return last;
    for (int i = 0; i < _recentProjects.size(); ++i)
    {
        const QString recent = QDir::cleanPath(_recentProjects.at(i));
        if (!recent.isEmpty() && !BlitzProjects::isBlitzRoot(recent))
            return recent;
    }
    return QDir::homePath();
}

//----------------------------------------------

void MainWindow::rememberRecentProject(QString root)
{
    const QString path = QDir::cleanPath(root.trimmed());
    if (path.isEmpty() || !QDir(path).exists())
        return;
    if (BlitzProjects::isBlitzRoot(path))
    {
        RecentProjects::forget(&_recentProjects, path);
        rebuildRecentProjectsMenu();
        updateProjectActions();
        return;
    }
    // A project that is already in the list moves to the newest place: the old
    // entry is removed, so the list has no repeats (see recentprojects.h).
    RecentProjects::remember(&_recentProjects, path);
    rememberOrdinaryProjectDir(path);
    rebuildRecentProjectsMenu();
    updateProjectActions();
}

//----------------------------------------------

void MainWindow::forgetRecentProject(QString root)
{
    RecentProjects::forget(&_recentProjects, root);
}

//----------------------------------------------

void MainWindow::pruneRecentProjects()
{
    // Stored lists of older versions may hold the same folder several times or
    // in another spelling of its path: keep the newest occurrence of each one.
    RecentProjects::prune(&_recentProjects);
    // Blitz projects live in the profile and must never appear in Recent.
    for (int i = _recentProjects.size() - 1; i >= 0; --i)
    {
        if (BlitzProjects::isBlitzRoot(_recentProjects.at(i)))
            _recentProjects.removeAt(i);
    }
}

//----------------------------------------------

void MainWindow::rebuildRecentProjectsMenu()
{
    if (!_recentMenu)
        return;
    _recentMenu->clear();
    if (_recentProjects.isEmpty())
    {
        QAction *empty = _recentMenu->addAction(tr("No recent projects"));
        empty->setEnabled(false);
        return;
    }
    for (int i = 0; i < _recentProjects.size(); ++i)
    {
        const QString path = _recentProjects.at(i);
        const QString label = QDir::toNativeSeparators(path);
        QAction *action = _recentMenu->addAction(label);
        action->setData(path);
        action->setToolTip(label);
        connect(action, SIGNAL(triggered()), this, SLOT(sltOpenRecentProject()));
    }
}

//----------------------------------------------

void MainWindow::updateProjectActions()
{
    const bool hasProject = hasOpenProject();
    const bool busy = anySessionBusy();
    const bool allowSwitch = !busy && !_resetting && !_closing;
    if (_openProjectAction)
        _openProjectAction->setEnabled(allowSwitch);
    if (_newProjectMenu)
        _newProjectMenu->setEnabled(allowSwitch);
    if (_newProjectDirectoryAction)
        _newProjectDirectoryAction->setEnabled(allowSwitch);
    if (_newProjectExistingAction)
        _newProjectExistingAction->setEnabled(allowSwitch);
    if (_newBlitzProjectAction)
        _newBlitzProjectAction->setEnabled(allowSwitch);
    if (_openLastAction)
        _openLastAction->setEnabled(allowSwitch && !_recentProjects.isEmpty());
    if (_recentMenu)
        _recentMenu->setEnabled(allowSwitch && !_recentProjects.isEmpty());
    if (_clearAction)
        _clearAction->setEnabled(hasProject && !_resetting);
    if (_fileClearAction)
        _fileClearAction->setEnabled(hasProject && !_resetting);
    if (_showChatAction)
        _showChatAction->setEnabled(hasProject);
    if (_projectMenu)
    {
        const QList<QAction *> projectActions = _projectMenu->actions();
        for (int i = 0; i < projectActions.size(); ++i)
        {
            QAction *action = projectActions.at(i);
            if (action && !action->isSeparator())
                action->setEnabled(hasProject);
        }
    }
    if (_projectSchemaAction)
    {
        _projectSchemaAction->setVisible(!activeProjectIsBlitz());
        _projectSchemaAction->setEnabled(hasProject && !activeProjectIsBlitz()
                                         && projectAwaitingFirstQuery());
    }
    if (_projectMySchemaAction)
    {
        _projectMySchemaAction->setVisible(!activeProjectIsBlitz());
        _projectMySchemaAction->setEnabled(hasProject && !activeProjectIsBlitz()
                                           && hasSavedTeamSchema());
    }
}

//----------------------------------------------

bool MainWindow::activeProjectIsBlitz() const
{
    return hasOpenProject() && projectWorkspace()
           && BlitzProjects::isBlitzRoot(projectWorkspace()->root());
}

//----------------------------------------------

bool MainWindow::projectAwaitingFirstQuery() const
{
    if (!hasOpenProject())
        return false;
    ChatSession *session = rootSession();
    if (!session || !session->agent())
        return true;
    session->ensureContentLoaded();
    const QList<LlmMessage> history = session->agent()->history();
    for (int i = 0; i < history.size(); ++i)
    {
        const LlmMessage &message = history.at(i);
        if (message.role != LlmRoleUser || message.hideInUi)
            continue;
        if (!message.content.trimmed().isEmpty() || !message.contentParts.isEmpty())
            return false;
    }
    return true;
}

//----------------------------------------------

void MainWindow::ensureTabVisible(QWidget *widget, QString title, QIcon icon)
{
    if (!_tabs || !widget)
        return;
    int index = _tabs->indexOf(widget);
    if (index < 0)
        index = _tabs->addTab(widget, icon, title);
    else
    {
        if (!title.isEmpty())
            _tabs->setTabText(index, title);
        if (!icon.isNull())
            _tabs->setTabIcon(index, icon);
    }
    widget->show();
    _tabs->setCurrentIndex(index);
}

//----------------------------------------------

void MainWindow::ensureSessionVisible(ChatSession *session)
{
    if (!session)
        return;
    if (!session->widget())
        attachSessionUi(session);
    restoreSessionContent(session);
    const QString title = session->worker()
                          ? workerWindowTitle(session->worker())
                          : session->title();
    ensureTabVisible(session->widget(), title, iconForSession(session));
    if (session->worker())
        applyWorkerUi(session->worker());
    if (session->widget())
    {
        session->widget()->syncRunningState();
        session->widget()->revealEnd();
    }
    refreshBusyTabs();
}

//----------------------------------------------

void MainWindow::updateSessionTabTitle(ChatSession *session)
{
    if (!_tabs || !session || !session->widget())
        return;
    const int index = _tabs->indexOf(session->widget());
    if (index < 0)
        return;
    const QString title = session->worker()
                          ? workerWindowTitle(session->worker())
                          : session->title();
    if (_tabs->tabText(index) != title)
        _tabs->setTabText(index, title);
    const QIcon icon = iconForSession(session);
    if (!icon.isNull())
        _tabs->setTabIcon(index, icon);
}

//----------------------------------------------

QIcon MainWindow::iconForSession(ChatSession *session) const
{
    if (!session)
        return AppIcons::mainChat();
    Worker *worker = session->worker();
    if (!worker)
        return AppIcons::mainChat();
    return AppIcons::forWorkerType(worker->type());
}

//----------------------------------------------

static void applySettingsPageTheme(SettingsPage *page, const QColor &chatColor)
{
    if (!page)
        return;
    page->applyTheme();
    if (QWidget *vp = page->viewport())
    {
        vp->setAutoFillBackground(true);
        QPalette pal = vp->palette();
        pal.setColor(QPalette::Window, chatColor);
        pal.setColor(QPalette::Base, chatColor);
        vp->setPalette(pal);
    }
}

//----------------------------------------------

void MainWindow::applyAppStyle()
{
    AppSettings *s = AppSettings::instance();
    QFont appFont = QApplication::font();
    QScreen *screen = QGuiApplication::primaryScreen();
    const qreal dpr = (screen && screen->devicePixelRatio() > 0.0)
                            ? screen->devicePixelRatio() : 1.0;
    appFont.setPixelSize(qMax(1, qRound(s->fontPointSize() * 96.0 / 72.0 * dpr)));
    QApplication::setFont(appFont);
    setFont(appFont);

    const QString win = s->windowColor().name();
    const QString text = s->textColor().name();
    const QString panel = s->panelColor().name();
    const QString accent = s->accentColor().name();
    const QString input = s->inputColor().name();
    const QString border = s->borderColor().name();
    const QString muted = s->mutedTextColor().name();
    const QString select = s->selectionColor().name();
    const QString selectText = s->selectionTextColor().name();
    const QString selectedItemText = selectText;
    const QString scroll = s->scrollbarColor().name();
    const QString hover = s->isLightTheme()
                          ? QColor(s->windowColor()).darker(104).name()
                          : QColor(s->toolbarColor()).lighter(132).name();
    const QString chatBg = s->chatBackgroundColor().name();
    // The caption sits on the window background: in the dark theme the two
    // shades are close, so the title band gets a slightly lighter tone and the
    // window header stays visible.
    const QString caption = s->isLightTheme()
                            ? win
                            : QColor(win).lighter(118).name();

    // The composer carries its own stylesheet, which overrides the application
    // one: without this call it keeps the light palette of its constructor.
    if (_composerBar)
        _composerBar->applyTheme(panel, input, text, border, muted, accent);

    // The QSS below styles most fields, but QTextBrowser and other widgets that
    // paint selection through the palette need the same pair; setting it on the
    // window makes children inherit it as well.
    QPalette selectionPalette = palette();
    selectionPalette.setColor(QPalette::Highlight, s->selectionColor());
    selectionPalette.setColor(QPalette::HighlightedText, s->selectionTextColor());
    selectionPalette.setColor(QPalette::Inactive, QPalette::Highlight, s->selectionColor());
    selectionPalette.setColor(QPalette::Inactive, QPalette::HighlightedText,
                              s->selectionTextColor());
    setPalette(selectionPalette);

    setStyleSheet(QString::fromUtf8(
        "QMainWindow { background:%1; color:%2; }"
        "QMainWindow::separator { background:transparent; width:0px; height:4px; border:none; }"
        "QSplitter#composerSplitter { background:%1; border:none; }"
        "QSplitter#composerSplitter::handle { background:%1; border:none; }"
        "QMenuBar { background:transparent; color:%2; border:none; padding:0 4px; }"
        "QWidget#windowCaption { background:%CAPTION%; border:none; border-bottom:1px solid %6; }"
        "QToolButton#captionIcon { background:transparent; border:none; border-radius:0;"
        "  padding:0; min-width:28px; max-width:28px; }"
        "QToolButton#captionIcon:hover { background:%HOVER%; }"
        "QToolButton#captionMin, QToolButton#captionMax, QToolButton#captionClose {"
        "  background:transparent; border:none; border-radius:0; padding:0;"
        "  min-width:46px; max-width:46px; }"
        "QMenuBar::item { background:transparent; padding:6px 10px; border-radius:6px; }"
        "QMenuBar::item:selected { background:%HOVER%; }"
        "QMenu { background:%3; color:%2; border:1px solid %6; border-radius:8px;"
        "  padding:6px; }"
        "QMenu::item { padding:7px 28px 7px 12px; border-radius:6px; }"
        "QMenu::item:selected { background:%7; color:%8; }"
        "QMenu::item:disabled { color:%MUTED%; background:transparent; }"
        "QMenu::separator { height:1px; background:%6; margin:6px 8px; }"
        "QStatusBar { background:%1; color:%MUTED%; border:none; }"
        "QStatusBar::item { border:none; }"
        "QToolBar { background:%1; border:none; border-bottom:1px solid %6;"
        "  spacing:4px; padding:4px 8px; }"
        "QToolBar::separator { background:%6; width:1px; margin:6px 4px; }"
        "QToolButton { background:transparent; color:%2; border:none;"
        "  padding:6px; border-radius:8px; }"
        "QToolButton:hover { background:%HOVER%; }"
        "QToolButton:pressed { background:%7; color:%8; }"
        "QToolButton:disabled { color:%MUTED%; }"
        "QDockWidget#projectDock, QDockWidget#graphThumbDock, QDockWidget#blitzDock {"
        "  background:transparent; color:%2; border:none;"
        "  titlebar-close-icon: url(none); titlebar-normal-icon: url(none); }"
        "QWidget#projectDockContent, QWidget#graphThumbDockContent, QWidget#blitzDockContent {"
        "  background:%3; border:none;"
        "  border-bottom-left-radius:10px; border-bottom-right-radius:10px; }"
        "QTreeView { background:%3; color:%2; alternate-background-color:%1;"
        "  border:none; outline:none; }"
        "QTreeView::branch { background:transparent; image:none; border-image:none; }"
        "QTreeView::item { color:%2; padding:3px 4px; border-radius:6px; }"
        "QTreeView::item:selected { background:%7; color:%9; }"
        "QTreeView::item:hover { background:%HOVER%; }"
        "QListWidget { background:%3; color:%2; border:1px solid %6; border-radius:8px; }"
        "QListWidget::item { padding:4px 6px; border-radius:6px; }"
        "QListWidget::item:selected { background:%7; color:%9; }"
        "QGroupBox { color:%2; border:1px solid %6; border-radius:8px;"
        "  margin-top:12px; padding:16px 12px 12px 12px; background:%3;"
        "  font-weight:bold; }"
        "QGroupBox * { font-weight:normal; }"
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left;"
        "  left:12px; padding:2px 8px; background-color:%3; color:%2;"
        "  border:1px solid %6; border-radius:6px; font-weight:bold; }"
        "QLabel { color:%2; }"
        "QLineEdit, QComboBox, QPlainTextEdit, QSpinBox, QTextEdit {"
        "  background:%5; color:%2; border:1px solid %6;"
        "  border-radius:8px; padding:6px 8px; selection-background-color:%7;"
        "  selection-color:%8; }"
        "QComboBox::drop-down { border:none; width:22px; }"
        "QComboBox QAbstractItemView { background:%3; color:%2; border:1px solid %6;"
        "  border-radius:8px; selection-background-color:%7; selection-color:%8; }"
        "QPushButton { background:%3; color:%2; border:1px solid %6;"
        "  border-radius:8px; padding:6px 14px; }"
        "QPushButton:hover { background:%HOVER%; }"
        "QPushButton:pressed { background:%7; color:%8; }"
        "QPushButton:disabled { color:%MUTED%; }"
        "QCheckBox { color:%2; spacing:8px; }"
        "QTabWidget::pane { border:1px solid %6; border-radius:10px;"
        "  background:%3; top:-1px; margin-top:-1px; }"
        "QTabBar { background:transparent; }"
        "QTabBar::tab { background:transparent; color:%MUTED%;"
        "  padding:8px 14px 8px 12px; border:none; margin-right:4px; min-height:22px; }"
        "QTabBar::tab:selected { color:%2; }"
        "QTabBar::tab:hover { color:%2; }"
        "QTabBar::close-button { margin-left:4px; }"
        "QScrollBar:vertical { background:transparent; width:10px; margin:2px; }"
        "QScrollBar::handle:vertical { background:%SCROLL%; min-height:24px;"
        "  border-radius:5px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background:none; }"
        "QScrollBar:horizontal { background:transparent; height:10px; margin:2px; }"
        "QScrollBar::handle:horizontal { background:%SCROLL%; min-width:24px;"
        "  border-radius:5px; }"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width:0; }"
        "QScrollArea#settingsPage { background:%CHAT%; border:none; }"
        "QScrollArea#settingsPage > QWidget { background:%CHAT%; }"
        "QWidget#settingsHost { background:%CHAT%; }"
        "QScrollArea#localModelsScroll { background:%CHAT%; border:none; }"
        "QScrollArea#localModelsScroll > QWidget { background:%CHAT%; }"
        "QWidget#localModelsRows { background:%CHAT%; }"
        "QScrollArea#statsScroll { background:%CHAT%; border:none; }"
        "QScrollArea#statsScroll > QWidget { background:%CHAT%; }"
        "QWidget#statsHost { background:%CHAT%; }"
        "QDialog, QMessageBox { background:%3; color:%2; }"
        "QMessageBox QLabel { color:%2; }"
        "QProgressBar { background:%5; color:%2; border:1px solid %6;"
        "  border-radius:6px; text-align:center; max-height:14px; }"
        "QProgressBar::chunk { background:%4; border-radius:5px; }")
                      .arg(win)
                      .arg(text)
                      .arg(panel)
                      .arg(accent)
                      .arg(input)
                      .arg(border)
                      .arg(select)
                      .arg(selectText)
                      .arg(selectedItemText)
                      .replace(QString::fromUtf8("%MUTED%"), muted)
                      .replace(QString::fromUtf8("%SCROLL%"), scroll)
                      .replace(QString::fromUtf8("%HOVER%"), hover)
                      .replace(QString::fromUtf8("%CAPTION%"), caption)
                      .replace(QString::fromUtf8("%CHAT%"), chatBg));

    if (_captionBar)
        _captionBar->update();
    if (_captionMin)
        _captionMin->update();
    if (_captionMax)
        _captionMax->update();
    if (_captionClose)
        _captionClose->update();

    if (_projectDock)
        _projectDock->applyTheme();
    updateWindowDockActions();
    if (_graphThumbDock)
    {
        _graphThumbDock->setStyleSheet(QString::fromUtf8(
            "QDockWidget#graphThumbDock {"
            "  background:transparent; border:none; }"
            ""
            ""));

        if (DockContentHost *host = dynamic_cast<DockContentHost *>(_graphThumbDock->widget()))
            host->applyTheme(panel, border);
        DockTitleBar *title = qobject_cast<DockTitleBar *>(
            _graphThumbDock->titleBarWidget());
        if (title)
            title->applyTheme(panel, text, border, muted);
    }
    if (_blitzDock)
    {
        _blitzDock->setStyleSheet(QString::fromUtf8(
            "QDockWidget#blitzDock {"
            "  background:transparent; border:none; }"
            ""
            ""));

        if (DockContentHost *host = dynamic_cast<DockContentHost *>(_blitzDock->widget()))
            host->applyTheme(panel, border);
        DockTitleBar *title = qobject_cast<DockTitleBar *>(
            _blitzDock->titleBarWidget());
        if (title)
            title->applyTheme(panel, text, border, muted);
        if (_blitzEmptyLabel)
            _blitzEmptyLabel->setStyleSheet(QString::fromUtf8(
                "color:%1; background:transparent;").arg(muted));
        if (_blitzList)
            _blitzList->setStyleSheet(QString::fromUtf8(
                "QListWidget#blitzList { background:transparent; color:%1; border:none; outline:none; }"
                "QListWidget#blitzList::item { border:none; outline:none; padding:0px; }"
                "QListWidget#blitzList::item:selected { background:%2; color:%1; }"
                "QListWidget#blitzList::item:focus { border:none; outline:none; background:%2; color:%1; }")
                .arg(text, input));
    }
    if (_composerBar)
        _composerBar->applyTheme(panel, input, text, border, muted, accent);
    if (_graphThumb)
        _graphThumb->applyTheme(panel, text, border, muted);
    if (_helpWindow)
        _helpWindow->applyTheme();
    styleStatusPills();
    updateGraphThumb();

    const QColor chatColor = s->chatBackgroundColor();

    // Every open project keeps its own graph, journal, tabs, chat pages and
    // project settings page. A theme change must reach all of them, not only
    // the active one: switching later must never bring back old colours.
    foreach (OpenProject *bundle, _openProjects)
    {
        if (!bundle || bundle == _activeProject)
            continue;
        if (bundle->graph)
            bundle->graph->applyTheme();
        if (bundle->journal)
            bundle->journal->applyTheme();
        if (bundle->tabs)
        {
            bundle->tabs->update();
            if (bundle->tabs->sessionBar())
                bundle->tabs->sessionBar()->update();
        }
        if (bundle->projectSettingsPage)
            applySettingsPageTheme(bundle->projectSettingsPage, chatColor);
        foreach (ChatSession *session, bundle->sessions)
        {
            if (session && session->widget())
                session->widget()->applyTheme();
        }
    }

    // The active project (or the initial empty pages before any project).
    if (_graph)
        _graph->applyTheme();
    if (_journal)
        _journal->applyTheme();
    if (_projectSettingsPage)
        applySettingsPageTheme(_projectSettingsPage, chatColor);
    if (_tabs)
        _tabs->update();
    if (_tabBar)
        _tabBar->update();
    foreach (ChatSession *session, _sessions)
    {
        if (session && session->widget())
            session->widget()->applyTheme();
    }

    // Hidden placeholders kept for the no-project state also follow the theme.
    if (_emptyGraph && _emptyGraph != _graph)
        _emptyGraph->applyTheme();
    if (_emptyJournal && _emptyJournal != _journal)
        _emptyJournal->applyTheme();
    if (_emptyProjectSettingsPage && _emptyProjectSettingsPage != _projectSettingsPage)
        applySettingsPageTheme(_emptyProjectSettingsPage, chatColor);
    applySettingsPageTheme(_settingsPage, chatColor);
    if (_blitzList)
    {
        const QList<QToolButton *> buttons = _blitzList->findChildren<QToolButton *>(
                    QString::fromUtf8("blitzDeleteButton"));
        foreach (QToolButton *button, buttons)
        {
            if (button)
                button->update();
        }
    }
    configureDockTabBars();
}

//----------------------------------------------

void MainWindow::focusWorkerSession(Worker *worker)
{
    if (!worker || !worker->session())
        return;
    if (isMinimized())
        showNormal();
    show();
    raise();
    activateWindow();
    QApplication::setActiveWindow(this);
    QApplication::alert(this);
    ensureSessionVisible(worker->session());
}

//----------------------------------------------

void MainWindow::restoreSessionContent(ChatSession *session)
{
    if (!session || !session->widget())
        return;

    session->ensureContentLoaded();
    ConversationWidget *widget = session->widget();
    if (widget->displayLog().isEmpty() && session->agent())
    {
        widget->restoreFromHistory(session->agent()->history());
        session->mergeJournalMessages();
    }

    Worker *worker = session->worker();
    if (!worker)
        return;
    if (worker->isWaitingConsoleInput())
    {
        if (worker->isAskingUser())
            widget->showUserQuestion(worker->consoleInputTranscript());
        else
            widget->showConsoleInput(worker->consoleInputTranscript());
    }
    else if (worker->isWaitingSubtreeBudget())
        widget->showSubtreeBudgetRequest(worker->subtreeBudgetPromptText());
    else if (worker->state() == WorkerStateWaitingApproval)
        widget->showPermissionRequest(worker->permissionAction(),
                                      worker->permissionOfferAlways());
    else if (worker->state() == WorkerStateWaitingContinuation)
        widget->showContinuationRequest(worker->lastError());
    else if (session->agent() && session->agent()->isWaitingToolBudget())
        widget->showToolBudgetRequest(session->agent()->toolBudgetChunk());
    else
        widget->hidePermissionRequest();
}

//----------------------------------------------

void MainWindow::updateComposerState()
{
    if (!_composer || !_composerBar)
        return;

    ChatSession *session = rootSession();
    Worker *worker = session ? session->worker() : 0;
    Agent *agent = session ? session->agent() : 0;
    const bool busy = agent && agent->isBusy();
    bool waiting = false;
    if (worker)
    {
        waiting = worker->state() == WorkerStateRunning
                  || worker->state() == WorkerStateWaitingChildren
                  || worker->state() == WorkerStateWaitingApproval
                  || worker->state() == WorkerStateWaitingContinuation;
    }

    // A clarification may be sent while the agent works: it waits in the queue and
    // reaches the model at the next free moment, so the running task is not cut.
    // While the work is going the send button stays alive: the text becomes a
    // clarification and reaches the model at the next request boundary.
    const bool canClarify = rootWorkInProgress();
    const bool canSend = hasOpenProject() && session && !_resetting
                         && ((!busy && !waiting) || canClarify);
    const bool active = anyWorkActive();
    const bool composerOn = hasOpenProject() && !_resetting;
    _composerBar->setComposerEnabled(composerOn);
    _composerBar->setReadOnly(false);
    _composerBar->setSchemaAvailable(projectAwaitingFirstQuery()
                                     && !activeProjectIsBlitz());
    _composerBar->setSendEnabled(canSend);
    if (canClarify)
        _composerBar->setPlaceholder(
            tr("The agent is working: this message will reach it at the next step"));
    _composerBar->setStopEnabled(active && !_resetting);
    setAllStopEnabled(active && !_resetting);
    updateWorkerMenu();
    refreshContextMeter();

    const LlmProfile profile = profileForComposerTarget();
    _composerBar->setThinkingAvailable(AppSettings::profileSupportsThinking(profile));
    ModelCapabilities caps =
        ModelCapabilityService::instance()->cachedOrHeuristic(profile);
    // If it is still only a heuristic, ask the API catalog once, for any modality.
    if (canSend && !profile.model.trimmed().isEmpty()
        && caps.source == QString::fromUtf8("heuristic"))
        caps = ModelCapabilityService::instance()->capabilitiesFor(profile);

    QString hint = tr("Auto");
    if (!profile.model.trimmed().isEmpty())
        hint = profile.model.trimmed();
    QString tip = tr("Model: %1\nInputs: %2")
                      .arg(profile.model.trimmed().isEmpty()
                               ? tr("(not set)")
                               : profile.model.trimmed(),
                           caps.inputModalities.isEmpty()
                               ? QString::fromUtf8("text")
                               : caps.inputModalities.join(QString::fromUtf8(" + ")));
    const QStringList refCats = referenceCategoriesFor(profile.modality, caps);
    if (!refCats.isEmpty())
    {
        QStringList labels;
        foreach (const QString &cat, refCats)
        {
            if (cat == QString::fromUtf8("image"))
                labels << tr("image");
            else if (cat == QString::fromUtf8("audio"))
                labels << tr("Audio");
            else if (cat == QString::fromUtf8("video"))
                labels << tr("Video");
        }
        if (!labels.isEmpty())
            tip += tr("\nReferences: %1").arg(labels.join(QString::fromUtf8(", ")));
    }
    _composerBar->setCapsHint(hint, tip);

    updateComposerAttachmentsUi();

    if (!hasOpenProject())
        _composerBar->setPlaceholder(tr("Open or create a project"));
    else if (!session)
        _composerBar->setPlaceholder(tr("No chief manager — sending will create a chat"));
    else
        _composerBar->setPlaceholder(tr("Message to the chief manager… Enter — send, Shift+Enter — line, drop files here"));
    refreshVersionControl();
}

//----------------------------------------------

void MainWindow::stopAllWork()
{
    if (_resetting)
        return;
    if (_workers)
        _workers->stopAll();
    foreach (ChatSession *session, _sessions)
    {
        if (session && session->agent())
            session->agent()->abort();
        if (session && session->widget())
            session->widget()->hidePermissionRequest();
    }
    statusBar()->showMessage(tr("Stopped in all chats"));
    updateComposerState();
    updateBusyTabs();
}

//----------------------------------------------

void MainWindow::updateBusyTabs()
{
    scheduleUiRefresh();
}

//----------------------------------------------

void MainWindow::refreshBusyTabs()
{
    QList<int> busy;
    if (_tabs)
    {
        foreach (ChatSession *session, _sessions)
        {
            if (!session || !session->widget() || !session->agent())
                continue;
            // Working is not only while a model request is in flight: a worker in
            // Running or WaitingChildren is busy even when
            // the agent is idle between requests.
            bool working = session->agent()->isBusy();
            if (!working && session->worker())
            {
                const WorkerState state = session->worker()->state();
                working = state == WorkerStateRunning
                          || state == WorkerStateWaitingChildren;
            }
            if (!working)
                continue;
            const int index = _tabs->indexOf(session->widget());
            if (index >= 0)
                busy.append(index);
        }
    }
    if (_tabBar)
        _tabBar->setBusyIndexes(busy);
    if (busy.isEmpty())
    {
        if (_tabBlinkTimer)
            _tabBlinkTimer->stop();
        _tabBlinkOn = false;
        if (_tabBar)
            _tabBar->setBlinkOn(false);
    }
    else if (_tabBlinkTimer && !_tabBlinkTimer->isActive())
    {
        _tabBlinkOn = true;
        if (_tabBar)
            _tabBar->setBlinkOn(true);
        _tabBlinkTimer->start();
    }
    updatePermissionHighlights();
}

//----------------------------------------------

QList<Worker *> MainWindow::pendingConfirmationWorkers() const
{
    QList<Worker *> list;
    if (!_workers)
        return list;
    foreach (Worker *worker, _workers->workers())
    {
        if (!worker)
            continue;
        const WorkerState state = worker->state();
        if (state == WorkerStateWaitingApproval
            || state == WorkerStateWaitingContinuation)
            list.append(worker);
    }
    return list;
}

//----------------------------------------------

void MainWindow::cycleConfirmation(int delta)
{
    const QList<Worker *> list = pendingConfirmationWorkers();
    if (list.isEmpty())
        return;

    int current = -1;
    QWidget *page = _tabs ? _tabs->currentWidget() : 0;
    for (int i = 0; i < list.size(); ++i)
    {
        ChatSession *session = list.at(i)->session();
        if (session && session->widget() == page)
            current = i;
    }

    int next = 0;
    if (current < 0)
        next = (delta >= 0) ? 0 : list.size() - 1;
    else
        next = (current + delta + list.size() * 8) % list.size();
    focusWorkerSession(list.at(next));
}

//----------------------------------------------

void MainWindow::updatePermissionHighlights()
{
    QList<int> pending;
    const QList<Worker *> workers = pendingConfirmationWorkers();
    if (_tabs)
    {
        foreach (Worker *worker, workers)
        {
            if (!worker || !worker->session() || !worker->session()->widget())
                continue;
            const int index = _tabs->indexOf(worker->session()->widget());
            if (index >= 0)
                pending.append(index);
        }
    }
    if (_tabBar)
        _tabBar->setPermissionIndexes(pending);
    const bool have = !workers.isEmpty();
    if (_prevConfirmAction)
        _prevConfirmAction->setEnabled(have);
    if (_nextConfirmAction)
        _nextConfirmAction->setEnabled(have);
}

//----------------------------------------------

bool MainWindow::anyWorkActive() const
{
    if (anySessionBusy())
        return true;
    if (!_workers)
        return false;
    foreach (Worker *worker, _workers->workers())
    {
        if (!worker)
            continue;
        const WorkerState state = worker->state();
        if (state == WorkerStateRunning
            || state == WorkerStateQueued
            || state == WorkerStateWaitingApproval
            || state == WorkerStateWaitingChildren
            || state == WorkerStateWaitingContinuation)
            return true;
    }
    return false;
}

//----------------------------------------------

void MainWindow::setAllStopEnabled(bool enabled)
{
    foreach (ChatSession *session, _sessions)
    {
        if (session && session->widget())
            session->widget()->setStopEnabled(enabled);
    }
}

//----------------------------------------------

bool MainWindow::anySessionBusy() const
{
    foreach (ChatSession *session, _sessions)
    {
        if (session->agent() && session->agent()->isBusy())
            return true;
    }
    return false;
}

//----------------------------------------------

void MainWindow::applyInspectToAllSessions()
{
    const bool requests = _inspectRequestsCheck && _inspectRequestsCheck->isChecked();
    const bool responses = _inspectResponsesCheck && _inspectResponsesCheck->isChecked();
    foreach (ChatSession *session, _sessions)
    {
        if (session->agent())
            session->agent()->setInspectIo(requests, responses);
    }
}

//----------------------------------------------

static bool validBranchName(const QString &name)
{
    if (name.isEmpty() || name.startsWith(QLatin1Char('-')) || name.endsWith(QLatin1Char('.'))
        || name.endsWith(QLatin1Char('/')) || name.endsWith(QString::fromUtf8(".lock")))
        return false;
    if (name.contains(QString::fromUtf8("..")) || name.contains(QString::fromUtf8("@{"))
        || name.contains(QString::fromUtf8("//")))
        return false;
    for (int i = 0; i < name.size(); ++i)
    {
        const QChar c = name.at(i);
        if (c.isSpace() || c == QLatin1Char('~') || c == QLatin1Char('^')
            || c == QLatin1Char(':') || c == QLatin1Char('?') || c == QLatin1Char('*')
            || c == QLatin1Char('[') || c == QLatin1Char('\\') || c.unicode() < 32)
            return false;
    }
    return true;
}

//----------------------------------------------

static bool nothingToCommit(const QString &text)
{
    const QString low = text.toLower();
    return low.contains(QString::fromUtf8("nothing to commit"))
           || low.contains(QString::fromUtf8("nothing added to commit"))
           || low.contains(QString::fromUtf8("no changes added to commit"))
           || low.contains(QString::fromUtf8("нечего фиксировать"))
           || low.contains(QString::fromUtf8("working tree clean"));
}

//----------------------------------------------

static bool pushNeedsUpstream(const QString &text)
{
    const QString low = text.toLower();
    return low.contains(QString::fromUtf8("no upstream"))
           || low.contains(QString::fromUtf8("set-upstream"))
           || low.contains(QString::fromUtf8("has no upstream"));
}

//----------------------------------------------

QString MainWindow::projectRootPath() const
{
    if (!hasOpenProject() || !projectWorkspace())
        return QString();
    return projectWorkspace()->root();
}

//----------------------------------------------

void MainWindow::refreshVersionControl()
{
    const QString root = projectRootPath();
    const bool repo = VcsRepo::isRepository(root);
    QString branch;
    if (repo)
    {
        branch = VcsRepo::currentBranch(root);
        if (branch.isEmpty())
            branch = QString::fromUtf8("HEAD");
    }
    if (_composerBar)
        _composerBar->setVersionControl(repo, branch, repo && !_vcsBusy);
    const bool canAct = repo && !_vcsBusy;
    if (_vcsCommitAction)
        _vcsCommitAction->setEnabled(canAct);
    if (_vcsPushAction)
        _vcsPushAction->setEnabled(canAct);
    if (_vcsPullAction)
        _vcsPullAction->setEnabled(canAct);
    if (_vcsNewBranchAction)
        _vcsNewBranchAction->setEnabled(canAct);
    if (_vcsSwitchBranchAction)
        _vcsSwitchBranchAction->setEnabled(canAct);
    if (_vcsAddAction)
        _vcsAddAction->setEnabled(!root.isEmpty() && !repo && !_vcsBusy);
}

//----------------------------------------------

void MainWindow::showVcsResult(bool ok, QString text, bool canceled)
{
    _vcsBusy = false;
    refreshVersionControl();
    if (canceled)
        return;
    QString shown = text.trimmed();
    if (shown.isEmpty())
        shown = ok ? tr("Done.") : tr("The Git command finished with an error.");

    QDialog dialog(this);
    dialog.setWindowTitle(tr("Version control"));
    dialog.resize(720, 480);
    QPlainTextEdit *view = new QPlainTextEdit(&dialog);
    view->setReadOnly(true);
    view->setLineWrapMode(QPlainTextEdit::NoWrap);
    view->setPlainText(shown);
    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    if (QPushButton *closeButton = buttons->button(QDialogButtonBox::Close))
        closeButton->setText(tr("Close"));
    connect(buttons, SIGNAL(rejected()), &dialog, SLOT(reject()));
    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    layout->addWidget(view, 1);
    layout->addWidget(buttons);
    dialog.exec();
}

//----------------------------------------------

bool MainWindow::askVcsText(QString title, QString label, QString okText, bool multiline,
                            QString *value)
{
    QDialog dialog(this);
    dialog.setWindowTitle(title);
    dialog.setMinimumWidth(420);
    QLabel *caption = new QLabel(label, &dialog);
    caption->setWordWrap(true);
    QPlainTextEdit *edit = new QPlainTextEdit(&dialog);
    QLineEdit *line = new QLineEdit(&dialog);
    edit->setVisible(multiline);
    line->setVisible(!multiline);
    if (multiline)
        edit->setMinimumHeight(90);
    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok
                                                     | QDialogButtonBox::Cancel, &dialog);
    QPushButton *ok = buttons->button(QDialogButtonBox::Ok);
    QPushButton *cancel = buttons->button(QDialogButtonBox::Cancel);
    if (ok)
    {
        ok->setText(okText);
        ok->setEnabled(false);
    }
    if (cancel)
        cancel->setText(tr("Cancel"));
    if (multiline && ok)
    {
        connect(edit, &QPlainTextEdit::textChanged, ok, [edit, ok]()
        {
            ok->setEnabled(!edit->toPlainText().trimmed().isEmpty());
        });
    }
    else if (ok)
    {
        connect(line, &QLineEdit::textChanged, ok, [line, ok]()
        {
            ok->setEnabled(!line->text().trimmed().isEmpty());
        });
    }
    connect(buttons, SIGNAL(accepted()), &dialog, SLOT(accept()));
    connect(buttons, SIGNAL(rejected()), &dialog, SLOT(reject()));
    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    layout->addWidget(caption);
    layout->addWidget(multiline ? static_cast<QWidget *>(edit) : static_cast<QWidget *>(line));
    layout->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted)
        return false;
    const QString text = multiline ? edit->toPlainText().trimmed() : line->text().trimmed();
    if (text.isEmpty())
        return false;
    if (value)
        *value = text;
    return true;
}

//----------------------------------------------

bool MainWindow::askVcsChoice(QString title, QString label, QString okText,
                              const QStringList &options, QString *value)
{
    QDialog dialog(this);
    dialog.setWindowTitle(title);
    dialog.setMinimumWidth(360);
    QLabel *caption = new QLabel(label, &dialog);
    QComboBox *combo = new QComboBox(&dialog);
    combo->addItems(options);
    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok
                                                     | QDialogButtonBox::Cancel, &dialog);
    QPushButton *ok = buttons->button(QDialogButtonBox::Ok);
    QPushButton *cancel = buttons->button(QDialogButtonBox::Cancel);
    if (ok)
    {
        ok->setText(okText);
        ok->setEnabled(!options.isEmpty());
    }
    if (cancel)
        cancel->setText(tr("Cancel"));
    connect(buttons, SIGNAL(accepted()), &dialog, SLOT(accept()));
    connect(buttons, SIGNAL(rejected()), &dialog, SLOT(reject()));
    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    layout->addWidget(caption);
    layout->addWidget(combo);
    layout->addWidget(buttons);
    if (dialog.exec() != QDialog::Accepted || combo->currentText().trimmed().isEmpty())
        return false;
    if (value)
        *value = combo->currentText().trimmed();
    return true;
}

//----------------------------------------------

void MainWindow::sltComposerVcsAction(QString actionId)
{
    if (actionId == QString::fromUtf8("commit"))
        sltVcsCommit();
    else if (actionId == QString::fromUtf8("push"))
        sltVcsPush();
    else if (actionId == QString::fromUtf8("pull"))
        sltVcsPull();
    else if (actionId == QString::fromUtf8("new_branch"))
        sltVcsNewBranch();
    else if (actionId == QString::fromUtf8("switch_branch"))
        sltVcsSwitchBranch();
}

//----------------------------------------------

void MainWindow::sltVcsCommit()
{
    if (_vcsBusy)
        return;
    const QString root = projectRootPath();
    if (root.isEmpty() || !VcsRepo::isRepository(root))
        return;
    QString message;
    if (!askVcsText(tr("Commit"),
                    tr("Changes to files that Git already tracks will be recorded. "
                       "New untracked files are not included in this commit."),
                    tr("Commit"), true, &message))
        return;
    _vcsBusy = true;
    refreshVersionControl();
    QString text;
    bool canceled = false;
    QTemporaryFile messageFile;
    messageFile.setAutoRemove(true);
    messageFile.setFileTemplate(QDir::tempPath()
                                + QString::fromUtf8("/unique-commit-XXXXXX.txt"));
    const QByteArray messageBytes = message.toUtf8() + '\n';
    if (!messageFile.open() || messageFile.write(messageBytes) != messageBytes.size())
    {
        _vcsBusy = false;
        refreshVersionControl();
        showVcsResult(false, tr("Failed to write the commit message."), false);
        return;
    }
    messageFile.flush();
    messageFile.close();
    QStringList commitArgs;
    commitArgs << QString::fromUtf8("-c") << QString::fromUtf8("i18n.commitEncoding=utf-8");
    commitArgs << QString::fromUtf8("-c") << QString::fromUtf8("status.showUntrackedFiles=no");
    commitArgs << QString::fromUtf8("commit") << QString::fromUtf8("-a") << QString::fromUtf8("-F");
    commitArgs << QDir::toNativeSeparators(messageFile.fileName());
    const bool ok = VcsRepo::run(this, root, commitArgs, QByteArray(), &text, &canceled);
    if (!ok && !canceled && nothingToCommit(text))
    {
        _vcsBusy = false;
        refreshVersionControl();
        QMessageBox box(QMessageBox::Information, tr("Commit"),
                        tr("Nothing to commit."), QMessageBox::Ok, this);
        if (QAbstractButton *button = box.button(QMessageBox::Ok))
            button->setText(tr("Close"));
        box.exec();
        return;
    }
    showVcsResult(ok, text, canceled);
}

//----------------------------------------------

void MainWindow::sltVcsPush()
{
    if (_vcsBusy)
        return;
    const QString root = projectRootPath();
    if (root.isEmpty() || !VcsRepo::isRepository(root))
        return;
    _vcsBusy = true;
    refreshVersionControl();
    QString text;
    bool canceled = false;
    QStringList args;
    args << QString::fromUtf8("push");
    bool ok = VcsRepo::run(this, root, args, QByteArray(), &text, &canceled);
    if (!ok && !canceled && pushNeedsUpstream(text))
    {
        QMessageBox box(QMessageBox::Question, tr("Version control"),
                        tr("The branch has no remote copy. Push it to origin and remember the link?"),
                        QMessageBox::Yes | QMessageBox::No, this);
        if (QAbstractButton *yes = box.button(QMessageBox::Yes))
            yes->setText(tr("Push to origin"));
        if (QAbstractButton *no = box.button(QMessageBox::No))
            no->setText(tr("Cancel"));
        if (box.exec() == QMessageBox::Yes)
        {
            QStringList upstream;
            upstream << QString::fromUtf8("push") << QString::fromUtf8("-u");
            upstream << QString::fromUtf8("origin") << QString::fromUtf8("HEAD");
            ok = VcsRepo::run(this, root, upstream, QByteArray(), &text, &canceled);
        }
        else
        {
            showVcsResult(false, text, false);
            return;
        }
    }
    showVcsResult(ok, text, canceled);
}

//----------------------------------------------

void MainWindow::sltVcsPull()
{
    if (_vcsBusy)
        return;
    const QString root = projectRootPath();
    if (root.isEmpty() || !VcsRepo::isRepository(root))
        return;
    _vcsBusy = true;
    refreshVersionControl();
    QString text;
    bool canceled = false;
    QStringList args;
    args << QString::fromUtf8("pull");
    const bool ok = VcsRepo::run(this, root, args, QByteArray(), &text, &canceled);
    showVcsResult(ok, text, canceled);
}

//----------------------------------------------

void MainWindow::sltVcsNewBranch()
{
    if (_vcsBusy)
        return;
    const QString root = projectRootPath();
    if (root.isEmpty() || !VcsRepo::isRepository(root))
        return;
    QString name;
    if (!askVcsText(tr("Create branch"), tr("Branch name:"), tr("Create"), false, &name))
        return;
    if (!validBranchName(name))
    {
        QMessageBox box(QMessageBox::Warning, tr("Create branch"),
                        tr("Invalid branch name."), QMessageBox::Ok, this);
        if (QAbstractButton *button = box.button(QMessageBox::Ok))
            button->setText(tr("Close"));
        box.exec();
        return;
    }
    _vcsBusy = true;
    refreshVersionControl();
    QString text;
    bool canceled = false;
    QStringList args;
    args << QString::fromUtf8("checkout") << QString::fromUtf8("-b") << name;
    const bool ok = VcsRepo::run(this, root, args, QByteArray(), &text, &canceled);
    showVcsResult(ok, text, canceled);
}

//----------------------------------------------

void MainWindow::sltVcsSwitchBranch()
{
    if (_vcsBusy)
        return;
    const QString root = projectRootPath();
    if (root.isEmpty() || !VcsRepo::isRepository(root))
        return;
    _vcsBusy = true;
    refreshVersionControl();
    QString text;
    bool canceled = false;
    QStringList branches = VcsRepo::localBranches(this, root, &text, &canceled);
    if (canceled || (branches.isEmpty() && !text.isEmpty()))
    {
        showVcsResult(false, text, canceled);
        return;
    }
    const QString current = VcsRepo::currentBranch(root);
    QStringList others;
    foreach (const QString &name, branches)
    {
        if (name != current)
            others << name;
    }
    _vcsBusy = false;
    refreshVersionControl();
    if (others.isEmpty())
    {
        QMessageBox box(QMessageBox::Information, tr("Switch branch"),
                        tr("No other branches."), QMessageBox::Ok, this);
        if (QAbstractButton *button = box.button(QMessageBox::Ok))
            button->setText(tr("Close"));
        box.exec();
        return;
    }
    QString chosen;
    if (!askVcsChoice(tr("Switch branch"), tr("Branch:"), tr("Switch"),
                     others, &chosen))
        return;
    _vcsBusy = true;
    refreshVersionControl();
    QStringList args;
    args << QString::fromUtf8("checkout") << chosen;
    const bool ok = VcsRepo::run(this, root, args, QByteArray(), &text, &canceled);
    showVcsResult(ok, text, canceled);
}

//----------------------------------------------

void MainWindow::sltVcsAdd()
{
    if (_vcsBusy)
        return;
    const QString root = projectRootPath();
    if (root.isEmpty() || VcsRepo::isRepository(root))
        return;
    QMessageBox box(QMessageBox::Question, tr("Add repository"),
                    tr("There is no repository in the project directory. Create a Git repository in this folder?"),
                    QMessageBox::Yes | QMessageBox::No, this);
    box.setDefaultButton(QMessageBox::No);
    if (QAbstractButton *yes = box.button(QMessageBox::Yes))
        yes->setText(tr("Add"));
    if (QAbstractButton *no = box.button(QMessageBox::No))
        no->setText(tr("Cancel"));
    if (box.exec() != QMessageBox::Yes)
        return;
    _vcsBusy = true;
    refreshVersionControl();
    QString text;
    bool canceled = false;
    QStringList args;
    args << QString::fromUtf8("init");
    const bool ok = VcsRepo::run(this, root, args, QByteArray(), &text, &canceled);
    showVcsResult(ok, text, canceled);
}

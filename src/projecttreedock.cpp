#include "projecttreedock.h"
//----------------------------------------------
#include "appsettings.h"
#include "docktitlebar.h"
#include "blitzprojects.h"
//----------------------------------------------
#include <QApplication>
#include <QClipboard>
#include <QColor>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include "projecttreemodel.h"
#include <QFileSystemWatcher>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPainter>
#include <QPalette>
#include <QPolygon>
#include <QProcess>
#include <QPushButton>
#include <QSet>
#include <QMetaObject>
#include <QSortFilterProxyModel>
#include <QStackedWidget>
#include <QStringList>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QStyleOptionViewItem>
#include <QThread>
#include <QTimer>
#include <QTreeView>
#include <QVBoxLayout>
#include <QUrl>
#include <QtGlobal>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

//----------------------------------------------

static const int kFlashMs = 2000;
static const int kMaxWatchDirs = 400;

//----------------------------------------------

static bool projectSkipDirName(QString name)
{
    const QString lower = name.toLower();
    return lower.startsWith(QString::fromUtf8("___project___"))
           || lower == QString::fromUtf8(".git")
           || lower == QString::fromUtf8(".svn")
           || lower == QString::fromUtf8(".hg")
           || lower == QString::fromUtf8(".vs")
           || lower == QString::fromUtf8(".idea")
           || lower == QString::fromUtf8(".vscode")
           || lower == QString::fromUtf8("node_modules")
           || lower == QString::fromUtf8("__pycache__")
           || lower == QString::fromUtf8(".cache")
           || lower == QString::fromUtf8("build")
           || lower == QString::fromUtf8("debug")
           || lower == QString::fromUtf8("release");
}

//----------------------------------------------

static bool projectRelIsNoisy(QString rel)
{
    rel.replace(QChar('\\'), QChar('/'));
    const QStringList parts = rel.split(QChar('/'), QString::SkipEmptyParts);
    for (int i = 0; i < parts.size(); ++i)
    {
        if (projectSkipDirName(parts.at(i)))
            return true;
    }
    return false;
}

//----------------------------------------------

class ProjectTreeWatchThread : public QThread
{
public:
    ProjectTreeWatchThread(QObject *receiver, QString root)
        : QThread(0)
        , _receiver(receiver)
        , _root(root)
        , _stopEvent(0)
        , _stop(0)
    {
        setPriority(QThread::LowPriority);
#ifdef Q_OS_WIN
        _stopEvent = CreateEventW(0, TRUE, FALSE, 0);
#endif
    }

    virtual ~ProjectTreeWatchThread()
    {
#ifdef Q_OS_WIN
        if (_stopEvent)
            CloseHandle(reinterpret_cast<HANDLE>(_stopEvent));
#endif
    }

    /** Wake the thread: waiting is on an event, not a blocking read. */
    void requestStop()
    {
        _stop = 1;
#ifdef Q_OS_WIN
        if (_stopEvent)
            SetEvent(reinterpret_cast<HANDLE>(_stopEvent));
#endif
    }

protected:
    virtual void run()
    {
#ifdef Q_OS_WIN
        if (!_stopEvent)
            return;
        const QString native = QDir::toNativeSeparators(_root);
        HANDLE dir = CreateFileW(
            reinterpret_cast<LPCWSTR>(native.utf16()),
            FILE_LIST_DIRECTORY,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            0,
            OPEN_EXISTING,
            FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED,
            0);
        if (dir == INVALID_HANDLE_VALUE)
            return;
        HANDLE ioEvent = CreateEventW(0, TRUE, FALSE, 0);
        if (!ioEvent)
        {
            CloseHandle(dir);
            return;
        }

        DWORD buffer[16384];
        while (!_stop)
        {
            OVERLAPPED ov;
            ZeroMemory(&ov, sizeof(ov));
            ov.hEvent = ioEvent;
            ResetEvent(ioEvent);
            const BOOL ok = ReadDirectoryChangesW(
                dir,
                buffer,
                sizeof(buffer),
                TRUE,
                FILE_NOTIFY_CHANGE_FILE_NAME
                    | FILE_NOTIFY_CHANGE_DIR_NAME
                    | FILE_NOTIFY_CHANGE_LAST_WRITE
                    | FILE_NOTIFY_CHANGE_SIZE
                    | FILE_NOTIFY_CHANGE_CREATION,
                0,
                &ov,
                0);
            if (!ok)
                break;

            HANDLE handles[2];
            handles[0] = ioEvent;
            handles[1] = reinterpret_cast<HANDLE>(_stopEvent);
            const DWORD waited = WaitForMultipleObjects(2, handles, FALSE, INFINITE);
            if (waited != WAIT_OBJECT_0)
            {
                CancelIo(dir);
                WaitForSingleObject(ioEvent, 1000);
                break;
            }
            DWORD bytes = 0;
            if (!GetOverlappedResult(dir, &ov, &bytes, FALSE))
                break;
            if (bytes == 0)
                continue;

            const char *raw = reinterpret_cast<const char *>(buffer);
            DWORD offset = 0;
            int posted = 0;
            while (offset < bytes)
            {
                const FILE_NOTIFY_INFORMATION *info =
                    reinterpret_cast<const FILE_NOTIFY_INFORMATION *>(raw + offset);
                const int nameChars = int(info->FileNameLength / sizeof(WCHAR));
                const QString rel = QString::fromWCharArray(info->FileName, nameChars);
                if (!projectRelIsNoisy(rel) && posted < 40)
                {
                    const QString abs = QDir::cleanPath(_root + QChar('/') + rel);
                    if (_receiver)
                    {
                        QMetaObject::invokeMethod(_receiver, "sltOsPathChanged",
                                                  Qt::QueuedConnection,
                                                  Q_ARG(QString, abs));
                    }
                    ++posted;
                }
                if (info->NextEntryOffset == 0)
                    break;
                offset += info->NextEntryOffset;
            }
        }
        CloseHandle(ioEvent);
        CloseHandle(dir);
#else
        Q_UNUSED(_receiver);
#endif
    }

private:
    QObject *_receiver;
    QString  _root;
    void    *_stopEvent;
    volatile int _stop;
};

//----------------------------------------------

/**
 * @brief Request posted into the watch worker thread.
 *
 * A plain QEvent: it can be sent with QCoreApplication::postEvent from the UI
 * thread and is handled in the thread the worker lives in, so no UI object is
 * touched there.
 */
class ProjectWatchRequest : public QEvent
{
public:
    enum Mode
    {
        AddMode = 0,
        ClearMode
    };

    static QEvent::Type eventType()
    {
        static QEvent::Type type =
            static_cast<QEvent::Type>(QEvent::registerEventType());
        return type;
    }

    ProjectWatchRequest(Mode mode, const QStringList &paths)
        : QEvent(eventType())
        , _mode(mode)
        , _paths(paths)
    {
    }

    Mode mode() const { return _mode; }
    QStringList paths() const { return _paths; }

private:
    Mode        _mode;
    QStringList _paths;
};

//----------------------------------------------

/**
 * @brief Directory watching performed in a worker thread.
 *
 * The object is created on the UI thread, then moved to its own QThread. The
 * QFileSystemWatcher is created in watcher(), i.e. after the move, and is
 * destroyed together with the object inside the worker thread: not a single
 * OS handle is opened or closed from the UI thread.
 *
 * The class deliberately has no Q_OBJECT: a new moc rule would need a qmake
 * run, and the build must stay valid without one. Requests arrive as posted
 * ProjectWatchRequest events (event() override), the result goes back through
 * a queued call of the receiver slot ProjectTreeDock::sltDirectoryChanged -
 * that call is the callback standing in for a signal.
 */
class ProjectWatchWorker : public QObject
{
public:
    explicit ProjectWatchWorker(QObject *receiver)
        : QObject(0)
        , _receiver(receiver)
        , _watcher(0)
    {
    }

    virtual ~ProjectWatchWorker()
    {
        // Runs on the worker thread: the watcher and its handles die here.
        delete _watcher;
        _watcher = 0;
        _watched.clear();
    }

    /** Create the watcher on the worker thread (called from QThread::started). */
    void startWatch()
    {
        // Safety net: if this is ever called from another thread, the watcher
        // is created lazily on the first request inside the worker thread
        // instead of getting the wrong thread affinity.
        if (thread() != QThread::currentThread())
            return;
        watcher();
    }

    /** Put one directory under observation; the cap is enforced here. */
    void addPath(QString path)
    {
        const QString clean = QDir::cleanPath(path.trimmed());
        if (clean.isEmpty() || _watched.contains(clean))
            return;
        if (_watched.size() >= kMaxWatchDirs)
            return;
        QFileSystemWatcher *w = watcher();
        if (!w)
            return;
        if (w->addPath(clean))
            _watched.insert(clean);
    }

    /** Stop observing everything: used on project switch and on shutdown. */
    void removeAll()
    {
        _watched.clear();
        if (!_watcher)
            return;
        const QStringList dirs = _watcher->directories();
        if (!dirs.isEmpty())
            _watcher->removePaths(dirs);
    }

protected:
    virtual bool event(QEvent *e)
    {
        if (e->type() == ProjectWatchRequest::eventType())
        {
            ProjectWatchRequest *req = static_cast<ProjectWatchRequest *>(e);
            if (req->mode() == ProjectWatchRequest::ClearMode)
            {
                removeAll();
                if (QThread *th = qobject_cast<QThread *>(thread()))
                    th->quit();
            }
            else
            {
                const QStringList paths = req->paths();
                for (int i = 0; i < paths.size(); ++i)
                    addPath(paths.at(i));
            }
            return true;
        }
        return QObject::event(e);
    }

private:
    QFileSystemWatcher *watcher()
    {
        if (_watcher)
            return _watcher;
        _watcher = new QFileSystemWatcher();
        connect(_watcher, &QFileSystemWatcher::directoryChanged,
                this, &ProjectWatchWorker::notifyPathChanged);
        return _watcher;
    }

    /** Callback replacing a signal: the receiver slot runs on the UI thread. */
    void notifyPathChanged(const QString &path)
    {
        if (!_receiver || path.isEmpty())
            return;
        QMetaObject::invokeMethod(_receiver, "sltDirectoryChanged",
                                  Qt::QueuedConnection,
                                  Q_ARG(QString, path));
    }

    QObject            *_receiver;
    QFileSystemWatcher *_watcher;
    QSet<QString>       _watched;
};

//----------------------------------------------

static void treeLog(const QString &line)
{
    QString base;
    if (AppSettings::instance())
        base = AppSettings::instance()->projectRoot();
    if (base.isEmpty())
        base = QDir::currentPath();
    QFile f(base + QString::fromUtf8("/___project___/tmp/load_timing.log"));
    if (!f.open(QIODevice::WriteOnly | QIODevice::Append))
        return;
    f.write(line.toUtf8());
    f.close();
}

static qint64 g_treePaintCalls = 0;
static qint64 g_treePaintMs = 0;
static qint64 g_treeFilterCalls = 0;
static qint64 g_treeLogFlip = 0;

static void treeTickCounters()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (g_treeLogFlip > 0 && now - g_treeLogFlip < 500)
        return;
    g_treeLogFlip = now;
    treeLog(QString::fromUtf8("tree paint calls=%1 ms=%2 filter=%3\n")
                .arg(g_treePaintCalls)
                .arg(g_treePaintMs)
                .arg(g_treeFilterCalls));
}

//----------------------------------------------

class ProjectNameFilter : public QSortFilterProxyModel
{
public:
    explicit ProjectNameFilter(QObject *parent = 0)
        : QSortFilterProxyModel(parent)
    {
    }

protected:
    virtual bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
    {
        ++g_treeFilterCalls;
        treeTickCounters();
        const QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
        const QString name = sourceModel()->data(index, Qt::DisplayRole).toString();
        if (name.startsWith(QString::fromUtf8("___project___"), Qt::CaseInsensitive))
            return false;
        return true;
    }

    virtual bool filterAcceptsColumn(int sourceColumn, const QModelIndex &) const
    {
        return sourceColumn == 0;
    }
};

//----------------------------------------------

class ProjectTreeView : public QTreeView
{
public:
    explicit ProjectTreeView(ProjectTreeDock *dock, QWidget *parent = 0)
        : QTreeView(parent)
        , _dock(dock)
    {
        setObjectName(QString::fromUtf8("projectTree"));
        setDragEnabled(true);
        setAcceptDrops(true);
        setDropIndicatorShown(true);
        setDragDropMode(QAbstractItemView::DragDrop);
        setDefaultDropAction(Qt::CopyAction);
        setDragDropOverwriteMode(false);
        setSelectionMode(QAbstractItemView::ExtendedSelection);
    }

protected:
    virtual void dragEnterEvent(QDragEnterEvent *event)
    {
        if (event && event->mimeData() && event->mimeData()->hasUrls())
        {
            event->setDropAction(Qt::CopyAction);
            event->accept();
            return;
        }
        event->ignore();
    }

    virtual void dragMoveEvent(QDragMoveEvent *event)
    {
        if (event && event->mimeData() && event->mimeData()->hasUrls())
        {
            event->setDropAction(Qt::CopyAction);
            event->accept();
            return;
        }
        event->ignore();
    }

    virtual void dropEvent(QDropEvent *event)
    {
        if (!_dock || !event || !event->mimeData() || !event->mimeData()->hasUrls())
        {
            if (event)
                event->ignore();
            return;
        }
        QStringList paths;
        foreach (const QUrl &url, event->mimeData()->urls())
        {
            const QString local = url.toLocalFile();
            if (!local.isEmpty())
                paths.append(local);
        }
        if (paths.isEmpty())
        {
            event->ignore();
            return;
        }
        const QModelIndex index = indexAt(event->pos());
        _dock->copyDroppedLocalFiles(paths, index);
        if (index.isValid())
            expand(index);
        event->setDropAction(Qt::CopyAction);
        event->accept();
    }

private:
    ProjectTreeDock *_dock;

protected:
    virtual void drawBranches(QPainter *painter, const QRect &rect,
                              const QModelIndex &index) const
    {
        if (!painter || !index.isValid() || !model())
            return;

        int depth = 0;
        QModelIndex parent = index.parent();
        const QModelIndex root = rootIndex();
        while (parent.isValid() && parent != root)
        {
            ++depth;
            parent = parent.parent();
        }

        const int indent = qMax(12, indentation());
        const QRect arrowRect(rect.x() + depth * indent, rect.y(), indent, rect.height());
        if (!model()->hasChildren(index))
            return;

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(Qt::NoPen);
        painter->setBrush(AppSettings::instance()->mutedTextColor());
        const int cx = arrowRect.center().x();
        const int cy = arrowRect.center().y();
        QPolygon tri;
        if (isExpanded(index))
        {
            tri << QPoint(cx - 5, cy - 3)
                << QPoint(cx + 5, cy - 3)
                << QPoint(cx, cy + 5);
        }
        else
        {
            tri << QPoint(cx - 3, cy - 6)
                << QPoint(cx + 5, cy)
                << QPoint(cx - 3, cy + 6);
        }
        painter->drawPolygon(tri);
        painter->restore();
    }
};

//----------------------------------------------

class ProjectTreeDelegate : public QStyledItemDelegate
{
public:
    ProjectTreeDelegate(ProjectTreeDock *dock, ProjectTreeModel *model,
                        QSortFilterProxyModel *proxy, QObject *parent)
        : QStyledItemDelegate(parent)
        , _dock(dock)
        , _model(model)
        , _proxy(proxy)
    {
    }

    QString filePath(const QModelIndex &index) const
    {
        if (!_model || !_proxy || !index.isValid())
            return QString();
        return _model->filePath(_proxy->mapToSource(index));
    }

    virtual void paint(QPainter *painter, const QStyleOptionViewItem &option,
                       const QModelIndex &index) const
    {
        const qint64 paintStart = QDateTime::currentMSecsSinceEpoch();
        QStyleOptionViewItem opt(option);
        initStyleOption(&opt, index);

        const qreal amount = _dock ? _dock->flashAmount(filePath(index)) : 0;
        if (amount > 0 && painter)
        {
            const QColor green(46, 160, 90);
            QColor base = opt.palette.color(QPalette::Base);
            if (opt.state & QStyle::State_Selected)
                base = AppSettings::instance()->selectionColor();
            const QColor mix(
                int(base.red()   + (green.red()   - base.red())   * amount),
                int(base.green() + (green.green() - base.green()) * amount),
                int(base.blue()  + (green.blue()  - base.blue())  * amount));
            painter->fillRect(option.rect, mix);
            opt.backgroundBrush = Qt::NoBrush;
            opt.state &= ~QStyle::State_Selected;
        }
        QStyledItemDelegate::paint(painter, opt, index);
        ++g_treePaintCalls;
        g_treePaintMs += QDateTime::currentMSecsSinceEpoch() - paintStart;
        treeTickCounters();
    }

private:
    ProjectTreeDock       *_dock;
    ProjectTreeModel      *_model;
    QSortFilterProxyModel *_proxy;
};

//----------------------------------------------

ProjectTreeDock::ProjectTreeDock(QWidget *parent)
    : QDockWidget(parent)
    , _model(new ProjectTreeModel(this))
    , _proxy(new ProjectNameFilter(this))
    , _contentHost(new DockContentHost(this))
    , _stack(new QStackedWidget(_contentHost))
    , _emptyLabel(new QLabel(_contentHost))
    , _tree(new ProjectTreeView(this, _contentHost))
    , _delegate(0)
    , _titleBar(new DockTitleBar(tr("Project"), this))
    , _osWatch(0)
    , _watchThread(0)
    , _watchWorker(0)
    , _flashTimer(new QTimer(this))
    , _ready(false)
{
    setWindowTitle(tr("Project"));
    setObjectName(QString::fromUtf8("projectDock"));
    DockPanel::configureFrame(this);
    setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
    setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
    _titleBar->setObjectName(QString::fromUtf8("projectDockTitleBar"));
    setTitleBarWidget(_titleBar);

    _contentHost->setObjectName(QString::fromUtf8("projectDockContent"));
    _contentHost->setAttribute(Qt::WA_StyledBackground, true);

    _emptyLabel->setAlignment(Qt::AlignCenter);
    _emptyLabel->setWordWrap(true);
    _emptyLabel->setText(tr("No project open"));
    _emptyLabel->setMargin(16);

    _proxy->setSourceModel(_model);
    _delegate = new ProjectTreeDelegate(this, _model, _proxy, _tree);
    _tree->setItemDelegate(_delegate);
    _tree->setHeaderHidden(true);
    _tree->setAnimated(false);
    _tree->setUniformRowHeights(true);
    _tree->setExpandsOnDoubleClick(true);
    _tree->setRootIsDecorated(true);
    _tree->setItemsExpandable(true);
    _tree->setIndentation(18);
    _tree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(_tree, SIGNAL(customContextMenuRequested(QPoint)),
            this, SLOT(sltContextMenu(QPoint)));
    connect(_tree, SIGNAL(doubleClicked(QModelIndex)),
            this, SLOT(sltDoubleClicked(QModelIndex)));
    connect(_tree, SIGNAL(expanded(QModelIndex)),
            this, SLOT(sltExpanded(QModelIndex)));
    _flashTimer->setInterval(40);
    connect(_flashTimer, SIGNAL(timeout()), this, SLOT(sltFlashTick()));

    _stack->addWidget(_emptyLabel);
    _stack->addWidget(_tree);
    QVBoxLayout *hostLay = _contentHost->contentLayout();


    hostLay->addWidget(_stack, 1);
    setWidget(_contentHost);
    showEmptyState();
    applyTheme();
}

//----------------------------------------------

ProjectTreeDock::~ProjectTreeDock()
{
    stopOsWatch();
}

//----------------------------------------------

void ProjectTreeDock::releaseFileModel()
{
    clearWatches();
    _root.clear();
    if (_tree)
    {
        _tree->setUpdatesEnabled(false);
        _tree->setRootIndex(QModelIndex());
        _tree->setModel(0);
        _tree->setUpdatesEnabled(true);
    }
    if (_model)
        _model->setRoot(QString());
    showEmptyState();
}

//----------------------------------------------

void ProjectTreeDock::setProjectRoot(QString path)
{
    const QString root = QDir::cleanPath(path.trimmed());
    // The same root and the tree is already bound: do not rebuild it,
    // or every call would restart file watching.
    if (!root.isEmpty() && normalizePath(root) == normalizePath(_root)
        && _tree && _tree->model() == _proxy && _osWatch)
        return;
    clearWatches();
    _root = root;
    if (root.isEmpty() || !QDir(root).exists())
    {
        showEmptyState();
        return;
    }

    const qint64 treeT0 = QDateTime::currentMSecsSinceEpoch();
    if (_tree)
        _tree->setUpdatesEnabled(false);
    // setRoot only starts the root listing on a worker thread and returns at
    // once: the project load must not wait for the file tree.
    const QModelIndex sourceRoot = _model->setRoot(root);
    const qint64 treeT1 = QDateTime::currentMSecsSinceEpoch();
    bindTreeModel();
    const qint64 treeT2 = QDateTime::currentMSecsSinceEpoch();
    if (sourceRoot.isValid() && _proxy)
    {
        const QModelIndex viewRoot = _proxy->mapFromSource(sourceRoot);
        if (viewRoot.isValid())
            _tree->setRootIndex(viewRoot);
    }
    const qint64 treeT3 = QDateTime::currentMSecsSinceEpoch();
    if (_tree)
    {
        _tree->setEnabled(true);
        _tree->setUpdatesEnabled(true);
    }
    const qint64 treeT4 = QDateTime::currentMSecsSinceEpoch();
    treeLog(QString::fromUtf8("tree setRoot=%1 bind=%2 rootIdx=%3 updates=%4 rows=%5\n")
                .arg(treeT1 - treeT0)
                .arg(treeT2 - treeT1)
                .arg(treeT3 - treeT2)
                .arg(treeT4 - treeT3)
                .arg(_proxy ? _proxy->rowCount() : -1));
    if (_stack)
        _stack->setCurrentWidget(_tree);
    refreshTitle();
    QTimer::singleShot(0, this, SLOT(sltStartWatch()));
}

//----------------------------------------------

void ProjectTreeDock::showEmptyState()
{
    _root.clear();
    if (_stack)
        _stack->setCurrentWidget(_emptyLabel);
    setDockTitle(tr("Project"));
}

//----------------------------------------------

void ProjectTreeDock::retranslateUi()
{
    if (_root.isEmpty())
    {
        setDockTitle(tr("Project"));
        if (_emptyLabel)
            _emptyLabel->setText(tr("No project open"));
    }
    else
        refreshTitle();
}

//----------------------------------------------

QString ProjectTreeDock::projectDisplayName() const
{
    if (_root.isEmpty())
        return QString();
    if (BlitzProjects::isBlitzRoot(_root))
        return BlitzProjects::nameForRoot(_root);
    const QString name = QDir(_root).dirName();
    return name.isEmpty() ? _root : name;
}

//----------------------------------------------

void ProjectTreeDock::refreshTitle()
{
    if (_root.isEmpty())
    {
        setDockTitle(tr("Project"));
        return;
    }
    setDockTitle(tr("Project — %1").arg(projectDisplayName()));
}

//----------------------------------------------

void ProjectTreeDock::bindTreeModel()
{
    if (!_tree || !_proxy)
        return;
    if (_tree->model() != _proxy)
        _tree->setModel(_proxy);
    if (_tree->header())
    {
        _tree->header()->setStretchLastSection(true);
        for (int c = 1; c < _model->columnCount(); ++c)
            _tree->hideColumn(c);
    }
}

//----------------------------------------------

qreal ProjectTreeDock::flashAmount(QString absPath) const
{
    const QString key = normalizePath(absPath);
    if (key.isEmpty())
        return 0;
    const qint64 until = _flashUntilMs.value(key, 0);
    if (until <= 0)
        return 0;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (now >= until)
        return 0;
    const qint64 start = until - kFlashMs;
    return qBound(0.0, 1.0 - qreal(now - start) / qreal(kFlashMs), 1.0);
}

//----------------------------------------------

QString ProjectTreeDock::normalizePath(QString path) const
{
    QString abs = QDir::cleanPath(path.trimmed());
    abs.replace(QChar('\\'), QChar('/'));
#ifdef Q_OS_WIN
    abs = abs.toLower();
#endif
    return abs;
}

//----------------------------------------------

bool ProjectTreeDock::skipDirName(QString name) const
{
    return projectSkipDirName(name);
}

//----------------------------------------------

bool ProjectTreeDock::isServicePath(QString path) const
{
    if (_root.isEmpty() || path.trimmed().isEmpty())
        return false;
    const QString clean = normalizePath(path);
    const QString store = normalizePath(_root + QString::fromUtf8("/___project___"));
    return clean == store || clean.startsWith(store + QString::fromUtf8("/"));
}

//----------------------------------------------

void ProjectTreeDock::clearWatches()
{
    _ready = false;
    _flashUntilMs.clear();
    if (_flashTimer)
        _flashTimer->stop();
    // The handles and the cap now live in the worker thread. stopOsWatch()
    // itself posts ClearMode (remove every path and quit), so a second post
    // here could race with the worker being deleted as the thread finishes.
    stopOsWatch();
}

//----------------------------------------------

void ProjectTreeDock::stopOsWatch()
{
    if (_osWatch)
    {
        ProjectTreeWatchThread *thread = _osWatch;
        _osWatch = 0;
        thread->requestStop();
        if (thread->wait(2000))
            delete thread;
        else
        {
            // The thread has not woken yet: do not kill it; let it delete itself.
            connect(thread, SIGNAL(finished()), thread, SLOT(deleteLater()));
        }
    }
    if (!_watchThread)
        return;
    QThread *thread = _watchThread;
    ProjectWatchWorker *worker = _watchWorker;
    _watchThread = 0;
    _watchWorker = 0;
    // While the thread is running its worker is alive; once the thread has
    // finished the worker was already deleted through finished -> deleteLater.
    if (worker && thread->isRunning())
    {
        // Drop the OS handles inside the worker thread, then leave the loop.
        QCoreApplication::postEvent(
            worker,
            new ProjectWatchRequest(ProjectWatchRequest::ClearMode, QStringList()));
    }
    if (thread->wait(3000))
        delete thread;
    else
    {
        // Never kill a thread that may still hold OS handles: it removes
        // itself when it finishes.
        connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    }
}

//----------------------------------------------

void ProjectTreeDock::startOsWatch()
{
    stopOsWatch();
    if (_root.isEmpty())
        return;
    // The file level watcher: ReadDirectoryChangesW over the project root in its own
    // low priority thread. Without it nothing calls sltOsPathChanged, so changed
    // files never flash in the tree.
    _osWatch = new ProjectTreeWatchThread(this, _root);
    _osWatch->start();
    // Directory watching gets its own thread. The worker is created here on the
    // UI thread, then moved: everything it creates afterwards (the watcher and
    // its handles) belongs to the worker thread.
    _watchThread = new QThread();
    _watchThread->setObjectName(QString::fromUtf8("projectWatchThread"));
    _watchWorker = new ProjectWatchWorker(this);
    _watchWorker->moveToThread(_watchThread);

    ProjectWatchWorker *worker = _watchWorker;
    connect(_watchThread, &QThread::started, worker, [worker]() {
        worker->startWatch();
    });
    connect(_watchThread, &QThread::finished, worker, &QObject::deleteLater);
    _watchThread->start();
}

//----------------------------------------------

void ProjectTreeDock::watchAddPaths(const QStringList &paths)
{
    if (paths.isEmpty())
        return;
    if (!_watchWorker || !_watchThread || !_watchThread->isRunning())
        return;
    QCoreApplication::postEvent(
        _watchWorker,
        new ProjectWatchRequest(ProjectWatchRequest::AddMode, paths));
}

//----------------------------------------------

void ProjectTreeDock::watchRemoveAll()
{
    if (!_watchWorker || !_watchThread || !_watchThread->isRunning())
        return;
    QCoreApplication::postEvent(
        _watchWorker,
        new ProjectWatchRequest(ProjectWatchRequest::ClearMode, QStringList()));
}

//----------------------------------------------

void ProjectTreeDock::sltOsPathChanged(const QString &path)
{
    if (!_ready)
        return;
    const QString clean = QDir::cleanPath(path);
    if (clean.contains(QString::fromUtf8("/___project___")))
        return;
    const QString name = QFileInfo(clean).fileName();
    if (skipDirName(name) && normalizePath(clean) != normalizePath(_root))
        return;
    startFlash(clean);
}

//----------------------------------------------

void ProjectTreeDock::sltStartWatch()
{
    if (_root.isEmpty())
        return;
    startOsWatch();
    addWatch(_root);
    _ready = true;
}

//----------------------------------------------

void ProjectTreeDock::sltExpanded(const QModelIndex &index)
{
    if (!_ready)
        return;
    const QString path = filePathForIndex(index);
    if (path.isEmpty() || !QFileInfo(path).isDir())
        return;
    addWatch(path);
}

//----------------------------------------------

void ProjectTreeDock::addWatch(QString dir)
{
    if (dir.isEmpty())
        return;
    const QString clean = QDir::cleanPath(dir);
    if (clean.contains(QString::fromUtf8("/___project___")))
        return;
    const QString name = QFileInfo(clean).fileName();
    if (skipDirName(name) && QDir::cleanPath(_root) != clean)
        return;
    // The request only travels to the worker thread: the watcher handles and
    // the kMaxWatchDirs cap are kept there. Nothing is created here.
    watchAddPaths(QStringList() << clean);
    // Directory contents are not listed here. Changes come from
    // the OS watcher (sltOsPathChanged) and from the watcher in the worker
    // thread (sltDirectoryChanged). The old walk with a QFileInfo per file cost
    // about 420 ms on a directory of 10,000 files and ran on every expand
    // of a tree node and on every directory change.
}

//----------------------------------------------

void ProjectTreeDock::startFlash(QString absPath)
{
    const QString key = normalizePath(absPath);
    if (key.isEmpty() || _root.isEmpty())
        return;
    const qint64 until = QDateTime::currentMSecsSinceEpoch() + kFlashMs;
    _flashUntilMs.insert(key, until);

    QString parent = QFileInfo(key).path();
    const QString root = normalizePath(_root);
    while (!parent.isEmpty() && parent != root && parent.startsWith(root))
    {
        _flashUntilMs.insert(parent, until);
        const QString up = QFileInfo(parent).path();
        if (up == parent)
            break;
        parent = up;
    }
    if (!root.isEmpty())
        _flashUntilMs.insert(root, until);

    if (_flashTimer && !_flashTimer->isActive())
        _flashTimer->start();
    refreshView();
}

//----------------------------------------------

void ProjectTreeDock::refreshView()
{
    if (_tree && _tree->viewport())
        _tree->viewport()->update();
}

//----------------------------------------------

void ProjectTreeDock::sltDirectoryChanged(const QString &path)
{
    if (!_ready)
        return;
    const QString clean = QDir::cleanPath(path);
    if (clean.contains(QString::fromUtf8("/___project___")))
        return;
    // The OS watcher names changed files with exact paths. Here it is enough
    // to highlight the directory itself, without listing its contents.
    startFlash(clean);
}

//----------------------------------------------

void ProjectTreeDock::sltFlashTick()
{
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    QList<QString> dead;
    for (QHash<QString, qint64>::const_iterator it = _flashUntilMs.constBegin();
         it != _flashUntilMs.constEnd(); ++it)
    {
        if (it.value() <= now)
            dead.append(it.key());
    }
    foreach (const QString &key, dead)
        _flashUntilMs.remove(key);
    refreshView();
    if (_flashUntilMs.isEmpty() && _flashTimer)
        _flashTimer->stop();
}

//----------------------------------------------

void ProjectTreeDock::applyTheme()
{
    AppSettings *s = AppSettings::instance();
    const QString panel = s->panelColor().name();
    const QString win = s->windowColor().name();
    const QString text = s->textColor().name();
    const QString border = s->borderColor().name();
    const QString muted = s->mutedTextColor().name();
    const QString select = s->selectionColor().name();
    const QString selectText = s->selectionTextColor().name();
    const QString selectedItemText = selectText;
    const QString hover = s->isLightTheme()
                          ? QColor(s->windowColor()).darker(104).name()
                          : QColor(s->panelColor()).lighter(118).name();

    setStyleSheet(QString::fromUtf8(
        "QDockWidget#projectDock {"
        "  background:transparent; border:none; }"
        ""
        ""
        ""));
    if (_contentHost)
        _contentHost->applyTheme(panel, border);

    if (_titleBar)
        _titleBar->applyTheme(panel, text, border, muted);

    if (_emptyLabel)
    {
        _emptyLabel->setStyleSheet(QString::fromUtf8(
            "QLabel { background:%1; color:%2; }")
                                       .arg(panel, muted));
    }
    if (!_tree)
        return;
    _tree->setStyleSheet(QString::fromUtf8(
        "QTreeView#projectTree { background:%1; color:%2; border:none; outline:none; }"
        "QTreeView#projectTree::item { color:%2; background:transparent;"
        "  padding:2px 4px; border-radius:6px; }"
        "QTreeView#projectTree::item:hover { background:%4; }"
        "QTreeView#projectTree::item:selected { background:%3; color:%5; }"
        "QTreeView#projectTree::branch { background:transparent; image:none; border-image:none; }")
                             .arg(panel, text, select, hover, selectedItemText));
    QPalette treePalette = _tree->palette();
    treePalette.setColor(QPalette::Highlight, s->selectionColor());
    treePalette.setColor(QPalette::HighlightedText, s->selectionTextColor());
    treePalette.setColor(QPalette::Inactive, QPalette::Highlight, s->selectionColor());
    treePalette.setColor(QPalette::Inactive, QPalette::HighlightedText,
                         s->selectionTextColor());
    _tree->setPalette(treePalette);
    if (_tree->viewport())
        _tree->viewport()->setPalette(treePalette);
    Q_UNUSED(win);
}

//----------------------------------------------

void ProjectTreeDock::setDockTitle(QString title)
{
    setWindowTitle(title);
    if (_titleBar)
        _titleBar->setTitle(title);
}

//----------------------------------------------

QString ProjectTreeDock::filePathForIndex(const QModelIndex &viewIndex) const
{
    if (!viewIndex.isValid() || !_model || !_proxy || !_tree || !_tree->model())
        return QString();
    const QModelIndex source = _proxy->mapToSource(viewIndex);
    return _model->filePath(source);
}

//----------------------------------------------

QString ProjectTreeDock::selectedPath() const
{
    return filePathForIndex(_tree->currentIndex());
}

//----------------------------------------------

void ProjectTreeDock::openPath(QString path)
{
    const QFileInfo info(path);
    if (!info.exists() || info.isDir())
        return;
    QDesktopServices::openUrl(QUrl::fromLocalFile(info.absoluteFilePath()));
}

//----------------------------------------------

void ProjectTreeDock::sltDoubleClicked(const QModelIndex &index)
{
    const QString path = filePathForIndex(index);
    const QFileInfo info(path);
    if (!info.exists() || info.isDir())
        return;
    openPath(path);
}

//----------------------------------------------

static bool sameLocalPath(const QString &left, const QString &right)
{
    QString a = QDir::cleanPath(left);
    QString b = QDir::cleanPath(right);
    a.replace(QChar('\\'), QChar('/'));
    b.replace(QChar('\\'), QChar('/'));
#ifdef Q_OS_WIN
    return a.compare(b, Qt::CaseInsensitive) == 0;
#else
    return a == b;
#endif
}

//----------------------------------------------

static bool pathIsInside(const QString &parentDir, const QString &childPath)
{
    QString parent = QDir::cleanPath(parentDir);
    QString child = QDir::cleanPath(childPath);
    parent.replace(QChar('\\'), QChar('/'));
    child.replace(QChar('\\'), QChar('/'));
    if (!parent.endsWith(QChar('/')))
        parent += QChar('/');
#ifdef Q_OS_WIN
    return child.startsWith(parent, Qt::CaseInsensitive);
#else
    return child.startsWith(parent);
#endif
}

//----------------------------------------------

/** 0 means ask, 1 means replace all, 2 means skip all, 3 means cancel. */
static int askReplaceFile(QWidget *parent, const QString &name, int *mode)
{
    if (!mode)
        return 2;
    if (*mode == 1 || *mode == 2 || *mode == 3)
        return *mode;
    QMessageBox box(parent);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle(ProjectTreeDock::tr("Copying"));
    box.setText(ProjectTreeDock::tr("«%1» already exists. Replace it?").arg(name));
    QPushButton *yes = box.addButton(ProjectTreeDock::tr("Replace"), QMessageBox::YesRole);
    QPushButton *all = box.addButton(ProjectTreeDock::tr("Replace all"), QMessageBox::YesRole);
    QPushButton *skip = box.addButton(ProjectTreeDock::tr("Skip"), QMessageBox::NoRole);
    QPushButton *cancel = box.addButton(ProjectTreeDock::tr("Cancel"), QMessageBox::RejectRole);
    box.setDefaultButton(skip);
    box.exec();
    if (box.clickedButton() == cancel)
    {
        *mode = 3;
        return 3;
    }
    if (box.clickedButton() == all)
    {
        *mode = 1;
        return 1;
    }
    if (box.clickedButton() == yes)
        return 1;
    Q_UNUSED(skip);
    return 2;
}

//----------------------------------------------

static bool copyEntryInto(QWidget *parent, const QString &source, const QString &destDir,
                          int *mode, QString *error)
{
    if (mode && *mode == 3)
        return false;
    const QFileInfo info(source);
    if (!info.exists())
    {
        if (error)
            *error = ProjectTreeDock::tr("Could not copy: %1").arg(source);
        return false;
    }
    const QString srcClean = QDir::cleanPath(info.absoluteFilePath());
    const QString dest = QDir::cleanPath(destDir + QChar('/') + info.fileName());
    if (sameLocalPath(srcClean, dest))
        return true;
    if (pathIsInside(srcClean, dest))
    {
        if (error && error->isEmpty())
            *error = ProjectTreeDock::tr("Cannot copy a directory into itself.");
        return false;
    }
    if (info.isDir())
    {
        if (QFileInfo(dest).exists() && !QFileInfo(dest).isDir())
        {
            const int choice = askReplaceFile(parent, info.fileName(), mode);
            if (choice == 3)
                return false;
            if (choice != 1)
                return true;
            if (!QFile::remove(dest))
            {
                if (error)
                    *error = ProjectTreeDock::tr("Could not copy: %1").arg(info.fileName());
                return false;
            }
        }
        if (!QDir().mkpath(dest))
        {
            if (error)
                *error = ProjectTreeDock::tr("Could not copy: %1").arg(dest);
            return false;
        }
        const QFileInfoList entries = QDir(srcClean).entryInfoList(
            QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
        foreach (const QFileInfo &entry, entries)
        {
            if (!copyEntryInto(parent, entry.absoluteFilePath(), dest, mode, error))
                return false;
        }
        return true;
    }
    if (QFileInfo(dest).exists())
    {
        const int choice = askReplaceFile(parent, info.fileName(), mode);
        if (choice == 3)
            return false;
        if (choice != 1)
            return true;
        if (QFileInfo(dest).isDir())
        {
            if (!QDir(dest).removeRecursively())
            {
                if (error)
                    *error = ProjectTreeDock::tr("Could not copy: %1").arg(info.fileName());
                return false;
            }
        }
        else if (!QFile::remove(dest))
        {
            if (error)
                *error = ProjectTreeDock::tr("Could not copy: %1").arg(info.fileName());
            return false;
        }
    }
    if (!QFile::copy(srcClean, dest))
    {
        if (error)
            *error = ProjectTreeDock::tr("Could not copy: %1").arg(info.fileName());
        return false;
    }
    return true;
}

//----------------------------------------------

QString ProjectTreeDock::dropDirectoryForIndex(const QModelIndex &index) const
{
    if (_root.isEmpty())
        return QString();
    const QString path = filePathForIndex(index);
    if (path.isEmpty())
        return _root;
    const QFileInfo info(path);
    if (!info.exists())
        return _root;
    if (info.isDir())
        return info.absoluteFilePath();
    return info.absolutePath();
}

//----------------------------------------------

void ProjectTreeDock::copyDroppedLocalFiles(const QStringList &absolutePaths,
                                           const QModelIndex &target)
{
    if (_root.isEmpty() || absolutePaths.isEmpty())
        return;
    const QString destDir = dropDirectoryForIndex(target);
    if (destDir.isEmpty())
        return;
    if (isServicePath(destDir))
    {
        QMessageBox::information(this, tr("Copying"),
                                 tr("Cannot copy here."));
        return;
    }
    int mode = 0;
    QString error;
    foreach (const QString &path, absolutePaths)
    {
        if (mode == 3)
            break;
        if (path.trimmed().isEmpty() || isServicePath(path))
            continue;
        copyEntryInto(this, path, destDir, &mode, &error);
    }
    if (!error.isEmpty() && mode != 3)
        QMessageBox::warning(this, tr("Copying"), error);
}

//----------------------------------------------

void ProjectTreeDock::sltContextMenu(const QPoint &pos)
{
    const QModelIndex index = _tree->indexAt(pos);
    if (!index.isValid())
        return;

    _contextPath = filePathForIndex(index);
    const bool isDir = QFileInfo(_contextPath).isDir();

    QMenu menu(this);
    if (!isDir)
    {
        QAction *openAction = menu.addAction(tr("Open"));
        connect(openAction, SIGNAL(triggered()), this, SLOT(sltOpenFile()));
        menu.addSeparator();
    }

    QAction *revealAction = menu.addAction(tr("Show in Explorer"));
    connect(revealAction, SIGNAL(triggered()), this, SLOT(sltRevealInExplorer()));

    QAction *copyAction = menu.addAction(tr("Copy path"));
    connect(copyAction, SIGNAL(triggered()), this, SLOT(sltCopyPath()));

    const bool canDelete = normalizePath(_contextPath) != normalizePath(_root)
                           && !isServicePath(_contextPath);
    if (canDelete)
    {
        menu.addSeparator();
        QAction *deleteAction = menu.addAction(tr("Delete"));
        connect(deleteAction, SIGNAL(triggered()), this, SLOT(sltDeleteSelected()));
    }

    menu.addSeparator();
    emit customContextMenuRequested(&menu, _contextPath, isDir);

    if (!menu.isEmpty())
        menu.exec(_tree->viewport()->mapToGlobal(pos));
}

//----------------------------------------------

void ProjectTreeDock::sltDeleteSelected()
{
    if (_contextPath.isEmpty() || _root.isEmpty() || !_tree)
        return;
    QStringList paths;
    const QModelIndex current = _tree->currentIndex();
    const QModelIndexList selected = _tree->selectionModel()
                                     ? _tree->selectionModel()->selectedRows()
                                     : QModelIndexList();
    if (selected.size() > 1 && selected.contains(current))
    {
        foreach (const QModelIndex &index, selected)
        {
            const QString path = filePathForIndex(index);
            if (!path.isEmpty())
                paths.append(path);
        }
    }
    if (paths.isEmpty())
        paths.append(_contextPath);

    QStringList victims;
    foreach (const QString &path, paths)
    {
        if (normalizePath(path) == normalizePath(_root) || isServicePath(path))
            continue;
        bool nested = false;
        foreach (const QString &other, paths)
        {
            if (sameLocalPath(other, path))
                continue;
            if (pathIsInside(other, path))
            {
                nested = true;
                break;
            }
        }
        if (!nested)
            victims.append(path);
    }
    if (victims.isEmpty())
    {
        QMessageBox::information(this, tr("Deleting"),
                                 tr("Cannot delete the project root."));
        return;
    }

    QString question;
    if (victims.size() == 1)
    {
        const QString name = QFileInfo(victims.first()).fileName();
        if (QFileInfo(victims.first()).isDir())
            question = tr("Delete the directory «%1» and all of its contents?").arg(name);
        else
            question = tr("Delete «%1»?").arg(name);
    }
    else
        question = tr("Delete the selection (%1)?").arg(victims.size());

    QMessageBox box(this);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle(tr("Deleting"));
    box.setText(question);
    QPushButton *yes = box.addButton(tr("Delete"), QMessageBox::YesRole);
    QPushButton *no = box.addButton(tr("Cancel"), QMessageBox::RejectRole);
    box.setDefaultButton(no);
    box.exec();
    if (box.clickedButton() != yes)
        return;

    foreach (const QString &path, victims)
    {
        const QFileInfo info(path);
        bool ok = false;
        if (info.isDir())
            ok = QDir(path).removeRecursively();
        else
            ok = QFile::remove(path);
        if (!ok)
        {
            QMessageBox::warning(this, tr("Deleting"),
                                 tr("Could not delete: %1").arg(info.fileName()));
            return;
        }
    }
}

//----------------------------------------------

void ProjectTreeDock::sltOpenFile()
{
    openPath(_contextPath);
}

//----------------------------------------------

void ProjectTreeDock::sltRevealInExplorer()
{
    if (_contextPath.isEmpty())
        return;
    // Explorer needs an absolute path that still exists; a stale or root-only
    // path makes Windows pop up its own "cannot find" message box.
    const QFileInfo context(_contextPath);
    if (!context.exists())
    {
        qWarning("ProjectTreeDock: reveal skipped, path is gone: \"%s\"",
                 qPrintable(_contextPath));
        return;
    }
    const QString native = QDir::toNativeSeparators(context.absoluteFilePath());
#ifdef Q_OS_WIN
    QProcess::startDetached(QString::fromUtf8("explorer"),
                            QStringList()
                                << QString::fromUtf8("/select,") + native);
#else
    const QFileInfo info(native);
    const QString folder = info.isDir() ? info.absoluteFilePath() : info.absolutePath();
    QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
#endif
}

//----------------------------------------------

void ProjectTreeDock::sltCopyPath()
{
    if (_contextPath.isEmpty())
        return;
    QApplication::clipboard()->setText(QDir::toNativeSeparators(_contextPath));
}

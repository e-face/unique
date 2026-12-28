#include "projectcontext.h"
#include "appsettings.h"
#include "filechangestore.h"
#include "knowledgestore.h"
#include "projectworkspace.h"
#include "requesthistory.h"
//----------------------------------------------
#include <QDir>

//----------------------------------------------

ProjectContextNotifier::ProjectContextNotifier()
    : QObject(0)
{
}

//----------------------------------------------

static ProjectContext *g_activeContext = 0;

//----------------------------------------------

static QString cleanProjectRoot(const QString &root)
{
    const QString trimmed = root.trimmed();
    if (trimmed.isEmpty())
        return QString();
    return QDir::cleanPath(trimmed);
}

//----------------------------------------------

ProjectContext::ProjectContext(const QString &root, QObject *parent)
    : ProjectContext(root, parent, true)
{
}

//----------------------------------------------

ProjectContext::ProjectContext(const QString &root, QObject *parent, bool attachSettings)
    : QObject(parent)
    , _root(cleanProjectRoot(root))
    , _workspace(new ProjectWorkspace(this))
    , _knowledge(new KnowledgeStore(this))
    , _fileChanges(new FileChangeStore(this))
    , _requestHistory(0)
    , _settings()
    , _usage()
    , _stateLoaded(false)
{
    if (_workspace)
    {
        _workspace->setContext(this);
        _workspace->setRoot(_root);
    }
    if (_knowledge)
        _knowledge->setStoreDir(storeDir());
    if (_fileChanges)
        _fileChanges->setRoot(_root, true);
    _requestHistory = new RequestHistory(storeDir(), this);

    if (_fileChanges)
    {
        connect(_fileChanges, SIGNAL(changed()), this, SIGNAL(fileChangesChanged()));
        connect(_fileChanges, SIGNAL(loadProgress(int,int,QString)),
                this, SIGNAL(fileChangeLoadProgress(int,int,QString)));
    }
    if (_knowledge)
        connect(_knowledge, SIGNAL(indexChanged()),
                this, SIGNAL(knowledgeIndexChanged()));

    activate();
    if (attachSettings && !_root.isEmpty())
    {
        if (AppSettings *settings = AppSettings::instance())
            settings->setProjectRoot(_root);
    }
}

//----------------------------------------------

ProjectContext::~ProjectContext()
{
    if (g_activeContext == this)
    {
        g_activeContext = 0;
        emit notifier()->activeChanged(0);
    }
    disconnect(this, 0, 0, 0);
    delete _requestHistory;
    _requestHistory = 0;
}

//----------------------------------------------

ProjectContextNotifier *ProjectContext::notifier()
{
    static ProjectContextNotifier signaler;
    return &signaler;
}

//----------------------------------------------

ProjectContext *ProjectContext::active()
{
    return g_activeContext;
}

//----------------------------------------------

void ProjectContext::setActive(ProjectContext *context)
{
    if (g_activeContext == context)
        return;
    if (context)
    {
        context->activate();
        return;
    }
    if (g_activeContext)
    {
        if (AppSettings *settings = AppSettings::instance())
            settings->save();
        g_activeContext = 0;
        emit notifier()->activeChanged(0);
    }
}

//----------------------------------------------

ProjectContext *ProjectContext::open(const QString &root, QObject *parent)
{
    const QString clean = cleanProjectRoot(root);
    if (clean.isEmpty())
        return 0;
    ProjectContext *existing = g_activeContext;
    if (existing && existing->root() == clean)
        return existing;
    return new ProjectContext(clean, parent);
}

//----------------------------------------------

void ProjectContext::closeActive()
{
    ProjectContext *context = g_activeContext;
    if (context)
        delete context;
}

//----------------------------------------------

void ProjectContext::activate()
{
    if (g_activeContext == this)
        return;
    if (g_activeContext)
    {
        if (AppSettings *settings = AppSettings::instance())
            settings->save();
    }
    g_activeContext = this;
    emit notifier()->activeChanged(this);
    emit activated();
}

//----------------------------------------------

bool ProjectContext::isActive() const
{
    return g_activeContext == this;
}

//----------------------------------------------

bool ProjectContext::isOpen() const
{
    return !_root.isEmpty();
}

//----------------------------------------------

QString ProjectContext::root() const
{
    return _root;
}

//----------------------------------------------

QString ProjectContext::storeDirFor(const QString &root)
{
    const QString clean = cleanProjectRoot(root);
    if (clean.isEmpty())
        return QString();
    return clean + QString::fromUtf8("/___project___");
}

//----------------------------------------------

QString ProjectContext::storeDir() const
{
    return storeDirFor(_root);
}

//----------------------------------------------

QString ProjectContext::chatsDir() const
{
    const QString store = storeDir();
    return store.isEmpty() ? QString() : store + QString::fromUtf8("/chats");
}

//----------------------------------------------

QString ProjectContext::projectIniPath() const
{
    const QString store = storeDir();
    return store.isEmpty() ? QString() : store + QString::fromUtf8("/project.ini");
}

//----------------------------------------------

ProjectWorkspace *ProjectContext::workspace() const
{
    return _workspace;
}

//----------------------------------------------

KnowledgeStore *ProjectContext::knowledgeStore() const
{
    return _knowledge;
}

//----------------------------------------------

FileChangeStore *ProjectContext::fileChangeStore() const
{
    return _fileChanges;
}

//----------------------------------------------

RequestHistory *ProjectContext::requestHistory() const
{
    return _requestHistory;
}

//----------------------------------------------

WorkspaceSettings &ProjectContext::settings()
{
    return _settings;
}

//----------------------------------------------

const WorkspaceSettings &ProjectContext::settings() const
{
    return _settings;
}

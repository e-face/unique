#include "journalwidget.h"
//----------------------------------------------
#include "agent.h"
#include "appsettings.h"
#include "chatsession.h"
#include "markdownformatter.h"
//----------------------------------------------
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegExp>
#include <QSaveFile>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QtGlobal>
#include <QtMath>

//----------------------------------------------

static const int kJournalTextClip       = 16000;

static QString journalImageBase(const QString &storeDir)
{
    const QString store = storeDir.trimmed().isEmpty() ? ChatStore::storeDir() : storeDir;
    if (QFileInfo(store).fileName() == QString::fromUtf8("___project___"))
        return QFileInfo(store).absolutePath();
    return QString();
}
static const int kMaxPersistedEntries   = 100;
static const int kJournalPersistMs      = 500;
static const int kLiveRotateMs          = 3000;
static const int kLiveFadeMs            = 40;
/** Full brightness cycle from sharp to almost invisible and back to sharp, in milliseconds. */
static const int kLiveFadeCycleMs       = 2200;

//----------------------------------------------

JournalWidget::JournalWidget(QWidget *parent)
    : ConversationWidget(parent)
    , _storeDir()
    , _lastPermanentFromUser(false)
    , _loading(false)
    , _restoreIndex(0)
    , _restoreLastUser(-1)
    , _persistDirty(false)
    , _liveRotateTimer(0)
    , _liveFadeTimer(0)
    , _persistTimer(0)
    , _liveActionIndex(0)
    , _liveFadePhase(0.0)
    , _publishedFadeAlpha(-1)
    , _transientBody()
{
    setUserInputEnabled(false);
    setChatLiveActionVisible(true);

    _liveRotateTimer = new QTimer(this);
    _liveRotateTimer->setInterval(kLiveRotateMs);
    connect(_liveRotateTimer, SIGNAL(timeout()), this, SLOT(sltLiveActionRotate()));

    _liveFadeTimer = new QTimer(this);
    _liveFadeTimer->setInterval(kLiveFadeMs);
    connect(_liveFadeTimer, SIGNAL(timeout()), this, SLOT(sltLiveActionFade()));

    connect(this, SIGNAL(messageLinkActivated(QUrl)),
            this, SLOT(sltMessageLinkActivated(QUrl)));
}

//----------------------------------------------

void JournalWidget::resetUi()
{
    ConversationWidget::clearMessages();
    _transient = 0;
    _transientBody.clear();
    _lastPermanent = 0;
    _lastPermanentAuthor.clear();
    _lastPermanentFromUser = false;
    _renderedSignature.clear();
    _restoreIndex = 0;
    _restoreLastUser = -1;
    _agentActions.clear();
    _liveActions.clear();
    _liveActionIndex = 0;
    _liveFadePhase = 0.0;
    refreshLiveActionText();
}

//----------------------------------------------

void JournalWidget::clearMessages()
{
    _entries.clear();
    resetUi();
    schedulePersist();
}

//----------------------------------------------

void JournalWidget::setStoreDir(const QString &storeDir)
{
    _storeDir = QDir::cleanPath(storeDir.trimmed());
    if (storeDir.trimmed().isEmpty())
        _storeDir.clear();
}

//----------------------------------------------

bool JournalWidget::canPersist() const
{
    if (!_storeDir.trimmed().isEmpty())
        return true;
    return AppSettings::instance()->hasProjectSettings()
           && !ChatStore::storeDir().trimmed().isEmpty();
}

//----------------------------------------------

QString JournalWidget::persistPath() const
{
    const QString store = _storeDir.trimmed().isEmpty() ? ChatStore::storeDir() : _storeDir;
    return store + QString::fromUtf8("/journal.json");
}

//----------------------------------------------

void JournalWidget::schedulePersist()
{
    if (_loading || !canPersist())
        return;
    _persistDirty = true;
    if (!_persistTimer)
    {
        _persistTimer = new QTimer(this);
        _persistTimer->setSingleShot(true);
        connect(_persistTimer, SIGNAL(timeout()), this, SLOT(sltFlushPersist()));
    }
    _persistTimer->start(kJournalPersistMs);
}

//----------------------------------------------

void JournalWidget::flushPersist()
{
    if (_persistTimer)
        _persistTimer->stop();
    sltFlushPersist();
}

//----------------------------------------------

void JournalWidget::sltFlushPersist()
{
    if (!_persistDirty)
        return;
    _persistDirty = false;
    if (!canPersist())
        return;

    QJsonArray items;
    const int start = qMax(0, _entries.size() - kMaxPersistedEntries);
    for (int i = start; i < _entries.size(); ++i)
    {
        const JournalEntry &entry = _entries.at(i);
        QJsonObject object;
        object.insert(QString::fromUtf8("author"), entry.author);
        object.insert(QString::fromUtf8("text"), entry.text);
        object.insert(QString::fromUtf8("fromUser"), entry.fromUser);
        if (!entry.workerId.trimmed().isEmpty())
            object.insert(QString::fromUtf8("workerId"), entry.workerId);
        items.append(object);
    }
    QJsonObject root;
    root.insert(QString::fromUtf8("entries"), items);

    const QString path = persistPath();
    const QString dir = QFileInfo(path).absolutePath();
    if (!QDir().mkpath(dir))
        return;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    file.commit();
}

//----------------------------------------------

void JournalWidget::loadPersisted()
{
    _entries.clear();
    resetUi();
    _persistDirty = false;
    if (_persistTimer)
        _persistTimer->stop();
    if (!canPersist())
        return;

    QFile file(persistPath());
    if (!file.exists() || !file.open(QIODevice::ReadOnly))
        return;
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return;
    const QJsonArray items = document.object().value(QString::fromUtf8("entries")).toArray();
    const int start = qMax(0, items.size() - kMaxPersistedEntries);
    for (int i = start; i < items.size(); ++i)
    {
        const QJsonObject object = items.at(i).toObject();
        JournalEntry entry;
        entry.author = object.value(QString::fromUtf8("author")).toString();
        entry.text = object.value(QString::fromUtf8("text")).toString();
        entry.fromUser = object.value(QString::fromUtf8("fromUser")).toBool();
        entry.workerId = object.value(QString::fromUtf8("workerId")).toString();
        if (entry.text.trimmed().isEmpty() && entry.author.trimmed().isEmpty())
            continue;
        _entries.append(entry);
    }
    rebuildFromEntries();
}

//----------------------------------------------

void JournalWidget::rememberEntry(const QString &author, const QString &text, bool fromUser,
                                  const QString &workerId)
{
    if (_loading)
        return;
    JournalEntry entry;
    entry.author = author;
    entry.text = text;
    entry.fromUser = fromUser;
    entry.workerId = workerId.trimmed();
    _entries.append(entry);
    while (_entries.size() > kMaxPersistedEntries)
        _entries.removeFirst();
    schedulePersist();
}

//----------------------------------------------

#include <QDateTime>

void JournalWidget::rebuildFromEntries()
{
    // A full rebuild destroys and re-creates every entry widget, so it runs only
    // when the entry list really changed: an identical list keeps the widgets.
    QString signature;
    for (int i = 0; i < _entries.size(); ++i)
        signature += _entries.at(i).author + QLatin1Char('\x1f')
                     + _entries.at(i).text + QLatin1Char('\x1e');
    // The signature is per widget: two projects never compare their feeds, and
    // resetUi() clears it when the bubbles are gone, so a reload always draws.
    if (signature == _renderedSignature && !_entries.isEmpty())
        return;

    static int s_rebuilds = 0;
    static qint64 s_windowStart = 0;
    static qint64 s_lastMs = 0;
    const qint64 started = QDateTime::currentMSecsSinceEpoch();
    const QList<JournalEntry> keep = _entries;
    int lastUser = -1;
    for (int i = 0; i < keep.size(); ++i)
    {
        if (keep.at(i).fromUser)
            lastUser = i;
    }
    resetUi();
    _renderedSignature = signature;
    _loading = true;
    _restoreIndex = 0;
    _restoreLastUser = lastUser;
    foreach (const JournalEntry &entry, keep)
        addPermanent(entry.author, entry.text, entry.fromUser, entry.workerId);
    _restoreIndex = 0;
    _restoreLastUser = -1;
    _entries = keep;
    _loading = false;

    s_lastMs = QDateTime::currentMSecsSinceEpoch() - started;
    ++s_rebuilds;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (s_windowStart == 0)
        s_windowStart = now;
    else if (now - s_windowStart >= 5000)
    {
        qDebug("journal rebuilds %d in %.1f s, entries %d, last %lld ms",
               s_rebuilds, (now - s_windowStart) / 1000.0, _entries.size(),
               static_cast<long long>(s_lastMs));
        s_rebuilds = 0;
        s_windowStart = now;
    }
}

 //----------------------------------------------

void JournalWidget::attachAgent(Agent *agent, QString label, QString workerId)
{
    if (!agent)
        return;
    if (_labels.contains(agent))
    {
        _labels[agent] = label;
        if (!workerId.trimmed().isEmpty())
            _workerIds[agent] = workerId.trimmed();
        return;
    }
    _labels.insert(agent, label);
    if (!workerId.trimmed().isEmpty())
        _workerIds.insert(agent, workerId.trimmed());
    connect(agent, SIGNAL(userMessage(QString)),
            this, SLOT(sltJournalUser(QString)));
    connect(agent, SIGNAL(assistantMessage(QString)),
            this, SLOT(sltJournalAssistant(QString)));
    // The report of finish_task/complete_task never travels as a plain assistant
    // message: its reply text is suppressed and the report goes out as
    // reportMessage. Without this connect no worker report reaches the journal.
    connect(agent, SIGNAL(reportMessage(QString)),
            this, SLOT(sltJournalAssistant(QString)));
    connect(agent, SIGNAL(assistantRetracted(QString)),
            this, SLOT(sltJournalRetracted(QString)));
    connect(agent, SIGNAL(toolCallStarted(QString,QString,QString)),
            this, SLOT(sltToolCallStarted(QString,QString)));
    connect(agent, SIGNAL(toolCallFinished(QString,QString,bool)),
            this, SLOT(sltToolCallFinished(QString,QString,bool)));
    connect(agent, SIGNAL(busyChanged(bool)),
            this, SLOT(sltJournalBusyChanged(bool)));
    connect(agent, SIGNAL(compactingChanged(bool)),
            this, SLOT(sltJournalCompactingChanged(bool)));
    connect(agent, SIGNAL(notice(QString)),
            this, SLOT(sltJournalNotice(QString)));
    connect(agent, SIGNAL(forwardedContext(QString)),
            this, SLOT(sltJournalForwarded(QString)));
    connect(agent, SIGNAL(failed(QString)),
            this, SLOT(sltJournalFailed(QString)));
    connect(agent, SIGNAL(destroyed(QObject*)),
            this, SLOT(sltAgentDestroyed(QObject*)));

    if (agent->isBusy())
        setAgentLiveAction(agent, tr("Thinking . . ."));
}

//----------------------------------------------

void JournalWidget::detachAgent(Agent *agent)
{
    if (!agent)
        return;
    if (!_labels.contains(agent))
        return;
    disconnect(agent, 0, this, 0);
    _labels.remove(agent);
    _workerIds.remove(agent);
    _pendingToolArgs.remove(agent);
    clearAgentLiveAction(agent);
}

//----------------------------------------------

void JournalWidget::setAgentLabel(Agent *agent, QString label)
{
    if (agent && _labels.contains(agent))
        _labels[agent] = label;
}

//----------------------------------------------

void JournalWidget::sltAgentDestroyed(QObject *object)
{
    _labels.remove(object);
    _workerIds.remove(object);
    _pendingToolArgs.remove(object);
    clearAgentLiveAction(object);
}

//----------------------------------------------

QString JournalWidget::labelFor(QObject *sender) const
{
    const QString label = _labels.value(sender);
    if (label.isEmpty())
        return tr("Chat");
    return label;
}

//----------------------------------------------

QString JournalWidget::workerIdFor(QObject *sender) const
{
    return _workerIds.value(sender);
}

//----------------------------------------------

QString JournalWidget::workerChatUrl(const QString &workerId)
{
    const QString id = workerId.trimmed();
    if (id.isEmpty())
        return QString();
    return QString::fromUtf8("unique-worker:%1").arg(id);
}

//----------------------------------------------

QString JournalWidget::workerIdFromUrl(const QUrl &url)
{
    if (url.scheme() != QString::fromUtf8("unique-worker"))
        return QString();
    QString id = url.path();
    if (id.startsWith(QChar('/')))
        id = id.mid(1);
    if (id.isEmpty())
    {
        const QString s = url.toString();
        const int colon = s.indexOf(QChar(':'));
        if (colon >= 0)
            id = s.mid(colon + 1);
    }
    if (id.startsWith(QString::fromUtf8("//")))
        id = id.mid(2);
    return id.trimmed();
}

//----------------------------------------------

void JournalWidget::bindTitleLink(QWidget *bubble, const QString &workerId)
{
    ChatMessageFrame *frame = qobject_cast<ChatMessageFrame *>(bubble);
    if (!frame)
        return;
    const QString url = workerChatUrl(workerId);
    if (!url.isEmpty())
        frame->setTitleLink(url);
}

//----------------------------------------------

void JournalWidget::sltMessageLinkActivated(const QUrl &url)
{
    const QString id = workerIdFromUrl(url);
    if (!id.isEmpty())
        emit workerChatRequested(id);
}

//----------------------------------------------

QString JournalWidget::caption(const QString &author, const QString &title)
{
    const QString who = author.trimmed();
    const QString what = title.trimmed();
    if (who.isEmpty())
        return what;
    if (what.isEmpty())
        return who;
    return QString::fromUtf8("%1 \xC2\xB7 %2").arg(who, what);
}

//----------------------------------------------

QString JournalWidget::actionTitleForTool(const QString &name)
{
    const QString n = name.trimmed();
    if (n == QString::fromUtf8("read_file"))
        return JournalWidget::tr("reading file");
    if (n == QString::fromUtf8("write_file") || n == QString::fromUtf8("create_file"))
        return JournalWidget::tr("writing file");
    if (n == QString::fromUtf8("replace_in_file"))
        return JournalWidget::tr("replacing in file");
    if (n == QString::fromUtf8("delete_file") || n == QString::fromUtf8("rename_file"))
        return JournalWidget::tr("file");
    if (n == QString::fromUtf8("list_dir") || n == QString::fromUtf8("list_directory"))
        return JournalWidget::tr("listing directory");
    if (n == QString::fromUtf8("search_files"))
        return JournalWidget::tr("searching the project");
    if (n == QString::fromUtf8("find_in_files"))
        return JournalWidget::tr("searching in files");
    if (n == QString::fromUtf8("web_search"))
        return JournalWidget::tr("web search");
    if (n == QString::fromUtf8("read_page"))
        return JournalWidget::tr("reading page");
    if (n == QString::fromUtf8("read_pdf"))
        return JournalWidget::tr("PDF text");
    if (n == QString::fromUtf8("pdf_page_image"))
        return JournalWidget::tr("PDF page image");
    if (n == QString::fromUtf8("run_command"))
        return JournalWidget::tr("command");
    if (n == QString::fromUtf8("complete_task"))
        return JournalWidget::tr("completing task");
    if (n == QString::fromUtf8("plan_work"))
        return JournalWidget::tr("plan");
    if (n == QString::fromUtf8("ask_user"))
        return JournalWidget::tr("clarification");
    if (n == QString::fromUtf8("list_tools"))
        return JournalWidget::tr("listing tools");
    if (n == QString::fromUtf8("list_worker_presets"))
        return JournalWidget::tr("listing workers");
    if (n == QString::fromUtf8("spawn_worker") || n == QString::fromUtf8("create_worker")
        || n == QString::fromUtf8("delegate_task"))
        return JournalWidget::tr("delegation");
    if (n == QString::fromUtf8("group_speak"))
        return JournalWidget::tr("group message");
    if (n.isEmpty())
        return JournalWidget::tr("function");
    return n;
}

//----------------------------------------------

QString JournalWidget::toolArgsExcerpt(const QString &name, const QString &arguments)
{
    const QJsonDocument doc = QJsonDocument::fromJson(arguments.toUtf8());
    if (!doc.isObject())
    {
        QString raw = arguments.trimmed();
        raw.replace(QChar('\n'), QChar(' '));
        raw.replace(QChar('\r'), QChar(' '));
        return raw;
    }
    const QJsonObject o = doc.object();
    const QString n = name.trimmed();
    QString excerpt;
    if (n == QString::fromUtf8("run_command"))
    {
        const QJsonArray cmds = o.value(QString::fromUtf8("commands")).toArray();
        if (!cmds.isEmpty())
            excerpt = cmds.at(0).toString();
        if (excerpt.isEmpty())
            excerpt = o.value(QString::fromUtf8("command")).toString();
    }
    else if (n == QString::fromUtf8("replace_in_file"))
    {
        excerpt = o.value(QString::fromUtf8("path")).toString();
        const QString oldText = o.value(QString::fromUtf8("old")).toString();
        if (!oldText.isEmpty())
        {
            if (!excerpt.isEmpty())
                excerpt += QString::fromUtf8(": ");
            excerpt += oldText;
        }
    }
    else if (n == QString::fromUtf8("search_files") || n == QString::fromUtf8("find_in_files"))
    {
        excerpt = o.value(QString::fromUtf8("pattern")).toString();
        if (excerpt.isEmpty())
        {
            const QJsonArray patterns = o.value(QString::fromUtf8("patterns")).toArray();
            if (!patterns.isEmpty())
                excerpt = patterns.at(0).toString();
        }
    }
    else if (n == QString::fromUtf8("read_page"))
    {
        excerpt = o.value(QString::fromUtf8("url")).toString();
        if (excerpt.isEmpty())
        {
            const QJsonArray urls = o.value(QString::fromUtf8("urls")).toArray();
            if (!urls.isEmpty())
            {
                excerpt = urls.at(0).toString();
                if (urls.size() > 1)
                    excerpt += QString::fromUtf8(" (+%1)").arg(urls.size() - 1);
            }
        }
    }
    else if (n == QString::fromUtf8("web_search"))
    {
        excerpt = o.value(QString::fromUtf8("engine")).toString();
        const QString query = o.value(QString::fromUtf8("query")).toString();
        if (!query.isEmpty())
        {
            if (!excerpt.isEmpty())
                excerpt += QString::fromUtf8(": ");
            excerpt += query;
        }
    }
    else if (n == QString::fromUtf8("pdf_page_image"))
    {
        excerpt = o.value(QString::fromUtf8("path")).toString();
        const QString pages = o.value(QString::fromUtf8("pages")).toString();
        const int dpi = o.value(QString::fromUtf8("dpi")).toInt();
        if (dpi > 0)
            excerpt += QString::fromUtf8(" %1 dpi").arg(dpi);
        if (!pages.isEmpty())
            excerpt += QString::fromUtf8(" p.%1").arg(pages);
    }
    else if (n == QString::fromUtf8("read_pdf"))
    {
        excerpt = o.value(QString::fromUtf8("path")).toString();
        if (excerpt.isEmpty())
            excerpt = o.value(QString::fromUtf8("url")).toString();
    }
    else if (n == QString::fromUtf8("read_file") || n == QString::fromUtf8("write_file")
             || n == QString::fromUtf8("create_file") || n == QString::fromUtf8("delete_file")
             || n == QString::fromUtf8("rename_file")
             || n == QString::fromUtf8("list_directory") || n == QString::fromUtf8("list_dir"))
    {
        const QJsonArray paths = o.value(QString::fromUtf8("paths")).toArray();
        if (!paths.isEmpty())
            excerpt = paths.at(0).toString();
        if (excerpt.isEmpty())
        {
            const QJsonArray files = o.value(QString::fromUtf8("files")).toArray();
            if (!files.isEmpty() && files.at(0).isObject())
                excerpt = files.at(0).toObject().value(QString::fromUtf8("path")).toString();
        }
        if (excerpt.isEmpty())
            excerpt = o.value(QString::fromUtf8("path")).toString();
    }
    else if (n == QString::fromUtf8("delegate_task") || n == QString::fromUtf8("spawn_worker"))
    {
        excerpt = o.value(QString::fromUtf8("task")).toString();
        if (excerpt.isEmpty())
            excerpt = o.value(QString::fromUtf8("instruction")).toString();
    }
    else if (n == QString::fromUtf8("group_speak"))
    {
        excerpt = o.value(QString::fromUtf8("message")).toString();
    }
    else if (n == QString::fromUtf8("complete_task"))
    {
        excerpt = o.value(QString::fromUtf8("result")).toString();
    }
    else if (n == QString::fromUtf8("plan_work"))
    {
        excerpt = o.value(QString::fromUtf8("title")).toString();
    }
    else if (n == QString::fromUtf8("ask_user"))
    {
        excerpt = o.value(QString::fromUtf8("question")).toString();
    }
    excerpt = excerpt.trimmed();
    excerpt.replace(QChar('\n'), QChar(' '));
    excerpt.replace(QChar('\r'), QChar(' '));
    while (excerpt.contains(QString::fromUtf8("  ")))
        excerpt.replace(QString::fromUtf8("  "), QString::fromUtf8(" "));
    return excerpt;
}

//----------------------------------------------

QString JournalWidget::friendlyIngressBody(const QString &text, int ingress)
{
    QString t = text.trimmed();
    if (ingress == AgentUserIngressGroup)
    {
        if (t.startsWith(QString::fromUtf8("[Your turn as narrator]")))
            return JournalWidget::tr("Turn in the group discussion");
        if (t.startsWith(QString::fromUtf8("[Group VOTE required]")))
            return JournalWidget::tr("Vote in the group");
        if (t.startsWith(QString::fromUtf8("[Group dialogue DONE]")))
            return JournalWidget::tr("The group reached a decision");
        if (t.startsWith(QString::fromUtf8("[Waiting]"))
            || t.startsWith(QString::fromUtf8("[Waiting for other votes]")))
            return JournalWidget::tr("Waiting for a turn in the group");
    }
    if (t.startsWith(QString::fromUtf8("Follow-up from your parent worker.")))
    {
        const int sep = t.indexOf(QString::fromUtf8("\n\n"));
        if (sep >= 0)
            t = t.mid(sep + 2).trimmed();
    }
    if (t.contains(QString::fromUtf8("CONTEXT HANDOFF")))
    {
        const QString marker = QString::fromUtf8("--- your assignment ---");
        const int at = t.indexOf(marker);
        if (at >= 0)
            t = t.mid(at + marker.size()).trimmed();
    }
    if (t.size() > 600)
        t = t.left(597) + QString::fromUtf8("...");
    return t;
}

//----------------------------------------------

static QString shortNameFromLabel(const QString &label)
{
    QString name = label.trimmed();
    const int dot = name.indexOf(QString::fromUtf8(" \xC2\xB7 "));
    if (dot > 0)
        return name.left(dot).trimmed();
    const QString toolPrefix = JournalWidget::tr("Tool: ");
    const QString toolPrefixRu = QString::fromUtf8("Инструмент: ");
    if (name.startsWith(toolPrefix))
        name = name.mid(toolPrefix.size()).trimmed();
    else if (toolPrefixRu != toolPrefix && name.startsWith(toolPrefixRu))
        name = name.mid(toolPrefixRu.size()).trimmed();
    const int dash = name.indexOf(QString::fromUtf8(" \xE2\x80\x94 "));
    if (dash > 0)
        name = name.left(dash).trimmed();
    return name;
}

//----------------------------------------------

static QString firstJournalLine(const QString &text)
{
    QString t = text.trimmed();
    t.replace(QChar('\r'), QChar('\n'));
    const int nl = t.indexOf(QChar('\n'));
    if (nl > 0)
        t = t.left(nl);
    t.replace(QRegExp(QString::fromUtf8("\\s+")), QString::fromUtf8(" "));
    t = t.trimmed();
    if (t.size() > 88)
        t = t.left(85) + QString::fromUtf8("…");
    return t;
}

//----------------------------------------------

static QString exchangeTitle(const QString &from, const QString &to, const QString &heading)
{
    const QString author = from.trimmed().isEmpty()
                           ? JournalWidget::tr("worker")
                           : from.trimmed();
    const QString dest = to.trimmed().isEmpty()
                         ? JournalWidget::tr("worker")
                         : to.trimmed();
    const QString title = heading.trimmed();
    if (title.isEmpty())
        return QString::fromUtf8("%1 \xE2\x86\x92 %2").arg(author, dest);
    return QString::fromUtf8("%1 \xE2\x86\x92 %2: %3").arg(author, dest, title);
}

//----------------------------------------------

static void splitExchangeCaption(const QString &who, QString *caption, QString *note)
{
    const int arrow = who.indexOf(QString::fromUtf8(" \xE2\x86\x92 "));
    const int colon = (arrow >= 0) ? who.indexOf(QString::fromUtf8(": "), arrow) : -1;
    if (colon > 0)
    {
        if (caption)
            *caption = who.left(colon).trimmed();
        if (note)
            *note = who.mid(colon + 2).trimmed();
        return;
    }
    if (caption)
        *caption = who;
    if (note)
        note->clear();
}

//----------------------------------------------

void JournalWidget::setAgentLiveAction(QObject *agent, const QString &action)
{
    if (!agent)
        return;
    const QString text = action.trimmed();
    if (text.isEmpty())
    {
        clearAgentLiveAction(agent);
        return;
    }
    _agentActions.insert(agent, text);
    rebuildLiveActionList();
    refreshLiveActionText();
}

//----------------------------------------------

void JournalWidget::clearAgentLiveAction(QObject *agent)
{
    if (!agent)
        return;
    if (!_agentActions.contains(agent))
        return;
    _agentActions.remove(agent);
    rebuildLiveActionList();
    refreshLiveActionText();
}

//----------------------------------------------

void JournalWidget::rebuildLiveActionList()
{
    _liveActions.clear();
    QHashIterator<QObject *, QString> it(_agentActions);
    while (it.hasNext())
    {
        it.next();
        if (!it.key() || it.value().trimmed().isEmpty())
            continue;
        LiveAction item;
        item.agent = it.key();
        item.text = caption(labelFor(it.key()), it.value());
        _liveActions.append(item);
    }
    if (_liveActionIndex >= _liveActions.size())
        _liveActionIndex = 0;
}

//----------------------------------------------

void JournalWidget::applyLiveActionFadeStyle()
{
    double alpha = 0.0;
    if (!_liveActions.isEmpty())
    {
        // 1 to about 0.12 and back to 1 along a sine.
        const double wave = 0.5 * (1.0 + qSin(_liveFadePhase * 2.0 * 3.14159265358979323846));
        alpha = 0.12 + wave * 0.88;
    }
    const int fade = qBound(0, int(alpha * 255.0 + 0.5), 255);
    if (fade != _publishedFadeAlpha)
    {
        _publishedFadeAlpha = fade;
        emit liveFadeChanged(_publishedFadeAlpha);
    }
}

//----------------------------------------------

void JournalWidget::refreshLiveActionText()
{
    if (_liveActions.isEmpty())
    {
        _liveFadePhase = 0.0;
        applyLiveActionFadeStyle();
        publishLiveStatus();
        if (_liveRotateTimer)
            _liveRotateTimer->stop();
        if (_liveFadeTimer)
            _liveFadeTimer->stop();
        return;
    }

    if (_liveActionIndex < 0 || _liveActionIndex >= _liveActions.size())
        _liveActionIndex = 0;
    // The live status is republished only when its text really differs, so the
    // fade timer does not touch the entry bubbles on every step.
    static QString s_lastLiveStatus;
    const QString liveText = _liveActions.at(_liveActionIndex).text;
    applyLiveActionFadeStyle();
    if (liveText != s_lastLiveStatus)
    {
        s_lastLiveStatus = liveText;
        publishLiveStatus();
    }

    if (_liveRotateTimer && !_liveRotateTimer->isActive())
        _liveRotateTimer->start();
    if (_liveFadeTimer && !_liveFadeTimer->isActive())
        _liveFadeTimer->start();
}

//----------------------------------------------

void JournalWidget::sltLiveActionRotate()
{
    if (_liveActions.isEmpty())
    {
        refreshLiveActionText();
        return;
    }
    _liveActionIndex = (_liveActionIndex + 1) % _liveActions.size();
    applyLiveActionFadeStyle();
    publishLiveStatus();
}

//----------------------------------------------

QString JournalWidget::currentLiveActionText() const
{
    if (_liveActions.isEmpty())
        return QString();
    int index = _liveActionIndex;
    if (index < 0 || index >= _liveActions.size())
        index = 0;
    return _liveActions.at(index).text.trimmed();
}

//----------------------------------------------

void JournalWidget::publishLiveStatus()
{
    const QString text = currentLiveActionText();
    // The action is shown in the chat's own row, in front of the waiting mark.
    setExternalActivity(text);
    if (text == _publishedLiveStatus)
        return;
    _publishedLiveStatus = text;
    emit liveStatusChanged(text);
}

//----------------------------------------------

void JournalWidget::sltLiveActionFade()
{
    if (_liveActions.isEmpty())
        return;
    const double step = double(kLiveFadeMs) / double(kLiveFadeCycleMs);
    _liveFadePhase += step;
    if (_liveFadePhase >= 1.0)
        _liveFadePhase -= 1.0;
    applyLiveActionFadeStyle();
}

//----------------------------------------------

void JournalWidget::addPermanent(const QString &author, const QString &text, bool fromUser,
                                 const QString &workerId)
{
    // A permanent record: the previous temporary one stays in the feed as it is.
    _transient = 0;
    // During a restore/rebuild the entries are replayed in saved order. Every
    // bubble before the last user record is created collapsed; the last user
    // record and everything after it keep the usual state.
    const bool restoring = _loading;
    const int restoreIndex = restoring ? _restoreIndex++ : -1;
    const bool forceCollapsed = restoring && restoreIndex < _restoreLastUser;
    const QString who = author.trimmed().isEmpty() ? tr("Chat") : author.trimmed();
    QString colorKey = who;
    const int arrowAt = who.indexOf(QString::fromUtf8(" \xE2\x86\x92 "));
    if (arrowAt > 0)
        colorKey = who.left(arrowAt).trimmed();
    if (fromUser)
        colorKey = QString::fromUtf8("Пользователь");

    if (_lastPermanent
        && _lastPermanentAuthor == who
        && _lastPermanentFromUser == fromUser)
    {
        if (!isRestoring())
            setPinBottom(isNearBottom());
        if (fromUser)
            _lastPermanent->appendEscapedParagraph(text);
        else
            // Keep the markdown of a merged assistant record lazy while the
            // bubble is collapsed; an expanded one renders it immediately.
            _lastPermanent->appendMarkdownParagraph(text.left(kJournalTextClip));
        if (restoring && restoreIndex >= _restoreLastUser
            && _lastPermanent->isCollapsed())
            _lastPermanent->setCollapsed(false);
        if (!workerId.trimmed().isEmpty())
            bindTitleLink(_lastPermanent, workerId);
        if (!isRestoring() && pinBottom())
            scheduleScrollToBottom();
        rememberEntry(who, text, fromUser, workerId);
        return;
    }

    QString caption;
    QString headerNote;
    splitExchangeCaption(who, &caption, &headerNote);
    QWidget *bubble = 0;
    if (fromUser)
    {
        bubble = addPlainBubble(caption, text, QString::fromUtf8("userMsg"), true,
                                forceCollapsed, !forceCollapsed, colorKey);
    }
    else
    {
        bubble = addBubble(caption, text.left(kJournalTextClip), text,
                           QString::fromUtf8("assistantMsg"), false, forceCollapsed,
                           colorKey, journalImageBase(_storeDir));
    }
    bindTitleLink(bubble, workerId);
    _lastPermanent = qobject_cast<ChatMessageFrame *>(bubble);
    if (_lastPermanent)
        _lastPermanent->setPreview(headerNote);
    _lastPermanentAuthor = who;
    _lastPermanentFromUser = fromUser;
    rememberEntry(who, text, fromUser, workerId);
}

//----------------------------------------------

void JournalWidget::addTransient(const QString &author, const QString &title,
                                 const QString &text, const QString &kind,
                                 const QString &workerId)
{
    if (_transient && _transientBody == text)
        return;
    _transientBody = text;
    if (_transient)
        removeBubble(_transient);
    QString objectName = kind;
    if (objectName.isEmpty())
        objectName = QString::fromUtf8("noticeMsg");
    const QString who = author.trimmed().isEmpty() ? tr("Chat") : author.trimmed();
    _transient = addPlainBubble(caption(who, title), text, objectName, false, true, false, who);
    bindTitleLink(_transient, workerId);
}

//----------------------------------------------

void JournalWidget::addAgentNote(Agent *agent, const QString &text)
{
    if (!agent || text.trimmed().isEmpty())
        return;
    addTransient(labelFor(agent), tr("Note"), text, QString::fromUtf8("noticeMsg"),
                 workerIdFor(agent));
}

//----------------------------------------------

void JournalWidget::sltJournalUser(const QString &text)
{
    Agent *agent = qobject_cast<Agent *>(sender());
    const int ingress = agent ? agent->lastUserIngress() : AgentUserIngressHuman;
    if (ingress == AgentUserIngressSystem)
        return;
    QString from = agent ? agent->turnAuthor() : QString();
    if (from.isEmpty())
    {
        if (ingress == AgentUserIngressHuman)
            from = tr("User");
        else if (ingress == AgentUserIngressGroup)
            from = tr("Group");
        else
            from = tr("Parent");
    }
    const QString to = shortNameFromLabel(labelFor(sender()));
    const QString body = friendlyIngressBody(text, ingress);
    if (body.trimmed().isEmpty())
        return;
    addPermanent(exchangeTitle(from, to, firstJournalLine(body)), body,
                 ingress == AgentUserIngressHuman, workerIdFor(sender()));
}

//----------------------------------------------

void JournalWidget::sltJournalRetracted(const QString &text)
{
    const QString wanted = text.trimmed();
    if (wanted.isEmpty())
        return;
    for (int i = _entries.size() - 1; i >= 0; --i)
    {
        if (_entries.at(i).text.trimmed() != wanted)
            continue;
        _entries.removeAt(i);
        rebuildFromEntries();
        schedulePersist();
        return;
    }
}

//----------------------------------------------

void JournalWidget::sltJournalAssistant(const QString &text)
{
    Agent *agent = qobject_cast<Agent *>(sender());
    const QString from = shortNameFromLabel(labelFor(sender()));
    QString to = agent ? agent->journalReplyTo() : QString();
    if (to.isEmpty())
        to = tr("User");
    const QString body = text.trimmed();
    if (body.isEmpty())
        return;
    const QString workerId = workerIdFor(sender());
    // The report of finish_task/complete_task comes as reportMessage, and the
    // same text may arrive again as a plain assistant message (the reply of that
    // turn or a later request). The journal prints every text once: a repeat of
    // the same non-user text from the same worker is skipped, so one run shows
    // one report block, never two identical ones.
    for (int i = _entries.size() - 1; i >= 0 && i >= _entries.size() - 20; --i)
    {
        const JournalEntry &entry = _entries.at(i);
        if (entry.fromUser || entry.text.trimmed() != body)
            continue;
        if (!workerId.isEmpty() && !entry.workerId.isEmpty()
            && entry.workerId != workerId)
            continue;
        return;
    }
    addPermanent(exchangeTitle(from, to, firstJournalLine(body)), text, false, workerId);
}

//----------------------------------------------

void JournalWidget::sltJournalNotice(const QString &text)
{
    addTransient(labelFor(sender()), tr("Note"), text,
                 QString::fromUtf8("noticeMsg"), workerIdFor(sender()));
}

//----------------------------------------------

void JournalWidget::sltJournalForwarded(const QString &text)
{
    Q_UNUSED(text);
    // Service context (handoff, reports) is not shown in the journal.
    // Only events a person can understand are shown.
}

//----------------------------------------------

void JournalWidget::sltJournalFailed(const QString &error)
{
    addTransient(labelFor(sender()), tr("Error"), error,
                 QString::fromUtf8("errorMsg"), workerIdFor(sender()));
}

//----------------------------------------------

void JournalWidget::sltToolCallStarted(const QString &name, const QString &arguments)
{
    _pendingToolArgs.insert(sender(), arguments);
    QString action = actionTitleForTool(name);
    const QString excerpt = toolArgsExcerpt(name, arguments);
    if (!excerpt.isEmpty())
        action += QString::fromUtf8(": ") + excerpt;
    setAgentLiveAction(sender(), action);
}

//----------------------------------------------

void JournalWidget::sltToolCallFinished(const QString &name, const QString &result, bool ok)
{
    Q_UNUSED(result);
    const QString arguments = _pendingToolArgs.take(sender());
    if (ok && name == QString::fromUtf8("plan_work"))
    {
        const QString plan = ConversationWidget::formatPlanWorkBody(arguments);
        if (!plan.isEmpty())
        {
            Agent *planAgent = qobject_cast<Agent *>(sender());
            const QString from = shortNameFromLabel(labelFor(sender()));
            QString to = planAgent ? planAgent->journalReplyTo() : QString();
            if (to.isEmpty())
                to = tr("User");
            QString heading = firstJournalLine(plan);
            while (heading.startsWith(QLatin1Char('#')))
                heading = heading.mid(1).trimmed();
            addPermanent(exchangeTitle(from, to, heading), plan, false,
                         workerIdFor(sender()));
        }
    }
    Agent *agent = qobject_cast<Agent *>(sender());
    if (agent && agent->isBusy())
        setAgentLiveAction(agent, tr("Thinking . . ."));
    else
        clearAgentLiveAction(sender());
}

//----------------------------------------------

void JournalWidget::sltJournalBusyChanged(bool busy)
{
    Agent *agent = qobject_cast<Agent *>(sender());
    if (!agent)
        return;
    if (busy)
    {
        if (!_agentActions.contains(agent)
            || _agentActions.value(agent) == tr("Thinking . . .")
            || _agentActions.value(agent).isEmpty())
            setAgentLiveAction(agent, tr("Thinking . . ."));
        return;
    }
    clearAgentLiveAction(agent);
}

//----------------------------------------------

void JournalWidget::sltJournalCompactingChanged(bool compacting)
{
    if (compacting)
        setAgentLiveAction(sender(), tr("compressing context"));
    else
    {
        Agent *agent = qobject_cast<Agent *>(sender());
        if (agent && agent->isBusy())
            setAgentLiveAction(agent, tr("Thinking . . ."));
        else
            clearAgentLiveAction(sender());
    }
}

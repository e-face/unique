#include "chatsession.h"
#include "projectcontext.h"
#include "idgen.h"
#include "agent.h"
#include "openaicompatibleclient.h"
#include "worker.h"
#include "workermanager.h"
#include "workertypes.h"
//----------------------------------------------
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QPointer>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QStringList>
#include <QUuid>
#include <QtGlobal>

//----------------------------------------------

ChatSession::ChatSession(QObject *parent)
    : QObject(parent)
    , _id(makeId())
    , _storeDir()
    , _client(new OpenAiCompatibleClient(QString(), QString(), this))
    , _agent(new Agent(this))
    , _widget(0)
    , _worker(0)
    , _restoreMaximized(false)
    , _restoreMinimized(false)
    , _hasRestoreGeometry(false)
    , _autoTitle(true)
    , _contentLoaded(true)
    , _contentDirty(true)
{
    connect(_agent, SIGNAL(historyChanged()), this, SLOT(sltMarkDirty()));
    connect(_agent, SIGNAL(notice(QString)), this, SLOT(sltMarkDirty()));
    connect(_agent, SIGNAL(serviceNotice(QString)), this, SLOT(sltMarkDirty()));
    connect(_agent, SIGNAL(toolBudgetStopRequested()), this, SLOT(sltToolBudgetStop()));
    _agent->setChatId(_id);
    // Any stop that does not come from finish_task/complete_task (network error,
    // empty reply, an exhausted budget, a stopped command) is confirmed by the
    // user, with the reason in the question.
    _agent->setAskUserOnUnplannedStop(true);
}

//----------------------------------------------

bool ChatSession::contentDirty() const
{
    return _contentDirty;
}

//----------------------------------------------

void ChatSession::markContentDirty()
{
    _contentDirty = true;
}

//----------------------------------------------

void ChatSession::clearContentDirty()
{
    _contentDirty = false;
}

//----------------------------------------------

void ChatSession::sltMarkDirty()
{
    _contentDirty = true;
}

//----------------------------------------------

void ChatSession::sltToolBudgetStop()
{
    finishWithLastText();
}

//----------------------------------------------

void ChatSession::scheduleFinishWithLastText()
{
    QMetaObject::invokeMethod(this, "sltFinishWithLastText", Qt::QueuedConnection);
}

//----------------------------------------------

void ChatSession::sltFinishWithLastText()
{
    finishWithLastText();
}

//----------------------------------------------

void ChatSession::finishWithLastText()
{
    QPointer<Worker> worker = _worker;
    if (!worker)
        return;
    QString text;
    if (_agent)
    {
        const QList<LlmMessage> history = _agent->history();
        for (int i = history.size() - 1; i >= 0; --i)
        {
            const LlmMessage &message = history.at(i);
            if (message.role != LlmRoleAssistant)
                continue;
            const QString content = message.content.trimmed();
            if (!content.isEmpty())
            {
                text = content;
                break;
            }
        }
    }
    if (text.isEmpty())
        text = tr("Work stopped: the function call limit is exhausted.");
    // A run that is still in a tool call must not go on to the model after the
    // worker was finished here: stop the loop at the end of the current batch.
    if (_agent)
        _agent->requestStopAfterTools();
    worker->complete(text, true);
}

//----------------------------------------------

void ChatSession::answerInterruption(bool continueWork, WorkerManager *workers)
{
    if (!_agent)
        return;
    QPointer<Worker> worker = _worker;
    const bool waiting = worker
            && worker->state() == WorkerStateWaitingContinuation;
    // A worker that waits for its permission is stuck in the permission loop: the
    // only way out is to answer that request. A bare continueChat leaves it waiting.
    const bool approval = worker && worker->state() == WorkerStateWaitingApproval;
    if (continueWork)
    {
        // The user answered the question: silent attempts start over from zero.
        _agent->resetUnplannedStopAttempts();
        if (approval)
            worker->resolvePermission(true, false, QString());
        else if (waiting)
            // A worker waiting for exactly this decision goes back to Running: the
            // status changes and it sends the model the "continue" turn itself. A
            // bare continueChat leaves the worker in WaitingContinuation for good.
            worker->resolveContinuation(true);
        else
            _agent->continueChat();
        return;
    }
    // Finish stops this task only: the program, the chat and its history stay.
    // Completing the worker with its last text would send a success report up and
    // the parent would simply go on, so the whole task tree is stopped instead:
    // every worker of the tree is marked stopped, the agents abort without asking
    // again, the children report STOPPED and the parent ignores them.
    _agent->requestStopAfterTools();
    if (workers && worker)
        workers->stopBranch(worker);
    else if (!worker)
        // The main chat may run without a worker: finish it by aborting the agent
        // silently instead of leaving the request running.
        _agent->abort(tr("the task was finished by the user"), false);
    else
        scheduleFinishWithLastText();
}

//----------------------------------------------

ChatSession::~ChatSession()
{
}

//----------------------------------------------

QString ChatSession::makeId()
{
    QString id = uniqueNewId();
    if (id.startsWith(QChar('{')))
        id.remove(0, 1);
    if (id.endsWith(QChar('}')))
        id.chop(1);
    return id;
}

//----------------------------------------------

QString ChatSession::id() const
{
    return _id;
}

//----------------------------------------------

void ChatSession::setId(QString id)
{
    const QString trimmed = id.trimmed();
    if (!trimmed.isEmpty())
        _id = trimmed;
    if (_agent)
        _agent->setChatId(_id);
}

//----------------------------------------------

QString ChatSession::title() const
{
    return _title;
}

//----------------------------------------------

void ChatSession::setTitle(QString title)
{
    _title = title;
}

//----------------------------------------------

bool ChatSession::autoTitle() const
{
    return _autoTitle;
}

//----------------------------------------------

void ChatSession::setAutoTitle(bool enabled)
{
    _autoTitle = enabled;
}

//----------------------------------------------

Agent *ChatSession::agent() const
{
    return _agent;
}

//----------------------------------------------

ConversationWidget *ChatSession::widget() const
{
    return _widget;
}

//----------------------------------------------

void ChatSession::setWidget(ConversationWidget *widget)
{
    _widget = widget;
    // Content may already be loaded from disk while the chat tab was not built
    // yet (the root chat is read eagerly, before its widget exists). The feed
    // read from the file belongs to that content: hand it to the widget as
    // soon as it appears, otherwise the chat rebuilds the feed from the folded
    // history and every older message looks lost.
    if (!_widget || !_contentLoaded)
        return;
    if (_widget->displayLog().isEmpty() && !_storedDisplay.isEmpty())
    {
        _widget->restoreDisplayLog(_storedDisplay);
        mergeJournalMessages();
    }
}

//----------------------------------------------

LlmClient *ChatSession::client() const
{
    return _client;
}

//----------------------------------------------

bool ChatSession::hasRestoreGeometry() const
{
    return _hasRestoreGeometry;
}

//----------------------------------------------

QRect ChatSession::restoreGeometry() const
{
    return _restoreGeometry;
}

//----------------------------------------------

bool ChatSession::restoreMaximized() const
{
    return _restoreMaximized;
}

//----------------------------------------------

bool ChatSession::restoreMinimized() const
{
    return _restoreMinimized;
}

//----------------------------------------------

bool ChatSession::contentLoaded() const
{
    return _contentLoaded;
}

//----------------------------------------------

void ChatSession::setStoreDir(const QString &storeDir)
{
    _storeDir = QDir::cleanPath(storeDir.trimmed());
    if (storeDir.trimmed().isEmpty())
        _storeDir.clear();
}

//----------------------------------------------

QString ChatSession::storeDir() const
{
    return _storeDir;
}

//----------------------------------------------

void ChatSession::ensureContentLoaded()
{
    if (_contentLoaded)
        return;
    ChatSnapshot shot;
    const bool loaded = _storeDir.isEmpty() ? ChatStore::loadChat(_id, &shot)
                                            : ChatStore::loadChatInDir(_storeDir, _id, &shot);
    if (loaded)
        applyContent(shot);
    else
        _contentLoaded = true;
}

//----------------------------------------------

static QString normalizedFeedText(const QString &text)
{
    QString out;
    out.reserve(text.size());
    bool space = false;
    for (int i = 0; i < text.size(); ++i)
    {
        const QChar c = text.at(i);
        if (c.isSpace())
        {
            space = true;
            continue;
        }
        if (space && !out.isEmpty())
            out.append(QChar(' '));
        space = false;
        out.append(c);
    }
    return out;
}

// A journal record and a feed bubble describe the same message when the record
// text sits inside the bubble text (both are the full message text).
static bool feedTextMatches(const QString &feedNormalized, const QString &entryNormalized)
{
    if (entryNormalized.isEmpty() || feedNormalized.isEmpty())
        return false;
    const QString head = entryNormalized.left(qMin(entryNormalized.size(), 160));
    return feedNormalized.contains(head);
}

//----------------------------------------------

void ChatSession::mergeJournalMessages()
{
    if (!_widget || _id.isEmpty())
        return;
    const QString dir = _storeDir.trimmed().isEmpty() ? ChatStore::storeDir() : _storeDir;
    if (dir.trimmed().isEmpty())
        return;
    QFile file(dir + QString::fromUtf8("/journal.json"));
    if (!file.exists() || !file.open(QIODevice::ReadOnly))
        return;
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return;
    const QJsonArray entries =
            document.object().value(QString::fromUtf8("entries")).toArray();
    QList<ChatDisplayItem> journal;
    QStringList journalKeys;
    QSet<QString> seenKeys;
    for (int i = 0; i < entries.size(); ++i)
    {
        const QJsonObject object = entries.at(i).toObject();
        if (object.value(QString::fromUtf8("workerId")).toString().trimmed() != _id)
            continue;
        const QString text = object.value(QString::fromUtf8("text")).toString();
        const QString key = normalizedFeedText(text);
        if (key.isEmpty() || seenKeys.contains(key))
            continue;
        seenKeys.insert(key);
        const bool fromUser = object.value(QString::fromUtf8("fromUser")).toBool();
        ChatDisplayItem item;
        item.kind = fromUser ? QString::fromUtf8("user") : QString::fromUtf8("assistant");
        item.title = item.kind;      // the widget localizes captions by kind
        item.authorKey = item.kind;
        item.text = text;
        journal.append(item);
        journalKeys.append(key);
    }
    if (journal.isEmpty())
        return;
    const QList<ChatDisplayItem> feed = _widget->displayLog();
    QStringList feedKeys;
    for (int i = 0; i < feed.size(); ++i)
        feedKeys.append(normalizedFeedText(feed.at(i).text));

    QList<ChatDisplayItem> merged;
    int f = 0;
    bool added = false;
    for (int k = 0; k < journal.size(); ++k)
    {
        const QString &key = journalKeys.at(k);
        int match = -1;
        for (int i = f; i < feed.size(); ++i)
        {
            if (feedTextMatches(feedKeys.at(i), key))
            {
                match = i;
                break;
            }
        }
        if (match < 0)
        {
            bool seen = false;
            for (int i = 0; i < f; ++i)
            {
                if (feedTextMatches(feedKeys.at(i), key))
                {
                    seen = true;
                    break;
                }
            }
            if (seen)
                continue;
            merged.append(journal.at(k));
            added = true;
            continue;
        }
        while (f <= match)
            merged.append(feed.at(f++));
    }
    while (f < feed.size())
        merged.append(feed.at(f++));
    if (!added || merged.size() <= feed.size())
        return;
    _widget->restoreDisplayLog(merged);
    markContentDirty();
}

//----------------------------------------------

void ChatSession::applyContent(const ChatSnapshot &shot)
{
    _storedDisplay = shot.display;
    if (_agent)
        _agent->setHistory(shot.history);
    if (_widget)
    {
        if (!shot.display.isEmpty())
            _widget->restoreDisplayLog(shot.display);
        else
            _widget->restoreFromHistory(shot.history);
    }
    _contentLoaded = true;
    _contentDirty = false;
    if (_agent)
        _agent->refreshContextUsage();
    // A chat file may lack messages (an old file without a feed, or a feed
    // rebuilt from the folded history): the project journal still has them.
    mergeJournalMessages();
}

//----------------------------------------------

ChatSnapshot ChatSession::snapshot(bool sealing) const
{
    ChatSnapshot shot;
    shot.id = _id;
    shot.title = _title;
    shot.autoTitle = _autoTitle;
    if (_contentLoaded && _agent)
    {
        if (sealing && _agent->isBusy())
            _agent->sealIncompleteToolCalls(
                QString::fromUtf8("Interrupted: application closed."));
        shot.history = _agent->history();
    }
    if (_contentLoaded && _widget)
        shot.display = _widget->displayLog();
    else if (_contentLoaded && !_id.isEmpty())
    {
        // Content is loaded but the chat widget is not attached: the stored
        // feed must survive, otherwise the write would erase the conversation
        // that is still on disk (it shows up lost on the next project load).
        ChatSnapshot stored;
        const bool read = _storeDir.isEmpty()
                ? ChatStore::loadChat(_id, &stored)
                : ChatStore::loadChatInDir(_storeDir, _id, &stored);
        if (read)
            shot.display = stored.display;
    }
    if (_worker)
    {
        shot.workerType = workerTypeToString(_worker->type());
        shot.parentId = _worker->parentWorker() ? _worker->parentWorker()->id() : QString();
        shot.toolName = _worker->toolName();
        shot.toolPurpose = _worker->toolPurpose();
        shot.task = _worker->task();
        shot.workerTitle = _worker->title();
        shot.personName = _worker->personName();
        shot.groupId = _worker->groupId();
        shot.groupRole = groupRoleToString(_worker->groupRole());
        shot.llmProfileId = _worker->llmProfileId();
        shot.presetId = _worker->presetId();
        shot.result = _worker->result();
        shot.lastError = _worker->lastError();
        shot.lastAssistant = _worker->lastAssistant();
        shot.permissionAction = _worker->permissionAction();
        shot.workerState = workerStateToString(_worker->state());
        shot.alwaysCommands = _worker->alwaysAllowedCommands();
        shot.changedFiles = _worker->changedFiles();
    }
    else
        shot.workerType = QString::fromUtf8("root");
    return shot;
}

//----------------------------------------------

bool ChatStore::hasChatFile(const QString &id)
{
    return QFile::exists(chatFilePath(id));
}

//----------------------------------------------

void ChatSession::applySnapshotMeta(const ChatSnapshot &shot)
{
    setId(shot.id);
    setTitle(shot.title);
    _autoTitle = shot.autoTitle;
    _restoreGeometry = shot.geometry;
    _restoreMaximized = shot.maximized;
    _restoreMinimized = shot.minimized;
    _hasRestoreGeometry = !shot.geometry.isNull() || shot.maximized || shot.minimized;
    // Content is not applied: ensureContentLoaded() reads it on first activation.
    // Metadata never counts as loaded content and never marks the chat dirty, so
    // a restore on its own cannot rewrite the file.
    _contentLoaded = false;
    _contentDirty = false;
}

//----------------------------------------------

void ChatSession::applySnapshot(const ChatSnapshot &shot)
{
    setId(shot.id);
    setTitle(shot.title);
    _autoTitle = shot.autoTitle;
    _restoreGeometry = shot.geometry;
    _restoreMaximized = shot.maximized;
    _restoreMinimized = shot.minimized;
    _hasRestoreGeometry = !shot.geometry.isNull() || shot.maximized || shot.minimized;

    const bool hasContent = !shot.history.isEmpty() || !shot.display.isEmpty();
    if (hasContent)
        applyContent(shot);
    else
        _contentLoaded = false;
}

//----------------------------------------------

Worker *ChatSession::worker() const
{
    return _worker;
}

//----------------------------------------------

void ChatSession::setWorker(Worker *worker)
{
    _worker = worker;
}

//----------------------------------------------

//----------------------------------------------

static QString chatProjectRoot()
{
    if (ProjectContext *context = ProjectContext::active())
    {
        if (context->isOpen())
            return context->root();
    }
    return QString();
}

//----------------------------------------------

QString ChatStore::storeDir()
{
    if (ProjectContext *context = ProjectContext::active())
    {
        if (context->isOpen())
            return context->storeDir();
    }
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

//----------------------------------------------

QString ChatStore::indexPath()
{
    return storeDir() + QString::fromUtf8("/chats.json");
}

//----------------------------------------------

QString ChatStore::uiStatePath()
{
    return storeDir() + QString::fromUtf8("/ui.json");
}

//----------------------------------------------

QString ChatStore::chatsDir()
{
    return storeDir() + QString::fromUtf8("/chats");
}

//----------------------------------------------

QString ChatStore::safeId(QString id)
{
    QString out;
    foreach (const QChar c, id)
    {
        if (c.isLetterOrNumber() || c == QChar('-') || c == QChar('_'))
            out += c;
        else
            out += QChar('_');
    }
    if (out.isEmpty())
        out = QString::fromUtf8("chat");
    return out;
}

//----------------------------------------------

QString ChatStore::chatFilePath(QString id)
{
    return chatsDir() + QChar('/') + safeId(id) + QString::fromUtf8(".json");
}

//----------------------------------------------

QString ChatStore::toolCallLogPath(QString id)
{
    return chatsDir() + QChar('/') + safeId(id) + QString::fromUtf8(".calls.log");
}

//----------------------------------------------

/** Maximum length of one string value inside the shortened arguments. */
static const int kToolCallTextChars = 160;
/** Total length of one log line (one call), in characters. */
static const int kToolCallLineChars = 1000;

/**
 * @brief true for argument keys whose value is file content and must not be logged.
 */
static bool isOmittedToolArgumentKey(const QString &key)
{
    return key == QString::fromUtf8("content")
           || key == QString::fromUtf8("new")
           || key == QString::fromUtf8("old");
}

static QString toolArgumentSizeMarker(int chars)
{
    return QString::fromUtf8("<%1 симв.>").arg(chars);
}

static QString shortenToolCallText(const QString &text, int maxChars)
{
    if (text.size() <= maxChars)
        return text;
    return text.left(maxChars) + QString::fromUtf8("…");
}

static int rawValueChars(const QJsonValue &value)
{
    if (value.isString())
        return value.toString().size();
    if (value.isArray())
        return QString::fromUtf8(QJsonDocument(value.toArray()).toJson(QJsonDocument::Compact)).size();
    if (value.isObject())
        return QString::fromUtf8(QJsonDocument(value.toObject()).toJson(QJsonDocument::Compact)).size();
    if (value.isNull() || value.isUndefined())
        return 0;
    if (value.isBool())
        return value.toBool() ? 4 : 5;
    if (value.isDouble()) {
        const double number = value.toDouble();
        if (number == double(qint64(number)))
            return QString::number(qint64(number)).size();
        return QString::number(number).size();
    }
    return 0;
}

/**
 * @brief Shorten one argument value recursively: content/new/old become a size
 *        marker, long strings are cut with an ellipsis, nesting and all other
 *        keys stay as they are.
 */
static QJsonValue shortenToolArgumentValue(const QJsonValue &value, const QString &key,
                                           int maxTextChars)
{
    if (isOmittedToolArgumentKey(key))
        return toolArgumentSizeMarker(rawValueChars(value));
    if (value.isString())
        return shortenToolCallText(value.toString(), maxTextChars);
    if (value.isObject()) {
        const QJsonObject in = value.toObject();
        QJsonObject out;
        for (QJsonObject::const_iterator it = in.constBegin(); it != in.constEnd(); ++it)
            out.insert(it.key(), shortenToolArgumentValue(it.value(), it.key(), maxTextChars));
        return out;
    }
    if (value.isArray()) {
        const QJsonArray in = value.toArray();
        QJsonArray out;
        for (int i = 0; i < in.size(); ++i)
            out.append(shortenToolArgumentValue(in.at(i), QString(), maxTextChars));
        return out;
    }
    return value;
}

static QJsonObject toolArgumentsObject(const QString &argumentsJson)
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(argumentsJson.toUtf8(), &error);
    if (error.error == QJsonParseError::NoError && doc.isObject())
        return doc.object();
    if (argumentsJson.trimmed().isEmpty())
        return QJsonObject();
    // Keep the column a JSON object even when the model sent broken JSON,
    // without copying the potentially huge raw text into the log.
    QJsonObject out;
    out.insert(QString::fromUtf8("_invalid"),
               toolArgumentSizeMarker(argumentsJson.size()));
    return out;
}

static QString shortenedToolArgumentsJson(const QJsonObject &raw, int maxTextChars)
{
    QJsonObject out;
    for (QJsonObject::const_iterator it = raw.constBegin(); it != raw.constEnd(); ++it)
        out.insert(it.key(), shortenToolArgumentValue(it.value(), it.key(), maxTextChars));
    return QString::fromUtf8(QJsonDocument(out).toJson(QJsonDocument::Compact));
}

/**
 * @brief Number of complete lines already in the append-only call log.
 */
static int toolCallLogLines(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return 0;
    int lines = 0;
    bool lastWasNewline = true;
    char buffer[8192];
    for (;;) {
        const qint64 got = file.read(buffer, sizeof(buffer));
        if (got <= 0)
            break;
        for (qint64 i = 0; i < got; ++i) {
            if (buffer[i] == '\n')
                ++lines;
        }
        lastWasNewline = (buffer[got - 1] == '\n');
    }
    if (file.size() > 0 && !lastWasNewline)
        ++lines;
    file.close();
    return lines;
}

static QString singleLineField(QString text, int maxChars)
{
    text.replace(QChar('\t'), QChar(' '));
    text.replace(QChar('\n'), QChar(' '));
    text.replace(QChar('\r'), QChar(' '));
    if (maxChars > 0 && text.size() > maxChars)
        text = text.left(maxChars) + QString::fromUtf8("…");
    return text;
}

bool ChatStore::appendToolCall(const QString &id, const QString &caller,
                               const QString &toolName, const QString &argumentsJson)
{
    return appendToolCallInDir(storeDir(), id, caller, toolName, argumentsJson);
}

//----------------------------------------------

bool ChatStore::appendToolCallInDir(const QString &storeDir, const QString &id,
                                    const QString &caller, const QString &toolName,
                                    const QString &argumentsJson)
{
    const QString dir = storeDir.trimmed().isEmpty() ? ChatStore::storeDir()
                                                     : QDir::cleanPath(storeDir);
    const QString chatId = id.trimmed();
    const QString dirPath = dir + QString::fromUtf8("/chats");
    const QString chatPath = dirPath + QChar('/') + safeId(chatId)
            + QString::fromUtf8(".calls.log");
    if (chatId.isEmpty()) {
        qWarning("unique: не удалось записать лог вызовов %s: пустой id чата",
                 qPrintable(chatPath));
        return false;
    }
    QDir dirHandle;
    if (!dirHandle.exists(dirPath) && !dirHandle.mkpath(dirPath)) {
        qWarning("unique: не удалось записать лог вызовов %s: не удалось создать каталог %s",
                 qPrintable(chatPath), qPrintable(dirPath));
        return false;
    }

    const QString path = chatPath;
    const int sequence = toolCallLogLines(path) + 1;
    const QString time = QDateTime::currentDateTime().toString(Qt::ISODate);
    const QString callerField = singleLineField(
                caller.trimmed().isEmpty() ? QString::fromUtf8("unknown") : caller.trimmed(), 160);
    const QString toolField = singleLineField(toolName.trimmed(), 80);
    const QString chatField = singleLineField(chatId, 80);
    const QJsonObject raw = toolArgumentsObject(argumentsJson);

    QString line;
    static const int limits[] = { 160, 120, 80, 60, 40, 24, 12, 4 };
    for (size_t i = 0; i < sizeof(limits) / sizeof(limits[0]); ++i) {
        const QString args = shortenedToolArgumentsJson(raw, limits[i]);
        line = QString::fromUtf8("%1\t%2\t%3\t%4\t%5\t%6")
                   .arg(sequence)
                   .arg(time)
                   .arg(chatField)
                   .arg(callerField)
                   .arg(toolField)
                   .arg(args);
        if (line.size() <= kToolCallLineChars)
            break;
    }
    if (line.size() > kToolCallLineChars)
        line = line.left(kToolCallLineChars - 1) + QString::fromUtf8("…");

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        qWarning("unique: не удалось записать лог вызовов %s: %s",
                 qPrintable(path), qPrintable(file.errorString()));
        return false;
    }
    const QByteArray bytes = line.toUtf8();
    const qint64 written = file.write(bytes);
    const qint64 newline = written == bytes.size() ? file.write("\n", 1) : -1;
    bool ok = (written == bytes.size()) && (newline == 1);
    if (!ok) {
        QString reason = file.errorString();
        if (reason.trimmed().isEmpty())
            reason = QString::fromUtf8("записано %1 из %2 байт").arg(written).arg(bytes.size());
        qWarning("unique: не удалось записать лог вызовов %s: %s",
                 qPrintable(path), qPrintable(reason));
    }
    else if (!file.flush()) {
        ok = false;
        qWarning("unique: не удалось записать лог вызовов %s: %s",
                 qPrintable(path), qPrintable(file.errorString()));
    }
    file.close();
    return ok;
}

//----------------------------------------------

void ChatStore::setProjectRoot(QString root)
{
    const QString trimmed = root.trimmed();
    if (trimmed.isEmpty())
    {
        ProjectContext::setActive(0);
        return;
    }
    const QString clean = QDir::cleanPath(trimmed);
    ProjectContext *context = ProjectContext::active();
    if (context && context->root() == clean)
        return;
    if (!context || context->root() != clean)
        new ProjectContext(clean);
}

//----------------------------------------------

QString ChatStore::filePath()
{
    return indexPath();
}

//----------------------------------------------

static QJsonArray contentPartsForStorage(const QJsonArray &parts)
{
    // Do not write base64 media to disk: the save thread and chat JSON would swell
    // to tens of MB and often kill the process on 32-bit.
    QJsonArray out;
    for (int i = 0; i < parts.size(); ++i)
    {
        QJsonObject part = parts.at(i).toObject();
        const QString type = part.value(QString::fromUtf8("type")).toString();
        if (type == QString::fromUtf8("image_url"))
        {
            QJsonObject imageUrl = part.value(QString::fromUtf8("image_url")).toObject();
            const QString url = imageUrl.value(QString::fromUtf8("url")).toString();
            // source_path stays so the next request can read the file again.
            imageUrl.insert(QString::fromUtf8("url"),
                            QString::fromUtf8("[omitted image, %1 chars]").arg(url.size()));
            part.insert(QString::fromUtf8("image_url"), imageUrl);
        }
        else if (type == QString::fromUtf8("input_audio"))
        {
            QJsonObject audio = part.value(QString::fromUtf8("input_audio")).toObject();
            const QString data = audio.value(QString::fromUtf8("data")).toString();
            audio.insert(QString::fromUtf8("data"),
                         QString::fromUtf8("[omitted audio, %1 chars]").arg(data.size()));
            part.insert(QString::fromUtf8("input_audio"), audio);
        }
        else if (type == QString::fromUtf8("file"))
        {
            QJsonObject file = part.value(QString::fromUtf8("file")).toObject();
            if (file.contains(QString::fromUtf8("file_data")))
            {
                const QString data = file.value(QString::fromUtf8("file_data")).toString();
                file.insert(QString::fromUtf8("file_data"),
                            QString::fromUtf8("[omitted file, %1 chars]").arg(data.size()));
                part.insert(QString::fromUtf8("file"), file);
            }
        }
        else if (type == QString::fromUtf8("text"))
        {
            QString text = part.value(QString::fromUtf8("text")).toString();
            if (text.size() > 200000)
            {
                part.insert(QString::fromUtf8("text"),
                            text.left(200000) + QString::fromUtf8("\n…[truncated]…"));
            }
        }
        out.append(part);
    }
    return out;
}

//----------------------------------------------

QJsonObject ChatStore::messageToJson(const LlmMessage &message)
{
    QJsonObject object;
    object.insert(QString::fromUtf8("role"), llmRoleToString(message.role));
    object.insert(QString::fromUtf8("content"), message.content);
    if (!message.contentParts.isEmpty())
        object.insert(QString::fromUtf8("content_parts"),
                      contentPartsForStorage(message.contentParts));
    if (!message.name.isEmpty())
        object.insert(QString::fromUtf8("name"), message.name);
    if (!message.toolCallId.isEmpty())
        object.insert(QString::fromUtf8("tool_call_id"), message.toolCallId);
    if (!message.reasoningContent.isEmpty())
        object.insert(QString::fromUtf8("reasoning_content"), message.reasoningContent);
    if (message.hideInUi)
        object.insert(QString::fromUtf8("hide_in_ui"), true);

    if (!message.toolCalls.isEmpty())
    {
        QJsonArray calls;
        foreach (const LlmToolCall &call, message.toolCalls)
        {
            QJsonObject item;
            item.insert(QString::fromUtf8("id"), call.id);
            item.insert(QString::fromUtf8("name"), call.name);
            item.insert(QString::fromUtf8("arguments"), call.arguments);
            calls.append(item);
        }
        object.insert(QString::fromUtf8("tool_calls"), calls);
    }
    return object;
}

//----------------------------------------------

LlmMessage ChatStore::messageFromJson(const QJsonObject &object)
{
    LlmMessage message;
    message.role = llmRoleFromString(object.value(QString::fromUtf8("role")).toString());
    const QJsonValue contentVal = object.value(QString::fromUtf8("content"));
    if (contentVal.isArray())
    {
        message.contentParts = contentVal.toArray();
        // Text for the UI: join the text parts.
        QStringList texts;
        for (int i = 0; i < message.contentParts.size(); ++i)
        {
            const QJsonObject part = message.contentParts.at(i).toObject();
            if (part.value(QString::fromUtf8("type")).toString()
                == QString::fromUtf8("text"))
                texts.append(part.value(QString::fromUtf8("text")).toString());
        }
        message.content = texts.join(QChar('\n'));
    }
    else
        message.content = contentVal.toString();
    if (object.contains(QString::fromUtf8("content_parts")))
        message.contentParts = object.value(QString::fromUtf8("content_parts")).toArray();
    message.name = object.value(QString::fromUtf8("name")).toString();
    message.toolCallId = object.value(QString::fromUtf8("tool_call_id")).toString();
    message.reasoningContent = object.value(QString::fromUtf8("reasoning_content")).toString();
    message.hideInUi = object.value(QString::fromUtf8("hide_in_ui")).toBool();

    const QJsonArray calls = object.value(QString::fromUtf8("tool_calls")).toArray();
    for (int i = 0; i < calls.size(); ++i)
    {
        const QJsonObject item = calls.at(i).toObject();
        LlmToolCall call;
        call.id = item.value(QString::fromUtf8("id")).toString();
        call.name = item.value(QString::fromUtf8("name")).toString();
        call.arguments = item.value(QString::fromUtf8("arguments")).toString();
        if (call.name.isEmpty())
        {
            const QJsonObject function = item.value(QString::fromUtf8("function")).toObject();
            call.name = function.value(QString::fromUtf8("name")).toString();
            if (call.arguments.isEmpty())
                call.arguments = function.value(QString::fromUtf8("arguments")).toString();
        }
        message.toolCalls.append(call);
    }
    return message;
}

//----------------------------------------------

QJsonObject ChatStore::displayToJson(const ChatDisplayItem &item)
{
    QJsonObject object;
    object.insert(QString::fromUtf8("kind"), item.kind);
    object.insert(QString::fromUtf8("title"), item.title);
    object.insert(QString::fromUtf8("text"), item.text);
    if (!item.authorKey.isEmpty())
        object.insert(QString::fromUtf8("authorKey"), item.authorKey);
    return object;
}

//----------------------------------------------

ChatDisplayItem ChatStore::displayFromJson(const QJsonObject &object)
{
    ChatDisplayItem item;
    item.kind = object.value(QString::fromUtf8("kind")).toString();
    item.title = object.value(QString::fromUtf8("title")).toString();
    item.text = object.value(QString::fromUtf8("text")).toString();
    item.authorKey = object.value(QString::fromUtf8("authorKey")).toString();
    if (item.authorKey.isEmpty())
        item.authorKey = item.title;
    return item;
}

//----------------------------------------------

QJsonObject ChatStore::snapshotMetaToJson(const ChatSnapshot &shot)
{
    QJsonObject object;
    object.insert(QString::fromUtf8("id"), shot.id);
    object.insert(QString::fromUtf8("title"), shot.title);
    object.insert(QString::fromUtf8("maximized"), shot.maximized);
    object.insert(QString::fromUtf8("minimized"), shot.minimized);
    object.insert(QString::fromUtf8("autoTitle"), shot.autoTitle);
    object.insert(QString::fromUtf8("workerType"), shot.workerType);
    object.insert(QString::fromUtf8("parentId"), shot.parentId);
    if (!shot.toolName.isEmpty())
        object.insert(QString::fromUtf8("toolName"), shot.toolName);
    if (!shot.toolPurpose.isEmpty())
        object.insert(QString::fromUtf8("toolPurpose"), shot.toolPurpose);
    object.insert(QString::fromUtf8("task"), shot.task);
    if (!shot.workerTitle.isEmpty())
        object.insert(QString::fromUtf8("workerTitle"), shot.workerTitle);
    if (!shot.personName.isEmpty())
        object.insert(QString::fromUtf8("personName"), shot.personName);
    if (!shot.groupId.isEmpty())
        object.insert(QString::fromUtf8("groupId"), shot.groupId);
    if (!shot.groupRole.isEmpty() && shot.groupRole != QString::fromUtf8("none"))
        object.insert(QString::fromUtf8("groupRole"), shot.groupRole);
    if (!shot.llmProfileId.isEmpty())
        object.insert(QString::fromUtf8("llmProfileId"), shot.llmProfileId);
    if (!shot.presetId.isEmpty())
        object.insert(QString::fromUtf8("presetId"), shot.presetId);
    object.insert(QString::fromUtf8("result"), shot.result);
    object.insert(QString::fromUtf8("workerState"), shot.workerState);
    object.insert(QString::fromUtf8("lastError"), shot.lastError);
    object.insert(QString::fromUtf8("lastAssistant"), shot.lastAssistant);
    object.insert(QString::fromUtf8("permissionAction"), shot.permissionAction);
    QJsonArray always;
    foreach (const QString &item, shot.alwaysCommands)
        always.append(item);
    object.insert(QString::fromUtf8("alwaysCommands"), always);
    if (!shot.changedFiles.isEmpty())
    {
        QJsonArray changed;
        foreach (const QString &item, shot.changedFiles)
            changed.append(item);
        object.insert(QString::fromUtf8("changedFiles"), changed);
    }
    object.insert(QString::fromUtf8("x"), shot.geometry.x());
    object.insert(QString::fromUtf8("y"), shot.geometry.y());
    object.insert(QString::fromUtf8("w"), shot.geometry.width());
    object.insert(QString::fromUtf8("h"), shot.geometry.height());
    return object;
}

//----------------------------------------------

ChatSnapshot ChatStore::snapshotMetaFromJson(const QJsonObject &object)
{
    ChatSnapshot shot;
    shot.id = object.value(QString::fromUtf8("id")).toString();
    shot.title = object.value(QString::fromUtf8("title")).toString();
    shot.maximized = object.value(QString::fromUtf8("maximized")).toBool();
    shot.minimized = object.value(QString::fromUtf8("minimized")).toBool();
    shot.autoTitle = object.value(QString::fromUtf8("autoTitle")).toBool(true);
    shot.workerType = object.value(QString::fromUtf8("workerType")).toString();
    shot.parentId = object.value(QString::fromUtf8("parentId")).toString();
    shot.toolName = object.value(QString::fromUtf8("toolName")).toString();
    shot.toolPurpose = object.value(QString::fromUtf8("toolPurpose")).toString();
    shot.task = object.value(QString::fromUtf8("task")).toString();
    shot.workerTitle = object.value(QString::fromUtf8("workerTitle")).toString();
    shot.personName = object.value(QString::fromUtf8("personName")).toString();
    shot.groupId = object.value(QString::fromUtf8("groupId")).toString();
    shot.groupRole = object.value(QString::fromUtf8("groupRole")).toString();
    shot.llmProfileId = object.value(QString::fromUtf8("llmProfileId")).toString();
    shot.presetId = object.value(QString::fromUtf8("presetId")).toString();
    shot.result = object.value(QString::fromUtf8("result")).toString();
    shot.workerState = object.value(QString::fromUtf8("workerState")).toString();
    shot.lastError = object.value(QString::fromUtf8("lastError")).toString();
    shot.lastAssistant = object.value(QString::fromUtf8("lastAssistant")).toString();
    shot.permissionAction = object.value(QString::fromUtf8("permissionAction")).toString();
    const QJsonArray always = object.value(QString::fromUtf8("alwaysCommands")).toArray();
    for (int a = 0; a < always.size(); ++a)
        shot.alwaysCommands.append(always.at(a).toString());
    const QJsonArray changed = object.value(QString::fromUtf8("changedFiles")).toArray();
    for (int c = 0; c < changed.size(); ++c)
        shot.changedFiles.append(changed.at(c).toString());
    shot.geometry = QRect(object.value(QString::fromUtf8("x")).toInt(),
                          object.value(QString::fromUtf8("y")).toInt(),
                          object.value(QString::fromUtf8("w")).toInt(),
                          object.value(QString::fromUtf8("h")).toInt());
    return shot;
}

//----------------------------------------------

void ChatStore::fillContentFromJson(ChatSnapshot *shot, const QJsonObject &object)
{
    if (!shot)
        return;
    const QJsonArray history = object.value(QString::fromUtf8("history")).toArray();
    for (int h = 0; h < history.size(); ++h)
        shot->history.append(messageFromJson(history.at(h).toObject()));
    const QJsonArray display = object.value(QString::fromUtf8("display")).toArray();
    for (int d = 0; d < display.size(); ++d)
        shot->display.append(displayFromJson(display.at(d).toObject()));
}

//----------------------------------------------

bool ChatStore::writeJsonFile(QString path, const QJsonObject &root)
{
    const QString dir = QFileInfo(path).absolutePath();
    if (!QDir().mkpath(dir))
    {
        qWarning("unique: не удалось создать каталог сессий %s", qPrintable(dir));
        return false;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
    {
        qWarning("unique: не удалось записать %s", qPrintable(path));
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    if (!file.commit())
    {
        qWarning("unique: не удалось сохранить %s", qPrintable(path));
        return false;
    }
    return true;
}

//----------------------------------------------

bool ChatStore::readJsonFile(QString path, QJsonObject *root)
{
    if (!root)
        return false;
    QFile file(path);
    if (!file.exists() || !file.open(QIODevice::ReadOnly))
        return false;
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
        return false;
    *root = document.object();
    return true;
}

//----------------------------------------------

bool ChatStore::saveChat(const ChatSnapshot &shot)
{
    if (chatProjectRoot().isEmpty())
        return false;
    return saveChatInDir(storeDir(), shot);
}

//----------------------------------------------

bool ChatStore::saveChatInDir(const QString &storeDir, const ChatSnapshot &shot)
{
    const QString store = QDir::cleanPath(storeDir.trimmed());
    if (store.isEmpty() || shot.id.isEmpty())
        return false;
    QJsonObject object = snapshotMetaToJson(shot);
    QJsonArray history;
    foreach (const LlmMessage &message, shot.history)
        history.append(messageToJson(message));
    object.insert(QString::fromUtf8("history"), history);
    QJsonArray display;
    foreach (const ChatDisplayItem &item, shot.display)
        display.append(displayToJson(item));
    object.insert(QString::fromUtf8("display"), display);
    const QString path = store + QString::fromUtf8("/chats") + QChar('/')
            + safeId(shot.id) + QString::fromUtf8(".json");
    return writeJsonFile(path, object);
}

//----------------------------------------------

bool ChatStore::loadChat(QString id, ChatSnapshot *shot)
{
    return loadChatInDir(storeDir(), id, shot);
}

//----------------------------------------------

bool ChatStore::loadChatInDir(const QString &storeDir, QString id, ChatSnapshot *shot)
{
    if (!shot || id.isEmpty())
        return false;
    const QString dir = storeDir.trimmed().isEmpty() ? ChatStore::storeDir()
                                                     : QDir::cleanPath(storeDir);
    const QString path = dir + QString::fromUtf8("/chats") + QChar('/')
            + safeId(id) + QString::fromUtf8(".json");
    QJsonObject object;
    if (!readJsonFile(path, &object))
        return false;
    *shot = snapshotMetaFromJson(object);
    if (shot->id.isEmpty())
        shot->id = id;
    fillContentFromJson(shot, object);
    return true;
}

//----------------------------------------------

void ChatStore::removeChat(QString id)
{
    if (id.isEmpty())
        return;
    // The chat json goes away, its append-only .calls.log stays on disk.
    QFile::remove(chatFilePath(id));
}

//----------------------------------------------

bool ChatStore::migrateLegacyMonolith()
{
    QString legacy = storeDir() + QString::fromUtf8("/openchats.json");
    if (!QFileInfo(legacy).exists())
    {
        legacy = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                 + QString::fromUtf8("/openchats.json");
    }
    QJsonObject root;
    if (!readJsonFile(legacy, &root))
        return false;

    QList<ChatSnapshot> chats;
    const QJsonArray list = root.value(QString::fromUtf8("chats")).toArray();
    for (int i = 0; i < list.size(); ++i)
    {
        const QJsonObject object = list.at(i).toObject();
        ChatSnapshot shot = snapshotMetaFromJson(object);
        fillContentFromJson(&shot, object);
        if (shot.id.isEmpty())
            continue;
        saveChat(shot);
        shot.history.clear();
        shot.display.clear();
        chats.append(shot);
    }
    return save(chats, root.value(QString::fromUtf8("activeId")).toString());
}

//----------------------------------------------

bool ChatStore::save(const QList<ChatSnapshot> &chats, QString activeId)
{
    if (chatProjectRoot().isEmpty())
        return false;
    return saveInDir(storeDir(), chats, activeId);
}

//----------------------------------------------

bool ChatStore::saveInDir(const QString &storeDir, const QList<ChatSnapshot> &chats,
                          QString activeId)
{
    const QString store = QDir::cleanPath(storeDir.trimmed());
    if (store.isEmpty())
        return false;
    QSet<QString> keep;
    QJsonArray list;
    foreach (const ChatSnapshot &shot, chats)
    {
        if (shot.id.isEmpty())
            continue;
        keep.insert(safeId(shot.id));
        list.append(snapshotMetaToJson(shot));
    }

    QDir dir(store + QString::fromUtf8("/chats"));
    const QStringList files = dir.entryList(QStringList() << QString::fromUtf8("*.json"),
                                            QDir::Files);
    foreach (const QString &name, files)
    {
        const QString stem = QFileInfo(name).completeBaseName();
        if (!keep.contains(stem))
            dir.remove(name);
    }

    QJsonObject root;
    root.insert(QString::fromUtf8("version"), 2);
    root.insert(QString::fromUtf8("activeId"), activeId);
    root.insert(QString::fromUtf8("chats"), list);

    // Write the index only when it actually changed.
    static QString    s_lastIndexPath;
    static QByteArray s_lastIndexBytes;
    const QString path = store + QString::fromUtf8("/chats.json");
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Compact);
    if (path == s_lastIndexPath && bytes == s_lastIndexBytes && QFileInfo(path).exists())
        return true;
    if (!writeJsonFile(path, root))
        return false;
    s_lastIndexPath = path;
    s_lastIndexBytes = bytes;
    return true;
}

//----------------------------------------------

bool ChatStore::load(QList<ChatSnapshot> *chats, QString *activeId)
{
    if (!chats || chatProjectRoot().isEmpty())
        return false;
    chats->clear();
    if (activeId)
        activeId->clear();

    if (!QFileInfo(indexPath()).exists())
        migrateLegacyMonolith();

    QJsonObject root;
    if (!readJsonFile(indexPath(), &root))
        return false;
    if (activeId)
        *activeId = root.value(QString::fromUtf8("activeId")).toString();

    const QJsonArray list = root.value(QString::fromUtf8("chats")).toArray();
    for (int i = 0; i < list.size(); ++i)
    {
        ChatSnapshot shot = snapshotMetaFromJson(list.at(i).toObject());
        if (shot.id.isEmpty())
            continue;
        chats->append(shot);
    }
    return !chats->isEmpty();
}

//----------------------------------------------

bool ChatStore::saveUiState(const ProjectUiState &ui)
{
    if (chatProjectRoot().isEmpty())
        return false;
    QJsonObject root;
    root.insert(QString::fromUtf8("version"), 1);
    root.insert(QString::fromUtf8("activePage"), ui.activePage);
    QJsonArray tabs;
    foreach (const QString &key, ui.openTabs)
    {
        if (!key.trimmed().isEmpty())
            tabs.append(key);
    }
    root.insert(QString::fromUtf8("openTabs"), tabs);
    root.insert(QString::fromUtf8("geometry"),
                QString::fromLatin1(ui.geometry.toBase64()));
    root.insert(QString::fromUtf8("windowState"),
                QString::fromLatin1(ui.windowState.toBase64()));
    return writeJsonFile(uiStatePath(), root);
}

//----------------------------------------------

bool ChatStore::loadUiState(ProjectUiState *ui)
{
    if (!ui || chatProjectRoot().isEmpty())
        return false;
    *ui = ProjectUiState();
    QJsonObject root;
    if (!readJsonFile(uiStatePath(), &root))
        return false;
    ui->activePage = root.value(QString::fromUtf8("activePage")).toString();
    const QJsonArray tabs = root.value(QString::fromUtf8("openTabs")).toArray();
    for (int i = 0; i < tabs.size(); ++i)
    {
        const QString key = tabs.at(i).toString().trimmed();
        if (!key.isEmpty())
            ui->openTabs.append(key);
    }
    ui->geometry = QByteArray::fromBase64(
        root.value(QString::fromUtf8("geometry")).toString().toLatin1());
    ui->windowState = QByteArray::fromBase64(
        root.value(QString::fromUtf8("windowState")).toString().toLatin1());
    return !ui->activePage.isEmpty() || !ui->openTabs.isEmpty()
           || !ui->geometry.isEmpty();
}

#include "worker.h"
#include "idgen.h"
#include <QCoreApplication>
//----------------------------------------------
#include "agent.h"
#include "applocale.h"
#include "appsettings.h"
#include "chatsession.h"
#include "mcphub.h"
#include "knowledgestore.h"
#include "llmtypes.h"
#include "projectbrief.h"
#include "workermanager.h"
//----------------------------------------------
#include <QDateTime>
#include <QEventLoop>
#include <QMetaObject>
#include <QRegExp>
#include <QtGlobal>
#include <QStringList>
#include <QTimer>
#include <QUuid>

//----------------------------------------------

/** How many characters of a child's report enter the parent's context automatically. */
static const int kChildResultReportChars = 2500;
/** Length of the child's task label in the report (the full text is already in history). */
static const int kChildTaskLabelChars = 120;

//----------------------------------------------

Worker::Worker(QObject *parent)
    : QObject(parent)
    , _type(WorkerTypeExecutor)
    , _state(WorkerStateIdle)
    , _parentWorker(0)
    , _session(0)
    , _groupRole(GroupRoleNone)
    , _completed(false)
    , _skipIdleComplete(false)
    , _needsParentReport(false)
    , _parentReportNudged(false)
    , _continueRetry(false)
    , _permissionLoopActive(false)
    , _askingUser(false)
    , _consoleInputLoopActive(false)
    , _consoleInputSent(false)
    , _resumeContinueChat(false)
    , _userStopped(false)
    , _unusedParentTurns(0)
    , _permissionOfferAlways(false)
    , _toolStarted(false)
    , _toolInterrupted(false)
    , _waitingForTool(0)
    , _parkForGroupDialogue(false)
    , _hasVerification(false)
    , _verificationPassed(false)
    , _toolBatchCount(0)
    , _subtreeBatchAllowance(0)
    , _startedAtMs(0)
    , _subtreeMsAllowance(0)
    , _subtreeBudgetGranted(false)
    , _subtreeBudgetLoopActive(false)
    , _pendingSubtreeGrantBatches(0)
    , _pendingSubtreeGrantMs(0)
    , _actedAfterPlan(false)
    , _taskFinished(false)
    , _idleNudges(0)
{
    QString id = uniqueNewId();
    if (id.startsWith(QChar('{')))
        id.remove(0, 1);
    if (id.endsWith(QChar('}')))
        id.chop(1);
    _id = id;
}

//----------------------------------------------

Worker::~Worker()
{
}

//----------------------------------------------

QString Worker::id() const
{
    return _id;
}

//----------------------------------------------

void Worker::setId(QString id)
{
    const QString trimmed = id.trimmed();
    if (!trimmed.isEmpty())
        _id = trimmed;
}

//----------------------------------------------

WorkerType Worker::type() const
{
    return _type;
}

//----------------------------------------------

void Worker::setType(WorkerType type)
{
    _type = normalizeWorkerType(type);
}

//----------------------------------------------

WorkerState Worker::state() const
{
    return _state;
}

//----------------------------------------------

void Worker::setState(WorkerState state)
{
    if (_state == state)
    {
        // A repeated request for the same waiting state must also look at the
        // children again: the "finished" signal may already have been lost.
        if (state == WorkerStateWaitingChildren)
            scheduleChildrenRecheck();
        return;
    }
    _state = state;
    emit stateChanged();
    // Any way into the waiting state arms the safety net below.
    if (state == WorkerStateWaitingChildren)
    {
        scheduleChildrenRecheck();
        qWarning("Unique: worker %s waits for children: %d without an answer",
                 qPrintable(_id), unfinishedChildren().size());
    }
    else if (_childrenRecheckTimer && _childrenRecheckTimer->isActive()
             && !_childrenAnsweredPending)
        _childrenRecheckTimer->stop();
    // A worker that waits for a permission, a continuation or its children can stay
    // in that state forever when nobody looks at its chat. Say so and ask.
    if (state == WorkerStateWaitingApproval
        || state == WorkerStateWaitingContinuation
        || state == WorkerStateWaitingChildren)
        QTimer::singleShot(15000, this, SLOT(sltAskUserWhatToDo()));
    else
        _attentionAsked = false;
}

//----------------------------------------------

Worker *Worker::parentWorker() const
{
    return _parentWorker;
}

//----------------------------------------------

void Worker::setParentWorker(Worker *parent)
{
    _parentWorker = parent;
}

//----------------------------------------------

QList<Worker *> Worker::children() const
{
    return _children;
}

//----------------------------------------------

bool Worker::answeredState(WorkerState state) const
{
    return state == WorkerStateCompleted || state == WorkerStateFailed;
}

//----------------------------------------------

QList<Worker *> Worker::unfinishedChildren() const
{
    QList<Worker *> list;
    foreach (Worker *child, _children)
    {
        // Group peers are not tasks: the chief does not wait for their complete_task.
        if (child && !child->isGroupInterlocutor() && !child->hasAnswered())
            list.append(child);
    }
    return list;
}

//----------------------------------------------

bool Worker::hasUnfinishedChildren() const
{
    return !unfinishedChildren().isEmpty();
}

//----------------------------------------------

bool Worker::hasAnswered() const
{
    return _completed || answeredState(_state);
}

//----------------------------------------------

void Worker::addChild(Worker *child)
{
    if (!child)
        return;
    if (_children.contains(child))
        return;
    _children.append(child);
    child->setParentWorker(this);
    connect(child, SIGNAL(finished()), this, SLOT(sltChildFinished()));
    // Children's stateChanged is intentionally not forwarded upward: the main window
    // is subscribed to every worker directly, and a cascade along the parent chain
    // caused a full UI rebuild per depth level on one change.
}

//----------------------------------------------

void Worker::detachChild(Worker *child)
{
    if (!child)
        return;
    disconnect(child, SIGNAL(finished()), this, SLOT(sltChildFinished()));
    _children.removeAll(child);
    _delegatedThisBatch.removeAll(child);
    if (child->parentWorker() == this)
        child->setParentWorker(0);
}

//----------------------------------------------

Worker *Worker::childById(QString id) const
{
    const QString trimmed = id.trimmed();
    if (trimmed.isEmpty())
        return 0;
    foreach (Worker *child, _children)
    {
        if (child && child->id() == trimmed)
            return child;
    }
    return 0;
}

//----------------------------------------------

static QString normalizeAssignment(QString text)
{
    QString t = text.trimmed().toLower();
    t.replace(QRegExp(QString::fromUtf8("\\s+")), QString::fromUtf8(" "));
    return t;
}

//----------------------------------------------

static QSet<QString> assignmentTokens(QString text)
{
    QSet<QString> tokens;
    const QString normalized = normalizeAssignment(text);
    QRegExp re(QString::fromUtf8("[a-z0-9_./\\\\+-]+"));
    int pos = 0;
    while ((pos = re.indexIn(normalized, pos)) != -1)
    {
        const QString word = re.cap(0);
        if (word.size() >= 3)
            tokens.insert(word);
        pos += re.matchedLength();
    }
    return tokens;
}

//----------------------------------------------

static double assignmentScore(QString left, QString right)
{
    const QString a = normalizeAssignment(left);
    const QString b = normalizeAssignment(right);
    if (a.isEmpty() || b.isEmpty())
        return 0;
    if (a == b)
        return 1;
    const int minLen = qMin(a.size(), b.size());
    if (minLen >= 16 && (a.contains(b) || b.contains(a)))
        return 0.86;

    const QSet<QString> ta = assignmentTokens(left);
    const QSet<QString> tb = assignmentTokens(right);
    if (ta.isEmpty() || tb.isEmpty())
        return 0;
    int overlap = 0;
    foreach (const QString &token, ta)
    {
        if (tb.contains(token))
            ++overlap;
    }
    if (overlap < 2)
        return 0;
    const int denom = ta.size() + tb.size() - overlap;
    if (denom <= 0)
        return 0;
    return double(overlap) / double(denom);
}

//----------------------------------------------

Worker *Worker::findChildForAssignment(WorkerType type, QString workerId,
                                       QString task) const
{
    const QString id = workerId.trimmed();
    if (!id.isEmpty())
        return childById(id);

    Worker *best = 0;
    double bestScore = 0;
    int ties = 0;
    foreach (Worker *child, _children)
    {
        if (!child || child->type() != type)
            continue;
        const double score = assignmentScore(child->task(), task);
        if (score < 0.48)
            continue;
        if (score > bestScore + 0.02)
        {
            best = child;
            bestScore = score;
            ties = 0;
        }
        else if (best && qAbs(score - bestScore) <= 0.02)
            ++ties;
    }
    if (ties > 0)
        return 0;
    return best;
}

//----------------------------------------------

/** Preset of a child as a reference: its own, or the first of its role and profile. */
static QString childPresetId(const Worker *child)
{
    if (!child)
        return QString();
    const QString own = child->presetId().trimmed();
    if (!own.isEmpty())
        return own;
    return AppSettings::instance()
        ->presetForWorker(child->type(), child->llmProfileId())
        .id.trimmed();
}

QString Worker::childrenSummary() const
{
    if (_children.isEmpty())
        return QString::fromUtf8("No child workers.");

    QString text = QString::fromUtf8("Child workers (%1):\n").arg(_children.size());
    foreach (Worker *child, _children)
    {
        if (!child)
            continue;
        const QString presetId = childPresetId(child);
        text += QString::fromUtf8("\n- id=%1 type=%2 preset=%3 state=%4\n  task: %5\n")
                    .arg(child->id(),
                         workerTypeToString(child->type()),
                         presetId.isEmpty() ? QString::fromUtf8("(none)") : presetId,
                         workerStateToString(child->state()),
                         child->task().trimmed());
        const QString result = child->result().trimmed();
        if (!result.isEmpty())
        {
            QString preview = result;
            if (preview.size() > 240)
                preview = preview.left(237) + QString::fromUtf8("...");
            text += QString::fromUtf8("  last result: %1\n").arg(preview);
        }
    }
    return text;
}

//----------------------------------------------

bool Worker::canAcceptFollowUp() const
{
    if (!_session || !_session->agent())
        return false;
    if (_session->agent()->isBusy())
        return false;
    if (_state == WorkerStateWaitingApproval
        || _state == WorkerStateWaitingChildren
        || _state == WorkerStateWaitingContinuation)
        return false;
    return true;
}

//----------------------------------------------

void Worker::sendFollowUp(QString message)
{
    const QString trimmed = message.trimmed();
    if (trimmed.isEmpty() || !_session || !_session->agent())
        return;
    stampTurnAuthor();
    _parkForGroupDialogue = false;
    _completed = false;
    _skipIdleComplete = false;
    _needsParentReport = false;
    _parentReportNudged = false;
    _userStopped = false;
    _resumeContinueChat = false;
    _lastError.clear();
    _result.clear();
    clearWorkPlan();
    setState(WorkerStateRunning);

    WorkerManager *manager = qobject_cast<WorkerManager *>(parent());
    if (manager && workerTaskKindIsMediaExecutor(manager->modalityOf(this)))
    {
        _task = trimmed;
        pushTaskAnchor();
        _session->agent()->recordLocalExchange(
            trimmed, QString(), AgentUserIngressFollowUp);
        bool ok = false;
        const QString report = manager->runMediaExecutor(this, &ok);
        _lastAssistant = report;
        _session->agent()->recordLocalExchange(
            QString(), report, AgentUserIngressFollowUp);
        complete(report, ok);
        return;
    }

    // A follow-up from the parent does not fold history in advance. Compression
    // runs on its own when context approaches the limit.
    if (isTool())
    {
        // A clarification continues the current run's conversation; new tasks
        // reset the history in beginToolRun().
        _session->agent()->sendUserMessage(trimmed, AgentUserIngressAssignment);
        return;
    }
    // Do not disguise group action prompts as a follow-up from the parent
    // (otherwise the model thinks the assignment was reopened).
    const bool groupAction =
        trimmed.startsWith(QString::fromUtf8("[Your turn as narrator]"))
        || trimmed.startsWith(QString::fromUtf8("[Group VOTE required]"))
        || trimmed.startsWith(QString::fromUtf8("[Group dialogue DONE]"))
        || trimmed.startsWith(QString::fromUtf8("[Waiting]"))
        || trimmed.startsWith(QString::fromUtf8("[Waiting for other votes]"));
    if (groupAction)
    {
        _session->agent()->sendUserMessage(trimmed, AgentUserIngressGroup);
        return;
    }
    _session->agent()->sendUserMessage(
        QString::fromUtf8(
            "Follow-up from your parent worker. Continue the SAME assignment; "
            "do not start from scratch unless the parent explicitly asks.\n\n%1")
            .arg(trimmed),
        AgentUserIngressFollowUp);
}

//----------------------------------------------

void Worker::beginFollowUp(QString message)
{
    const QString trimmed = message.trimmed();
    if (trimmed.isEmpty())
        return;
    _pendingFollowUps.append(trimmed);
    _pendingAuthors.append(_incomingAuthor.trimmed());
    _incomingAuthor.clear();
    _userStopped = false;
    if (canAcceptFollowUp())
        sltFlushFollowUps();
}

//----------------------------------------------

void Worker::clearPendingFollowUps()
{
    _pendingFollowUps.clear();
    _pendingAuthors.clear();
    // Clarifications are not dropped here: they live in the agent queue and a normal
    // completion must deliver them. Only an explicit stop discards the queue.
}

//----------------------------------------------

bool Worker::hasPendingClarifications() const
{
    return !_pendingClarifications.isEmpty();
}

//----------------------------------------------

void Worker::queueUserClarification(QString message)
{
    const QString trimmed = message.trimmed();
    if (trimmed.isEmpty())
        return;
    if (!_session || !_session->agent())
        return;
    _pendingClarifications.append(trimmed);
    sltFlushClarifications();
}

//----------------------------------------------

void Worker::sltFlushClarifications()
{
    if (_userStopped || _completed)
        return;
    if (_pendingClarifications.isEmpty())
        return;
    if (!_session || !_session->agent())
        return;
    Agent *agent = _session->agent();
    const QString text = _pendingClarifications.takeFirst();
    // Deliberately not sendFollowUp(): that path clears the work plan and resets
    // the report counters, which would break the task the user only wanted to
    // refine. The plan, the state and the counters stay untouched.
    const QString prefix = AppLocale::instance()->model(
        QString::fromUtf8("user_clarification"),
        QString::fromUtf8(
            "The user adds a clarification to the task you are doing now. "
            "Keep the current plan and continue from where you are: do not start "
            "over and do not drop finished steps.\n\n"));
    agent->setTurnAuthor(tr("User"));
    // The agent owns delivery: while a run is going the text is pulled in at the next
    // request boundary, otherwise it goes out as an ordinary user message.
    agent->queueUserInjection(prefix + text, AgentUserIngressFollowUp);
    if (!_pendingClarifications.isEmpty())
        QMetaObject::invokeMethod(this, "sltFlushClarifications", Qt::QueuedConnection);
}

//----------------------------------------------

bool Worker::hasPendingFollowUps() const
{
    return !_pendingFollowUps.isEmpty();
}

//----------------------------------------------

void Worker::sltFlushFollowUps()
{
    if (_userStopped)
        return;
    if (_pendingFollowUps.isEmpty())
        return;
    if (!canAcceptFollowUp())
        return;
    WorkerManager *manager = qobject_cast<WorkerManager *>(parent());
    if (manager && !manager->canStartNow())
    {
        // No free slots: join the manager queue, not only when state is Queued.
        _completed = false;
        _skipIdleComplete = true;
        _result.clear();
        manager->requestStart(this);
        return;
    }
    const QString next = _pendingFollowUps.takeFirst();
    const QString author = _pendingAuthors.isEmpty() ? QString() : _pendingAuthors.takeFirst();
    _incomingAuthor = author;
    sendFollowUp(next);
}

//----------------------------------------------

ChatSession *Worker::session() const
{
    return _session;
}

//----------------------------------------------

void Worker::setSession(ChatSession *session)
{
    if (_session == session)
        return;
    if (_session && _session->agent())
        disconnect(_session->agent(), 0, this, 0);
    _session = session;
    bindAgent();
}

//----------------------------------------------

void Worker::bindAgent()
{
    if (!_session || !_session->agent())
        return;
    connect(_session->agent(), SIGNAL(busyChanged(bool)),
            this, SLOT(sltBusyChanged(bool)));
    connect(_session->agent(), SIGNAL(requestCompleted()),
            this, SLOT(sltClarificationWindow()));
    connect(_session->agent(), SIGNAL(assistantMessage(QString)),
            this, SLOT(sltAssistantMessage(QString)));
    connect(_session->agent(), SIGNAL(failed(QString)),
            this, SLOT(sltFailed(QString)));
    connect(_session->agent(), SIGNAL(toolBatchFinished()),
            this, SLOT(sltToolBatchFinished()));
    // A child that ends its turn without complete_task leaves the parent without a
    // report: that must not pass silently, ask the user instead.
    connect(_session->agent(), SIGNAL(busyChanged(bool)),
            this, SLOT(sltCheckIdleWithoutReport(bool)));
    pushTaskAnchor();
}

//----------------------------------------------

QString Worker::task() const
{
    return _task;
}

//----------------------------------------------

void Worker::setTask(QString task)
{
    _task = task;
    pushTaskAnchor();
}

//----------------------------------------------

void Worker::pushTaskAnchor()
{
    if (!_session || !_session->agent())
        return;
    // The task wording from the parent (or the user query for the main
    // chat) stays verbatim when context is compressed. For a tool the task
    // is the next run request and must not be pinned: the tool's purpose
    // is already in the system prompt.
    _session->agent()->setTaskAnchor(isTool() ? QString() : _task);
}

//----------------------------------------------

QString Worker::title() const
{
    return _title;
}

//----------------------------------------------

void Worker::setTitle(QString title)
{
    QString clean = title.simplified();
    if (clean.size() > 80)
        clean = clean.left(77) + QString::fromUtf8("…");
    if (_title == clean)
        return;
    _title = clean;
    emit stateChanged();
}

//----------------------------------------------

QString Worker::personName() const
{
    return _personName;
}

//----------------------------------------------

void Worker::setPersonName(QString name)
{
    const QString clean = name.simplified();
    if (_personName == clean)
        return;
    _personName = clean;
    emit stateChanged();
}

//----------------------------------------------

QString Worker::shortName() const
{
    const QString person = _personName.trimmed();
    if (!person.isEmpty())
        return person;
    if (isTool())
    {
        const QString tool = toolName().trimmed();
        if (!tool.isEmpty())
            return tool;
        return tr("Tool");
    }
    return tr("Executor");
}

//----------------------------------------------

void Worker::setIncomingAuthor(const QString &name)
{
    _incomingAuthor = name.trimmed();
}

//----------------------------------------------

void Worker::stampTurnAuthor()
{
    if (!_session || !_session->agent())
        return;
    QString author = _incomingAuthor.trimmed();
    _incomingAuthor.clear();
    if (author.isEmpty() && _parentWorker)
        author = _parentWorker->shortName();
    if (author.isEmpty())
        author = tr("User");
    _session->agent()->setTurnAuthor(author);
}

//----------------------------------------------

QString Worker::llmProfileId() const
{
    return _llmProfileId;
}

//----------------------------------------------

void Worker::setLlmProfileId(QString id)
{
    const QString clean = id.trimmed();
    if (_llmProfileId == clean)
        return;
    _llmProfileId = clean;
}

//----------------------------------------------

QString Worker::presetId() const
{
    return _presetId;
}

//----------------------------------------------

void Worker::setPresetId(QString id)
{
    const QString clean = id.trimmed();
    if (_presetId == clean)
        return;
    _presetId = clean;
}

//----------------------------------------------

QString Worker::groupId() const
{
    return _groupId;
}

//----------------------------------------------

void Worker::setGroupId(QString id)
{
    _groupId = id.trimmed();
}

//----------------------------------------------

GroupRole Worker::groupRole() const
{
    return _groupRole;
}

//----------------------------------------------

void Worker::setGroupRole(GroupRole role)
{
    _groupRole = role;
}

//----------------------------------------------

bool Worker::isGroupChief() const
{
    return _groupRole == GroupRoleChief && !_groupId.isEmpty();
}

//----------------------------------------------

bool Worker::isGroupInterlocutor() const
{
    return _groupRole == GroupRoleInterlocutor && !_groupId.isEmpty();
}

//----------------------------------------------

bool Worker::canSpawnChildren() const
{
    if (isGroupInterlocutor() || isTool() || isBlitzRootWorker())
        return false;
    return type() == WorkerTypeExecutor;
}

//----------------------------------------------

QString Worker::displayLabel() const
{
    QString taskPart = _title;
    if (taskPart.isEmpty())
        taskPart = shortLabelFromTask(_task);
    if (!_personName.isEmpty() && !taskPart.isEmpty())
        return _personName + QString::fromUtf8(" — ") + taskPart;
    if (!_personName.isEmpty())
        return _personName;
    return taskPart;
}

//----------------------------------------------

QString Worker::shortLabelFromTask(QString task)
{
    // Task texts of neighboring workers start with the same preamble
    // (project, rules, context), so the first 40 characters do not tell
    // them apart. Look for a line with an explicit task title, otherwise take the first
    // meaningful line without markdown noise.
    const QStringList rawLines = task.split(QChar('\n'));
    QStringList lines;
    foreach (const QString &raw, rawLines)
    {
        const QString line = raw.simplified();
        if (!line.isEmpty())
            lines.append(line);
    }
    if (lines.isEmpty())
        return QString();

    static const QRegExp marker(
        QString::fromUtf8("^[#*\\-\\s]*(?:\\*\\*)?\\s*(?:задача|подзадача|цель|название|заголовок|"
                          "task|subtask|goal|title|objective)\\s*(?:\\*\\*)?\\s*[:：—\\-]\\s*(.+)$"),
        Qt::CaseInsensitive);
    QString picked;
    foreach (const QString &line, lines)
    {
        if (marker.indexIn(line) == 0)
        {
            picked = marker.cap(1);
            break;
        }
    }
    if (picked.isEmpty())
    {
        // A markdown heading at the start is the best candidate.
        foreach (const QString &line, lines)
        {
            if (line.startsWith(QChar('#')))
            {
                picked = line;
                break;
            }
        }
    }
    if (picked.isEmpty())
        picked = lines.first();

    picked.remove(QRegExp(QString::fromUtf8("^[#*\\-\\d.)\\s]+")));
    picked.remove(QString::fromUtf8("**"));
    picked = picked.simplified();
    // Cut at a sentence boundary if the gist fits in the first sentence.
    const int stop = picked.indexOf(QRegExp(QString::fromUtf8("[.!?;]\\s")));
    if (stop >= 12)
        picked = picked.left(stop);
    if (picked.size() > 60)
        picked = picked.left(57) + QString::fromUtf8("…");
    return picked;
}

//----------------------------------------------

QString Worker::result() const
{
    return _result;
}

//----------------------------------------------

void Worker::setResult(QString result)
{
    _result = result;
}

//----------------------------------------------

QString Worker::lastError() const
{
    return _lastError;
}

//----------------------------------------------

QString Worker::lastAssistant() const
{
    return _lastAssistant;
}

//----------------------------------------------

QString Worker::permissionAction() const
{
    return _permissionAction;
}

//----------------------------------------------

int Worker::depth() const
{
    int d = 0;
    const Worker *walk = _parentWorker;
    while (walk)
    {
        ++d;
        walk = walk->parentWorker();
    }
    return d;
}

//----------------------------------------------

bool Worker::isRoot() const
{
    return _parentWorker == 0 && _type != WorkerTypeTool;
}

//----------------------------------------------

bool Worker::isBlitzRootWorker() const
{
    if (!isRoot() || isTool())
        return false;
    WorkerManager *manager = qobject_cast<WorkerManager *>(parent());
    return manager && manager->isBlitzRootWorker(const_cast<Worker *>(this));
}

//----------------------------------------------

bool Worker::isTool() const
{
    return _type == WorkerTypeTool;
}

//----------------------------------------------

bool Worker::isUserStopped() const
{
    return _userStopped;
}

//----------------------------------------------

QString Worker::toolName() const
{
    return _toolName;
}

//----------------------------------------------

void Worker::setToolName(QString name)
{
    _toolName = name.simplified();
}

//----------------------------------------------

QString Worker::toolPurpose() const
{
    return _toolPurpose;
}

//----------------------------------------------

void Worker::setToolPurpose(QString purpose)
{
    _toolPurpose = purpose.trimmed();
}

//----------------------------------------------

void Worker::noteFileChanged(QString path)
{
    QString rel = path.trimmed();
    rel.replace(QChar('\\'), QChar('/'));
    while (rel.startsWith(QString::fromUtf8("./")))
        rel.remove(0, 2);
    if (rel.isEmpty())
        return;
    if (!_changedFiles.contains(rel))
        _changedFiles.append(rel);
    ProjectBrief::instance()->invalidate();
}

//----------------------------------------------

QStringList Worker::changedFiles() const
{
    return _changedFiles;
}

//----------------------------------------------

void Worker::setChangedFiles(const QStringList &files)
{
    _changedFiles.clear();
    foreach (const QString &item, files)
    {
        QString rel = item.trimmed();
        rel.replace(QChar('\\'), QChar('/'));
        while (rel.startsWith(QString::fromUtf8("./")))
            rel.remove(0, 2);
        if (!rel.isEmpty() && !_changedFiles.contains(rel))
            _changedFiles.append(rel);
    }
}

//----------------------------------------------

QString Worker::changedFilesText() const
{
    if (_changedFiles.isEmpty())
        return QString();
    QString text = QString::fromUtf8("Files changed:");
    foreach (const QString &item, _changedFiles)
        text += QString::fromUtf8("\n- ") + item;
    return text;
}

//----------------------------------------------

bool Worker::toolInterrupted() const
{
    return _toolInterrupted;
}

//----------------------------------------------

void Worker::setToolInterrupted(bool on)
{
    _toolInterrupted = on;
}

//----------------------------------------------

bool Worker::toolIsFree() const
{
    if (!isTool())
        return false;
    if (!_session || !_session->agent())
        return false;
    if (_session->agent()->isBusy())
        return false;
    if (_state == WorkerStateRunning || _state == WorkerStateQueued
        || _state == WorkerStateWaitingApproval
        || _state == WorkerStateWaitingContinuation
        || _state == WorkerStateWaitingChildren)
        return false;
    return true;
}

//----------------------------------------------

void Worker::beginToolRun(QString message, bool clarifying)
{
    // A new task starts from scratch: the tool sees only the system prompt and
    // this request. A clarification continues the run that is still in progress.
    const QString trimmed = message.trimmed();
    if (trimmed.isEmpty())
        return;
    _toolInterrupted = false;
    _changedFiles.clear();
    WorkerManager *manager = qobject_cast<WorkerManager *>(parent());
    const bool media = manager
            && workerTaskKindIsMediaExecutor(manager->modalityOf(this));
    // Media tools keep their previous behaviour (every run is a follow-up).
    if (media && _toolStarted)
    {
        beginFollowUp(trimmed);
        return;
    }
    if (!media && _toolStarted && clarifying)
    {
        beginFollowUp(trimmed);
        return;
    }
    _toolStarted = true;
    _task = trimmed;
    // After restore a tool may be marked as having answered.
    // Otherwise requestStart() silently refuses to start it.
    _completed = false;
    if (!media && _session && _session->agent())
    {
        // Content may be loaded lazily; load it before clearing so the old
        // snapshot cannot come back in startTask().
        _session->ensureContentLoaded();
        _session->agent()->clearHistory();
    }
    if (answeredState(_state))
        setState(WorkerStateIdle);
    if (manager)
        manager->requestStart(this);
    else
        startTask();
}

//----------------------------------------------

bool Worker::waitingForTool() const
{
    return _waitingForTool > 0;
}

//----------------------------------------------

void Worker::setWaitingForTool(bool waiting)
{
    if (waiting)
        ++_waitingForTool;
    else if (_waitingForTool > 0)
        --_waitingForTool;
}

//----------------------------------------------

void Worker::parkForGroupDialogue()
{
    _parkForGroupDialogue = true;
    _skipIdleComplete = true;
}

//----------------------------------------------

void Worker::setVerification(bool present, bool passed, QString command, QString output,
                             QString artifact, QString digest)
{
    _hasVerification = present;
    _verificationPassed = present && passed;
    _verificationCommand = command.trimmed();
    _verificationOutput = output.trimmed();
    _verificationArtifact = artifact.trimmed();
    _verificationDigest = digest.trimmed();
}

//----------------------------------------------

bool Worker::hasVerification() const
{
    return _hasVerification;
}

//----------------------------------------------

bool Worker::verificationPassed() const
{
    return _hasVerification && _verificationPassed;
}

//----------------------------------------------

QString Worker::verificationCommand() const
{
    return _verificationCommand;
}

//----------------------------------------------

QString Worker::verificationOutput() const
{
    return _verificationOutput;
}

//----------------------------------------------

QString Worker::verificationArtifact() const
{
    return _verificationArtifact;
}

//----------------------------------------------

QString Worker::verificationDigest() const
{
    return _verificationDigest;
}

//----------------------------------------------

void Worker::noteToolBatch()
{
    ++_toolBatchCount;
}

//----------------------------------------------

int Worker::toolBatchCount() const
{
    return _toolBatchCount;
}

//----------------------------------------------

int Worker::subtreeToolBatches() const
{
    int total = _toolBatchCount;
    foreach (Worker *child, _children)
    {
        if (child)
            total += child->subtreeToolBatches();
    }
    return total;
}

//----------------------------------------------

qint64 Worker::startedAtMs() const
{
    return _startedAtMs;
}

//----------------------------------------------

qint64 Worker::subtreeElapsedMs() const
{
    qint64 start = _startedAtMs;
    foreach (Worker *child, _children)
    {
        if (!child || child->startedAtMs() <= 0)
            continue;
        if (start <= 0 || child->startedAtMs() < start)
            start = child->startedAtMs();
    }
    if (start <= 0)
        return 0;
    return QDateTime::currentMSecsSinceEpoch() - start;
}

//----------------------------------------------

int Worker::subtreeBatchLimit() const
{
    return WorkerManager::maxSubtreeToolBatches() + _subtreeBatchAllowance;
}

//----------------------------------------------

qint64 Worker::subtreeMsLimit() const
{
    return WorkerManager::maxSubtreeMs() + _subtreeMsAllowance;
}

//----------------------------------------------

bool Worker::requestSubtreeBudgetGrant(int grantBatches, qint64 grantMs)
{
    if (_userStopped)
        return false;
    _subtreeBudgetGranted = false;
    _pendingSubtreeGrantBatches = qMax(0, grantBatches);
    _pendingSubtreeGrantMs = qMax(qint64(0), grantMs);

    const int usedBatches = subtreeToolBatches();
    const int limitBatches = subtreeBatchLimit();
    const int usedMin = int(subtreeElapsedMs() / 60000);
    const int limitMin = int(subtreeMsLimit() / 60000);
    const QString text = tr(
        "Subtree budget exhausted.\n"
        "Tool batches: %1 / %2. Time: ≈%3 / %4 min.\n"
        "Reset the limits (+%5 batches, +%6 min) and continue creating children?")
                             .arg(usedBatches)
                             .arg(limitBatches)
                             .arg(usedMin)
                             .arg(limitMin)
                             .arg(_pendingSubtreeGrantBatches)
                             .arg(int(_pendingSubtreeGrantMs / 60000));

    setState(WorkerStateWaitingApproval);
    _subtreeBudgetPromptText = text;
    emit subtreeBudgetRequested(text);

    _subtreeBudgetLoopActive = true;
    QEventLoop loop;
    connect(this, SIGNAL(subtreeBudgetResolved()), &loop, SLOT(quit()));
    loop.exec();
    _subtreeBudgetLoopActive = false;
    _subtreeBudgetPromptText.clear();

    if (_state == WorkerStateWaitingApproval)
        setState(WorkerStateRunning);
    return _subtreeBudgetGranted;
}

//----------------------------------------------

void Worker::resolveSubtreeBudget(bool granted)
{
    _subtreeBudgetGranted = granted;
    if (granted)
    {
        _subtreeBatchAllowance += _pendingSubtreeGrantBatches;
        _subtreeMsAllowance += _pendingSubtreeGrantMs;
    }
    _pendingSubtreeGrantBatches = 0;
    _pendingSubtreeGrantMs = 0;
    emit subtreeBudgetResolved();
}

//----------------------------------------------

bool Worker::isWaitingSubtreeBudget() const
{
    return _subtreeBudgetLoopActive;
}

//----------------------------------------------

QString Worker::subtreeBudgetPromptText() const
{
    return _subtreeBudgetPromptText;
}

//----------------------------------------------

void Worker::applyPersistedState(WorkerState state, QString result,
                                 QString lastError, QString lastAssistant,
                                 QString permissionAction)
{
    _result = result;
    _lastError = lastError;
    _lastAssistant = lastAssistant;
    _permissionAction = permissionAction;
    _skipIdleComplete = false;
    _resumeContinueChat = false;
    if (isTool())
        _toolStarted = !_task.trimmed().isEmpty();

    if (answeredState(state))
    {
        _completed = true;
        _state = state;
        return;
    }

    if (state == WorkerStateIdle && !isRoot() && !result.trimmed().isEmpty())
    {
        _completed = true;
        _state = WorkerStateCompleted;
        return;
    }

    _completed = false;
    if (state == WorkerStateWaitingContinuation
        || state == WorkerStateWaitingApproval
        || state == WorkerStateWaitingChildren)
        _skipIdleComplete = true;
    _state = state;
}

//----------------------------------------------

void Worker::resumeAfterRestore()
{
    if (_completed || hasAnswered())
        return;

    if (isTool())
    {
        // The requesting worker no longer waits for the result after a restart:
        // just free the tool for new runs.
        _completed = true;
        _skipIdleComplete = false;
        _pendingFollowUps.clear();
        _pendingAuthors.clear();
        if (!_result.trimmed().isEmpty() || _toolStarted)
            _state = WorkerStateCompleted;
        else
            _state = WorkerStateIdle;
        return;
    }

    if (_state == WorkerStateQueued)
    {
        WorkerManager *manager = qobject_cast<WorkerManager *>(parent());
        _state = WorkerStateIdle;
        if (manager)
            manager->requestStart(this);
        else
            startTask();
        return;
    }

    // Chat history is loaded only where it is needed immediately. Tools do not
    // load it, and a queued worker reads it itself in startTask(). Previously,
    // opening a project read the chats of every unfinished worker in a row.
    if (_session)
        _session->ensureContentLoaded();

    if (_state == WorkerStateWaitingChildren)
    {
        if (!hasUnfinishedChildren())
            QMetaObject::invokeMethod(this, "sltFinishWaitingChildren",
                                      Qt::QueuedConnection);
        return;
    }

    if (_state == WorkerStateWaitingApproval)
    {
        QString action = _permissionAction.trimmed();
        if (action.isEmpty())
            action = QString::fromUtf8("Pending action");
        emit permissionRequested(action);
        return;
    }

    if (_state == WorkerStateWaitingContinuation)
    {
        QString error = _lastError.trimmed();
        if (error.isEmpty())
            error = QString::fromUtf8("Application was restarted. Continue the task.");
        emit continuationRequested(error);
        return;
    }

    if (isRoot() && _state == WorkerStateIdle)
        return;

    _skipIdleComplete = true;
    _resumeContinueChat = (_state == WorkerStateRunning);
    if (_lastError.trimmed().isEmpty())
        _lastError = QString::fromUtf8(
            "Application was restarted. Continue the assigned task from the current history.");
    setState(WorkerStateWaitingContinuation);
    emit continuationRequested(_lastError);
}

//----------------------------------------------

void Worker::quitBlockingLoops()
{
    _pendingFollowUps.clear();
    _pendingAuthors.clear();
    _completed = true;
    _skipIdleComplete = true;
    _permissionLoopActive = false;
    _consoleInputSent = false;
    _consoleInputLoopActive = false;
    _consoleInputTranscript.clear();
    emit permissionResolved();
    emit consoleInputResolved();
    emit continuationResolved();
    emit subtreeBudgetResolved();
    emit finished();
}

//----------------------------------------------

void Worker::beginUserStop()
{
    _userStopped = true;
    _skipIdleComplete = true;
    _parkForGroupDialogue = false;
    _pendingFollowUps.clear();
    _pendingAuthors.clear();
    _delegatedThisBatch.clear();
    if (_session && _session->agent())
        _session->agent()->abort(tr("worker stopped"), false);
    _permissionLoopActive = false;
    _consoleInputSent = false;
    _consoleInputLoopActive = false;
    _consoleInputTranscript.clear();
    emit permissionResolved();
    emit consoleInputResolved();
    emit continuationResolved();
    emit subtreeBudgetResolved();
}

//----------------------------------------------

void Worker::finishUserStop()
{
    if (!_userStopped)
        return;
    if (isRoot())
    {
        _completed = false;
        _skipIdleComplete = false;
        _userStopped = false;
        setState(WorkerStateIdle);
        return;
    }
    if (!hasAnswered())
    {
        complete(QString::fromUtf8("STOPPED: the user stopped all workers."), false);
    }
}

//----------------------------------------------

void Worker::forceStop()
{
    beginUserStop();
    finishUserStop();
}

//----------------------------------------------

void Worker::forceReportToParent()
{
    if (isRoot())
        return;
    if (_session && _session->agent())
        _session->agent()->abort(tr("worker stopped, work ended"));
    _userStopped = true;
    _skipIdleComplete = true;
    _pendingFollowUps.clear();
    _pendingAuthors.clear();
    QString report = composeParentReport();
    if (report.trimmed().isEmpty())
        report = _lastAssistant.trimmed();
    if (report.trimmed().isEmpty())
        report = QString::fromUtf8(
            "FORCED REPORT: the user interrupted the worker and sent this report.");
    else
        report = QString::fromUtf8("FORCED REPORT (user interrupted the worker):\n")
                 + report;
    _completed = false;
    complete(report, true);
}

//----------------------------------------------

QString Worker::composeStartPrefix() const
{
    return composeStartPrefixInternal(true);
}

//----------------------------------------------

QString Worker::composeStartPrefixWithoutDocs() const
{
    return composeStartPrefixInternal(false);
}

//----------------------------------------------

QString Worker::composeStartPrefixInternal(bool includeDocs) const
{
    // A tool is outside the worker tree: no workspace card, lesson index,
    // tree state or parent handoff. Its context is tool.txt plus the request.
    // A blitz root has its own short prompt and no startup prefix at all.
    if (isTool() || isBlitzRootWorker())
        return QString();
    QStringList parts;
    WorkerManager *manager = qobject_cast<WorkerManager *>(parent());
    if (manager)
    {
        const QString startup = manager->startupContextFor(const_cast<Worker *>(this), includeDocs);
        if (!startup.trimmed().isEmpty())
            parts.append(startup);
    }
    if (_parentWorker)
    {
        QString arch = _parentWorker->architecture().trimmed();
        if (!arch.isEmpty())
        {
            if (arch.size() > 1500)
                arch = arch.left(1497) + QString::fromUtf8("...");
            parts.append(QString::fromUtf8("Architecture (from your manager):\n") + arch);
        }
        // The child already receives its assignment, so the parent text is only a
        // pointer to the goal; sibling reports are cut hard.
        QString handoff = QString::fromUtf8(
            "CONTEXT HANDOFF (use this; do not ignore):\n"
            "--- parent goal ---\n%1\n")
                              .arg(_parentWorker->task().trimmed().simplified().left(600));
        QString siblings = _parentWorker->childResultsReport().trimmed().simplified();
        if (siblings.size() > 900)
            siblings = siblings.left(897) + QString::fromUtf8("...");
        if (!siblings.isEmpty())
            handoff += QString::fromUtf8("--- sibling / prior child outcomes ---\n%1\n")
                           .arg(siblings);
        handoff += QString::fromUtf8(
            "COMMUNICATION: no dialogue with siblings. Work from your parent, report via "
            "complete_task. Keep your work isolated so contexts barely overlap. Name what "
            "you own. Group dialogue uses group_speak / group_await / group_propose / "
            "group_vote only.\n");
        parts.append(handoff);
    }
    if (includeDocs)
    {
        KnowledgeStore *knowledge = manager ? manager->knowledgeStore()
                                           : KnowledgeStore::instance();
        const QString hint = knowledge ? knowledge->hintFor(_type, _task) : QString();
        if (!hint.isEmpty())
            parts.append(hint);
    }
    // The state of the tree closes the prefix: a worker reads it right before its task.
    if (manager)
    {
        const QString state = manager->stateSummaryFor(const_cast<Worker *>(this));
        if (!state.trimmed().isEmpty())
            parts.append(state);
    }
    return parts.join(QString::fromUtf8("\n\n"));
}

//----------------------------------------------

QString Worker::composeStartMessage() const
{
    const QString prefix = composeStartPrefix();
    if (prefix.isEmpty())
        return _task;
    return prefix + QString::fromUtf8("\n\n") + _task;
}

//----------------------------------------------

void Worker::startTask()
{
    if (_task.trimmed().isEmpty())
        return;
    if (!_session || !_session->agent())
        return;
    WorkerManager *manager = qobject_cast<WorkerManager *>(parent());
    if (manager)
        manager->installTools(this);
    stampTurnAuthor();
    _session->ensureContentLoaded();
    _completed = false;
    _skipIdleComplete = false;
    _needsParentReport = false;
    _parentReportNudged = false;
    _userStopped = false;
    _resumeContinueChat = false;
    _lastAssistant.clear();
    _lastError.clear();
    _result.clear();
    if (!isTool())
        _changedFiles.clear();
    clearWorkPlan();
    _actedAfterPlan = false;
    _taskFinished = false;
    _idleNudges = 0;
    _hasVerification = false;
    _verificationPassed = false;
    _verificationCommand.clear();
    _verificationOutput.clear();
    _verificationArtifact.clear();
    _verificationDigest.clear();
    _toolBatchCount = 0;
    _startedAtMs = QDateTime::currentMSecsSinceEpoch();
    setState(WorkerStateRunning);

    if (manager && workerTaskKindIsMediaExecutor(manager->modalityOf(this)))
    {
        // Image, speech, audio, video, and embedding do not use chat tool calls.
        pushTaskAnchor();
        _session->agent()->recordLocalExchange(
            _task, QString(), AgentUserIngressAssignment);
        bool ok = false;
        const QString report = manager->runMediaExecutor(this, &ok);
        _lastAssistant = report;
        _session->agent()->recordLocalExchange(
            QString(), report, AgentUserIngressAssignment);
        complete(report, ok);
        return;
    }

    if (manager)
        manager->deliverFullContextDocs(this, false);
    QString prefix = manager ? composeStartPrefixWithoutDocs() : composeStartPrefix();
    if (manager)
    {
        const QString schema = manager->teamSchemaNoteFor(this);
        if (!schema.isEmpty())
        {
            if (!prefix.isEmpty())
                prefix += QString::fromUtf8("\n\n");
            prefix += schema;
        }
    }
    if (!prefix.isEmpty())
        _session->agent()->injectContext(prefix);
    _session->agent()->sendUserMessage(_task, AgentUserIngressAssignment);
}

//----------------------------------------------

void Worker::complete(QString result, bool ok)
{
    // The task is over: the MCP instances this worker opened must not outlive it.
    McpHub::instance()->closeInstancesFor(id());
    if (!_pendingFollowUps.isEmpty())
    {
        _result = result;
        _completed = false;
        _skipIdleComplete = true;
        QMetaObject::invokeMethod(this, "sltFlushFollowUps", Qt::QueuedConnection);
        return;
    }
    if (_completed)
        return;
    // Only the model's report goes up: it already retold the children, and their
    // full results stay available through get_child_result. A children summary
    // is added only when there is no report at all.
    QString text = result.trimmed();
    if (text.isEmpty() || text == QString::fromUtf8("(no output)"))
        text = composeParentReport();
    const QString files = changedFilesText();
    if (!files.isEmpty() && !text.contains(QString::fromUtf8("Files changed:")))
        text += QString::fromUtf8("\n\n") + files;
    _completed = true;
    _childrenAnsweredPending = false;
    if (_childrenRecheckTimer && _childrenRecheckTimer->isActive())
        _childrenRecheckTimer->stop();
    if (isTool() && ok)
        _toolInterrupted = false;
    _skipIdleComplete = false;
    _needsParentReport = false;
    _parentReportNudged = false;
    _result = text;
    // The child chat must show that the report left for the parent: otherwise the
    // worker just stops and nobody can tell whether complete_task happened.
    if (!isRoot() && _session && _session->agent())
    {
        QString title = QCoreApplication::translate("UserInterface", "to parent");
        if (_parentWorker)
        {
            const QString parentTitle = _parentWorker->title().trimmed();
            if (!parentTitle.isEmpty())
                title = QCoreApplication::translate("UserInterface", "to parent «%1»").arg(parentTitle);
        }
        _session->agent()->postNotice(
            tr("Report sent to %1: %2 characters.").arg(title).arg(text.size()));
    }
    WorkerManager *manager = qobject_cast<WorkerManager *>(parent());
    if (manager)
        manager->releaseFilePaths(this);
    setState(ok ? WorkerStateCompleted : WorkerStateFailed);
    emit finished();
}

//----------------------------------------------

void Worker::registerDelegated(Worker *child)
{
    if (!child)
        return;
    if (!_delegatedThisBatch.contains(child))
        _delegatedThisBatch.append(child);
    if (!_touchedThisTurn.contains(child))
        _touchedThisTurn.append(child);
    child->markUsed();
}

//----------------------------------------------

QString Worker::childResultsReport() const
{
    QString text;
    if (isRoot())
    {
        text = QString::fromUtf8(
            "All child workers have answered. You are the top executor: there is no "
            "parent. Your next reply finishes the task: call finish_task and put the "
            "report for the user into its report argument, so the text of the reply "
            "and the call are in the SAME reply: what was asked, what each part "
            "delivered, and the outcome. A call without a report is rejected. "
            "Do not tell the user to finish the rest. "
            "Do not spawn more workers unless something failed and still needs work.\n");
    }
    else
    {
        text = QString::fromUtf8(
            "All child workers have answered. You MUST now call complete_task with YOUR "
            "report for the parent worker. Do not address the end user. "
            "Summarize the assignment, what each child delivered, and the overall outcome. "
            "That complete_task result is how the parent learns you finished.\n");
    }
    const QList<Worker *> list = _delegatedThisBatch.isEmpty() ? _children : _delegatedThisBatch;
    if (list.isEmpty())
    {
        text += QString::fromUtf8("(no child workers)\n");
        return text;
    }
    bool clipped = false;
    foreach (Worker *child, list)
    {
        if (!child)
            continue;
        text += QString::fromUtf8("\n---\n");
        text += QString::fromUtf8("id=%1 type=%2 state=%3\n")
                    .arg(child->id(),
                         workerTypeToString(child->type()),
                         workerStateToString(child->state()));
        // The full task text is already in the parent's history (the
        // delegate_task arguments). Give only a short label for orientation.
        QString task = child->task().simplified();
        if (task.size() > kChildTaskLabelChars)
            task = task.left(kChildTaskLabelChars - 3) + QString::fromUtf8("...");
        if (!task.isEmpty())
            text += QString::fromUtf8("task: %1\n").arg(task);
        text += QString::fromUtf8("result:\n");
        QString result = child->result().trimmed();
        if (result.isEmpty())
            result = QString::fromUtf8("(empty)");
        else if (result.size() > kChildResultReportChars)
        {
            result = result.left(kChildResultReportChars)
                     + QString::fromUtf8("\n...[clipped: %1 of %2 chars shown; "
                                           "call get_child_result(worker_id=%3) for the full report]")
                           .arg(kChildResultReportChars)
                           .arg(result.size())
                           .arg(child->id());
            clipped = true;
        }
        text += result;
        text += QChar('\n');
    }
    if (clipped)
        text += QString::fromUtf8(
            "\nLong reports above are clipped; fetch a full one with get_child_result "
            "only if the clipped part is really needed.\n");
    return text;
}

//----------------------------------------------

QString Worker::childOutcomesSummary() const
{
    if (_children.isEmpty())
        return QString();

    // Fresh delegations in this batch come first (priority, not a cutoff).
    QList<Worker *> ordered;
    QList<Worker *> seen;
    foreach (Worker *child, _delegatedThisBatch)
    {
        if (!child || seen.contains(child))
            continue;
        seen.append(child);
        ordered.append(child);
    }
    foreach (Worker *child, _children)
    {
        if (!child || seen.contains(child))
            continue;
        seen.append(child);
        ordered.append(child);
    }

    static const int kPerChildChars = 120;
    static const int kBlockMaxChars = 750;

    QString text = QString::fromUtf8("Child outcomes:");
    int omitted = 0;
    for (int i = 0; i < ordered.size(); ++i)
    {
        Worker *child = ordered.at(i);
        QString snippet = child->result().trimmed();
        if (snippet.isEmpty())
            snippet = QString::fromUtf8("(empty)");
        if (snippet.size() > kPerChildChars)
            snippet = snippet.left(kPerChildChars - 3) + QString::fromUtf8("...");
        const QString row = QString::fromUtf8("\n- [%1 %2] %3")
                                .arg(workerTypeToString(child->type()),
                                     workerStateToString(child->state()),
                                     snippet);
        if (text.size() + row.size() > kBlockMaxChars)
        {
            omitted = ordered.size() - i;
            break;
        }
        text += row;
    }
    if (omitted > 0)
    {
        text += QString::fromUtf8(
                    "\n... (%1 more; use get_child_result for full reports)")
                    .arg(omitted);
    }
    return text;
}

//----------------------------------------------

QString Worker::composeParentReport() const
{
    QString text;
    const QString assignment = _task.trimmed();
    if (!assignment.isEmpty())
    {
        text += QString::fromUtf8("Assignment: ");
        text += assignment;
        text += QChar('\n');
    }
    QString body = _lastAssistant.trimmed();
    if (body == QString::fromUtf8("(no output)"))
        body.clear();
    if (!body.isEmpty())
    {
        text += body;
        text += QChar('\n');
    }
    const QString kids = childOutcomesSummary();
    if (!kids.isEmpty())
    {
        text += QChar('\n');
        text += kids;
    }
    text = text.trimmed();
    if (text.isEmpty())
        return QString::fromUtf8("(no output)");
    return text;
}

//----------------------------------------------

void Worker::onChildrenAnswered()
{
    if (!isRoot())
    {
        _needsParentReport = true;
        _parentReportNudged = false;
        _skipIdleComplete = true;
    }
    if (_session && _session->agent())
        _session->agent()->appendContextNote(childResultsReport());
}

//----------------------------------------------

QString Worker::askPermission(QString action, bool offerAlways, QString alwaysKey,
                              bool forceDialog)
{
    QString key = alwaysKey.trimmed();
    if (key.isEmpty())
        key = action.trimmed();
    if (offerAlways && !key.isEmpty()
        && AppSettings::instance()->isCommandAlwaysAllowed(key))
        return QString::fromUtf8("approved: always");
    // Editing settings and profiles always asks, even with auto-approve.
    if (!forceDialog && AppSettings::instance()->autoApprovePermissions())
        return QString::fromUtf8("approved");

    _permissionResult.clear();
    _permissionAction = action;
    _permissionOfferAlways = offerAlways;
    _pendingAlwaysKey = offerAlways ? key : QString();
    setState(WorkerStateWaitingApproval);
    emit permissionRequested(action);

    _permissionLoopActive = true;
    QEventLoop loop;
    connect(this, SIGNAL(permissionResolved()), &loop, SLOT(quit()));
    loop.exec();
    _permissionLoopActive = false;

    if (_state == WorkerStateWaitingApproval)
        setState(WorkerStateRunning);
    return _permissionResult;
}

//----------------------------------------------

bool Worker::askUserQuestion(QString question, QString *answer)
{
    _askingUser = true;
    const bool sent = askConsoleInput(question, answer);
    _askingUser = false;
    if (!sent || !answer)
        return false;
    if (answer->trimmed().isEmpty())
        return false;
    return true;
}

//----------------------------------------------

bool Worker::isAskingUser() const
{
    return _askingUser;
}

//----------------------------------------------

bool Worker::askConsoleInput(QString transcript, QString *line)
{
    _consoleInputLine.clear();
    _consoleInputSent = false;
    _consoleInputTranscript = transcript;
    _consoleInputLoopActive = true;
    emit consoleInputRequested(transcript);

    QEventLoop loop;
    connect(this, SIGNAL(consoleInputResolved()), &loop, SLOT(quit()));
    loop.exec();
    _consoleInputLoopActive = false;
    if (line)
        *line = _consoleInputLine;
    return _consoleInputSent;
}

//----------------------------------------------

void Worker::resolveConsoleInput(bool sent, QString line)
{
    _consoleInputSent = sent;
    _consoleInputLine = line;
    _consoleInputLoopActive = false;
    _consoleInputTranscript.clear();
    emit consoleInputResolved();
}

//----------------------------------------------

bool Worker::isWaitingConsoleInput() const
{
    return _consoleInputLoopActive;
}

//----------------------------------------------

QString Worker::consoleInputTranscript() const
{
    return _consoleInputTranscript;
}

//----------------------------------------------

void Worker::resolvePermission(bool approved, bool always, QString comment)
{
    if (approved)
        _permissionResult = QString::fromUtf8("approved");
    else
        _permissionResult = QString::fromUtf8("rejected");
    if (approved && always && _permissionOfferAlways
        && !_pendingAlwaysKey.trimmed().isEmpty())
    {
        AppSettings::instance()->addAlwaysAllowedCommand(_pendingAlwaysKey, _permissionAction);
        _permissionResult = QString::fromUtf8("approved: always");
    }
    if (!comment.trimmed().isEmpty())
    {
        _permissionResult += QString::fromUtf8(": ");
        _permissionResult += comment.trimmed();
    }
    emit permissionResolved();

    if (_permissionLoopActive || _completed)
        return;
    if (!_session || !_session->agent() || _session->agent()->isBusy())
        return;

    _skipIdleComplete = false;
    setState(WorkerStateRunning);
    QString message = QString::fromUtf8(
        "The user answered request_permission: %1")
                          .arg(_permissionResult);
    if (!_permissionAction.trimmed().isEmpty())
    {
        message += QString::fromUtf8("\nAction: ");
        message += _permissionAction.trimmed();
    }
    message += QString::fromUtf8("\nContinue the assigned task.");
    _session->agent()->sendUserMessage(message, AgentUserIngressSystem);
}

//----------------------------------------------

bool Worker::permissionOfferAlways() const
{
    return _permissionOfferAlways;
}

//----------------------------------------------

QStringList Worker::alwaysAllowedCommands() const
{
    return QStringList();
}

//----------------------------------------------

void Worker::setAlwaysAllowedCommands(const QStringList &commands)
{
    AppSettings::instance()->addAlwaysAllowedCommands(commands);
}

//----------------------------------------------

void Worker::markUsed()
{
    _unusedParentTurns = 0;
}

//----------------------------------------------

QString Worker::currentAssignment() const
{
    if (!_task.trimmed().isEmpty())
        return _task;
    if (!_session || !_session->agent())
        return QString();
    const QList<LlmMessage> history = _session->agent()->history();
    for (int i = history.size() - 1; i >= 0; --i)
    {
        if (history.at(i).role != LlmRoleUser)
            continue;
        const QString text = history.at(i).content.trimmed();
        if (text.isEmpty())
            continue;
        if (text.startsWith(QString::fromUtf8("All child workers have answered")))
            continue;
        if (text.startsWith(QString::fromUtf8("Follow-up from your parent")))
            continue;
        if (text.startsWith(QString::fromUtf8("The user answered")))
            continue;
        if (text.startsWith(QString::fromUtf8("Previous model request failed")))
            continue;
        return text;
    }
    return QString();
}

//----------------------------------------------

bool Worker::hasWorkPlan() const
{
    return !_architecture.trimmed().isEmpty() && !_workPlan.isEmpty();
}

//----------------------------------------------

QString Worker::architecture() const
{
    return _architecture;
}

//----------------------------------------------

QList<WorkSubtask> Worker::workPlan() const
{
    return _workPlan;
}

//----------------------------------------------

bool Worker::specializationHits(QString specialization, QString text)
{
    // Short or generic words ("model", "работа") are not a domain match.
    static const char *kGeneric[] = {
        "work", "works", "task", "tasks", "file", "files", "text", "data",
        "model", "models", "worker", "workers", "tool", "tools",
        "this", "that", "with", "from", "your", "have", "and", "mode",
        "моде", "рабо", "зада", "файл", "текс", "данн", "инст", "ворк",
        "для", "или", "при", "как", "что", "это", "все", "его",
        0
    };
    const QString hayLower = text.toLower();
    QString token;
    const QString spec = specialization.toLower();
    const int n = spec.size();
    for (int i = 0; i <= n; ++i)
    {
        const bool boundary = (i == n) || !spec.at(i).isLetterOrNumber();
        if (!boundary)
        {
            token.append(spec.at(i));
            continue;
        }
        if (token.isEmpty())
            continue;
        const bool digit = token.contains(QRegExp(QString::fromUtf8("[0-9]")));
        QString key = token;
        if (token.size() >= 5)
            key = token.left(4);
        bool generic = (key.size() < 2) || (key.size() < 3 && !digit);
        if (!generic)
        {
            for (int g = 0; kGeneric[g] != 0; ++g)
            {
                if (key == QString::fromUtf8(kGeneric[g]))
                {
                    generic = true;
                    break;
                }
            }
        }
        if (!generic && hayLower.contains(key))
            return true;
        token.clear();
    }
    return false;
}

//----------------------------------------------

static bool hasInterruptedTool(const Worker *worker)
{
    if (!worker)
        return false;
    WorkerManager *manager = qobject_cast<WorkerManager *>(worker->parent());
    if (!manager)
        return false;
    foreach (Worker *tool, manager->tools())
    {
        if (tool && tool->toolInterrupted())
            return true;
    }
    return false;
}

//----------------------------------------------

static QString blockSelfPlanForStoppedTool(const Worker *worker,
                                           const QList<WorkSubtask> &items)
{
    foreach (const WorkSubtask &item, items)
    {
        if (item.how == QString::fromUtf8("tool"))
            return QString();
    }
    WorkerManager *manager = worker
                             ? qobject_cast<WorkerManager *>(worker->parent())
                             : 0;
    if (!manager)
        return QString();
    QStringList hits;
    foreach (Worker *tool, manager->tools())
    {
        if (!tool || !tool->toolInterrupted())
            continue;
        QString purpose = tool->toolPurpose().trimmed().simplified();
        if (purpose.size() > 80)
            purpose = purpose.left(77) + QString::fromUtf8("...");
        hits << QString::fromUtf8("tool_id=%1 name=\"%2\" purpose=\"%3\"")
                    .arg(tool->id(), tool->toolName(), purpose);
    }
    if (hits.isEmpty())
        return QString();
    return QString::fromUtf8(
        "These tools were stopped before they finished: %1. "
        "Mark that part how=tool and resume each one with run_tool. "
        "Do not do their work yourself.")
        .arg(hits.join(QString::fromUtf8("; ")));
}

//----------------------------------------------

static QString blockSelfPlanForSpecialist(QString ownPresetId, QString assignment,
                                          const QList<WorkSubtask> &items)
{
    bool anyDelegate = false;
    bool anyTool = false;
    QString hay = assignment.toLower();
    foreach (const WorkSubtask &item, items)
    {
        hay += QChar('\n');
        hay += item.name.toLower();
        hay += QChar('\n');
        hay += item.task.toLower();
        if (item.how == QString::fromUtf8("delegate"))
            anyDelegate = true;
        if (item.how == QString::fromUtf8("tool"))
            anyTool = true;
    }

    QStringList toolHits;
    const QList<WorkerPreset> presets = AppSettings::instance()->workerPresets();
    foreach (const WorkerPreset &preset, presets)
    {
        if (normalizeWorkerType(preset.type) != WorkerTypeTool)
            continue;
        if (!Worker::specializationHits(preset.specialization, hay))
            continue;
        QString spec = preset.specialization.trimmed().simplified();
        if (spec.size() > 80)
            spec = spec.left(77) + QString::fromUtf8("...");
        toolHits << QString::fromUtf8("preset_id=%1 specialization=\"%2\"")
                       .arg(preset.id, spec);
    }
    if (!toolHits.isEmpty() && !anyTool)
    {
        return QString::fromUtf8(
            "A tool preset matches this assignment: %1. "
            "Mark that part how=tool. Create the tool with create_tool and that "
            "preset_id, or run_tool if it already exists. Do not mark it how=delegate "
            "and do not do it yourself: an executor does not get that preset's functions.")
            .arg(toolHits.join(QString::fromUtf8("; ")));
    }

    if (anyDelegate)
        return QString();

    const QString ownId = ownPresetId.trimmed();
    if (!ownId.isEmpty())
    {
        const WorkerPreset own = AppSettings::instance()->workerPresetById(ownId);
        if (Worker::specializationHits(own.specialization, hay))
            return QString();
    }

    QStringList hits;
    foreach (const WorkerPreset &preset, presets)
    {
        if (preset.id == ownId)
            continue;
        if (normalizeWorkerType(preset.type) != WorkerTypeExecutor)
            continue;
        if (!Worker::specializationHits(preset.specialization, hay))
            continue;
        QString spec = preset.specialization.trimmed().simplified();
        if (spec.size() > 80)
            spec = spec.left(77) + QString::fromUtf8("...");
        hits << QString::fromUtf8("preset_id=%1 specialization=\"%2\"")
                    .arg(preset.id, spec);
    }
    if (hits.isEmpty())
        return QString();
    return QString::fromUtf8(
        "A worker preset matches this assignment and is not yours: %1. "
        "You must use that worker. If one from that preset is already "
        "created, reuse it with worker_id. Otherwise mark the part how=delegate "
        "and delegate_task with that preset_id and why=specialization. "
        "Do not do that part yourself.")
        .arg(hits.join(QString::fromUtf8("; ")));
}

//----------------------------------------------

QString Worker::applyWorkPlan(QString architecture, const QList<WorkSubtask> &items)
{
    const QString arch = architecture.trimmed();
    if (arch.size() < 40)
        return QString::fromUtf8(
            "Architecture is too short. Describe components, boundaries and data flow.");
    if (items.isEmpty())
        return QString::fromUtf8("The plan must list at least one subtask.");

    QList<WorkSubtask> normalized = items;
    QSet<QString> names;
    for (int i = 0; i < normalized.size(); ++i)
    {
        WorkSubtask &item = normalized[i];
        const QString name = item.name.trimmed().toLower();
        const QString task = item.task.trimmed();
        const QString complexity = item.complexity.trimmed().toLower();
        if (name.isEmpty())
            return QString::fromUtf8("Each subtask needs a name.");
        if (names.contains(name))
            return QString::fromUtf8("Duplicate subtask name: %1").arg(item.name.trimmed());
        names.insert(name);
        if (task.size() < 8)
            return QString::fromUtf8("Subtask '%1' needs a concrete task description.")
                .arg(item.name.trimmed());
        QString how = item.how.trimmed().toLower();
        if (how.isEmpty())
            how = (complexity == QString::fromUtf8("complex"))
                      ? QString::fromUtf8("delegate")
                      : QString::fromUtf8("self");
        if (how != QString::fromUtf8("self")
            && how != QString::fromUtf8("delegate")
            && how != QString::fromUtf8("tool"))
        {
            return QString::fromUtf8(
                "Subtask '%1' how must be self, delegate, or tool.")
                .arg(item.name.trimmed());
        }
        item.how = how;
        item.delegated = false;
    }

    const QString stoppedTool = blockSelfPlanForStoppedTool(this, normalized);
    if (!stoppedTool.isEmpty())
        return stoppedTool;
    if (!hasInterruptedTool(this))
    {
        const QString specialist = blockSelfPlanForSpecialist(_presetId, _task, normalized);
        if (!specialist.isEmpty())
            return specialist;
    }

    _architecture = arch;
    _workPlan = normalized;
    _actedAfterPlan = false;
    return QString();
}

//----------------------------------------------

WorkSubtask *Worker::findWorkSubtask(QString name, QString task)
{
    const QString wantName = name.trimmed().toLower();
    if (!wantName.isEmpty())
    {
        for (int i = 0; i < _workPlan.size(); ++i)
        {
            if (_workPlan.at(i).name.trimmed().toLower() == wantName)
                return &_workPlan[i];
        }
        return 0;
    }
    const QString wantTask = normalizeAssignment(task);
    if (wantTask.isEmpty())
        return 0;
    WorkSubtask *best = 0;
    int hits = 0;
    for (int i = 0; i < _workPlan.size(); ++i)
    {
        if (normalizeAssignment(_workPlan.at(i).task) == wantTask)
        {
            best = &_workPlan[i];
            ++hits;
        }
    }
    if (hits == 1)
        return best;
    return 0;
}

//----------------------------------------------

void Worker::markSubtaskDelegated(QString name)
{
    const QString want = name.trimmed().toLower();
    for (int i = 0; i < _workPlan.size(); ++i)
    {
        if (_workPlan.at(i).name.trimmed().toLower() == want)
        {
            _workPlan[i].delegated = true;
            return;
        }
    }
}

//----------------------------------------------

void Worker::noteToolRan()
{
    for (int i = 0; i < _workPlan.size(); ++i)
    {
        if (_workPlan.at(i).how == QString::fromUtf8("tool"))
            _workPlan[i].delegated = true;
    }
}

//----------------------------------------------

void Worker::clearWorkPlan()
{
    _architecture.clear();
    _workPlan.clear();
    _actedAfterPlan = false;
}

//----------------------------------------------

void Worker::noteWorkAction()
{
    if (hasWorkPlan())
        _actedAfterPlan = true;
}

//----------------------------------------------

bool Worker::needsWorkOpening() const
{
    if (!canSpawnChildren())
        return false;
    WorkerManager *manager = qobject_cast<WorkerManager *>(parent());
    if (!manager)
        return true;
    const WorkerTaskKind kind = manager->modalityOf(const_cast<Worker *>(this));
    if (workerTaskKindIsMediaExecutor(kind))
        return false;
    return true;
}

//----------------------------------------------

static bool workerHasTool(const Worker *worker, const char *name)
{
    if (!worker || !worker->session() || !worker->session()->agent())
        return true;
    return worker->session()->agent()->hasTool(QString::fromUtf8(name));
}

//----------------------------------------------

QString Worker::openingBlockReason() const
{
    if (!needsWorkOpening() || hasWorkPlan())
        return QString();
    const bool needPlan = workerHasTool(this, "plan_work");
    QStringList steps;
    if (needPlan)
        steps << QString::fromUtf8("plan_work");
    if (steps.isEmpty())
        return QString();
    return QString::fromUtf8(
        "Before any other action call, in order: %1. "
        "plan_work is your own plan. Save tokens and time. "
        "how=self is the default — you do the part. "
        "how=delegate or how=tool when you judge the task complex enough "
        "that a child or a tool is cheaper. If a specialized worker or a "
        "specialized tool exists for the assignment, you must use it and must "
        "not do that part yourself. A specialized tool has priority over doing "
        "that part yourself and over a worker that does not have the tool's "
        "functions. Reuse an already created worker (worker_id) "
        "or the existing tool (run_tool). If your own specialization matches, "
        "do the part here. "
        "Then carry the plan out. A status message does not finish the task.")
        .arg(steps.join(QString::fromUtf8(", ")));
}

//----------------------------------------------

void Worker::markTaskFinished()
{
    _taskFinished = true;
}

//----------------------------------------------

bool Worker::shouldNudgeToContinue() const
{
    if (_taskFinished)
        return false;
    if (_idleNudges >= 2 || !needsWorkOpening())
        return false;
    if (!hasWorkPlan())
        return !openingBlockReason().isEmpty();
    for (int i = 0; i < _workPlan.size(); ++i)
    {
        if ((_workPlan.at(i).how == QString::fromUtf8("delegate")
             || _workPlan.at(i).how == QString::fromUtf8("tool"))
            && !_workPlan.at(i).delegated)
            return true;
    }
    // The task ends only with finish_task carrying the report, never because a
    // reply happened to be short or empty: the text length says nothing about
    // whether the outcome was delivered.
    return false;
}

//----------------------------------------------

QString Worker::continueNudgeText() const
{
    if (!hasWorkPlan())
        return openingBlockReason();
    QStringList pending;
    QStringList pendingTools;
    for (int i = 0; i < _workPlan.size(); ++i)
    {
        if (_workPlan.at(i).delegated)
            continue;
        if (_workPlan.at(i).how == QString::fromUtf8("delegate"))
            pending << _workPlan.at(i).name.trimmed();
        else if (_workPlan.at(i).how == QString::fromUtf8("tool"))
            pendingTools << _workPlan.at(i).name.trimmed();
    }
    if (!pending.isEmpty())
    {
        return QString::fromUtf8(
            "You stopped in the middle. These plan parts are not delegated yet: %1. "
            "Continue the plan. A status message does not finish the task.")
            .arg(pending.join(QString::fromUtf8(", ")));
    }
    if (!pendingTools.isEmpty())
    {
        return QString::fromUtf8(
            "You stopped in the middle. These plan parts still need run_tool: %1. "
            "A stopped tool is resumed with run_tool. Do not do that work yourself.")
            .arg(pendingTools.join(QString::fromUtf8(", ")));
    }
    return QString::fromUtf8(
        "You stopped in the middle. Carry out the plan from plan_work. "
        "A status message does not finish the task. "
        "The top executor answers the user only when the outcome exists; "
        "a child calls complete_task only then.");
}

//----------------------------------------------

void Worker::resolveContinuation(bool retry)
{
    _continueRetry = retry;
    emit continuationResolved();
    if (retry)
        QMetaObject::invokeMethod(this, "sltResumeAfterError", Qt::QueuedConnection);
    else if (isRoot())
    {
        _skipIdleComplete = false;
        setState(WorkerStateIdle);
    }
    else
    {
        QString report = _lastAssistant.trimmed();
        const QString error = _lastError.trimmed();
        if (report.isEmpty())
            report = error.isEmpty()
                     ? QString::fromUtf8("FAILED: worker stopped after an error.")
                     : QString::fromUtf8("FAILED: %1").arg(error);
        else if (!error.isEmpty())
            report = QString::fromUtf8("FAILED: %1\n\nPartial output:\n%2")
                         .arg(error, report);
        complete(report, false);
    }
}

//----------------------------------------------

void Worker::sltResumeAfterError()
{
    if (_completed || !_session || !_session->agent())
        return;
    // The agent may still be busy with the request that failed: sending a message
    // now would raise "the agent is busy" back into sltFailed and the card would
    // come back on its own. Wait for the agent instead.
    if (_session->agent()->isBusy())
    {
        ++_resumeTries;
        if (_resumeTries > 60)
        {
            _resumeTries = 0;
            _lastError = tr("The agent is still busy after waiting; nothing was sent.");
            setState(WorkerStateWaitingContinuation);
            emit continuationRequested(_lastError);
            return;
        }
        QTimer::singleShot(800, this, SLOT(sltResumeAfterError()));
        return;
    }
    _resumeTries = 0;
    _skipIdleComplete = false;
    setState(WorkerStateRunning);
    if (_resumeContinueChat)
    {
        _resumeContinueChat = false;
        _session->agent()->continueChat();
        return;
    }
    QString message = QString::fromUtf8(
        "Previous model request failed");
    if (!_lastError.trimmed().isEmpty())
    {
        message += QString::fromUtf8(": ");
        message += _lastError.trimmed();
    }
    if (isRoot())
    {
        message += QString::fromUtf8(
            ".\nContinue the task and answer the user. "
            "You have no parent and you do not call complete_task.");
    }
    else
    {
        message += QString::fromUtf8(
            ".\nContinue your part. "
            "If you cannot finish it, call complete_task with what was done and what failed. "
            "The parent is still waiting for your part, not for the user.");
    }
    _session->agent()->sendUserMessage(message, AgentUserIngressSystem);
}

//----------------------------------------------

void Worker::sltClarificationWindow()
{
    if (_completed || !_session || !_session->agent())
        return;
    // Nothing is held and nothing is stopped: the agent pulls the queued texts into the
    // history at its own request boundary.
    _session->agent()->drainUserInjections();
}

//----------------------------------------------

void Worker::sltBusyChanged(bool busy)
{
    if (!busy)
        _resumeTries = 0;
    if (busy)
    {
        _userStopped = false;
        // A wait for children stays a wait: another turn of the agent must not
        // turn it into a plain run while the children are still unanswered.
        if (_state == WorkerStateIdle || _state == WorkerStateQueued
            || (_state == WorkerStateWaitingChildren && !hasUnfinishedChildren()))
            setState(WorkerStateRunning);
        return;
    }
    // The tool is free: the manager starts the next request from the queue.
    if (isTool())
        emit stateChanged();
    if (_userStopped)
        return;
    if (!_pendingClarifications.isEmpty())
    {
        QMetaObject::invokeMethod(this, "sltFlushClarifications", Qt::QueuedConnection);
        return;
    }
    if (!_pendingFollowUps.isEmpty())
    {
        QMetaObject::invokeMethod(this, "sltFlushFollowUps", Qt::QueuedConnection);
        return;
    }
    if (_completed)
        return;
    if (_state == WorkerStateWaitingApproval
        || _state == WorkerStateWaitingContinuation
        || _state == WorkerStateWaitingChildren)
        return;
    // A pause for a function-budget decision is not the end of the turn.
    if (_session && _session->agent() && _session->agent()->isWaitingToolBudget())
        return;
    QMetaObject::invokeMethod(this, "sltIdleAfterBusy", Qt::QueuedConnection);
}

//----------------------------------------------

void Worker::sltIdleAfterBusy()
{
    if (_completed || _userStopped)
        return;
    if (_state == WorkerStateWaitingApproval
        || _state == WorkerStateWaitingContinuation
        || _state == WorkerStateWaitingChildren)
        return;
    if (_session && _session->agent()
        && (_session->agent()->isBusy() || _session->agent()->isWaitingToolBudget()))
        return;
    // The children answered while this worker was busy with a turn of its own:
    // hand their results over now that the agent is free again.
    if (_childrenAnsweredPending && !hasUnfinishedChildren())
    {
        wakeForAnsweredChildren();
        return;
    }
    if (shouldNudgeToContinue() && _session && _session->agent())
    {
        ++_idleNudges;
        // The text just shown did not finish the task. Drop it so the chat
        // keeps the later report, not a copy of the same answer.
        _session->agent()->retractLastAssistant();
        setState(WorkerStateRunning);
        _session->agent()->sendUserMessage(continueNudgeText(), AgentUserIngressSystem);
        return;
    }
    if (isRoot())
    {
        if (_state == WorkerStateRunning
            && !(_session && _session->agent() && _session->agent()->hasPendingContinue()))
        {
            const QString answer = _lastAssistant.trimmed();
            if (!answer.isEmpty())
                _result = answer;
            setState(WorkerStateIdle);
            noteParentTurnEnded();
            emit finished();
        }
        return;
    }
    if (_needsParentReport)
    {
        if (!_parentReportNudged && _session && _session->agent())
        {
            _parentReportNudged = true;
            _skipIdleComplete = true;
            _session->agent()->sendUserMessage(
                QString::fromUtf8(
                    "You still have not called complete_task. "
                    "Call complete_task now with a concise report for your parent: "
                    "the assignment, what the children delivered, and the overall outcome. "
                    "Do not address the end user."),
                AgentUserIngressSystem);
            return;
        }
        complete(composeParentReport(), true);
        return;
    }
    if (_skipIdleComplete)
        return;
    if (_state != WorkerStateRunning)
        return;
    // Members of an active group dialogue do not finish the task between turns.
    if (!_groupId.isEmpty())
    {
        WorkerManager *manager = qobject_cast<WorkerManager *>(parent());
        if (manager && manager->isGroupDialogueActive(_groupId))
        {
            // A speaker or voter went idle without an action. Wake them again,
            // otherwise the others stay in group_await forever.
            if (manager->groupParticipantShouldAct(this))
            {
                setState(WorkerStateIdle);
                manager->ensureGroupParticipantActive(this);
                return;
            }
            setState(WorkerStateIdle);
            return;
        }
        // After a unanimous DONE, peers finish automatically with the outcome.
        // The chief (not the root) must call complete_task; otherwise there is one automatic report.
        if (manager && manager->isGroupDialogueDone(_groupId))
        {
            const QString outcome = manager->groupDialogueOutcome(_groupId);
            if (isGroupInterlocutor())
            {
                complete(QString::fromUtf8("Group dialogue DONE:\n%1").arg(outcome), true);
                return;
            }
            if (!isRoot())
            {
                if (!_parentReportNudged && _session && _session->agent())
                {
                    _parentReportNudged = true;
                    _skipIdleComplete = true;
                    _session->agent()->sendUserMessage(
                        QString::fromUtf8(
                            "[Group dialogue DONE]\nApproved result:\n%1\n\n"
                            "Call complete_task with this result if you must report to a parent, "
                            "OR start another round with the same members via group_speak / "
                            "group_propose.")
                            .arg(outcome),
                        AgentUserIngressSystem);
                    return;
                }
                complete(QString::fromUtf8("Group dialogue DONE:\n%1").arg(outcome), true);
                return;
            }
            // Root chief: the dialogue is over. Stay idle, with no automatic complete to the parent.
            setState(WorkerStateIdle);
            return;
        }
    }
    noteParentTurnEnded();
    QString text = _lastAssistant.trimmed();
    if (text.isEmpty())
        text = QString::fromUtf8("(no output)");
    complete(text, true);
}

//----------------------------------------------

void Worker::sltAssistantMessage(const QString &text)
{
    _lastAssistant = text;
}

//----------------------------------------------

void Worker::sltCheckIdleWithoutReport(bool busy)
{
    if (busy || _completed || _userStopped || !_needsParentReport)
        return;
    if (_state != WorkerStateRunning)
        return;
    if (!_session || !_session->agent() || _session->agent()->isBusy())
        return;
    // The child ended its turn without complete_task: the parent stays without a report.
    _session->agent()->askContinueOrFinish(
        tr("The child worker ended its turn and did not send a report to the parent "
           "(complete_task was not called).\nContinue working or finish the task?"));
}

//----------------------------------------------

void Worker::sltAskUserWhatToDo()
{
    if (_attentionAsked || _completed || _userStopped)
        return;
    if (!_session || !_session->agent())
        return;
    QString reason;
    if (_state == WorkerStateWaitingApproval)
    {
        // The user has the permission card to answer: the worker must be approved
        // or denied, not asked "continue or finish". The question card would take
        // the permission one's place and its buttons never resolve the permission.
        // Bring the permission card back instead and look again later.
        _attentionAsked = false;
        emit permissionRequested(_permissionAction);
        QTimer::singleShot(15000, this, SLOT(sltAskUserWhatToDo()));
        return;
    }
    else if (_state == WorkerStateWaitingContinuation)
        reason = tr("The worker is waiting for a decision: continue after the error.");
    else if (_state == WorkerStateWaitingChildren)
    {
        bool working = false;
        foreach (Worker *child, _children)
        {
            if (!child || answeredState(child->state())
                || child->state() == WorkerStateQueued)
                continue;
            working = true;
            break;
        }
        if (working)
        {
            // The children really are busy: this is a normal wait, not a stall.
            _attentionAsked = false;
            return;
        }
        reason = tr("The worker is waiting for reports from child workers, but they are not working.");
    }
    else
        return;
    _attentionAsked = true;
    _session->agent()->askContinueOrFinish(
        reason + QString::fromUtf8("\n")
        + tr("Continue working or finish the task?"));
}

//----------------------------------------------

void Worker::sltFailed(const QString &error)
{
    if (_completed || _userStopped || isRoot())
        return;
    _skipIdleComplete = true;
    _resumeContinueChat = false;
    // The same error while the card is already shown must not open it again.
    const bool sameError = (_state == WorkerStateWaitingContinuation)
        && (error == _lastError);
    _lastError = error;
    setState(WorkerStateWaitingContinuation);
    if (!sameError)
        emit continuationRequested(error);
}

//----------------------------------------------

void Worker::sltToolBatchFinished()
{
    if (_userStopped)
        return;
    // A clarification typed by the user must reach the model between two requests,
    // not after the whole task. The batch is over, so the loop is held here and the
    // clarification becomes the next turn with the same history and the same plan.
    if (_session && _session->agent() && !_pendingClarifications.isEmpty())
    {
        _session->agent()->holdForExternal();
        QMetaObject::invokeMethod(this, "sltFlushClarifications", Qt::QueuedConnection);
        return;
    }
    noteToolBatch();
    if (_parkForGroupDialogue)
    {
        _parkForGroupDialogue = false;
        if (_session && _session->agent())
            _session->agent()->holdForExternal();
        if (_state == WorkerStateRunning)
            setState(WorkerStateIdle);
        return;
    }
    if (_delegatedThisBatch.isEmpty() && !hasUnfinishedChildren())
        return;

    if (!hasUnfinishedChildren())
    {
        onChildrenAnswered();
        _delegatedThisBatch.clear();
        return;
    }

    setState(WorkerStateWaitingChildren);
    if (_session && _session->agent())
        _session->agent()->holdForExternal();
    if (!hasUnfinishedChildren())
        QMetaObject::invokeMethod(this, "sltFinishWaitingChildren",
                                  Qt::QueuedConnection);
}

//----------------------------------------------

void Worker::sltFinishWaitingChildren()
{
    if (_completed || _userStopped)
        return;
    if (hasUnfinishedChildren())
        return;
    if (_state != WorkerStateWaitingChildren)
    {
        // The wait is over in the children, but this worker has already left the
        // waiting state: resume from wherever it is now.
        _childrenAnsweredPending = true;
        scheduleChildrenRecheck();
        return;
    }
    _childrenAnsweredPending = true;
    wakeForAnsweredChildren();
}

//----------------------------------------------

void Worker::wakeForAnsweredChildren()
{
    if (_completed || _userStopped)
        return;
    if (hasUnfinishedChildren())
        return;
    if (!_session || !_session->agent())
        return;
    Agent *agent = _session->agent();
    // The batch that followed the delegation may still be running: retry later.
    if (agent->isBusy())
    {
        scheduleChildrenRecheck();
        return;
    }
    // A permission or a continuation choice is answered by the user first.
    if (_state == WorkerStateWaitingApproval
        || _state == WorkerStateWaitingContinuation
        || _state == WorkerStateQueued)
    {
        scheduleChildrenRecheck();
        return;
    }
    _childrenAnsweredPending = false;
    _childrenRecheckTries = 0;
    _delegatedThisBatch.clear();
    onChildrenAnswered();
    if (_state != WorkerStateRunning)
        setState(WorkerStateRunning);
    qWarning("Unique: worker %s resumes after its children answered (state=%s)",
             qPrintable(_id), qPrintable(workerStateToString(_state)));
    // The hold of holdForExternal() is lifted before the loop continues: without it
    // the agent stops again at the end of the next tool batch.
    agent->releaseExternal();
    agent->continueChat();
}

//----------------------------------------------

void Worker::sltChildFinished()
{
    if (_userStopped)
        return;
    emit stateChanged();
    if (hasUnfinishedChildren())
        return;
    // All children answered. The parent may be in any state right now: a new turn
    // made its agent busy, it waits for a permission, it left the waiting state on
    // busyChanged. Remember the answer and keep the retry timer, so the loop wakes
    // as soon as the worker is free, not only when the state happens to match.
    _childrenAnsweredPending = true;
    if (_state == WorkerStateWaitingChildren)
        QMetaObject::invokeMethod(this, "sltFinishWaitingChildren",
                                  Qt::QueuedConnection);
    scheduleChildrenRecheck();
}

//----------------------------------------------

void Worker::scheduleChildrenRecheck()
{
    // A child may have finished before this worker entered the waiting state, and the
    // "finished" signal then finds the worker in another state and is dropped. Look at
    // the children right away (queued) and then with a growing interval.
    QMetaObject::invokeMethod(this, "sltRecheckWaitingChildren", Qt::QueuedConnection);
    if (!_childrenRecheckTimer)
    {
        _childrenRecheckTimer = new QTimer(this);
        _childrenRecheckTimer->setInterval(500);
        connect(_childrenRecheckTimer, SIGNAL(timeout()),
                this, SLOT(sltRecheckWaitingChildren()));
    }
    if (!_childrenRecheckTimer->isActive())
    {
        _childrenRecheckTries = 0;
        _childrenRecheckTimer->setInterval(500);
        _childrenRecheckTimer->start();
    }
}

//----------------------------------------------

void Worker::sltRecheckWaitingChildren()
{
    const bool waiting = (_state == WorkerStateWaitingChildren);
    if (_completed || _userStopped
        || (!waiting && !_childrenAnsweredPending))
    {
        _childrenAnsweredPending = false;
        if (_childrenRecheckTimer && _childrenRecheckTimer->isActive())
            _childrenRecheckTimer->stop();
        return;
    }
    if (hasUnfinishedChildren())
        return; // the timer keeps ticking; the wait is real
    // No child is left without an answer: finish the wait from any state.
    wakeForAnsweredChildren();
    if (_childrenAnsweredPending)
    {
        // The agent is still busy: try again later with a growing pause.
        ++_childrenRecheckTries;
        const int pause = _childrenRecheckTries < 2 ? 1000
                        : (_childrenRecheckTries < 4 ? 2000 : 5000);
        if (_childrenRecheckTimer)
            _childrenRecheckTimer->setInterval(pause);
        return;
    }
    if (_childrenRecheckTimer && _childrenRecheckTimer->isActive())
        _childrenRecheckTimer->stop();
}

//----------------------------------------------

void Worker::noteParentTurnEnded()
{
    QMetaObject::invokeMethod(this, "sltPruneUnusedChildren", Qt::QueuedConnection);
}

//----------------------------------------------

void Worker::sltPruneUnusedChildren()
{
    if (_completed)
        return;
    if (_state == WorkerStateWaitingChildren
        || _state == WorkerStateWaitingApproval
        || _state == WorkerStateWaitingContinuation
        || _state == WorkerStateRunning)
        return;

    WorkerManager *manager = qobject_cast<WorkerManager *>(parent());
    Q_UNUSED(manager);
    const QList<Worker *> kids = _children;
    foreach (Worker *child, kids)
    {
        if (!child)
            continue;
        if (_touchedThisTurn.contains(child))
            child->markUsed();
        else
            ++child->_unusedParentTurns;
    }
    // Finished children are not deleted automatically: the parent can restart
    // them many times through delegate_task(worker_id=...) with new instructions.
    _touchedThisTurn.clear();
}

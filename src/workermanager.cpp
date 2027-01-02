#include "workermanager.h"
#include "projectcontext.h"
#include "blitzprojects.h"
#include "idgen.h"
#include <QSettings>
//----------------------------------------------
#include "agent.h"
#include "chatsession.h"
#include "modalitytools.h"
#include "modelcapabilities.h"
#include "browsertools.h"
#include "lookuptools.h"
#include "projectfiletools.h"
#include "settingstools.h"
#include "projectworkspace.h"
#include "worker.h"
#include "workertools.h"
#include "applocale.h"
#include "appsettings.h"
#include "teamschemaeditor.h"
#include "mcphub.h"
#include "mcpcontroltool.h"
#include "toolcatalog.h"
#include "knowledgestore.h"
//----------------------------------------------
#include <QDateTime>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QMap>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QRegExp>
#include <QSet>
#include <QTextStream>
#include <QTimer>
#include <QtGlobal>
#include <QUuid>

//----------------------------------------------

/** Budget: no more than this many unfinished children of one parent. */
static const int kMaxChildrenPerParent = 5;
/** Subtree budget: total tool batches (model calls that use tools). */
static const int kMaxSubtreeToolBatches = 120;
/** Subtree budget by time (45 minutes). */
static const qint64 kMaxSubtreeMs = 45LL * 60 * 1000;

//----------------------------------------------

WorkerManager::WorkerManager(QObject *parent)
    : QObject(parent)
    , _context(0)
    , _boundKnowledge(0)
    , _pumpScheduled(false)
    , _runCounter(0)
    , _talkCounter(0)
    , _spawnCount(0)
    , _completeCount(0)
    , _limitsApplyTimer(0)
    , _docsTimer(0)
    , _docsSnapshotsReady(false)
    , _docsSyncing(false)
    , _cardMtimeCache(0)
    , _cardSizeCache(0)
    , _cardExistsCache(false)
    , _cardCacheReady(false)
{
    // The counters live in the same ini as the program settings, so they survive a restart.
    {
        QSettings telemetry(AppSettings::settingsFilePath(), QSettings::IniFormat);
        _spawnCount = telemetry.value(QString::fromUtf8("workers/spawned"), 0).toInt();
        _completeCount = telemetry.value(QString::fromUtf8("workers/completed"), 0).toInt();
    }
    connect(AppSettings::instance(), SIGNAL(workerLimitsChanged()),
            this, SLOT(sltLimitsChanged()));
    connect(AppSettings::instance(), SIGNAL(workerPresetsChanged()),
            this, SLOT(sltPresetsChanged()));
    _docsTimer = new QTimer(this);
    _docsTimer->setInterval(500);
    connect(_docsTimer, SIGNAL(timeout()), this, SLOT(sltSyncContextDocs()));
    bindContext(ProjectContext::active());
}

//----------------------------------------------

WorkerManager::WorkerManager(ProjectContext *context, QObject *parent)
    : WorkerManager(parent)
{
    bindContext(context);
}

//----------------------------------------------

WorkerManager::WorkerManager(ProjectWorkspace *workspace, QObject *parent)
    : WorkerManager(parent)
{
    bindContext(workspace && workspace->context() ? workspace->context()
                                                   : ProjectContext::active());
}

//----------------------------------------------

ProjectContext *WorkerManager::context() const
{
    return _context;
}

//----------------------------------------------

bool WorkerManager::isBlitzProject() const
{
    if (!_context)
        return false;
    return BlitzProjects::isBlitzRoot(_context->root())
           || BlitzProjects::isBlitzStore(_context->storeDir());
}

//----------------------------------------------

bool WorkerManager::isBlitzRootWorker(Worker *worker) const
{
    return isBlitzProject() && worker && worker->isRoot() && !worker->isTool();
}

//----------------------------------------------

KnowledgeStore *WorkerManager::knowledgeStore() const
{
    if (_context && _context->knowledgeStore())
        return _context->knowledgeStore();
    return KnowledgeStore::instance();
}

//----------------------------------------------

ProjectWorkspace *WorkerManager::workspace() const
{
    return _context ? _context->workspace() : 0;
}

//----------------------------------------------

void WorkerManager::bindContext(ProjectContext *context)
{
    if (_context == context && _boundKnowledge)
        return;
    if (_boundKnowledge)
    {
        disconnect(_boundKnowledge, 0, this, 0);
        _boundKnowledge = 0;
    }
    _context = context;
    _docsState.clear();
    _docsSnapshotsReady = false;
    _docsSyncing = false;
    _cardSnapshot.clear();
    _indexSnapshot.clear();
    _cardCacheReady = false;
    _cardPathCache.clear();
    _cardRawCache.clear();
    _cardTextCache.clear();
    _cardMtimeCache = 0;
    _cardSizeCache = 0;
    _cardExistsCache = false;
    if (_docsTimer)
    {
        if (context)
            _docsTimer->start();
        else
            _docsTimer->stop();
    }
    if (context && context->knowledgeStore())
    {
        _boundKnowledge = context->knowledgeStore();
        connect(_boundKnowledge, SIGNAL(indexChanged()),
                this, SLOT(sltKnowledgeIndexChanged()));
    }
}

//----------------------------------------------

void WorkerManager::sltActiveContextChanged(ProjectContext *context)
{
    bindContext(context);
}

//----------------------------------------------

int WorkerManager::maxDepth() const
{
    return AppSettings::instance()->maxWorkerDepth();
}

//----------------------------------------------

int WorkerManager::maxConcurrent() const
{
    return AppSettings::instance()->maxConcurrentWorkers();
}

//----------------------------------------------

int WorkerManager::activeCount() const
{
    int count = 0;
    foreach (Worker *worker, _workers)
    {
        if (!worker)
            continue;
        // A worker blocked waiting for a tool does not hold a slot.
        // Otherwise the tool might never get a slot (a deadlock).
        if (worker->waitingForTool())
            continue;
        const WorkerState state = worker->state();
        if (state == WorkerStateRunning
            || state == WorkerStateWaitingApproval
            || state == WorkerStateWaitingContinuation)
            ++count;
        else if (worker->session() && worker->session()->agent()
                 && worker->session()->agent()->isBusy())
            ++count;
    }
    return count;
}

//----------------------------------------------

int WorkerManager::maxSubtreeToolBatches()
{
    return kMaxSubtreeToolBatches;
}

//----------------------------------------------

qint64 WorkerManager::maxSubtreeMs()
{
    return kMaxSubtreeMs;
}

//----------------------------------------------

int WorkerManager::queuedCount() const
{
    int count = 0;
    foreach (Worker *worker, _workers)
    {
        if (worker && worker->state() == WorkerStateQueued)
            ++count;
    }
    return count;
}

//----------------------------------------------

bool WorkerManager::canStartNow() const
{
    return activeCount() < maxConcurrent();
}

//----------------------------------------------

bool WorkerManager::canSpawnManagerUnder(Worker *parent) const
{
    if (!parent)
        return false;
    return parent->depth() + 1 < maxDepth();
}

//----------------------------------------------

bool WorkerManager::canSpawnLeafUnder(Worker *parent) const
{
    if (!parent)
        return false;
    return parent->depth() + 1 <= maxDepth();
}

//----------------------------------------------

QString WorkerManager::limitsSummaryFor(Worker *worker) const
{
    if (!worker)
        return QString();
    if (worker->isTool())
        return QString::fromUtf8(
            "You are a shared tool outside the worker tree: depth limits do not apply, "
            "you cannot create workers or tools. At most %1 workers run at the same time; "
            "you may briefly wait in a queue before a run starts.")
            .arg(maxConcurrent());
    const int depth = worker->depth();
    const int limit = maxDepth();
    QString text = QString::fromUtf8(
        "Worker tree limits: your depth is %1 of max %2 (root = 0). ")
                       .arg(depth)
                       .arg(limit);
    if (worker->isRoot())
    {
        text += QString::fromUtf8(
            "You are the top executor: you answer the user. "
            "There is no parent. The task is finished only by one reply that calls "
            "finish_task and carries the report in its report argument. The report is "
            "delivered ONCE, by that call: do not write it a second time as a plain "
            "reply, and do not end a reply with the report while calling nothing. "
            "A finish_task call without a report is rejected and the task stays "
            "unfinished. ");
    }
    else
    {
        text += QString::fromUtf8(
            "You report your finished part to your parent with complete_task. "
            "You do not answer the user. ");
    }
    if (worker->canSpawnChildren())
    {
        if (!canSpawnLeafUnder(worker))
        {
            text += QString::fromUtf8(
                "You are at the maximum depth and CANNOT spawn any child workers; "
                "finish the task yourself. ");
        }
        else
        {
            text += QString::fromUtf8(
                "The tool list and the worker presets are in the system prefix. "
                "Then call plan_work. "
                "Save tokens and time. Do the work yourself unless a child or a "
                "tool is cheaper. If a specialized worker or a specialized tool "
                "exists for the assignment, you must use it. Do not do that part "
                "yourself. Reuse an already created worker with worker_id, or run "
                "the existing tool with run_tool. Create a new child with that "
                "preset_id and why=specialization only when no such worker exists "
                "yet. Depth of a child would be %1. ")
                    .arg(depth + 1);
        }
    }
    text += QString::fromUtf8(
        "At most %1 workers talk to the model at the same time in the whole tree. "
        "Extra children wait in a queue and start automatically. "
        "Keep unfinished children ≤%2 per parent (economical parallelism). "
        "Subtree budgets: ≤%3 tool-batches and ≤%4 min wall time. "
        "User Stop is the kill-switch for all workers.")
                .arg(maxConcurrent())
                .arg(kMaxChildrenPerParent)
                .arg(kMaxSubtreeToolBatches)
                .arg(int(kMaxSubtreeMs / 60000));
    return text;
}

//----------------------------------------------

QString WorkerManager::loadSummary() const
{
    return QString::fromUtf8(
        "Workers active: %1 of %2 allowed, queued: %3. "
        "Session telemetry: spawned=%4 completed=%5. "
        "Max children/parent: %6. Subtree budgets: ≤%7 tool-batches, ≤%8 min.")
        .arg(activeCount())
        .arg(maxConcurrent())
        .arg(queuedCount())
        .arg(_spawnCount)
        .arg(_completeCount)
        .arg(kMaxChildrenPerParent)
        .arg(kMaxSubtreeToolBatches)
        .arg(int(kMaxSubtreeMs / 60000));
}

//----------------------------------------------

/**
 * The state of the tree in one block: depth and budgets, how many workers run and wait,
 * and which file each worker holds. It is the last part of a worker's prefix, because
 * it is the only piece that changes from run to run.
 */
QString WorkerManager::stateSummaryFor(Worker *worker) const
{
    QString text = limitsSummaryFor(worker);
    text += QString::fromUtf8("\n") + loadSummary();
    const QString owners = fileOwnershipSummary().trimmed();
    if (!owners.isEmpty())
        text += QString::fromUtf8("\nFile ownership:\n") + owners;
    return text;
}

//----------------------------------------------

void WorkerManager::requestStart(Worker *worker)
{
    if (!worker || !_workers.contains(worker))
        return;
    // Do not start workers that already answered until the parent clears complete
    // through beginFollowUp or sendFollowUp (there _completed is false).
    if (worker->hasAnswered())
        return;
    if (canStartNow())
    {
        _startQueue.removeAll(worker);
        if (worker->hasPendingFollowUps())
        {
            QMetaObject::invokeMethod(worker, "sltFlushFollowUps", Qt::QueuedConnection);
            return;
        }
        if (worker->state() == WorkerStateRunning
            && worker->session() && worker->session()->agent()
            && worker->session()->agent()->isBusy())
            return;
        worker->startTask();
        return;
    }
    if (!_startQueue.contains(worker))
        _startQueue.append(worker);
    worker->setState(WorkerStateQueued);
}

//----------------------------------------------

void WorkerManager::sltScheduleQueuePump()
{
    if (_pumpScheduled)
        return;
    _pumpScheduled = true;
    QMetaObject::invokeMethod(this, "sltPumpQueue", Qt::QueuedConnection);
}

//----------------------------------------------

void WorkerManager::sltPumpQueue()
{
    _pumpScheduled = false;
    while (!_startQueue.isEmpty() && canStartNow())
    {
        Worker *worker = _startQueue.takeFirst();
        if (!worker || !_workers.contains(worker))
            continue;
        if (worker->hasAnswered())
            continue;
        if (worker->state() != WorkerStateQueued)
            continue;
        if (worker->hasPendingFollowUps())
        {
            QMetaObject::invokeMethod(worker, "sltFlushFollowUps", Qt::QueuedConnection);
            continue;
        }
        worker->startTask();
    }
    if (!canStartNow())
        return;
    foreach (Worker *worker, _workers)
    {
        if (!canStartNow())
            break;
        if (!worker || worker->state() != WorkerStateQueued)
            continue;
        if (!worker->hasPendingFollowUps())
            continue;
        QMetaObject::invokeMethod(worker, "sltFlushFollowUps", Qt::QueuedConnection);
    }
}

//----------------------------------------------

void WorkerManager::sltLimitsChanged()
{
    if (!_limitsApplyTimer)
    {
        _limitsApplyTimer = new QTimer(this);
        _limitsApplyTimer->setSingleShot(true);
        connect(_limitsApplyTimer, SIGNAL(timeout()),
                this, SLOT(sltApplyLimitsChanged()));
    }
    _limitsApplyTimer->start(350);
}

//----------------------------------------------

void WorkerManager::sltApplyLimitsChanged()
{
    foreach (Worker *worker, _workers)
    {
        refreshPrompt(worker);
        if (!worker || !worker->session() || !worker->session()->agent())
            continue;
        Agent *agent = worker->session()->agent();
        const LlmProfile profile = AppSettings::instance()->profileForWorker(
                                       worker->type(), worker->llmProfileId());
        agent->applyProfileLimits(profile);
        agent->refreshContextUsage();
    }
    sltScheduleQueuePump();
}

//----------------------------------------------

void WorkerManager::sltPresetsChanged()
{
    foreach (Worker *worker, _workers)
    {
        if (!worker)
            continue;
        const WorkerState state = worker->state();
        if (state == WorkerStateRunning
            || state == WorkerStateWaitingApproval
            || state == WorkerStateWaitingChildren
            || state == WorkerStateWaitingContinuation)
            continue;
        installTools(worker);
    }
}

//----------------------------------------------

void WorkerManager::refreshPrompt(Worker *worker)
{
    if (!worker || !worker->session() || !worker->session()->agent())
        return;
    worker->session()->agent()->setSystemPrompt(promptFor(worker));
}

//----------------------------------------------

void WorkerManager::refreshAllPrompts()
{
    foreach (Worker *worker, _workers)
        refreshPrompt(worker);
}

//----------------------------------------------

Worker *WorkerManager::createRoot(ChatSession *session)
{
    WorkerPreset preset;
    if (isBlitzProject())
    {
        const WorkerPreset blitzPreset = AppSettings::instance()->blitzWorkerPreset();
        if (!blitzPreset.id.isEmpty())
            preset = blitzPreset;
    }
    if (preset.id.isEmpty())
        preset = AppSettings::instance()->rootWorkerPreset();
    QString profileId;
    if (!preset.id.isEmpty() && preset.type == WorkerTypeExecutor)
        profileId = preset.profileId.trimmed();
    const QString rootPresetId = (!preset.id.isEmpty() && preset.type == WorkerTypeExecutor)
                                 ? preset.id.trimmed() : QString();
    Worker *worker = createWorker(WorkerTypeExecutor,
                                  session ? session->id() : QString(), session,
                                  0, QString(), profileId, rootPresetId);
    if (worker)
        deliverFullContextDocs(worker, false);
    emit treeChanged();
    return worker;
}

//----------------------------------------------

Worker *WorkerManager::createWorker(WorkerType type, QString id, ChatSession *session,
                                    Worker *parent, QString task, QString llmProfileId,
                                    QString presetId)
{
    // The id is made here, where the live workers are visible, so it cannot repeat.
    QStringList takenWorkerIds;
    foreach (Worker *existingWorker, _workers)
    {
        if (existingWorker)
            takenWorkerIds.append(existingWorker->id());
    }
    Worker *worker = new Worker(this);
    worker->setId(uniqueNewId(takenWorkerIds));
    worker->setType(type);
    if (!id.trimmed().isEmpty())
        worker->setId(id);
    else if (session)
        worker->setId(session->id());
    worker->setTask(task);
    if (!llmProfileId.trimmed().isEmpty())
        worker->setLlmProfileId(llmProfileId);
    worker->setSession(session);
    if (session)
        session->setWorker(worker);
    if (parent)
        parent->addChild(worker);
    if (type != WorkerTypeTool)
        worker->setPersonName(allocatePersonName());
    _workers.append(worker);
    connectAgentSignals(worker);
    connect(worker, SIGNAL(stateChanged()), this, SLOT(sltScheduleQueuePump()));
    connect(worker, SIGNAL(finished()), this, SLOT(sltScheduleQueuePump()));
    if (type == WorkerTypeTool)
    {
        connect(worker, SIGNAL(stateChanged()), this, SLOT(sltToolStateChanged()));
        connect(worker, SIGNAL(finished()), this, SLOT(sltToolFinished()));
    }
    // The preset must be known before the tools are installed: MainWindow installs
    // them from workerCreated, and without the id the worker gets the tools of the
    // first preset with the same role and profile instead of its own function list.
    if (!presetId.trimmed().isEmpty())
        worker->setPresetId(presetId.trimmed());
    emit workerCreated(worker);
    return worker;
}

//----------------------------------------------

Worker *WorkerManager::createTool(Worker *creator, QString name, QString purpose, QString *error,
                                  QString llmProfileId, QString presetId)
{
    if (!creator || creator->isTool()
        || creator->type() != WorkerTypeExecutor)
    {
        if (error)
            *error = QString::fromUtf8("Only an executor can create tools.");
        return 0;
    }
    const QString cleanName = name.simplified();
    const QString cleanPurpose = purpose.trimmed();
    if (cleanName.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("Tool name is empty.");
        return 0;
    }
    if (cleanPurpose.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("Tool purpose is empty.");
        return 0;
    }
    Worker *existing = toolByIdOrName(cleanName);
    if (existing)
    {
        if (error)
            *error = QString::fromUtf8(
                "A tool named '%1' already exists (tool_id=%2). Reuse it with run_tool "
                "instead of creating a duplicate.\n%3")
                         .arg(cleanName, existing->id(), toolsSummary());
        return 0;
    }

    const QString profileId = llmProfileId.trimmed();
    if (!profileId.isEmpty())
    {
        const LlmProfile profile = AppSettings::instance()->profileById(profileId);
        if (profile.id.isEmpty())
        {
            if (error)
                *error = QString::fromUtf8("Unknown model profile id=%1.").arg(profileId);
            return 0;
        }
    }

    Worker *tool = createWorker(WorkerTypeTool, QString(), 0, 0, QString(), profileId,
                                presetId);
    tool->setToolName(cleanName);
    tool->setToolPurpose(cleanPurpose);
    refreshPrompt(tool);
    emit treeChanged();
    return tool;
}

//----------------------------------------------

Worker *WorkerManager::toolByIdOrName(QString key) const
{
    const QString clean = key.trimmed();
    if (clean.isEmpty())
        return 0;
    foreach (Worker *worker, _workers)
    {
        if (worker && worker->isTool() && worker->id() == clean)
            return worker;
    }
    foreach (Worker *worker, _workers)
    {
        if (worker && worker->isTool()
            && worker->toolName().compare(clean, Qt::CaseInsensitive) == 0)
            return worker;
    }
    return 0;
}

//----------------------------------------------

int WorkerManager::toolQueueLength(Worker *tool) const
{
    if (!tool)
        return 0;
    return _toolQueues.value(tool->id()).size();
}

//----------------------------------------------

bool WorkerManager::toolBusy(Worker *tool) const
{
    if (!tool)
        return false;
    if (_toolCurrent.contains(tool->id()))
        return true;
    return !tool->toolIsFree();
}

//----------------------------------------------

static WorkerPreset presetBoundTo(const Worker *worker);

QString WorkerManager::toolsSummary() const
{
    const QList<Worker *> list = tools();
    if (list.isEmpty())
        return AppLocale::instance()->model(QString::fromUtf8("tools_none"),
                                            QString::fromUtf8("No tools exist yet."));
    QString text = AppLocale::instance()->model(QString::fromUtf8("tools_header"),
                                                QString::fromUtf8("Available tools (%1):"))
                       .arg(list.size());
    bool anyMedia = false;
    foreach (Worker *tool, list)
    {
        QString status = toolBusy(tool) ? QString::fromUtf8("busy") : QString::fromUtf8("free");
        if (tool->toolInterrupted())
            status = QString::fromUtf8("stopped");
        const int queued = toolQueueLength(tool);
        if (queued > 0)
            status += QString::fromUtf8(", %1 waiting").arg(queued);
        QString purpose = tool->toolPurpose().simplified();
        if (purpose.size() > 300)
            purpose = purpose.left(297) + QString::fromUtf8("...");
        // The preset parameters are described once in the preset list: a tool
        // line only points at its preset and keeps what is its own.
        const WorkerTaskKind modality = modalityOf(tool);
        LlmProfile profile;
        if (!tool->llmProfileId().trimmed().isEmpty())
            profile = AppSettings::instance()->profileById(tool->llmProfileId());
        if (profile.id.isEmpty())
            profile = AppSettings::instance()->profileForWorkerType(WorkerTypeTool);
        const ModelCapabilities caps =
            ModelCapabilityService::instance()->capabilitiesFor(profile);
        if (!mediaParamsLine(modality, caps).isEmpty())
            anyMedia = true;
        const QString boundPreset = presetBoundTo(tool).id.trimmed();
        text += QString::fromUtf8(
                    "\n- tool_id=%1 name=\"%2\" [%3] preset=%4 purpose=\"%5\"")
                    .arg(tool->id(), tool->toolName(), status,
                         boundPreset.isEmpty() ? QString::fromUtf8("(none)") : boundPreset,
                         purpose);
    }
    if (anyMedia)
    {
        text += QString::fromUtf8(
            "\nMedia tools are not chat. run_tool request is one JSON object "
            "using that tool's params. Values in parentheses come from the "
            "provider catalog. Set every required key. Set an optional key only "
            "when the task asks for it, and only with a listed value. "
            "prompt/text is the content, not an instruction to save a file. "
            "output_path is the new file and is not sent to the provider. "
            "reference_image, reference_audio and reference_video are existing "
            "project files of that kind. Pass one only when params list that "
            "category. reference_path means reference_image.");
    }
    bool anyStopped = false;
    foreach (Worker *tool, list)
    {
        if (tool && tool->toolInterrupted())
        {
            anyStopped = true;
            break;
        }
    }
    if (anyStopped)
    {
        text += QString::fromUtf8(
            "\nTools marked stopped were interrupted before they finished. "
            "Resume each with run_tool. Do not do their work in this chat.");
    }
    return text;
}

//----------------------------------------------

QString WorkerManager::interruptedToolsNote() const
{
    QStringList hits;
    foreach (Worker *tool, tools())
    {
        if (!tool || !tool->toolInterrupted())
            continue;
        hits << QString::fromUtf8("tool_id=%1 name=\"%2\"").arg(tool->id(), tool->toolName());
    }
    if (hits.isEmpty())
        return QString();
    return QString::fromUtf8(
        "CONTINUE: these tools were interrupted before they finished: %1. "
        "The user's next message does not replace them. "
        "Resume each with run_tool. Do not do their work yourself.")
        .arg(hits.join(QString::fromUtf8("; ")));
}

//----------------------------------------------

QString WorkerManager::runTool(Worker *caller, QString toolKey, QString message, QString *error)
{
    if (!caller)
    {
        if (error)
            *error = QString::fromUtf8("Calling worker is missing.");
        return QString();
    }
    if (caller->isTool())
    {
        if (error)
            *error = QString::fromUtf8("A tool cannot run other tools.");
        return QString();
    }
    Worker *tool = toolByIdOrName(toolKey);
    if (!tool)
    {
        if (error)
            *error = QString::fromUtf8("No tool with tool_id or name '%1'.\n%2")
                         .arg(toolKey.trimmed(), toolsSummary());
        return QString();
    }
    const QString trimmed = message.trimmed();
    if (trimmed.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("Run request text is empty.");
        return QString();
    }

    ToolRun run;
    run.id = QString::fromUtf8("run-%1").arg(++_runCounter);
    run.caller = caller;
    // Only a request that arrives while the tool is working is a clarification.
    // When the tool is free, every request is a new task with a clean context.
    const bool clarifying = toolBusy(tool);
    run.clarifying = clarifying;
    // Media tools: the task is a plain prompt, with no LLM-instruction wrapper.
    if (workerTaskKindIsMediaExecutor(modalityOf(tool)))
        run.message = trimmed;
    else if (clarifying)
    {
        run.message = AppLocale::instance()->model(
            QString::fromUtf8("tool_clarification"),
            QString::fromUtf8(
                "Clarification from %1 worker (worker_id=%2) about the run you are "
                "doing now. This is not a new task: keep every result already produced "
                "in this run, do not rebuild it, and apply only what the clarification "
                "changes. Finish with complete_task and a short factual result for that "
                "worker.\n\n%3"))
                          .arg(workerTypeToString(caller->type()), caller->id(), trimmed);
    }
    else
    {
        run.message = AppLocale::instance()->model(
            QString::fromUtf8("tool_run_request"),
            QString::fromUtf8(
                "Run request from %1 worker (worker_id=%2). Do it within your purpose and "
                "finish with complete_task; the result goes back to that worker.\n\n%3"))
                          .arg(workerTypeToString(caller->type()), caller->id(), trimmed);
    }
    _toolQueues[tool->id()].append(run);
    pumpTool(tool);

    // Wait for the result without holding a concurrency slot. The tool must
    // be able to start even if every slot is held by waiters.
    QPointer<Worker> callerPtr(caller);
    QPointer<Worker> toolPtr(tool);
    caller->setWaitingForTool(true);
    sltScheduleQueuePump();

    QEventLoop loop;
    connect(this, SIGNAL(toolRunFinished(QString)), &loop, SLOT(quit()));
    connect(caller, SIGNAL(finished()), &loop, SLOT(quit()));
    connect(caller, SIGNAL(permissionResolved()), &loop, SLOT(quit()));
    connect(caller, SIGNAL(destroyed()), &loop, SLOT(quit()));
    while (!_finishedRuns.contains(run.id))
    {
        if (callerPtr.isNull() || callerPtr->isUserStopped() || callerPtr->hasAnswered())
            break;
        if (toolPtr.isNull())
            break;
        loop.exec();
    }
    if (callerPtr)
        callerPtr->setWaitingForTool(false);

    if (_finishedRuns.contains(run.id))
    {
        if (toolPtr && callerPtr)
        {
            foreach (const QString &item, toolPtr->changedFiles())
                callerPtr->noteFileChanged(item);
        }
        return _finishedRuns.take(run.id);
    }

    // Interrupted: drop the request from the queue. The current tool run
    // finishes on its own, and nobody needs the result.
    if (toolPtr)
    {
        QList<ToolRun> &queue = _toolQueues[toolPtr->id()];
        for (int i = 0; i < queue.size(); ++i)
        {
            if (queue.at(i).id == run.id)
            {
                queue.removeAt(i);
                break;
            }
        }
    }
    if (error)
        *error = QString::fromUtf8("Tool run was interrupted before the tool answered.");
    return QString();
}

//----------------------------------------------

void WorkerManager::pumpTool(Worker *tool)
{
    if (!tool || !_workers.contains(tool))
        return;
    const QString toolId = tool->id();
    if (_toolCurrent.contains(toolId))
        return;
    QList<ToolRun> &queue = _toolQueues[toolId];
    while (!queue.isEmpty() && queue.first().caller.isNull())
        queue.removeFirst();
    if (queue.isEmpty())
        return;
    if (!tool->toolIsFree())
        return;
    const ToolRun run = queue.takeFirst();
    _toolCurrent.insert(toolId, run);
    tool->beginToolRun(run.message, run.clarifying);
}

//----------------------------------------------

void WorkerManager::finishToolRun(QString runId, QString result)
{
    if (runId.isEmpty())
        return;
    _finishedRuns.insert(runId, result);
    emit toolRunFinished(runId);
}

//----------------------------------------------

void WorkerManager::failToolRuns(Worker *tool, QString reason)
{
    if (!tool)
        return;
    const QString toolId = tool->id();
    const bool stopped = reason.startsWith(QString::fromUtf8("STOPPED:"));
    const bool hadWork = _toolCurrent.contains(toolId)
                         || !_toolQueues.value(toolId).isEmpty();
    if (stopped && hadWork)
        tool->setToolInterrupted(true);
    if (_toolCurrent.contains(toolId))
    {
        const ToolRun current = _toolCurrent.take(toolId);
        finishToolRun(current.id, reason);
    }
    const QList<ToolRun> queue = _toolQueues.take(toolId);
    foreach (const ToolRun &run, queue)
        finishToolRun(run.id, reason);
}

//----------------------------------------------

void WorkerManager::sltToolStateChanged()
{
    Worker *tool = qobject_cast<Worker *>(sender());
    if (!tool || !tool->isTool())
        return;
    if (!_toolCurrent.contains(tool->id()))
        pumpTool(tool);
}

//----------------------------------------------

void WorkerManager::sltToolFinished()
{
    Worker *tool = qobject_cast<Worker *>(sender());
    if (!tool || !tool->isTool())
        return;
    const QString toolId = tool->id();
    if (_toolCurrent.contains(toolId))
    {
        const ToolRun current = _toolCurrent.take(toolId);
        QString result = tool->result().trimmed();
        if (result.isEmpty())
            result = QString::fromUtf8("(tool produced no output)");
        if (tool->state() == WorkerStateFailed)
            result = QString::fromUtf8("TOOL FAILED: ") + result;
        finishToolRun(current.id, result);
    }
    // The next in the queue waits until the tool is actually
    // free. The agent is still busy, and the state updates asynchronously.
    QMetaObject::invokeMethod(this, "sltPumpTools", Qt::QueuedConnection);
}

//----------------------------------------------

void WorkerManager::sltPumpTools()
{
    foreach (Worker *tool, tools())
    {
        if (tool && !_toolCurrent.contains(tool->id()))
            pumpTool(tool);
    }
}

//----------------------------------------------

bool WorkerManager::destroyTool(QString id)
{
    Worker *tool = workerById(id);
    if (!tool || !tool->isTool())
        return false;
    destroyWorkerNow(tool);
    emit treeChanged();
    return true;
}

//----------------------------------------------

bool WorkerManager::canSpawn(WorkerType parentType, WorkerType childType) const
{
    Q_UNUSED(childType);
    return normalizeWorkerType(parentType) == WorkerTypeExecutor;
}

//----------------------------------------------

Worker *WorkerManager::spawn(Worker *parent, WorkerType type, QString task, QString *error,
                             QString llmProfileId, QString presetId)
{
    if (!parent)
    {
        if (error)
            *error = QString::fromUtf8("Parent worker is missing.");
        return 0;
    }
    if (!parent->canSpawnChildren())
    {
        if (error)
            *error = QString::fromUtf8(
                "This worker cannot create children.");
        return 0;
    }
    if (type == WorkerTypeTool)
    {
        if (error)
            *error = QString::fromUtf8(
                "Tools are not children: use create_tool to make a shared tool and run_tool "
                "to run it. delegate_task accepts only an executor.");
        return 0;
    }
    if (!canSpawn(parent->type(), type))
    {
        if (error)
            *error = QString::fromUtf8(
                "This worker type is not allowed to delegate to '%1'.")
                         .arg(workerTypeToString(type));
        return 0;
    }
    if (!canSpawnLeafUnder(parent))
    {
        if (error)
            *error = QString::fromUtf8(
                "Worker tree depth limit reached (max depth %1, you are at depth %2). "
                "No child workers can be created here; finish the task yourself.")
                         .arg(maxDepth())
                         .arg(parent->depth());
        return 0;
    }
    if (parent->unfinishedChildren().size() >= kMaxChildrenPerParent)
    {
        if (error)
            *error = QString::fromUtf8(
                "Child budget exhausted: at most %1 unfinished children per parent "
                "(economical parallelism). Wait for results or dismiss finished work "
                "before spawning more.")
                         .arg(kMaxChildrenPerParent);
        return 0;
    }
    if (parent->subtreeToolBatches() >= parent->subtreeBatchLimit()
        || parent->subtreeElapsedMs() >= parent->subtreeMsLimit())
    {
        if (!parent->requestSubtreeBudgetGrant(kMaxSubtreeToolBatches, kMaxSubtreeMs))
        {
            if (error)
            {
                if (parent->subtreeToolBatches() >= parent->subtreeBatchLimit())
                {
                    *error = QString::fromUtf8(
                        "Subtree tool-batch budget exhausted (%1 / %2). "
                        "User denied reset. Finish with complete_task or stop — "
                        "do not spawn more children.")
                                 .arg(parent->subtreeToolBatches())
                                 .arg(parent->subtreeBatchLimit());
                }
                else
                {
                    *error = QString::fromUtf8(
                        "Subtree time budget exhausted (%1 min). User denied reset.")
                                 .arg(int(parent->subtreeMsLimit() / 60000));
                }
            }
            return 0;
        }
    }
    if (parent->subtreeToolBatches() >= parent->subtreeBatchLimit()
        || parent->subtreeElapsedMs() >= parent->subtreeMsLimit())
    {
        if (error)
            *error = QString::fromUtf8(
                "Subtree budget still exhausted after grant "
                "(batches %1/%2, time ≈%3/%4 min).")
                         .arg(parent->subtreeToolBatches())
                         .arg(parent->subtreeBatchLimit())
                         .arg(int(parent->subtreeElapsedMs() / 60000))
                         .arg(int(parent->subtreeMsLimit() / 60000));
        return 0;
    }
    QString trimmed = task.trimmed();
    if (trimmed.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("Task text is empty.");
        return 0;
    }
    // CONTEXT HANDOFF goes into injectContext at startTask, not into the assignment text.
    Worker *child = createWorker(WorkerTypeExecutor, QString(), 0, parent, trimmed,
                                 llmProfileId, presetId);
    ++_spawnCount;
    {
        QSettings telemetry(AppSettings::settingsFilePath(), QSettings::IniFormat);
        telemetry.setValue(QString::fromUtf8("workers/spawned"), _spawnCount);
        telemetry.setValue(QString::fromUtf8("workers/completed"), _completeCount);
        telemetry.sync();
    }
    emit treeChanged();
    return child;
}

//----------------------------------------------

QString WorkerManager::allocatePersonName() const
{
    static const char *kNamesRu[] = {
        "Алексей", "Мария", "Иван", "Елена", "Дмитрий", "Анна", "Сергей", "Ольга",
        "Андрей", "Наталья", "Павел", "Екатерина", "Николай", "Татьяна", "Михаил",
        "Юлия", "Артём", "Ирина", "Владимир", "Светлана", "Роман", "Виктория",
        "Кирилл", "Дарья", "Максим", "Полина", "Игорь", "Алина", "Егор", "София",
        "Глеб", "Валерия", "Лев", "Ксения", "Тимур", "Вера", "Марк", "Людмила", 0
    };
    static const char *kNamesEn[] = {
        "Alex", "Maria", "Ivan", "Helen", "Dmitri", "Anna", "Serge", "Olga",
        "Andrew", "Natalie", "Paul", "Catherine", "Nicholas", "Tatiana", "Michael",
        "Julia", "Artem", "Irene", "Vladimir", "Svetlana", "Roman", "Victoria",
        "Kirill", "Daria", "Maxim", "Polina", "Igor", "Alina", "Egor", "Sophia",
        "Gleb", "Valeria", "Lev", "Ksenia", "Timur", "Vera", "Mark", "Lyudmila", 0
    };
    static const char *kNamesZh[] = {
        "阿列克谢", "玛丽亚", "伊万", "叶莲娜", "德米特里", "安娜", "谢尔盖", "奥尔加",
        "安德烈", "娜塔莉娅", "帕维尔", "叶卡捷琳娜", "尼古拉", "塔季扬娜", "米哈伊尔",
        "尤利娅", "阿尔乔姆", "伊琳娜", "弗拉基米尔", "斯维特兰娜", "罗曼", "维多利亚",
        "基里尔", "达丽娅", "马克西姆", "波琳娜", "伊戈尔", "阿琳娜", "叶戈尔", "索菲亚",
        "格列布", "瓦列里娅", "列夫", "克谢尼娅", "季穆尔", "维拉", "马克", "柳德米拉", 0
    };
    const QString lang = AppLocale::instance()->language();
    const char **names = kNamesRu;
    if (lang == QString::fromUtf8("en"))
        names = kNamesEn;
    else if (lang == QString::fromUtf8("zh"))
        names = kNamesZh;

    QSet<QString> used;
    foreach (Worker *worker, _workers)
    {
        if (worker && !worker->personName().isEmpty())
            used.insert(worker->personName());
    }
    for (int i = 0; names[i]; ++i)
    {
        const QString name = QString::fromUtf8(names[i]);
        if (!used.contains(name))
            return name;
    }
    return tr("Worker %1").arg(used.size() + 1);
}

//----------------------------------------------

QList<Worker *> WorkerManager::groupMembers(QString groupId) const
{
    QList<Worker *> list;
    const QString id = groupId.trimmed();
    if (id.isEmpty())
        return list;
    foreach (Worker *worker, _workers)
    {
        if (worker && worker->groupId() == id)
            list.append(worker);
    }
    return list;
}

//----------------------------------------------

Worker *WorkerManager::addGroupMember(Worker *chief, QString presetId, QString *error)
{
    if (!chief)
    {
        if (error)
            *error = QString::fromUtf8("Chief worker is missing.");
        return 0;
    }
    if (chief->type() != WorkerTypeExecutor)
    {
        if (error)
            *error = QString::fromUtf8(
                "Only an executor can add group members.");
        return 0;
    }
    if (chief->isGroupInterlocutor())
    {
        if (error)
            *error = QString::fromUtf8("Group interlocutors cannot add members.");
        return 0;
    }

    const WorkerPreset preset = AppSettings::instance()->workerPresetById(presetId);
    if (preset.id.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8(
                "Unknown preset_id. Available presets:\n%1")
                         .arg(AppSettings::instance()->workerPresetsSummary());
        return 0;
    }
    if (preset.type == WorkerTypeTool)
    {
        if (error)
            *error = QString::fromUtf8(
                "Tools are not group members; use create_tool / run_tool.");
        return 0;
    }

    // In a group, each member has their own model profile.
    const QString wantProfile = preset.profileId.trimmed();
    if (!wantProfile.isEmpty())
    {
        QString chiefProfile = chief->llmProfileId().trimmed();
        if (chiefProfile.isEmpty())
            chiefProfile = AppSettings::instance()->profileForWorkerType(chief->type()).id;
        if (chiefProfile == wantProfile)
        {
            if (error)
                *error = QString::fromUtf8(
                    "Group members must use different model profiles. "
                    "The chief already uses this profile; pick another preset.\n%1")
                             .arg(AppSettings::instance()->workerPresetsSummary());
            return 0;
        }
        foreach (Worker *member, groupMembers(chief->groupId()))
        {
            if (!member || member == chief)
                continue;
            QString mid = member->llmProfileId().trimmed();
            if (mid.isEmpty())
                mid = AppSettings::instance()->profileForWorkerType(member->type()).id;
            if (mid == wantProfile)
            {
                if (error)
                    *error = QString::fromUtf8(
                        "Group already has a member with this model profile (%1). "
                        "Choose a preset with a different profile.\n%2")
                                 .arg(member->personName().isEmpty() ? member->id()
                                                                    : member->personName(),
                                      AppSettings::instance()->workerPresetsSummary());
                return 0;
            }
        }
    }

    if (chief->groupId().isEmpty())
    {
        QString gid = QUuid::createUuid().toString();
        gid.remove(QChar('{')).remove(QChar('}'));
        chief->setGroupId(gid);
        chief->setGroupRole(GroupRoleChief);
    }
    else if (chief->groupRole() == GroupRoleNone)
        chief->setGroupRole(GroupRoleChief);

    Worker *peer = createWorker(preset.type, QString(), 0, chief, QString(),
                                preset.profileId, preset.id);
    peer->setGroupId(chief->groupId());
    peer->setGroupRole(GroupRoleInterlocutor);
    peer->setTask(QString::fromUtf8(
        "You are %1, an interlocutor in a discussion group led by %2 (%3). "
        "Debate until you and the chief agree. Each turn answers their last point with evidence "
        "from the project files, or from web_search plus read_page on the result address. "
        "A title or a snippet is not the fact. Do not repeat the chief's search. "
        "Do not assign scenario weights until the page text contains the figure. "
        "Do not repeat yourself and do not open a side topic. "
        "Then group_end_turn. The chief proposes when you agree; you vote. "
        "A rejection continues the discussion. After a unanimous vote, stop. "
        "You MUST NOT create child workers or delegate tasks.")
                      .arg(peer->personName(),
                           chief->personName().isEmpty() ? chief->id() : chief->personName(),
                           workerTypeToString(chief->type())));
    refreshPrompt(peer);
    installTools(peer);
    refreshPrompt(chief);
    installTools(chief);
    emit treeChanged();
    requestStart(peer);
    startGroupDialogue(chief->groupId());
    return peer;
}

//----------------------------------------------

bool WorkerManager::isGroupDialogueActive(QString groupId) const
{
    const GroupDialogue d = _groupDialogues.value(groupId.trimmed());
    return d.phase == GroupDialogueSpeaking || d.phase == GroupDialogueVoting;
}

//----------------------------------------------

bool WorkerManager::isGroupDialogueDone(QString groupId) const
{
    const GroupDialogue d = _groupDialogues.value(groupId.trimmed());
    return d.phase == GroupDialogueDone;
}

//----------------------------------------------

QString WorkerManager::groupDialogueOutcome(QString groupId) const
{
    return _groupDialogues.value(groupId.trimmed()).outcome;
}

//----------------------------------------------

void WorkerManager::syncDialogueOrder(GroupDialogue *dialogue) const
{
    if (!dialogue)
        return;
    const QList<Worker *> members = groupMembers(dialogue->groupId);
    QStringList order;
    foreach (Worker *worker, members)
    {
        if (worker && worker->isGroupChief())
            order.append(worker->id());
    }
    foreach (Worker *worker, members)
    {
        if (worker && !worker->isGroupChief())
            order.append(worker->id());
    }
    // Keep the known order and append new members at the end.
    QStringList merged;
    foreach (const QString &id, dialogue->order)
    {
        if (order.contains(id) && !merged.contains(id))
            merged.append(id);
    }
    foreach (const QString &id, order)
    {
        if (!merged.contains(id))
            merged.append(id);
    }
    dialogue->order = merged;
    if (dialogue->speakerIndex < 0 || dialogue->speakerIndex >= dialogue->order.size())
        dialogue->speakerIndex = 0;
}

//----------------------------------------------

Worker *WorkerManager::currentSpeaker(const GroupDialogue &dialogue) const
{
    if (dialogue.order.isEmpty())
        return 0;
    if (dialogue.speakerIndex < 0 || dialogue.speakerIndex >= dialogue.order.size())
        return 0;
    return workerById(dialogue.order.at(dialogue.speakerIndex));
}

//----------------------------------------------

QStringList WorkerManager::dialoguePeerIds(const GroupDialogue &dialogue) const
{
    QStringList ids;
    foreach (const QString &id, dialogue.order)
    {
        Worker *member = workerById(id);
        if (member && !member->isGroupChief())
            ids.append(id);
    }
    return ids;
}

//----------------------------------------------

int WorkerManager::chiefOrderIndex(const GroupDialogue &dialogue) const
{
    for (int i = 0; i < dialogue.order.size(); ++i)
    {
        Worker *member = workerById(dialogue.order.at(i));
        if (member && member->isGroupChief())
            return i;
    }
    return 0;
}

//----------------------------------------------

static bool memberSpoke(const GroupDialogue &dialogue, const QString &workerId)
{
    for (int i = 0; i < dialogue.transcript.size(); ++i)
    {
        const GroupUtterance &utterance = dialogue.transcript.at(i);
        if (utterance.workerId == workerId
            && utterance.kind == QLatin1String("speak")
            && !utterance.text.trimmed().isEmpty())
            return true;
    }
    return false;
}

//----------------------------------------------

static bool everyPeerSpoke(const GroupDialogue &dialogue, const QStringList &peerIds)
{
    if (peerIds.isEmpty())
        return false;
    foreach (const QString &id, peerIds)
    {
        if (!memberSpoke(dialogue, id))
            return false;
    }
    return true;
}

//----------------------------------------------

static bool spokeThisTenure(const GroupDialogue &dialogue, const QString &workerId)
{
    int floorSeq = 0;
    for (int i = dialogue.transcript.size() - 1; i >= 0; --i)
    {
        if (dialogue.transcript.at(i).kind == QLatin1String("turn"))
        {
            floorSeq = dialogue.transcript.at(i).seq;
            break;
        }
    }
    for (int i = 0; i < dialogue.transcript.size(); ++i)
    {
        const GroupUtterance &utterance = dialogue.transcript.at(i);
        if (utterance.workerId == workerId
            && utterance.kind == QLatin1String("speak")
            && utterance.seq > floorSeq
            && !utterance.text.trimmed().isEmpty())
            return true;
    }
    return false;
}

//----------------------------------------------

static QString narratorInstruction(bool chief)
{
    const QString sources = QString::fromUtf8(
        "Use the sources before you agree or object. Read the project files that bear on "
        "the question. When the fact is not in the project, call web_search, then read_page "
        "on the result address that bears on the fact. A title or a short snippet is not the fact. "
        "If the snippet has no number, date, or figure, the search did not check that point: "
        "read the page, or say the point is unchecked. "
        "Do not repeat a search the other side already showed. "
        "Do not assign scenario weights until the page text contains the figure. "
        "Do not settle a point you have not checked. "
        "A turn that only repeats your previous statement does not count: add a new fact, "
        "a correction, or a concession, then group_end_turn.");
    if (chief)
    {
        return QString::fromUtf8(
            "Discuss until you and the interlocutors agree. "
            "State your position with the evidence, then group_end_turn. "
            "Answer their objections with evidence and pass the floor again while you still disagree. "
            "When you actually agree, group_propose(result) and stop passing the floor. "
            "Do not propose before they have spoken. "
            "After a unanimous vote the round is over: do not open another one.\n")
            + sources;
    }
    return QString::fromUtf8(
        "Discuss until you and the chief agree. "
        "Answer the chief's last point with evidence from the project or from web_search. "
        "If you disagree, say what is wrong and what the evidence supports. "
        "If you agree, say so and why. Do not open a side topic and do not repeat yourself. "
        "Call group_speak, then group_end_turn. The chief proposes; you group_vote. "
        "A rejection continues the discussion. After a unanimous vote, stop.\n")
        + sources;
}

//----------------------------------------------

static QString roundClosedMessage(const QString &outcome)
{
    return QString::fromUtf8(
        "This round is finished. Result:\n%1\n"
        "Do not start another round and do not pass the turn. "
        "The chief reports this result. Interlocutors stop.")
        .arg(outcome);
}

//----------------------------------------------

int WorkerManager::appendGroupEvent(GroupDialogue *dialogue, QString kind, Worker *from,
                                    QString text)
{
    if (!dialogue)
        return 0;
    if (dialogue->nextSeq < 1)
        dialogue->nextSeq = 1;
    GroupUtterance u;
    u.seq = dialogue->nextSeq++;
    u.kind = kind;
    u.workerId = from ? from->id() : QString();
    u.name = from
        ? (from->personName().isEmpty() ? from->id() : from->personName())
        : QString::fromUtf8("system");
    u.text = text;
    dialogue->transcript.append(u);
    return u.seq;
}

//----------------------------------------------

int WorkerManager::latestSeq(const GroupDialogue &dialogue) const
{
    if (dialogue.transcript.isEmpty())
        return qMax(0, dialogue.nextSeq - 1);
    return dialogue.transcript.last().seq;
}

//----------------------------------------------

void WorkerManager::ackGroupCursor(GroupDialogue *dialogue, Worker *worker, int seq)
{
    if (!dialogue || !worker || seq <= 0)
        return;
    const int prev = dialogue->cursor.value(worker->id(), 0);
    if (seq > prev)
        dialogue->cursor.insert(worker->id(), seq);
}

//----------------------------------------------

QString WorkerManager::formatTranscript(const GroupDialogue &dialogue, int afterSeq) const
{
    QStringList lines;
    for (int i = 0; i < dialogue.transcript.size(); ++i)
    {
        const GroupUtterance &u = dialogue.transcript.at(i);
        if (u.seq <= afterSeq)
            continue;
        const QString kind = u.kind.isEmpty() ? QString::fromUtf8("speak") : u.kind;
        lines << QString::fromUtf8("#%1 [%2] %3: %4")
                     .arg(u.seq)
                     .arg(kind, u.name, u.text);
    }
    if (lines.isEmpty())
        return afterSeq > 0 ? QString::fromUtf8("(no new events)")
                            : QString::fromUtf8("(empty)");
    return lines.join(QString::fromUtf8("\n"));
}

//----------------------------------------------

QString WorkerManager::groupDialogueStatus(QString groupId, int afterSeq) const
{
    const QString id = groupId.trimmed();
    if (!_groupDialogues.contains(id))
        return QString::fromUtf8("No active group dialogue.");
    const GroupDialogue d = _groupDialogues.value(id);
    QString phase = QString::fromUtf8("idle");
    if (d.phase == GroupDialogueSpeaking)
        phase = QString::fromUtf8("speaking");
    else if (d.phase == GroupDialogueVoting)
        phase = QString::fromUtf8("voting");
    else if (d.phase == GroupDialogueDone)
        phase = QString::fromUtf8("done");
    Worker *speaker = currentSpeaker(d);
    const QString speakerName = speaker
        ? (speaker->personName().isEmpty() ? speaker->id() : speaker->personName())
        : QString::fromUtf8("-");
    return QString::fromUtf8(
        "phase=%1; narrator=%2 (worker_id=%3); turns_passed=%4; members=%5; seq=%6\n"
        "Transcript:\n%7")
        .arg(phase, speakerName,
             speaker ? speaker->id() : QString::fromUtf8("-"),
             QString::number(d.speakCount),
             QString::number(d.order.size()), QString::number(latestSeq(d)),
             formatTranscript(d, afterSeq));
}

//----------------------------------------------

/**
 * @brief Delta of new events for one participant (cursor + roundId dedup).
 *
 * @return false when there is nothing new to send.
 */
bool WorkerManager::deltaFor(GroupDialogue *dialogue, Worker *worker,
                             QString *delta, bool *fullTranscript)
{
    if (!dialogue || !worker || !delta || !fullTranscript)
        return false;
    const int after = dialogue->cursor.value(worker->id(), 0);
    // A round the participant has not seen yet is shown as a full transcript
    // (his own history may have been compacted), but exactly once per round.
    *fullTranscript = (dialogue->roundSeen.value(worker->id(), -1)
        != dialogue->roundId);
    ackGroupCursor(dialogue, worker, latestSeq(*dialogue));
    dialogue->roundSeen.insert(worker->id(), dialogue->roundId);
    const QString text = formatTranscript(*dialogue,
        *fullTranscript ? 0 : after);
    *delta = text;
    return !(text.isEmpty()
        || text.startsWith(QString::fromUtf8("(no new"))
        || text.startsWith(QString::fromUtf8("(empty")));
}

//----------------------------------------------

QString WorkerManager::resumeMessageFor(Worker *worker, GroupDialogue *dialogue, bool ackCursor)
{
    if (!worker || !dialogue)
        return QString();
    const int after = dialogue->cursor.value(worker->id(), 0);
    const QString delta = formatTranscript(*dialogue, after);
    const int tipSeq = latestSeq(*dialogue);
    if (ackCursor)
        ackGroupCursor(dialogue, worker, tipSeq);

    if (dialogue->phase == GroupDialogueDone)
    {
        return QString::fromUtf8(
            "[Group dialogue DONE] seq=%1\nApproved result:\n%2\n\n"
            "New events since your cursor:\n%3\n\n"
            "This round is finished. Do not start another round and do not pass the turn. "
            "The chief reports this result. Interlocutors stop. "
            "Do not group_vote on the old proposal.")
            .arg(tipSeq)
            .arg(dialogue->outcome, delta);
    }
    if (dialogue->phase == GroupDialogueVoting)
    {
        const bool voted = dialogue->voted.contains(worker->id());
        if (voted)
        {
            return QString::fromUtf8(
                "[Waiting for other votes] seq=%1\nProposal by %2:\n%3\n\n"
                "New events:\n%4\n\n"
                "You already voted. Call group_await ONCE to park until the vote ends.")
                .arg(tipSeq)
                .arg(dialogue->proposalBy, dialogue->proposal, delta);
        }
        return QString::fromUtf8(
            "[Group VOTE required] seq=%1\nProposal by %2:\n%3\n\n"
            "New events:\n%4\n\n"
            "ACTION: call group_vote(approve=true|false, comment=...) NOW. "
            "Unanimous approval required. This is not a broadcast of others' speech.")
            .arg(tipSeq)
            .arg(dialogue->proposalBy, dialogue->proposal, delta);
    }
    Worker *speaker = currentSpeaker(*dialogue);
    if (speaker == worker)
    {
        const QString tip = narratorInstruction(worker->isGroupChief());
        return QString::fromUtf8(
            "[Your turn as narrator] seq=%1\n%2\nDo NOT call group_await while you are narrator.\n\n"
            "New events:\n%3")
            .arg(tipSeq)
            .arg(tip, delta);
    }
    const QString speakerName = speaker
        ? (speaker->personName().isEmpty() ? speaker->id() : speaker->personName())
        : QString::fromUtf8("?");
    return QString::fromUtf8(
        "[Waiting] seq=%1 Narrator is %2. Call group_await ONCE to park until YOUR turn "
        "or vote (exactly-once wake). Do not poll.\nNew events so far:\n%3")
        .arg(tipSeq)
        .arg(speakerName, delta);
}

//----------------------------------------------

bool WorkerManager::workerShouldAct(Worker *worker, const GroupDialogue &dialogue) const
{
    if (!worker)
        return false;
    if (dialogue.phase == GroupDialogueDone)
        return !dialogue.terminalDelivered.contains(worker->id());
    if (dialogue.phase == GroupDialogueVoting)
        return !dialogue.voted.contains(worker->id());
    if (dialogue.phase == GroupDialogueSpeaking)
        return currentSpeaker(dialogue) == worker;
    return false;
}

//----------------------------------------------

void WorkerManager::wakeGroupAwaiter(Worker *worker, QString message)
{
    if (!worker)
        return;
    const QString id = worker->id();
    const bool wasAwaiting = _groupAwaiting.contains(id);
    _groupAwaiting.remove(id);
    _groupAwaitResults.remove(id);
    if (wasAwaiting)
        emit groupAwaitFinished(id);
    const QString trimmed = message.trimmed();
    if (!trimmed.isEmpty())
    {
        if (!worker->groupId().isEmpty() && _groupDialogues.contains(worker->groupId()))
        {
            const GroupDialogue dialogue = _groupDialogues.value(worker->groupId());
            QString author = tr("Group");
            Worker *speaker = currentSpeaker(dialogue);
            if (speaker && speaker != worker)
                author = speaker->shortName();
            else if (worker->parentWorker())
                author = worker->parentWorker()->shortName();
            worker->setIncomingAuthor(author);
        }
        worker->beginFollowUp(trimmed);
    }
}

//----------------------------------------------

bool WorkerManager::groupParticipantShouldAct(Worker *worker) const
{
    if (!worker || worker->groupId().isEmpty())
        return false;
    if (!_groupDialogues.contains(worker->groupId()))
        return false;
    return workerShouldAct(worker, _groupDialogues.value(worker->groupId()));
}

//----------------------------------------------

void WorkerManager::ensureGroupParticipantActive(Worker *worker)
{
    if (!worker || worker->groupId().isEmpty())
        return;
    if (!_groupDialogues.contains(worker->groupId()))
        return;
    GroupDialogue &d = _groupDialogues[worker->groupId()];
    if (!workerShouldAct(worker, d))
        return;
    if (worker->session() && worker->session()->agent()
        && worker->session()->agent()->isBusy())
        return;
    if (worker->hasPendingFollowUps())
        return;
    if (worker->state() == WorkerStateWaitingApproval
        || worker->state() == WorkerStateWaitingContinuation
        || worker->state() == WorkerStateWaitingChildren)
        return;

    const int nudges = d.actionNudges.value(worker->id(), 0);
    if (nudges >= 3)
        return;
    d.actionNudges.insert(worker->id(), nudges + 1);
    deliverGroupAction(worker, &d);
    saveGroupDialogues();
}

//----------------------------------------------

void WorkerManager::failGroupAwaitsForWorker(Worker *worker, QString reason)
{
    if (!worker)
        return;
    if (_groupAwaiting.contains(worker->id()))
        wakeGroupAwaiter(worker, reason);
    const QString gid = worker->groupId();
    if (gid.isEmpty() || !_groupDialogues.contains(gid))
        return;
    foreach (Worker *member, groupMembers(gid))
    {
        if (member && member != worker && _groupAwaiting.contains(member->id()))
            wakeGroupAwaiter(member, reason);
    }
}

//----------------------------------------------

void WorkerManager::deliverGroupAction(Worker *worker, GroupDialogue *dialogue)
{
    if (!worker || !dialogue)
        return;
    if (!workerShouldAct(worker, *dialogue))
        return;
    if (dialogue->phase == GroupDialogueDone
        && dialogue->terminalDelivered.contains(worker->id()))
        return;

    // Drop stale foreign follow-ups so narrator, vote, and DONE do not pile up.
    worker->clearPendingFollowUps();

    // Incremental delivery: no repeat of the whole transcript each turn.
    QString delta;
    bool fullTranscript = false;
    const bool hasDelta = deltaFor(dialogue, worker, &delta, &fullTranscript);
    const QString msg = resumeMessageFor(worker, dialogue, false);
    QString out;
    if (!hasDelta && !fullTranscript)
    {
        out = msg;
    }
    else
    {
        const QStringList parts = msg.split(QChar('\n'));
        QStringList head;
        for (int i = 0; i < parts.size(); ++i)
        {
            if (parts.at(i).startsWith(QString::fromUtf8("New events")))
                break;
            head.append(parts.at(i));
        }
        out = head.join(QChar('\n')).trimmed();
        if (out.isEmpty())
            out = msg;
        else if (fullTranscript)
            out += QString::fromUtf8("\n\nTranscript:\n") + delta;
        else
            out += QString::fromUtf8("\n\nNew events:\n") + delta;
    }
    if (dialogue->phase == GroupDialogueDone)
        dialogue->terminalDelivered.insert(worker->id());

    _groupAwaiting.remove(worker->id());
    _groupAwaitResults.remove(worker->id());
    QString author = tr("Group");
    Worker *speaker = currentSpeaker(*dialogue);
    if (speaker && speaker != worker)
        author = speaker->shortName();
    else if (worker->parentWorker())
        author = worker->parentWorker()->shortName();
    worker->setIncomingAuthor(author);
    worker->beginFollowUp(out);
}

//----------------------------------------------

void WorkerManager::advanceDialogueAfterChange(QString groupId)
{
    if (!_groupDialogues.contains(groupId))
        return;
    GroupDialogue &d = _groupDialogues[groupId];
    syncDialogueOrder(&d);
    foreach (Worker *member, groupMembers(groupId))
    {
        if (!member)
            continue;
        deliverGroupAction(member, &d);
    }
    saveGroupDialogues();
}

//----------------------------------------------

void WorkerManager::finishGroupDialogue(QString groupId, QString outcome)
{
    if (!_groupDialogues.contains(groupId))
        return;
    GroupDialogue &d = _groupDialogues[groupId];
    d.phase = GroupDialogueDone;
    d.outcome = outcome.trimmed();
    d.lastOutcome = d.outcome;
    appendGroupEvent(&d, QString::fromUtf8("done"), 0, d.outcome);

    foreach (Worker *member, groupMembers(groupId))
    {
        if (!member)
            continue;
        member->clearPendingFollowUps();
    }

    saveGroupDialogues();

    foreach (Worker *member, groupMembers(groupId))
    {
        if (!member)
            continue;
        if (d.terminalDelivered.contains(member->id()))
            continue;
        // Peers finish without an extra LLM turn; the chief gets one DONE.
        if (member->isGroupInterlocutor())
        {
            d.terminalDelivered.insert(member->id());
            ackGroupCursor(&d, member, latestSeq(d));
            _groupAwaiting.remove(member->id());
            _groupAwaitResults.remove(member->id());
            member->complete(QString::fromUtf8("Group dialogue DONE:\n%1").arg(d.outcome),
                             true);
            continue;
        }
        deliverGroupAction(member, &d);
    }
    saveGroupDialogues();
}

//----------------------------------------------

void WorkerManager::startGroupDialogue(QString groupId)
{
    const QString id = groupId.trimmed();
    if (id.isEmpty())
        return;
    const QList<Worker *> members = groupMembers(id);
    if (members.size() < 2)
        return;

    GroupDialogue d = _groupDialogues.value(id);
    const bool fresh = (d.phase == GroupDialogueIdle || d.phase == GroupDialogueDone
                        || !_groupDialogues.contains(id));
    d.groupId = id;
    syncDialogueOrder(&d);
    if (fresh)
    {
        if (d.phase == GroupDialogueDone && !d.outcome.isEmpty())
            d.lastOutcome = d.outcome;
        d.speakerIndex = 0;
        d.speakCount = 0;
        d.phase = GroupDialogueSpeaking;
        d.transcript.clear();
        d.proposal.clear();
        d.proposalBy.clear();
        d.voted.clear();
        d.approvals.clear();
        d.voteComments.clear();
        d.outcome.clear();
        d.nextSeq = 1;
        d.cursor.clear();
        // New round: the transcript restarts, so a full transcript goes only
        // to participants who have not seen this round yet.
        ++d.roundId;
        d.roundSeen.clear();
        d.terminalDelivered.clear();
        d.actionNudges.clear();
        foreach (Worker *member, members)
        {
            if (member)
                member->clearPendingFollowUps();
        }
    }
    else
    {
        syncDialogueOrder(&d);
    }
    _groupDialogues.insert(id, d);
    saveGroupDialogues();

    // Only whoever must act (usually the chief narrator), with no broadcast to everyone.
    advanceDialogueAfterChange(id);
}

//----------------------------------------------

bool WorkerManager::reopenGroupDialogue(QString groupId, Worker *starter, QString *error)
{
    const QString id = groupId.trimmed();
    if (id.isEmpty() || !starter || starter->groupId() != id)
    {
        if (error)
            *error = QString::fromUtf8("Not in this group.");
        return false;
    }
    if (groupMembers(id).size() < 2)
    {
        if (error)
            *error = QString::fromUtf8("Group dialogue needs at least 2 members.");
        return false;
    }
    // Force a new round: phase Done makes startGroupDialogue reset the state.
    if (_groupDialogues.contains(id))
    {
        GroupDialogue &d = _groupDialogues[id];
        if (d.phase != GroupDialogueDone && d.phase != GroupDialogueIdle)
        {
            if (error)
                *error = QString::fromUtf8(
                    "A dialogue round is already in progress (phase not done).");
            return false;
        }
        d.phase = GroupDialogueDone;
        if (d.outcome.isEmpty() && !d.lastOutcome.isEmpty())
            d.outcome = d.lastOutcome;
    }
    startGroupDialogue(id);
    // The starter (usually the chief) becomes the first narrator.
    if (_groupDialogues.contains(id) && starter)
    {
        GroupDialogue &d = _groupDialogues[id];
        const int idx = d.order.indexOf(starter->id());
        if (idx >= 0)
            d.speakerIndex = idx;
        saveGroupDialogues();
        advanceDialogueAfterChange(id);
    }
    return _groupDialogues.contains(id)
           && _groupDialogues.value(id).phase == GroupDialogueSpeaking;
}

//----------------------------------------------

QString WorkerManager::groupSpeak(Worker *from, QString message, QString *error)
{
    if (!from || from->groupId().isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("Not in a group.");
        return QString();
    }
    if (!_groupDialogues.contains(from->groupId()))
        startGroupDialogue(from->groupId());
    if (!_groupDialogues.contains(from->groupId()))
    {
        if (error)
            *error = QString::fromUtf8("Group dialogue needs at least 2 members.");
        return QString();
    }
    if (_groupDialogues.value(from->groupId()).phase == GroupDialogueDone)
    {
        if (error)
            *error = roundClosedMessage(_groupDialogues.value(from->groupId()).outcome);
        return QString();
    }
    GroupDialogue &d = _groupDialogues[from->groupId()];
    syncDialogueOrder(&d);
    if (d.phase == GroupDialogueVoting)
    {
        if (error)
            *error = QString::fromUtf8(
                "Voting in progress. Call group_vote, not group_speak.");
        return QString();
    }
    if (currentSpeaker(d) != from)
    {
        if (error)
            *error = QString::fromUtf8(
                "Only the current narrator may group_speak. Call group_await.");
        return QString();
    }
    const QString body = message.trimmed();
    if (body.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("Message is empty.");
        return QString();
    }
    appendGroupEvent(&d, QString::fromUtf8("speak"), from, body);
    ackGroupCursor(&d, from, latestSeq(d));
    saveGroupDialogues();
    QString prefix;
    if (!d.lastOutcome.isEmpty() && d.speakCount == 0 && d.transcript.size() == 1)
    {
        prefix = QString::fromUtf8(
            "New discussion round started (previous outcome kept for context:\n%1).\n")
                     .arg(d.lastOutcome);
    }
    const QString nextStep = from->isGroupChief()
        ? QString::fromUtf8(
            "Call group_end_turn() to hear the answer. "
            "Keep going while you disagree, using the project, web_search, and read_page. "
            "When you actually agree, group_propose(result) instead of passing the floor.")
        : QString::fromUtf8(
            "Call group_end_turn(). The chief proposes only when you agree. "
            "If you still disagree, say the new evidence on your next turn. Do not repeat yourself.");
    return QString::fromUtf8(
        "%1Replica recorded (seq=%2). Your own words are already in this "
        "conversation, so they are not repeated back to you. Listeners are "
        "NOT woken separately. %3")
        .arg(prefix)
        .arg(latestSeq(d))
        .arg(nextStep);
}

//----------------------------------------------

QString WorkerManager::groupEndTurn(Worker *from, QString *error)
{
    if (!from || from->groupId().isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("Not in a group.");
        return QString();
    }
    if (!_groupDialogues.contains(from->groupId()))
    {
        if (error)
            *error = QString::fromUtf8("No active group dialogue.");
        return QString();
    }
    GroupDialogue &d = _groupDialogues[from->groupId()];
    syncDialogueOrder(&d);
    if (d.phase == GroupDialogueDone)
    {
        if (error)
            *error = roundClosedMessage(d.outcome);
        return QString();
    }
    if (d.phase != GroupDialogueSpeaking)
    {
        if (error)
            *error = QString::fromUtf8("Not in speaking phase.");
        return QString();
    }
    if (currentSpeaker(d) != from)
    {
        if (error)
            *error = QString::fromUtf8("Only the current narrator may end the turn.");
        return QString();
    }
    if (!spokeThisTenure(d, from->id()))
    {
        if (error)
            *error = QString::fromUtf8(
                "Say something new with group_speak before group_end_turn. "
                "Use the project or web_search. Do not pass an empty turn.");
        return QString();
    }
    if (d.order.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("No members in dialogue order.");
        return QString();
    }
    ++d.speakCount;
    d.speakerIndex = (d.speakerIndex + 1) % d.order.size();
    d.actionNudges.clear();
    Worker *next = currentSpeaker(d);
    const QString nextName = next
        ? (next->personName().isEmpty() ? next->id() : next->personName())
        : QString::fromUtf8("?");
    appendGroupEvent(&d, QString::fromUtf8("turn"), from,
                     QString::fromUtf8("Pass floor to %1").arg(nextName));
    ackGroupCursor(&d, from, latestSeq(d));
    saveGroupDialogues();
    advanceDialogueAfterChange(from->groupId());
    return QString::fromUtf8(
        "Turn passed. Next narrator: %1 (worker_id=%2). Turns passed: %3.\n"
        "If you are not the next narrator, call group_await once.\n"
        "New events since your last turn:\n%4")
        .arg(nextName, next ? next->id() : QString(),
             QString::number(d.speakCount),
             formatTranscript(d, d.cursor.value(from->id(), 0)));
}

//----------------------------------------------

QString WorkerManager::groupPropose(Worker *from, QString result, QString *error)
{
    if (!from || from->groupId().isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("Not in a group.");
        return QString();
    }
    if (!_groupDialogues.contains(from->groupId()))
        startGroupDialogue(from->groupId());
    if (!_groupDialogues.contains(from->groupId()))
    {
        if (error)
            *error = QString::fromUtf8("Group dialogue needs at least 2 members.");
        return QString();
    }
    if (_groupDialogues.value(from->groupId()).phase == GroupDialogueDone)
    {
        if (error)
            *error = roundClosedMessage(_groupDialogues.value(from->groupId()).outcome);
        return QString();
    }
    GroupDialogue &d = _groupDialogues[from->groupId()];
    syncDialogueOrder(&d);
    if (!from->isGroupChief())
    {
        if (error)
            *error = QString::fromUtf8(
                "Only the chief closes the round with group_propose. "
                "Answer with group_speak, then group_end_turn.");
        return QString();
    }
    if (!everyPeerSpoke(d, dialoguePeerIds(d)))
    {
        if (error)
            *error = QString::fromUtf8(
                "The interlocutor has not answered yet. "
                "Keep the discussion: group_speak, group_end_turn, and answer what they bring back. "
                "group_propose only when you agree.");
        return QString();
    }
    const QString body = result.trimmed();
    if (body.isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("Proposal is empty.");
        return QString();
    }
    d.phase = GroupDialogueVoting;
    d.proposal = body;
    d.proposalBy = from->personName().isEmpty() ? from->id() : from->personName();
    d.voted.clear();
    d.approvals.clear();
    d.voteComments.clear();
    d.actionNudges.clear();
    d.voted.insert(from->id());
    d.approvals.insert(from->id());
    d.voteComments.insert(from->id(), QString::fromUtf8("proposer"));
    appendGroupEvent(&d, QString::fromUtf8("proposal"), from, body);
    ackGroupCursor(&d, from, latestSeq(d));
    saveGroupDialogues();

    if (d.approvals.size() >= d.order.size() && !d.order.isEmpty())
    {
        finishGroupDialogue(from->groupId(), d.proposal);
        return roundClosedMessage(_groupDialogues.value(from->groupId()).outcome);
    }
    advanceDialogueAfterChange(from->groupId());
    return QString::fromUtf8(
        "Proposal submitted (seq=%1). Waiting for unanimous group_vote from other members.\n%2")
        .arg(latestSeq(d))
        .arg(body);
}

//----------------------------------------------

QString WorkerManager::groupVote(Worker *from, bool approve, QString comment, QString *error)
{
    if (!from || from->groupId().isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("Not in a group.");
        return QString();
    }
    if (!_groupDialogues.contains(from->groupId()))
    {
        if (error)
            *error = QString::fromUtf8("No active group dialogue.");
        return QString();
    }
    GroupDialogue &d = _groupDialogues[from->groupId()];
    syncDialogueOrder(&d);
    if (d.phase == GroupDialogueDone)
    {
        ackGroupCursor(&d, from, latestSeq(d));
        d.terminalDelivered.insert(from->id());
        saveGroupDialogues();
        if (error)
            *error = roundClosedMessage(d.outcome);
        return QString();
    }
    if (d.phase != GroupDialogueVoting)
    {
        return QString::fromUtf8(
            "No proposal pending. Narrator should group_propose first "
            "(or dialogue not in voting phase).");
    }
    if (d.voted.contains(from->id()))
    {
        return QString::fromUtf8(
            "You already voted on this proposal (idempotent). "
            "Call group_await once if waiting for others.");
    }
    d.voted.insert(from->id());
    d.voteComments.insert(from->id(), comment.trimmed());
    if (approve)
        d.approvals.insert(from->id());
    appendGroupEvent(&d, QString::fromUtf8("vote"), from,
                     approve ? QString::fromUtf8("APPROVE")
                             : QString::fromUtf8("REJECT: %1")
                                   .arg(comment.trimmed().isEmpty()
                                            ? QString::fromUtf8("(no comment)")
                                            : comment.trimmed()));
    ackGroupCursor(&d, from, latestSeq(d));

    if (!approve)
    {
        d.phase = GroupDialogueSpeaking;
        d.proposal.clear();
        d.speakerIndex = chiefOrderIndex(d);
        d.voted.clear();
        d.approvals.clear();
        d.voteComments.clear();
        d.actionNudges.clear();
        saveGroupDialogues();
        advanceDialogueAfterChange(from->groupId());
        return QString::fromUtf8(
            "Objection recorded. The chief answers it with evidence, then the discussion "
            "continues until you agree. Do not repeat the same objection without a new fact. "
            "web_search and the project files are in play.");
    }

    if (d.approvals.size() >= d.order.size() && d.voted.size() >= d.order.size())
    {
        finishGroupDialogue(from->groupId(), d.proposal);
        return roundClosedMessage(_groupDialogues.value(from->groupId()).outcome);
    }
    saveGroupDialogues();
    return QString::fromUtf8("Approve recorded (%1/%2). Waiting for remaining votes.")
        .arg(d.approvals.size())
        .arg(d.order.size());
}

//----------------------------------------------

QString WorkerManager::groupAwait(Worker *from, QString *error)
{
    if (!from || from->groupId().isEmpty())
    {
        if (error)
            *error = QString::fromUtf8("Not in a group.");
        return QString();
    }
    // Idle, or a missing round: raise speaking, otherwise everyone parks
    // with workerShouldAct false and nobody answers.
    if (!_groupDialogues.contains(from->groupId())
        || _groupDialogues.value(from->groupId()).phase == GroupDialogueIdle)
        startGroupDialogue(from->groupId());
    if (!_groupDialogues.contains(from->groupId()))
    {
        if (error)
            *error = QString::fromUtf8("Group dialogue needs at least 2 members.");
        return QString();
    }

    GroupDialogue &d = _groupDialogues[from->groupId()];
    syncDialogueOrder(&d);

    if (d.phase == GroupDialogueDone)
    {
        const QString status = resumeMessageFor(from, &d, true);
        d.terminalDelivered.insert(from->id());
        _groupAwaiting.remove(from->id());
        from->clearPendingFollowUps();
        saveGroupDialogues();
        return status + QString::fromUtf8(
            "\n\nThe round is closed. Do not start another one.");
    }

    if (workerShouldAct(from, d))
    {
        _groupAwaiting.remove(from->id());
        const QString status = resumeMessageFor(from, &d, true);
        saveGroupDialogues();
        return status + QString::fromUtf8(
            "\n\nACTION REQUIRED NOW — do not park. "
            "Call group_speak / group_end_turn / group_propose / group_vote as instructed.");
    }

    // Ack cursor: lines from before the park are already in status; on wake only new ones arrive.
    const QString status = resumeMessageFor(from, &d, true);
    _groupAwaiting.insert(from->id());
    from->parkForGroupDialogue();
    saveGroupDialogues();
    return status + QString::fromUtf8(
        "\n\nParked until a follow-up arrives for YOUR turn/vote only. "
        "Do not call any more tools in this turn.");
}

//----------------------------------------------

QString WorkerManager::groupDialoguesPath() const
{
    const QString dir = ChatStore::storeDir();
    if (dir.isEmpty())
        return QString();
    return dir + QString::fromUtf8("/group_dialogues.json");
}

//----------------------------------------------

void WorkerManager::saveGroupDialogues() const
{
    const QString path = groupDialoguesPath();
    if (path.isEmpty())
        return;
    QDir().mkpath(QFileInfo(path).absolutePath());
    QJsonArray items;
    foreach (const QString &gid, _groupDialogues.keys())
    {
        const GroupDialogue &d = _groupDialogues[gid];
        QJsonObject obj;
        obj.insert(QString::fromUtf8("groupId"), d.groupId);
        obj.insert(QString::fromUtf8("order"), QJsonArray::fromStringList(d.order));
        obj.insert(QString::fromUtf8("speakerIndex"), d.speakerIndex);
        obj.insert(QString::fromUtf8("speakCount"), d.speakCount);
        obj.insert(QString::fromUtf8("nextSeq"), d.nextSeq);
        QString phase = QString::fromUtf8("idle");
        if (d.phase == GroupDialogueSpeaking)
            phase = QString::fromUtf8("speaking");
        else if (d.phase == GroupDialogueVoting)
            phase = QString::fromUtf8("voting");
        else if (d.phase == GroupDialogueDone)
            phase = QString::fromUtf8("done");
        obj.insert(QString::fromUtf8("phase"), phase);
        QJsonArray transcript;
        foreach (const GroupUtterance &u, d.transcript)
        {
            QJsonObject row;
            row.insert(QString::fromUtf8("seq"), u.seq);
            row.insert(QString::fromUtf8("kind"), u.kind);
            row.insert(QString::fromUtf8("workerId"), u.workerId);
            row.insert(QString::fromUtf8("name"), u.name);
            row.insert(QString::fromUtf8("text"), u.text);
            transcript.append(row);
        }
        obj.insert(QString::fromUtf8("transcript"), transcript);
        obj.insert(QString::fromUtf8("proposal"), d.proposal);
        obj.insert(QString::fromUtf8("proposalBy"), d.proposalBy);
        obj.insert(QString::fromUtf8("voted"), QJsonArray::fromStringList(d.voted.toList()));
        obj.insert(QString::fromUtf8("approvals"),
                   QJsonArray::fromStringList(d.approvals.toList()));
        QJsonObject comments;
        foreach (const QString &key, d.voteComments.keys())
            comments.insert(key, d.voteComments.value(key));
        obj.insert(QString::fromUtf8("voteComments"), comments);
        obj.insert(QString::fromUtf8("outcome"), d.outcome);
        obj.insert(QString::fromUtf8("lastOutcome"), d.lastOutcome);
        QJsonObject cursors;
        foreach (const QString &key, d.cursor.keys())
            cursors.insert(key, d.cursor.value(key));
        obj.insert(QString::fromUtf8("cursor"), cursors);
        obj.insert(QString::fromUtf8("roundId"), d.roundId);
        QJsonObject roundSeen;
        foreach (const QString &key, d.roundSeen.keys())
            roundSeen.insert(key, d.roundSeen.value(key));
        obj.insert(QString::fromUtf8("roundSeen"), roundSeen);
        obj.insert(QString::fromUtf8("terminalDelivered"),
                   QJsonArray::fromStringList(d.terminalDelivered.toList()));
        items.append(obj);
    }
    QJsonObject root;
    root.insert(QString::fromUtf8("dialogues"), items);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return;
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

//----------------------------------------------

void WorkerManager::loadGroupDialogues()
{
    _groupDialogues.clear();
    const QString path = groupDialoguesPath();
    if (path.isEmpty() || !QFile::exists(path))
        return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject())
        return;
    const QJsonArray items = doc.object().value(QString::fromUtf8("dialogues")).toArray();
    for (int i = 0; i < items.size(); ++i)
    {
        const QJsonObject obj = items.at(i).toObject();
        GroupDialogue d;
        d.groupId = obj.value(QString::fromUtf8("groupId")).toString();
        if (d.groupId.isEmpty())
            continue;
        const QJsonArray order = obj.value(QString::fromUtf8("order")).toArray();
        for (int j = 0; j < order.size(); ++j)
            d.order.append(order.at(j).toString());
        d.speakerIndex = obj.value(QString::fromUtf8("speakerIndex")).toInt();
        d.speakCount = obj.value(QString::fromUtf8("speakCount")).toInt();
        d.nextSeq = obj.value(QString::fromUtf8("nextSeq")).toInt(1);
        const QString phase = obj.value(QString::fromUtf8("phase")).toString();
        if (phase == QString::fromUtf8("speaking"))
            d.phase = GroupDialogueSpeaking;
        else if (phase == QString::fromUtf8("voting"))
            d.phase = GroupDialogueVoting;
        else if (phase == QString::fromUtf8("done"))
            d.phase = GroupDialogueDone;
        else
            d.phase = GroupDialogueIdle;
        const QJsonArray transcript = obj.value(QString::fromUtf8("transcript")).toArray();
        int maxSeq = 0;
        for (int j = 0; j < transcript.size(); ++j)
        {
            const QJsonObject row = transcript.at(j).toObject();
            GroupUtterance u;
            u.seq = row.value(QString::fromUtf8("seq")).toInt(j + 1);
            u.kind = row.value(QString::fromUtf8("kind")).toString();
            if (u.kind.isEmpty())
                u.kind = QString::fromUtf8("speak");
            u.workerId = row.value(QString::fromUtf8("workerId")).toString();
            u.name = row.value(QString::fromUtf8("name")).toString();
            u.text = row.value(QString::fromUtf8("text")).toString();
            d.transcript.append(u);
            if (u.seq > maxSeq)
                maxSeq = u.seq;
        }
        if (d.nextSeq <= maxSeq)
            d.nextSeq = maxSeq + 1;
        d.proposal = obj.value(QString::fromUtf8("proposal")).toString();
        d.proposalBy = obj.value(QString::fromUtf8("proposalBy")).toString();
        const QJsonArray voted = obj.value(QString::fromUtf8("voted")).toArray();
        for (int j = 0; j < voted.size(); ++j)
            d.voted.insert(voted.at(j).toString());
        const QJsonArray approvals = obj.value(QString::fromUtf8("approvals")).toArray();
        for (int j = 0; j < approvals.size(); ++j)
            d.approvals.insert(approvals.at(j).toString());
        const QJsonObject comments = obj.value(QString::fromUtf8("voteComments")).toObject();
        foreach (const QString &key, comments.keys())
            d.voteComments.insert(key, comments.value(key).toString());
        d.outcome = obj.value(QString::fromUtf8("outcome")).toString();
        d.lastOutcome = obj.value(QString::fromUtf8("lastOutcome")).toString();
        if (d.lastOutcome.isEmpty() && d.phase == GroupDialogueDone && !d.outcome.isEmpty())
            d.lastOutcome = d.outcome;
        const QJsonObject cursors = obj.value(QString::fromUtf8("cursor")).toObject();
        foreach (const QString &key, cursors.keys())
            d.cursor.insert(key, cursors.value(key).toInt());
        d.roundId = obj.value(QString::fromUtf8("roundId")).toInt();
        const QJsonObject seen = obj.value(QString::fromUtf8("roundSeen")).toObject();
        foreach (const QString &key, seen.keys())
            d.roundSeen.insert(key, seen.value(key).toInt());
        const QJsonArray terminal = obj.value(QString::fromUtf8("terminalDelivered")).toArray();
        for (int j = 0; j < terminal.size(); ++j)
            d.terminalDelivered.insert(terminal.at(j).toString());
        syncDialogueOrder(&d);
        _groupDialogues.insert(d.groupId, d);
    }
}

//----------------------------------------------

void WorkerManager::resumeGroupDialogues()
{
    const QStringList ids = _groupDialogues.keys();
    foreach (const QString &gid, ids)
    {
        GroupDialogue &d = _groupDialogues[gid];
        if (d.phase != GroupDialogueSpeaking && d.phase != GroupDialogueVoting)
            continue;
        syncDialogueOrder(&d);
        if (d.order.size() < 2)
            continue;
        advanceDialogueAfterChange(gid);
    }
}

//----------------------------------------------

void WorkerManager::reinstallToolsAndResumeGroups()
{
    foreach (Worker *worker, _workers)
        installTools(worker);
    loadGroupDialogues();
    resumeGroupDialogues();
}

//----------------------------------------------

QString WorkerManager::findTalkWaitId(Worker *caller, Worker *peer) const
{
    if (!caller || !peer)
        return QString();
    const QList<QString> queue = _talkWaitQueue.value(peer->id());
    foreach (const QString &waitId, queue)
    {
        const TalkWait wait = _talkWaits.value(waitId);
        if (wait.caller == caller && wait.peer == peer)
            return waitId;
    }
    return QString();
}

//----------------------------------------------

bool WorkerManager::peerReadyForTalkReply(Worker *peer) const
{
    if (!peer || !peer->session() || !peer->session()->agent())
        return false;
    if (peer->session()->agent()->isBusy())
        return false;
    if (peer->hasPendingFollowUps())
        return false;
    const WorkerState state = peer->state();
    if (state == WorkerStateWaitingApproval
        || state == WorkerStateWaitingContinuation
        || state == WorkerStateWaitingChildren)
        return false;
    return true;
}

//----------------------------------------------

bool WorkerManager::talkWaitReachable(Worker *from, Worker *to) const
{
    if (!from || !to)
        return false;
    if (from == to)
        return true;
    QSet<QString> seen;
    QList<Worker *> queue;
    queue.append(from);
    seen.insert(from->id());
    while (!queue.isEmpty())
    {
        Worker *node = queue.takeFirst();
        foreach (const TalkWait &wait, _talkWaits)
        {
            if (wait.caller != node || wait.peer.isNull())
                continue;
            Worker *next = wait.peer.data();
            if (next == to)
                return true;
            if (seen.contains(next->id()))
                continue;
            seen.insert(next->id());
            queue.append(next);
        }
    }
    return false;
}

//----------------------------------------------

bool WorkerManager::wouldCreateTalkCycle(Worker *from, Worker *peer) const
{
    // An edge from a worker to a peer closes a cycle if that peer can already reach the worker.
    return talkWaitReachable(peer, from);
}

//----------------------------------------------

void WorkerManager::finishTalk(QString waitId, QString reply)
{
    if (waitId.isEmpty() || !_talkWaits.contains(waitId))
        return;
    const TalkWait wait = _talkWaits.take(waitId);
    if (wait.peer)
    {
        QList<QString> &queue = _talkWaitQueue[wait.peer->id()];
        queue.removeAll(waitId);
        if (queue.isEmpty())
            _talkWaitQueue.remove(wait.peer->id());
    }
    _finishedTalks.insert(waitId, reply);
    emit talkFinished(waitId);
}

//----------------------------------------------

void WorkerManager::failTalksForWorker(Worker *worker, QString reason)
{
    if (!worker)
        return;
    const QStringList waitIds = _talkWaits.keys();
    foreach (const QString &waitId, waitIds)
    {
        const TalkWait wait = _talkWaits.value(waitId);
        if (wait.caller != worker && wait.peer != worker)
            continue;
        finishTalk(waitId, reason);
    }
}

//----------------------------------------------

void WorkerManager::armTalkHead(Worker *peer)
{
    if (!peer)
        return;
    const QList<QString> queue = _talkWaitQueue.value(peer->id());
    if (queue.isEmpty())
        return;
    const QString waitId = queue.first();
    if (!_talkWaits.contains(waitId))
        return;
    _talkWaits[waitId].armed = true;
}

//----------------------------------------------

void WorkerManager::maybeFinishTalkHead(Worker *peer)
{
    if (!peer || !peerReadyForTalkReply(peer))
        return;
    const QList<QString> queue = _talkWaitQueue.value(peer->id());
    if (queue.isEmpty())
        return;
    const QString waitId = queue.first();
    if (!_talkWaits.contains(waitId))
        return;
    const TalkWait wait = _talkWaits.value(waitId);
    if (!wait.armed)
        return;
    QString reply = peer->lastAssistant().trimmed();
    if (reply.isEmpty() && peer->hasAnswered())
        reply = peer->result().trimmed();
    if (reply.isEmpty())
        reply = QString::fromUtf8("(no reply text)");
    const QString peerName = peer->personName().isEmpty() ? peer->id() : peer->personName();
    finishTalk(waitId,
               QString::fromUtf8("Reply from %1 (worker_id=%2):\n%3")
                   .arg(peerName, peer->id(), reply));
}

//----------------------------------------------

QString WorkerManager::talkTo(Worker *from, QString peerId, QString message, QString *error)
{
    Q_UNUSED(from);
    Q_UNUSED(peerId);
    Q_UNUSED(message);
    // Discussion happens only inside a group (group_*). Outside a group there is an assignment from the parent,
    // a complete_task reply, and delegation to children. talk_to is forbidden.
    if (error)
    {
        *error = QString::fromUtf8(
            "talk_to is disabled. Workers outside a group do not discuss peers: "
            "receive the assignment from the parent and report via complete_task; "
            "managers assign children via delegate_task. "
            "Group members use group_speak / group_await / group_end_turn / "
            "group_propose / group_vote.");
    }
    return QString();
}

//----------------------------------------------

QString WorkerManager::changedFilesForChildren(Worker *parent) const
{
    if (!parent)
        return QString();
    QStringList files;
    foreach (Worker *child, parent->children())
    {
        if (!child)
            continue;
        foreach (const QString &item, child->changedFiles())
        {
            if (!files.contains(item))
                files.append(item);
        }
    }
    if (files.isEmpty())
        return QString();
    QString text = QString::fromUtf8("Files changed by previous workers:");
    foreach (const QString &item, files)
        text += QString::fromUtf8("\n- ") + item;
    return text;
}

//----------------------------------------------

void WorkerManager::noteTaskCompleted()
{
    ++_completeCount;
    QSettings telemetry(AppSettings::settingsFilePath(), QSettings::IniFormat);
    telemetry.setValue(QString::fromUtf8("workers/spawned"), _spawnCount);
    telemetry.setValue(QString::fromUtf8("workers/completed"), _completeCount);
    telemetry.sync();
}

//----------------------------------------------

bool WorkerManager::claimFilePath(Worker *worker, QString relativePath, QString *error)
{
    if (!worker)
    {
        if (error)
            *error = QString::fromUtf8("Worker is missing.");
        return false;
    }
    QString path = QDir::cleanPath(relativePath.trimmed());
    if (path.startsWith(QString::fromUtf8("./")))
        path = path.mid(2);
    if (path.isEmpty() || path == QString::fromUtf8("."))
        return true;
    const QString ownerId = _fileOwners.value(path);
    if (!ownerId.isEmpty() && ownerId != worker->id())
    {
        Worker *owner = workerById(ownerId);
        const QString name = owner
            ? (owner->personName().isEmpty() ? owner->id() : owner->personName())
            : ownerId;
        if (error)
            *error = QString::fromUtf8(
                "REFUSED (file ownership): '%1' is claimed by %2 (worker_id=%3). "
                "One active writer per file — wait for them to complete_task or pick another path.")
                         .arg(path, name, ownerId);
        return false;
    }
    _fileOwners.insert(path, worker->id());
    return true;
}

//----------------------------------------------

void WorkerManager::releaseFilePaths(Worker *worker)
{
    if (!worker)
        return;
    const QString id = worker->id();
    const QStringList keys = _fileOwners.keys();
    foreach (const QString &path, keys)
    {
        if (_fileOwners.value(path) == id)
            _fileOwners.remove(path);
    }
}

//----------------------------------------------

QString WorkerManager::fileOwnershipSummary() const
{
    if (_fileOwners.isEmpty())
        return QString();
    QStringList lines;
    lines << QString::fromUtf8("Active file ownership (one writer):");
    foreach (const QString &path, _fileOwners.keys())
    {
        const QString id = _fileOwners.value(path);
        Worker *owner = workerById(id);
        const QString name = owner
            ? (owner->personName().isEmpty() ? id : owner->personName())
            : id;
        lines << QString::fromUtf8("- %1 → %2").arg(path, name);
    }
    return lines.join(QChar('\n'));
}

//----------------------------------------------

QString WorkerManager::workspaceCardText() const
{
    // The card lives in the open project. storeDir() is the chat store and can be
    // empty or point at another working copy early in a session, so the project root
    // from the settings is checked too: saying "missing" while the file is right
    // there is worse than looking twice.
    QStringList candidates;
    ProjectContext *context = _context;
    const QString dir = context ? context->storeDir() : QString();
    if (!dir.isEmpty())
        candidates.append(dir + QString::fromUtf8("/workspace_card.md"));
    const QString root = context ? context->root() : QString();
    if (!root.isEmpty())
    {
        candidates.append(root + QString::fromUtf8("/___project___/workspace_card.md"));
        candidates.append(root + QString::fromUtf8("/workspace_card.md"));
    }
    QString path;
    for (int i = 0; i < candidates.size(); ++i)
    {
        if (QFile::exists(candidates.at(i)))
        {
            path = candidates.at(i);
            break;
        }
    }
    const QFileInfo info(path);
    const bool exists = !path.isEmpty() && info.exists() && info.isFile();
    const qint64 mtime = exists ? info.lastModified().toMSecsSinceEpoch() : 0;
    const qint64 size = exists ? info.size() : 0;
    if (_cardCacheReady
        && path == _cardPathCache
        && exists == _cardExistsCache
        && mtime == _cardMtimeCache
        && size == _cardSizeCache)
        return _cardTextCache;

    _cardPathCache = path;
    _cardExistsCache = exists;
    _cardMtimeCache = mtime;
    _cardSizeCache = size;
    _cardRawCache.clear();
    _cardTextCache.clear();
    if (!exists)
    {
        _cardTextCache = QString::fromUtf8(
            "Workspace card: missing (optional ___project___/workspace_card.md with Build/Run/"
            "Lint/Src/Tmp conventions). Prefer creating it so workers stop rediscovering the env.");
        _cardCacheReady = true;
        return _cardTextCache;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        _cardCacheReady = true;
        return QString();
    }
    _cardRawCache = QString::fromUtf8(file.readAll()).trimmed();
    if (!_cardRawCache.isEmpty())
        _cardTextCache = QString::fromUtf8("Workspace card:\n") + _cardRawCache;
    _cardCacheReady = true;
    return _cardTextCache;
}

//----------------------------------------------

void WorkerManager::destroyWorkerNow(Worker *worker)
{
    if (!worker)
        return;

    const QList<Worker *> kids = worker->children();
    foreach (Worker *child, kids)
        destroyWorkerNow(child);

    Worker *parent = worker->parentWorker();
    if (parent)
        parent->detachChild(worker);

    if (worker->isTool())
        failToolRuns(worker, QString::fromUtf8(
            "TOOL DELETED: the user removed this tool before it answered."));

    failTalksForWorker(worker, QString::fromUtf8(
        "talk_to aborted: peer or caller was removed."));
    const QString gid = worker->groupId();
    failGroupAwaitsForWorker(worker, QString::fromUtf8(
        "group_await aborted: member was removed."));
    releaseFilePaths(worker);

    if (worker->session() && worker->session()->agent())
        worker->session()->agent()->abort();
    worker->quitBlockingLoops();

    _workers.removeAll(worker);
    _docsState.remove(worker);
    _startQueue.removeAll(worker);
    if (!gid.isEmpty() && _groupDialogues.contains(gid))
    {
        GroupDialogue &d = _groupDialogues[gid];
        syncDialogueOrder(&d);
        if (d.order.size() < 2)
            _groupDialogues.remove(gid);
        else
            advanceDialogueAfterChange(gid);
        saveGroupDialogues();
    }
    emit workerAboutToBeRemoved(worker);
    worker->setSession(0);
    worker->disconnect();
    worker->deleteLater();
    sltScheduleQueuePump();
}

//----------------------------------------------

void WorkerManager::sltPurgeWorker(QString id)
{
    Worker *worker = workerById(id);
    if (!worker)
        return;
    destroyWorkerNow(worker);
    emit treeChanged();
}

//----------------------------------------------

bool WorkerManager::dismissChild(Worker *parent, QString childId, QString *error)
{
    if (!parent)
    {
        if (error)
            *error = QString::fromUtf8("Parent worker is missing.");
        return false;
    }
    Worker *child = parent->childById(childId);
    if (!child)
    {
        if (error)
            *error = QString::fromUtf8(
                "No direct child with worker_id=%1.\n%2")
                         .arg(childId.trimmed(), parent->childrenSummary());
        return false;
    }
    if (child->isRoot())
    {
        if (error)
            *error = QString::fromUtf8("The root worker cannot be dismissed.");
        return false;
    }

    const QList<Worker *> kids = child->children();
    foreach (Worker *grand, kids)
        destroyWorkerNow(grand);

    child->clearPendingFollowUps();
    if (child->result().trimmed().isEmpty())
        child->setResult(QString::fromUtf8(
            "DISMISSED: parent removed this worker."));
    if (child->session() && child->session()->agent())
        child->session()->agent()->abort();
    if (!child->hasAnswered())
        child->quitBlockingLoops();

    QMetaObject::invokeMethod(this, "sltPurgeWorker", Qt::QueuedConnection,
                              Q_ARG(QString, child->id()));
    emit treeChanged();
    return true;
}

//----------------------------------------------

bool WorkerManager::forceRemoveFinished(Worker *worker, QString *error)
{
    if (!worker)
    {
        if (error)
            *error = QString::fromUtf8("Worker is missing.");
        return false;
    }
    if (worker->isRoot())
    {
        if (error)
            *error = QString::fromUtf8("The root worker cannot be removed.");
        return false;
    }
    const WorkerState st = worker->state();
    if (st != WorkerStateCompleted && st != WorkerStateFailed)
    {
        if (error)
            *error = QString::fromUtf8(
                "Only finished workers (completed or failed) can be removed.");
        return false;
    }

    const QList<Worker *> kids = worker->children();
    foreach (Worker *child, kids)
        destroyWorkerNow(child);

    QMetaObject::invokeMethod(this, "sltPurgeWorker", Qt::QueuedConnection,
                              Q_ARG(QString, worker->id()));
    emit treeChanged();
    return true;
}

//----------------------------------------------

int WorkerManager::countWorkersUsingProfile(QString profileId) const
{
    const QString clean = profileId.trimmed();
    if (clean.isEmpty())
        return 0;
    int count = 0;
    foreach (Worker *worker, _workers)
    {
        if (worker && worker->llmProfileId().trimmed() == clean)
            ++count;
    }
    return count;
}

//----------------------------------------------

int WorkerManager::removeWorkersUsingProfile(QString profileId)
{
    const QString clean = profileId.trimmed();
    if (clean.isEmpty())
        return 0;

    QList<Worker *> doomed;
    QList<Worker *> rootsToClear;
    foreach (Worker *worker, _workers)
    {
        if (!worker || worker->llmProfileId().trimmed() != clean)
            continue;
        if (worker->isRoot())
            rootsToClear.append(worker);
        else
            doomed.append(worker);
    }

    int removed = 0;
    // Leaves and tools first: destroyWorkerNow also removes children.
    for (int i = doomed.size() - 1; i >= 0; --i)
    {
        Worker *worker = doomed.at(i);
        if (!_workers.contains(worker))
            continue;
        destroyWorkerNow(worker);
        ++removed;
    }
    foreach (Worker *root, rootsToClear)
    {
        if (!root)
            continue;
        root->setLlmProfileId(QString());
        root->setPresetId(QString());
        refreshPrompt(root);
        ++removed;
    }
    if (removed > 0)
        emit treeChanged();
    return removed;
}

//----------------------------------------------

QString WorkerManager::runAndWait(Worker *worker)
{
    if (!worker)
        return QString::fromUtf8("Worker is missing.");
    if (worker->state() == WorkerStateCompleted || worker->state() == WorkerStateFailed)
        return worker->result();

    QEventLoop loop;
    connect(worker, SIGNAL(finished()), &loop, SLOT(quit()));
    if (worker->state() == WorkerStateIdle)
        requestStart(worker);
    if (worker->state() != WorkerStateCompleted && worker->state() != WorkerStateFailed)
        loop.exec();
    return worker->result();
}

//----------------------------------------------

static void addLookupTools(Agent *agent, ProjectWorkspace *workspace, Worker *worker)
{
    if (!agent || !workspace)
        return;
    agent->addTool(new SearchFilesAgentTool(workspace, worker, agent));
    agent->addTool(new FindInFilesAgentTool(workspace, worker, agent));
    agent->addTool(new ReadPdfAgentTool(workspace, worker, agent));
    agent->addTool(new WaitForAgentTool(agent, worker, agent));
    if (worker)
    {
        agent->addTool(new WebSearchAgentTool(worker, agent));
        agent->addTool(new ReadPageAgentTool(worker, agent));
    }
}

//----------------------------------------------

static void addBrowserTools(Agent *agent, ProjectWorkspace *workspace, Worker *worker)
{
    // The headless browser is a process of its own, so a tool without a worker
    // (a media tool, a checker) gets none of these.
    if (!agent || !worker)
        return;
    agent->addTool(new BrowserLaunchTool(worker, workspace, agent));
    agent->addTool(new BrowserAttachTool(worker, workspace, agent));
    agent->addTool(new BrowserStatusTool(worker, agent));
    agent->addTool(new BrowserTargetsTool(worker, workspace, agent));
    agent->addTool(new BrowserOpenTool(worker, workspace, agent));
    agent->addTool(new BrowserScreenshotTool(worker, workspace, agent));
    agent->addTool(new BrowserDomTool(worker, workspace, agent));
    agent->addTool(new BrowserTextTool(worker, workspace, agent));
    agent->addTool(new BrowserStylesTool(worker, workspace, agent));
    agent->addTool(new BrowserEvalTool(worker, workspace, agent));
    agent->addTool(new BrowserConsoleTool(worker, workspace, agent));
    agent->addTool(new BrowserNetworkTool(worker, workspace, agent));
    agent->addTool(new BrowserClickTool(worker, workspace, agent));
    agent->addTool(new BrowserCloseTool(worker, agent));
}

//----------------------------------------------

static void addFileAndShellTools(Agent *agent, ProjectWorkspace *workspace, Worker *worker)
{
    if (!agent || !workspace)
        return;
    agent->addTool(new CreateFileAgentTool(workspace, worker, agent));
    agent->addTool(new WriteFileAgentTool(workspace, worker, agent));
    agent->addTool(new ReplaceInFileAgentTool(workspace, worker, agent));
    agent->addTool(new PdfPageImageAgentTool(workspace, worker, agent));
    agent->addTool(new DeleteFileAgentTool(workspace, worker, agent));
    agent->addTool(new RenameFileAgentTool(workspace, worker, agent));
    agent->addTool(new ReadFileAgentTool(workspace, agent));
    agent->addTool(new ListDirectoryAgentTool(workspace, agent));






    addLookupTools(agent, workspace, worker);
    addBrowserTools(agent, workspace, worker);
    agent->addTool(new RunCommandAgentTool(workspace, worker, agent));
    agent->addTool(new TerminalAgentTool(TerminalAgentTool::Write, worker, agent));
    agent->addTool(new TerminalAgentTool(TerminalAgentTool::Read, worker, agent));
    agent->addTool(new RequestPermissionTool(worker, agent));
    agent->addTool(new McpStatusTool(worker, agent));
    agent->addTool(new McpControlTool(worker, agent));
}

//----------------------------------------------

static void addReadOnlyFileTools(Agent *agent, ProjectWorkspace *workspace)
{
    if (!agent || !workspace)
        return;
    agent->addTool(new ReadFileAgentTool(workspace, agent));
    agent->addTool(new ListDirectoryAgentTool(workspace, agent));
}

//----------------------------------------------

static void addModalityTools(Agent *agent, ProjectWorkspace *workspace, Worker *worker,
                             WorkerTaskKind modality)
{
    if (!agent || !workspace || !worker)
        return;
    switch (modality)
    {
    case WorkerTaskKindImageGeneration:
        agent->addTool(new GenerateImageTool(workspace, worker, agent));
        break;
    case WorkerTaskKindSpeech:
        agent->addTool(new TextToSpeechTool(workspace, worker, agent));
        agent->addTool(new SpeechToTextTool(workspace, worker, agent));
        break;
    case WorkerTaskKindAudioGeneration:
        agent->addTool(new GenerateAudioTool(workspace, worker, agent));
        break;
    case WorkerTaskKindVideoGeneration:
        agent->addTool(new GenerateVideoTool(workspace, worker, agent));
        break;
    case WorkerTaskKindEmbedding:
        agent->addTool(new EmbedTextsTool(workspace, worker, agent));
        break;
    case WorkerTaskKindDecisions:
        agent->addTool(new ProposeDecisionTool(workspace, worker, agent));
        break;
    default:
        break;
    }
}

//----------------------------------------------

static void addLlmRoleTools(WorkerManager *manager, Agent *agent, Worker *worker)
{
    if (!manager || !agent || !worker)
        return;
    // A tool never delegates and never manages workers, groups or the plan:
    // its only role function is the complete_task channel back to the caller.
    if (worker->isTool())
    {
        agent->addTool(new CompleteTaskTool(worker, agent));
        return;
    }
    const bool blitzRoot = worker->isBlitzRootWorker();
    if (!worker->isTool() && !blitzRoot)
    {
        agent->addTool(new ListGroupMembersTool(manager, worker, agent));
        agent->addTool(new GroupAwaitTool(manager, worker, agent));
        agent->addTool(new GroupSpeakTool(manager, worker, agent));
        agent->addTool(new GroupEndTurnTool(manager, worker, agent));
        agent->addTool(new GroupProposeTool(manager, worker, agent));
        agent->addTool(new GroupVoteTool(manager, worker, agent));
    }
    if (blitzRoot)
    {
        agent->addTool(new CreateToolTool(manager, worker, agent));
        agent->addTool(new DeleteToolTool(manager, worker, agent));
        agent->addTool(new PlanWorkTool(worker, agent));
        agent->addTool(new RunToolTool(manager, worker, agent));
        agent->addTool(new FinishTaskTool(worker, agent));
        return;
    }

    if (worker->isGroupInterlocutor())
    {
        agent->addTool(new CompleteTaskTool(worker, agent));
        return;
    }

    switch (worker->type())
    {
    case WorkerTypeManager:
    case WorkerTypeTester:
    case WorkerTypeExecutor:
        agent->addTool(new ListChildWorkersTool(worker, agent));
        agent->addTool(new GetChildResultTool(worker, agent));
        agent->addTool(new DelegateTaskTool(manager, worker, agent));
        agent->addTool(new DismissChildWorkerTool(manager, worker, agent));
        agent->addTool(new AddGroupMemberTool(manager, worker, agent));
        agent->addTool(new CreateToolTool(manager, worker, agent));
        agent->addTool(new DeleteToolTool(manager, worker, agent));
        agent->addTool(new PlanWorkTool(worker, agent));
        agent->addTool(new RunToolTool(manager, worker, agent));
        if (!worker->isRoot())
        agent->addTool(new CompleteTaskTool(worker, agent));
        else
            agent->addTool(new FinishTaskTool(worker, agent));
        break;
    case WorkerTypeTool:
        agent->addTool(new CompleteTaskTool(worker, agent));
        break;
    }
}

//----------------------------------------------

WorkerTaskKind WorkerManager::modalityOf(Worker *worker) const
{
    if (!worker)
        return WorkerTaskKindLlm;
    QString profileId = worker->llmProfileId().trimmed();
    LlmProfile profile;
    if (!profileId.isEmpty())
        profile = AppSettings::instance()->profileById(profileId);
    if (profile.id.isEmpty())
        profile = AppSettings::instance()->profileForWorkerType(worker->type());
    return profile.modality;
}

//----------------------------------------------

static bool imagePathIsReference(const QString &task)
{
    const QString low = task.toLower();
    return low.contains(QString::fromUtf8("reference"))
        || low.contains(QString::fromUtf8("референс"))
        || low.contains(QString::fromUtf8("на основе"))
        || low.contains(QString::fromUtf8("по образц"))
        || low.contains(QString::fromUtf8("исходн"))
        || low.contains(QString::fromUtf8("input image"));
}

//----------------------------------------------

static QString imagePromptWithoutSaveClause(const QString &task, const QString &outputPath)
{
    const QStringList parts = task.split(QRegExp(QString::fromUtf8("[\\n.!?]+")),
                                         QString::SkipEmptyParts);
    QStringList keep;
    foreach (const QString &part, parts)
    {
        const QString piece = part.trimmed();
        if (piece.isEmpty())
            continue;
        const QString low = piece.toLower();
        const bool namesFile = !outputPath.isEmpty()
                               && low.contains(outputPath.toLower());
        const bool saveTalk = low.contains(QString::fromUtf8("сохран"))
                              || low.contains(QString::fromUtf8("save"))
                              || low.contains(QString::fromUtf8("запиш"))
                              || low.contains(QString::fromUtf8("положи"))
                              || low.contains(QString::fromUtf8("output"));
        if (namesFile && saveTalk)
            continue;
        keep.append(piece);
    }
    QString text = keep.isEmpty() ? task.trimmed() : keep.join(QString::fromUtf8(". "));
    QRegExp lead(QString::fromUtf8(
                     "^\\s*(сгенерируй\\s+картинк\\w*|сгенерируй\\s+изображени\\w*"
                     "|нарисуй|generate\\s+an?\\s+image|draw)\\s*[:\\-—]?\\s*"),
                 Qt::CaseInsensitive);
    text.remove(lead);
    return text.trimmed();
}

//----------------------------------------------

static QString mediaFileInTask(const QString &task, const QString &extensions)
{
    QRegExp hint(QString::fromUtf8("(\\S+\\.(%1))").arg(extensions));
    hint.setCaseSensitivity(Qt::CaseInsensitive);
    if (hint.indexIn(task) < 0)
        return QString();
    return hint.cap(1);
}

//----------------------------------------------

static bool takeMediaJson(const QString &task, QJsonObject *args)
{
    if (!args)
        return false;
    const QJsonDocument doc = QJsonDocument::fromJson(task.toUtf8());
    if (!doc.isObject())
        return false;
    *args = doc.object();
    return true;
}

//----------------------------------------------

static void ensureMediaPrompt(QJsonObject *args)
{
    if (!args)
        return;
    if (!args->value(QString::fromUtf8("prompt")).toString().trimmed().isEmpty())
        return;
    const QString text = args->value(QString::fromUtf8("text")).toString().trimmed();
    if (!text.isEmpty())
        args->insert(QString::fromUtf8("prompt"), text);
}

//----------------------------------------------

static bool taskAsksToTranscribe(const QString &task)
{
    const QString low = task.toLower();
    return low.contains(QString::fromUtf8("транскриб"))
        || low.contains(QString::fromUtf8("распозна"))
        || low.contains(QString::fromUtf8("расшифр"))
        || low.contains(QString::fromUtf8("speech to text"))
        || low.contains(QString::fromUtf8("transcribe"));
}

//----------------------------------------------

QString WorkerManager::runMediaExecutor(Worker *worker, bool *ok)
{
    if (ok)
        *ok = false;
    if (!worker || !worker->session() || !worker->session()->agent())
        return QString::fromUtf8("Worker session/agent is missing.");

    Agent *agent = worker->session()->agent();
    const WorkerTaskKind modality = modalityOf(worker);
    QString toolName;
    QJsonObject args;
    const QString task = worker->task().trimmed();

    switch (modality)
    {
    case WorkerTaskKindImageGeneration:
    {
        toolName = QString::fromUtf8("generate_image");
        // JSON with the fields from params (prompt, output_path, size, and so on).
        // In ordinary text a file name is where to save, not an input image.
        if (takeMediaJson(task, &args))
            ensureMediaPrompt(&args);
        else
        {
            QRegExp imgHint(QString::fromUtf8(
                "(\\S+\\.(png|jpe?g|webp|gif|bmp))"));
            imgHint.setCaseSensitivity(Qt::CaseInsensitive);
            QString fileName;
            if (imgHint.indexIn(task) >= 0)
                fileName = imgHint.cap(1);
            QString saveName;
            if (!fileName.isEmpty() && imagePathIsReference(task))
                args.insert(QString::fromUtf8("reference_path"), fileName);
            else if (!fileName.isEmpty())
            {
                saveName = fileName;
                args.insert(QString::fromUtf8("output_path"), fileName);
            }
            const QString prompt = imagePromptWithoutSaveClause(task, saveName);
            args.insert(QString::fromUtf8("prompt"),
                        prompt.isEmpty() ? task : prompt);
        }
        break;
    }
    case WorkerTaskKindSpeech:
    {
        QJsonObject given;
        if (takeMediaJson(task, &given))
        {
            const QString path = given.value(QString::fromUtf8("path")).toString().trimmed();
            const QString text = given.value(QString::fromUtf8("text")).toString().trimmed();
            const QString prompt = given.value(QString::fromUtf8("prompt")).toString().trimmed();
            const bool transcribe = given.value(QString::fromUtf8("transcribe")).toBool()
                || taskAsksToTranscribe(task)
                || (!path.isEmpty() && text.isEmpty() && prompt.isEmpty());
            if (transcribe && !path.isEmpty())
            {
                toolName = QString::fromUtf8("speech_to_text");
                args.insert(QString::fromUtf8("path"), path);
                break;
            }
            toolName = QString::fromUtf8("text_to_speech");
            args = buildTextToSpeechToolArgs(task, 0);
            break;
        }
        // A file name is where to save speech. Transcribe only if the text says so.
        const QString fileName = mediaFileInTask(
            task, QString::fromUtf8("wav|mp3|m4a|ogg|flac|webm|aac"));
        if (!fileName.isEmpty() && taskAsksToTranscribe(task))
        {
            toolName = QString::fromUtf8("speech_to_text");
            args.insert(QString::fromUtf8("path"), fileName);
        }
        else
        {
            toolName = QString::fromUtf8("text_to_speech");
            args = buildTextToSpeechToolArgs(task, 0);
            if (!fileName.isEmpty()
                && args.value(QString::fromUtf8("output_path")).toString().trimmed().isEmpty())
                args.insert(QString::fromUtf8("output_path"), fileName);
        }
        break;
    }
    case WorkerTaskKindAudioGeneration:
    {
        toolName = QString::fromUtf8("generate_audio");
        if (takeMediaJson(task, &args))
        {
            ensureMediaPrompt(&args);
            break;
        }
        const QString fileName = mediaFileInTask(
            task, QString::fromUtf8("mp3|wav|m4a|ogg|flac"));
        if (!fileName.isEmpty() && !imagePathIsReference(task))
            args.insert(QString::fromUtf8("output_path"), fileName);
        const QString prompt = imagePromptWithoutSaveClause(task, fileName);
        args.insert(QString::fromUtf8("prompt"), prompt.isEmpty() ? task : prompt);
        break;
    }
    case WorkerTaskKindVideoGeneration:
    {
        toolName = QString::fromUtf8("generate_video");
        if (takeMediaJson(task, &args))
        {
            ensureMediaPrompt(&args);
            break;
        }
        const QString fileName = mediaFileInTask(
            task, QString::fromUtf8("mp4|webm|mov"));
        if (!fileName.isEmpty() && !imagePathIsReference(task))
            args.insert(QString::fromUtf8("output_path"), fileName);
        const QString prompt = imagePromptWithoutSaveClause(task, fileName);
        args.insert(QString::fromUtf8("prompt"), prompt.isEmpty() ? task : prompt);
        break;
    }
    case WorkerTaskKindEmbedding:
        toolName = QString::fromUtf8("embed_texts");
        if (takeMediaJson(task, &args))
        {
            if (args.value(QString::fromUtf8("text")).toString().trimmed().isEmpty())
            {
                const QString prompt =
                    args.value(QString::fromUtf8("prompt")).toString().trimmed();
                if (!prompt.isEmpty())
                    args.insert(QString::fromUtf8("text"), prompt);
            }
        }
        else
            args.insert(QString::fromUtf8("text"), task);
        break;
    default:
        return QString::fromUtf8("Not a media-executor modality (%1).")
            .arg(workerTaskKindToString(modality));
    }

    bool toolOk = false;
    const QString report = agent->invokeTool(
        toolName,
        QString::fromUtf8(QJsonDocument(args).toJson(QJsonDocument::Compact)),
        &toolOk);
    if (ok)
        *ok = toolOk;
    return report;
}

//----------------------------------------------

/** Preset bound to this worker, or the first preset with the same role and profile. */
static WorkerPreset presetBoundTo(const Worker *worker)
{
    if (!worker)
        return WorkerPreset();
    const QString presetId = worker->presetId().trimmed();
    if (!presetId.isEmpty())
    {
        const WorkerPreset byId = AppSettings::instance()->workerPresetById(presetId);
        if (!byId.id.isEmpty())
            return byId;
        qWarning("Unique: worker %s is bound to preset %s, but that preset is not "
                 "found; falling back to the role and profile preset",
                 qPrintable(worker->id()), qPrintable(presetId));
    }
    return AppSettings::instance()->presetForWorker(worker->type(), worker->llmProfileId());
}

//----------------------------------------------

/** Functions a tool worker never has, even when a preset lists them. */
static bool toolWorkerForbidsFunction(const QString &id)
{
    static const char *const names[] = {
        "delegate_task", "list_child_workers", "get_child_result",
        "dismiss_child_worker", "add_group_member", "list_group_members",
        "group_await", "group_speak", "group_end_turn", "group_propose",
        "group_vote", "talk_to", "plan_work", "create_tool", "delete_tool",
        "run_tool", "finish_task"
    };
    const QString clean = id.trimmed();
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        if (clean == QString::fromUtf8(names[i]))
            return true;
    }
    return false;
}

/** Functions a blitz root never has: no children, no groups, no map/knowledge. */
static bool blitzForbidsFunction(const QString &id)
{
    static const char *const names[] = {
        "delegate_task", "list_child_workers", "get_child_result",
        "dismiss_child_worker", "add_group_member", "list_group_members",
        "group_await", "group_speak", "group_end_turn", "group_propose",
        "group_vote", "talk_to", "complete_task", "remember_note", "forget_note",
        "generate_image", "text_to_speech", "speech_to_text", "generate_audio",
        "generate_video", "embed_texts", "propose_decision"
    };
    const QString clean = id.trimmed();
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        if (clean == QString::fromUtf8(names[i]))
            return true;
    }
    return false;
}

static QStringList blitzFilteredFunctions(const QStringList &source)
{
    QStringList out;
    foreach (const QString &raw, source)
    {
        const QString id = raw.trimmed();
        if (id.isEmpty() || blitzForbidsFunction(id))
            continue;
        if (!out.contains(id))
            out.append(id);
    }
    return out;
}

/** Exact function list of a tool worker: its preset list without forbidden ids. */
static QStringList toolWorkerFunctionList(const WorkerPreset &preset)
{
    const QStringList source = preset.toolIdsSet
            ? preset.toolIds : ToolCatalog::instance()->builtinIds();
    QStringList out;
    foreach (const QString &id, source)
    {
        const QString clean = id.trimmed();
        if (clean.isEmpty()
            || clean == QString::fromUtf8("list_tools")
            || clean == QString::fromUtf8("list_worker_presets")
            || toolWorkerForbidsFunction(clean))
            continue;
        if (!out.contains(clean))
            out.append(clean);
    }
    return out;
}

//----------------------------------------------

void WorkerManager::installTools(Worker *worker)
{
    if (!worker || !worker->session() || !worker->session()->agent())
        return;

    connectAgentSignals(worker);
    Agent *agent = worker->session()->agent();
    agent->clearTools();
    const bool blitzRoot = worker->isBlitzRootWorker();
    // A tool sees only tool.txt; a blitz root sees only the short blitz prompt.
    // The project directory, answer language and MCP blocks are runtime context.
    agent->setRuntimeContextEnabled(!worker->isTool() && !blitzRoot);
    // A blitz root answers in chat: a non-empty text reply ends the turn as the
    // answer to the user and is never repeated as an unplanned stop.
    agent->setPlainTextAnswerIsFinal(blitzRoot);
    agent->setSystemPrompt(promptFor(worker));
    if (worker->isTool() || blitzRoot)
        agent->rewriteSystemPrompt();
    // A tool call is a function call. Reasoning on that turn is tens of thousands
    // of tokens before the first function, and the chat just sits on "thinking".
    agent->setThinkingEnabled(!worker->isTool());

    const WorkerTaskKind modality = modalityOf(worker);

    if (workerTaskKindIsMediaExecutor(modality))
    {
        addReadOnlyFileTools(agent, workspace());
        addModalityTools(agent, workspace(), worker, modality);
        agent->addTool(new CompleteTaskTool(worker, agent));
        agent->addTool(new RequestPermissionTool(worker, agent));
    }
    else if (worker->isGroupInterlocutor())
    {
        // A discussion partner answers the chief. File edits and child workers
        // turn that answer into another task, and the dialogue never closes.
        addReadOnlyFileTools(agent, workspace());
        addLookupTools(agent, workspace(), worker);
        addLlmRoleTools(this, agent, worker);
    }
    else if (modality == WorkerTaskKindDecisions)
    {
        addReadOnlyFileTools(agent, workspace());
        addLookupTools(agent, workspace(), worker);
        addModalityTools(agent, workspace(), worker, modality);
        agent->addTool(new CompleteTaskTool(worker, agent));
        agent->addTool(new RequestPermissionTool(worker, agent));
        if (!worker->isGroupInterlocutor() && !worker->isTool())
        {
            agent->addTool(new ListChildWorkersTool(worker, agent));
            agent->addTool(new GetChildResultTool(worker, agent));
            agent->addTool(new DelegateTaskTool(this, worker, agent));
            agent->addTool(new DismissChildWorkerTool(this, worker, agent));
            agent->addTool(new CreateToolTool(this, worker, agent));
            agent->addTool(new DeleteToolTool(this, worker, agent));
            agent->addTool(new PlanWorkTool(worker, agent));
            agent->addTool(new RunToolTool(this, worker, agent));
        }
    }
    else
    {
        // The executor both does the work and calls children when needed.
        addFileAndShellTools(agent, workspace(), worker);
        addLlmRoleTools(this, agent, worker);
    }

    // Settings are read and edited only with the user's confirmation.
    // A media worker does not run a chat and does not call these tools.
    if (!workerTaskKindIsMediaExecutor(modality) && !worker->isGroupInterlocutor())
    {
        agent->addTool(new ReadSettingsTool(worker, agent));
        agent->addTool(new AskUserTool(worker, agent));
        if (!blitzRoot)
        {
            agent->addTool(new RememberNoteTool(worker, agent));
            agent->addTool(new ForgetNoteTool(worker, agent));
        }
        agent->addTool(new EditSettingsTool(worker, agent));
    }

    const bool toolWorker = worker->isTool();
    if (toolWorker && !workerTaskKindIsMediaExecutor(modality))
    {
        const WorkerPreset preset = presetBoundTo(worker);
        const QStringList requested = preset.toolIdsSet
                ? preset.toolIds : ToolCatalog::instance()->builtinIds();
        const QStringList allowed = toolWorkerFunctionList(preset);
        QStringList keep = allowed;
        // The only service function beyond the preset list: return the result.
        keep << QString::fromUtf8("complete_task");
        agent->retainTools(keep);
        ToolCatalog::instance()->addPlugins(agent, allowed);
        McpHub::instance()->addTools(agent, allowed);
        // attach_image is installed only when the preset explicitly lists it.
        if (allowed.contains(QString::fromUtf8("attach_image"))
            && workspace() && !agent->hasTool(QString::fromUtf8("attach_image")))
            agent->addTool(new AttachImageAgentTool(workspace(), agent));
        // A plugin, MCP server or builtin must not add anything beyond the list.
        agent->retainTools(keep);

        const QStringList installed = agent->toolNames();
        QStringList missing;
        foreach (const QString &id, requested)
        {
            const QString clean = id.trimmed();
            if (clean.isEmpty() || toolWorkerForbidsFunction(clean)
                || installed.contains(clean))
                continue;
            missing.append(clean);
        }
        if (!missing.isEmpty())
            qWarning("Unique: preset %s (worker %s) asks for tools that no builtin, "
                     "plugin or MCP server provides: %s",
                     qPrintable(preset.id), qPrintable(worker->id()),
                     qPrintable(missing.join(QString::fromUtf8(","))));
    }
    else if (!worker->isGroupInterlocutor()
             && !workerTaskKindIsMediaExecutor(modality))
    {
        const WorkerPreset preset = presetBoundTo(worker);
        if (preset.toolIdsSet)
        {
            QStringList allowed = blitzRoot ? blitzFilteredFunctions(preset.toolIds)
                                            : preset.toolIds;
            QStringList keep = allowed;
            if (blitzRoot)
            {
                // Core role functions stay even if the preset forgot them.
                const char *core[] = { "plan_work", "finish_task", "create_tool",
                                       "delete_tool", "run_tool", 0 };
                for (int i = 0; core[i]; ++i)
                {
                    const QString id = QString::fromUtf8(core[i]);
                    if (!keep.contains(id))
                        keep.append(id);
                }
            }
            else
            {
                // mcp_status and mcp_control are how a worker opens its own MCP
                // server, so a preset must not be able to drop them: without them
                // the model sees no MCP tools at all and works around the hub.
                keep << QString::fromUtf8("mcp_status")
                     << QString::fromUtf8("mcp_control");
            }
            agent->retainTools(keep);
            ToolCatalog::instance()->addPlugins(agent, allowed);
            McpHub::instance()->addTools(agent, allowed);

            // A function checked in the preset but provided by no source used to
            // vanish without a word: name it and its preset in the program journal.
            const QStringList installed = agent->toolNames();
            QStringList missing;
            foreach (const QString &id, preset.toolIds)
            {
                const QString clean = id.trimmed();
                if (clean.isEmpty() || (blitzRoot && blitzForbidsFunction(clean))
                    || installed.contains(clean))
                    continue;
                missing.append(clean);
            }
            if (!missing.isEmpty())
                qWarning("Unique: preset %s (worker %s) asks for tools that no builtin, "
                         "plugin or MCP server provides: %s",
                         qPrintable(preset.id), qPrintable(worker->id()),
                         qPrintable(missing.join(QString::fromUtf8(","))));
        }
    }

    // After retainTools so a preset cannot drop it. Media workers do not chat.
    if (!toolWorker && !workerTaskKindIsMediaExecutor(modality) && workspace())
        agent->addTool(new AttachImageAgentTool(workspace(), agent));

    // A blitz root never delegates, never manages groups and never writes the
    // project map or knowledge base, whatever its preset lists.
    if (blitzRoot)
    {
        QStringList keep;
        foreach (const QString &id, agent->toolNames())
        {
            if (!blitzForbidsFunction(id))
                keep.append(id);
        }
        agent->retainTools(keep);
    }

    const LlmProfile profile = AppSettings::instance()->profileForWorker(
                                   worker->type(), worker->llmProfileId());
    agent->applyProfileLimits(profile);
    agent->setProjectDirectory(workspace() ? workspace()->root() : QString());
}

//----------------------------------------------

void WorkerManager::reinstallIdleTools(const QString &presetId)
{
    foreach (Worker *worker, _workers)
    {
        if (!worker || !worker->session() || !worker->session()->agent())
            continue;
        if (!presetId.isEmpty() && worker->presetId() != presetId)
            continue;
        Agent *agent = worker->session()->agent();
        if (agent->isBusy() || agent->isInsideToolCall())
            continue;
        installTools(worker);
    }
}

//----------------------------------------------

void WorkerManager::stopAll()
{
    // Stop is the kill switch: every MCP instance goes down with the workers.
    McpHub::instance()->closeAllInstances();
    _startQueue.clear();
    const QList<Worker *> list = _workers;
    foreach (Worker *worker, list)
    {
        if (worker && worker->isTool())
            failToolRuns(worker, QString::fromUtf8("STOPPED: the user stopped all workers."));
    }
    foreach (Worker *worker, list)
    {
        if (worker)
            failTalksForWorker(worker, QString::fromUtf8(
                "talk_to aborted: workers were stopped."));
    }
    foreach (Worker *worker, list)
    {
        if (worker)
            failGroupAwaitsForWorker(worker, QString::fromUtf8(
                "group_await aborted: workers were stopped."));
    }
    saveGroupDialogues();
    _groupAwaiting.clear();
    _groupAwaitResults.clear();
    foreach (Worker *worker, list)
    {
        if (worker)
            worker->beginUserStop();
    }
    foreach (Worker *worker, list)
    {
        if (worker)
            worker->finishUserStop();
    }
    emit treeChanged();
}

//----------------------------------------------

void WorkerManager::stopBranch(Worker *worker)
{
    if (!worker)
        return;
    Worker *root = worker;
    while (root->parentWorker())
        root = root->parentWorker();
    QList<Worker *> list;
    foreach (Worker *w, _workers)
    {
        if (!w)
            continue;
        Worker *r = w;
        while (r->parentWorker())
            r = r->parentWorker();
        if (r == root)
            list.append(w);
    }
    if (list.isEmpty())
        return;
    McpHub::instance()->closeInstancesFor(worker->id());
    for (int i = _startQueue.size() - 1; i >= 0; --i)
    {
        if (list.contains(_startQueue.at(i)))
            _startQueue.removeAt(i);
    }
    // Every blocker is released first, then the agents are stopped silently and
    // only then the workers change state: a parent that hears about a finished
    // child must already be stopped, otherwise it continues the task.
    foreach (Worker *w, list)
    {
        if (w->isTool())
            failToolRuns(w, QString::fromUtf8("STOPPED: the user finished the task."));
    }
    foreach (Worker *w, list)
        failTalksForWorker(w, QString::fromUtf8("talk_to aborted: the user finished the task."));
    foreach (Worker *w, list)
        failGroupAwaitsForWorker(w, QString::fromUtf8(
            "group_await aborted: the user finished the task."));
    saveGroupDialogues();
    foreach (Worker *w, list)
    {
        _groupAwaiting.remove(w->id());
        _groupAwaitResults.remove(w->id());
    }
    foreach (Worker *w, list)
        w->beginUserStop();
    // The children report STOPPED first, while the parent is still marked stopped:
    // a root that is reset to Idle too early would hear "the child has answered"
    // and simply go on with the task.
    foreach (Worker *w, list)
    {
        if (!w->isRoot())
            w->finishUserStop();
    }
    foreach (Worker *w, list)
    {
        if (w->isRoot())
            w->finishUserStop();
    }
    emit treeChanged();
}

//----------------------------------------------

void WorkerManager::clear()
{
    const QList<Worker *> list = _workers;
    _workers.clear();
    _startQueue.clear();
    blockSignals(true);
    foreach (Worker *worker, list)
    {
        if (worker && worker->isTool())
            failToolRuns(worker, QString::fromUtf8("CLEARED: all workers were removed."));
    }
    _toolQueues.clear();
    _toolCurrent.clear();
    _talkWaits.clear();
    _talkWaitQueue.clear();
    _finishedTalks.clear();
    saveGroupDialogues();
    _groupDialogues.clear();
    _groupAwaiting.clear();
    _groupAwaitResults.clear();
    _fileOwners.clear();
    _docsState.clear();
    _docsSnapshotsReady = false;
    _cardSnapshot.clear();
    _indexSnapshot.clear();
    _cardCacheReady = false;
    _cardPathCache.clear();
    _cardRawCache.clear();
    _cardTextCache.clear();
    foreach (Worker *worker, list)
    {
        if (!worker)
            continue;
        if (worker->session() && worker->session()->agent())
            worker->session()->agent()->abort();
        worker->quitBlockingLoops();
        if (worker->session())
            worker->session()->setWorker(0);
        worker->setSession(0);
        worker->disconnect();
        worker->deleteLater();
    }
    blockSignals(false);
    emit treeChanged();
}

//----------------------------------------------

Worker *WorkerManager::workerById(QString id) const
{
    foreach (Worker *worker, _workers)
    {
        if (worker && worker->id() == id)
            return worker;
    }
    return 0;
}

//----------------------------------------------

QList<Worker *> WorkerManager::workers() const
{
    return _workers;
}

//----------------------------------------------

QList<Worker *> WorkerManager::roots() const
{
    QList<Worker *> list;
    foreach (Worker *worker, _workers)
    {
        if (worker && worker->parentWorker() == 0 && !worker->isTool())
            list.append(worker);
    }
    return list;
}

//----------------------------------------------

QList<Worker *> WorkerManager::tools() const
{
    QList<Worker *> list;
    foreach (Worker *worker, _workers)
    {
        if (worker && worker->isTool())
            list.append(worker);
    }
    return list;
}

//----------------------------------------------

void WorkerManager::linkParent(Worker *child, QString parentId)
{
    if (!child || parentId.isEmpty())
        return;
    Worker *parent = workerById(parentId);
    if (!parent)
        return;
    parent->addChild(child);
    refreshPrompt(child);
}

//----------------------------------------------

static QString replyFormatRule(const AppLocale *locale)
{
    const QString fallback = QString::fromUtf8(
        "\nREPLY FORMAT: The chat centers each image, chart, diagram, and table. "
        "Body text stays left, in short paragraphs. Do not add spaces or HTML to center anything.\n"
        "Order: one sentence with the result. Then, if a figure shows the answer better, "
        "that figure alone, with a blank line before and after it. Then a few short paragraphs "
        "or one list. One idea per paragraph. A heading only when there are two or more sections.\n"
        "Table — a markdown table: one header row, one row of --- cells, then data rows. "
        "Split cells with |. :--- left, :---: center, ---: right.\n"
        "Image — its own line ![caption](path). path is an existing project-relative or absolute "
        "file. The caption is the bracket text, not a second sentence under the image.\n"
        "Chart — a block that opens with three backticks and chart, and closes with three "
        "backticks. First line inside: bar, line, or pie. Optional next line: title: text. "
        "Then at most 24 lines: Label | number.\n"
        "Diagram — a block that opens with three backticks and diagram, and closes with "
        "three backticks. At most 24 nodes. One relation per line: A -> B or A -> B: label. "
        "A line that is only a name is a node. No extra caption.\n"
        "Do not draw a schema, a diagram, or a picture with characters. No boxes, "
        "no ASCII art, no lines made of symbols. A schema or a diagram is only the "
        "diagram block. A chart is only the chart block. A picture is only an image "
        "line that points at an existing file.\n"
        "Work note: before a stretch of more than one step, write a short note in this "
        "same format, in the language of the task. One sentence says what you are doing "
        "now. When there are two or more coarse steps, add one list; each item is one "
        "important step, not a tool name. Use a heading only when the note has two "
        "sections, such as the plan and the current step. Do not narrate every call. "
        "Do not repeat the note when the plan has not changed. The note is not the result "
        "and does not finish the task. The finished result still follows the order above.\n"
        "On every function call, set for_user to one short sentence in the user's language "
        "that says what this call does for them. The chat shows that sentence instead of "
        "the function name. It is not the work note and does not replace the result.");
    QString text = fallback;
    if (locale)
        text = locale->model(QString::fromUtf8("reply_format"), fallback);
    if (!text.startsWith(QLatin1Char('\n')))
        text.prepend(QLatin1Char('\n'));
    return text;
}

//----------------------------------------------

static QString builtinLookupRule(const AppLocale *locale)
{
    const QString fallback = QString::fromUtf8(
        "\nLOOKUP TOOLS: Search project files and logs in ___project___/tmp with the built-in lookup tools, never with findstr, Select-String, or find through run_command. Filter command output with run_command's filter parameter or by searching its log with the lookup tools, not with findstr/Select-String/find on the command line.\n"
        "search_files — literal substring or regex=true per line across project files and logs in ___project___/tmp. pattern or patterns (up to 8), optional path, glob, ignore_case, context (0..3), max_hits up to 200. If regex=false and a pattern contains regex signs (|, \\, (, [, +, {, ^, $), a zero-match reply hints to repeat with regex=true. files_only=true returns matching files with size in bytes, line count and hit count; name_only=true with glob (for example *.cpp;*.h or src/*tool*) returns matching project-relative paths with size in bytes and line count without reading contents, pattern/patterns optional; schema=true with language (a parser id, required and never guessed) returns file_schema outlines; files_only wins over schema. PDF and binary files are skipped here.\n"
        "find_in_files — literal substring or a regex in the files you name. paths, pattern, "
        "regex true or false. A regex is applied to each line. max_hits up to 200.\n"
        "read_pdf — text of a PDF. path for a project file, or url for http(s). "
        "offset and limit page through a long text (limit up to 80000 characters). "
        "It decodes Flate and LZW. Do not decompress a PDF in a script.\n"
        "web_search — titles, addresses, and snippets. You choose engine: duckduckgo, bing, "
        "google, or yandex. limit up to 30. A title or a snippet is not the page. "
        "If nothing was parsed, that is not an empty web.\n"
        "read_page — text of http(s) result addresses from web_search. Pass url for one "
        "page, or urls for up to 30 pages in one call. Not a search page. "
        "offset and limit apply to each page (one page: default 12000, max 40000 "
        "characters). A batch shares about 90000 characters, so each page is shorter "
        "when many addresses are requested. The call asks the user to confirm, the "
        "same way web_search does. Do not curl a search page.\n"
        "replace_in_file — replace text in one file: path, old, new, "
        "replace_all, regex. old is an exact fragment; with regex=true it is a "
        "regular expression ('.' does not match a newline, write \\n) and new is a "
        "replacement template (\\1...\\9 or $1...$9 are capture groups, \\n a "
        "newline). new may be empty to delete. If old occurs more than once and "
        "replace_all is false, the file is left unchanged and the lines of the "
        "matches are reported. edits=[{old,new},...] applies several replacements "
        "in order in memory and writes the file once; any failed edit leaves the "
        "file unchanged and names the edit number; the reply lists each edit's "
        "number and lines, and verify=true adds one verification block at the end. "
        "Do not write a patch script for this. A worker that cannot edit files "
        "does not have this tool.\n"
        "pdf_page_image — PNG of PDF pages at a resolution you set. path, dpi "
        "(36..300; 72 is the page size in points, 144 is a sharp page), pages "
        "such as 1 or 1-3 or 1,4. At most 12 pages. Images go to output_dir or "
        "___project___/tmp. Show one in chat as an image line with that path. "
        "Do not render a page with your own script. A worker that cannot edit "
        "files does not have this tool.\n"
        "A build, a test, or a program you wrote still uses run_command. Filter its "
        "output with the filter parameter (words/regex), never by piping through "
        "Select-String or Get-Content in the command line: one run is enough. If the "
        "middle of the reply is omitted as chars omitted, use the named omitted line "
        "range and read_file offset to continue.");
    if (!locale)
        return fallback;
    return locale->model(QString::fromUtf8("builtin_lookup"), fallback);
}

//----------------------------------------------

static QString internetSearchRule(const AppLocale *locale)
{
    const QString fallback = QString::fromUtf8(
        "\nINTERNET SEARCH: Any search on the internet requires the user's confirmation "
        "before it starts. Do not search the web, open a page to look something up, "
        "fetch online results, or delegate such a search until the user approves. "
        "For result addresses call read_page (urls, up to 30 in one call). "
        "It asks for the same confirmation as web_search. "
        "run_command shows the same dialog as other shell commands, including Always "
        "for that program. After the user presses Always, later searches with the same "
        "program run without another question. If you cannot run the search yourself, "
        "call request_permission and wait for the answer. If the user rejects it, "
        "do not search.");
    if (!locale)
        return fallback;
    return locale->model(QString::fromUtf8("internet_search"), fallback);
}

//----------------------------------------------

/**
 * @brief Text of a model key with a leading newline stripped by the loader put back.
 *        The key is the file name in config/model; the single common English set
 *        supplies every language.
 */
static QString modelNote(const QString &key, const QString &fallback)
{
    QString text = AppLocale::instance()->model(key, fallback);
    if (!text.isEmpty() && !text.startsWith(QLatin1Char('\n')))
        text.prepend(QLatin1Char('\n'));
    return text;
}

//----------------------------------------------

static QString specializationPrompt(const WorkerPreset &preset, bool textWorker)
{
    if (!textWorker)
        return QString();
    if (!preset.toolIdsSet && preset.specialization.trimmed().isEmpty())
    {
        if (preset.id.trimmed().isEmpty())
            return QString();
        return modelNote(
                   QString::fromUtf8("specialization_preset"),
                   QString::fromUtf8(
                   "\nYour preset_id is %1. "
                   "If a specialized worker or a specialized tool exists for the "
                   "assignment, you must use it. Do not do that part yourself. "
                   "A specialized tool has priority over doing that part yourself "
                   "and over a worker that does not have the tool's functions. "
                   "Reuse an already created worker with worker_id, or run the "
                   "existing tool with run_tool. Create a new child with that "
                   "preset_id and why=specialization only when no such worker "
                   "exists yet.\n"))
            .arg(preset.id.trimmed());
    }
    QString note = preset.specialization.trimmed();
    if (note.isEmpty())
        note = QString::fromUtf8("(not set)");
    return modelNote(
               QString::fromUtf8("specialization_spec"),
               QString::fromUtf8(
               "\nSPECIALIZATION: %1\n"
               "Your preset_id is %2.\n"
               "You only have the tools attached to this call. "
               "Do not call a tool that is not in that list. "
               "If this specialization matches the assignment, do that part here. "
               "Do not delegate it to another preset with the same specialization. "
               "If a specialized worker or a specialized tool exists for another "
               "part, you must use it. Do not do that part yourself. "
               "A specialized tool has priority over doing that part yourself "
               "and over a worker that does not have the tool's functions. Reuse an "
               "already created worker with worker_id, or run the existing tool "
               "with run_tool. Create a new child only when no such worker exists "
               "yet. "
               "If plan_work is missing from the list, skip that step.\n"))
        .arg(note, preset.id.trimmed().isEmpty()
                       ? QString::fromUtf8("(none)")
                       : preset.id.trimmed());
}

//----------------------------------------------


//----------------------------------------------

static QString fixedCatalog(const WorkerManager *manager, Worker *worker)
{
    if (!manager || !worker || worker->isTool() || worker->isGroupInterlocutor())
        return QString();
    if (workerTaskKindIsMediaExecutor(manager->modalityOf(worker)))
        return QString();
    return modelNote(
               QString::fromUtf8("fixed_catalog"),
               QString::fromUtf8(
               "\n\nTOOLS AND WORKER PRESETS:\n"
               "This list belongs to the system prefix of this chat and is not repeated. "
               "Do not request it again. A tool created later is named by that call's result. "
               "Read functions= here before create_tool, run_tool, and delegate_task.\n%1\n%2"))
        .arg(AppSettings::instance()->workerPresetsSummary(), manager->toolsSummary());
}

//----------------------------------------------

void WorkerManager::refreshPrompts()
{
    const QList<Worker *> all = workers();
    foreach (Worker *worker, all)
    {
        if (!worker || !worker->session() || !worker->session()->agent())
            continue;
        Agent *agent = worker->session()->agent();
        agent->setSystemPrompt(promptFor(worker));
        agent->rewriteSystemPrompt();
    }
}

//----------------------------------------------

static bool workerHasToolNamed(Worker *worker, const char *name)
{
    if (worker && worker->session() && worker->session()->agent())
    {
        const QStringList names = worker->session()->agent()->toolNames();
        if (!names.isEmpty())
            return names.contains(QString::fromUtf8(name));
    }
    // Tools are not installed yet: keep the guidance rather than guess.
    return true;
}

//----------------------------------------------

QString WorkerManager::promptFor(Worker *worker) const
{
    if (!worker)
        return QString();
    const AppLocale *locale = AppLocale::instance();
    if (isBlitzRootWorker(worker))
    {
        const QString dir = workspace() ? QDir::cleanPath(workspace()->root()) : QString();
        const QString fallback = QString::fromUtf8(
            "BLITZ project worker: you are the only worker of this project and do the task "
            "yourself with the functions installed for this call.\n"
            "Project directory: %1\n"
            "All file operations must stay inside it; use relative paths. All temporary "
            "files, logs and downloads of this project go only to ___project___/tmp of this "
            "project (create it if missing). Do not put throwaway files in a project-root "
            "tmp/ or among source files, and do not read, list or modify the rest of "
            "___project___.\n"
            "PERMISSIONS: a run_command call whose working directory is outside the project "
            "directory, or a command that can change files or OS configuration (create, "
            "modify, delete, rename or move files; install or remove software; change "
            "registry, services, environment, network or other OS settings), needs the "
            "user's confirmation first. A command inside the project directory that changes "
            "nothing and only reads runs without confirmation. When one run_command call "
            "has several commands, each one is checked; if any requires confirmation, the "
            "whole call asks once.\n"
            "FINISH: when the task is done, you must end by calling finish_task with the "
            "full report for the user. Do not end with plain text.");
        QString text = locale->model(QString::fromUtf8("blitz"), fallback);
        text.replace(QString::fromUtf8("%1"),
                     dir.isEmpty() ? QString::fromUtf8("(not selected)") : dir);
        text += replyFormatRule(locale);
        return text;
    }
    const WorkerPreset specPreset = presetBoundTo(worker);
    const QString specNote = specializationPrompt(
        specPreset, !workerTaskKindIsMediaExecutor(modalityOf(worker)));
    const WorkerType type = worker->type();
    if (worker->isTool())
    {
        const QString toolFallback = QString::fromUtf8(
            "TOOL worker \"%1\": a reusable specialist shared by all workers, without parent or children. PURPOSE: %2\n"
            "Each message is a run request: do only that, within your purpose, with this call's functions. End with complete_task: a short factual result. A function you lack: complete_task and name it; never stay silent. Before delete/rename/overwrite call request_permission.\n"
            "Latest run request only; the purpose is not more work. An earlier request, even in a summary, is closed: never continue it or rebuild its output.\n"
            "Make only the named outputs; no helper file, probe, copy. A failing check: fix that output, check once; still failing: complete_task and say what. No second attempt.\n"
            "An installed function outranks a program you write: call it.");
        return locale->model(QString::fromUtf8("tool"), toolFallback)
                .arg(worker->toolName().isEmpty() ? QString::fromUtf8("tool")
                                                  : worker->toolName(),
                     worker->toolPurpose().isEmpty()
                         ? QString::fromUtf8("(not specified; follow each request).")
                         : worker->toolPurpose());
    }
    // Tool guidance is instruction text paid on every request: keep it only when
    // that tool is really attached to this worker.
    const bool hasWeb = workerHasToolNamed(worker, "web_search");
    const bool hasLookup = workerHasToolNamed(worker, "search_files")
                           || workerHasToolNamed(worker, "read_file");
    const QString verificationDepth = locale->model(
        QString::fromUtf8("verification_depth"),
        QString::fromUtf8(
            "\nCHECKING: Check the outcome the assignment actually asked for. "
            "A note that describes the remaining work does not count."));
    QString base;
    if (worker->isGroupInterlocutor())
    {
        base = locale->model(QString::fromUtf8("group_interlocutor"),
                             QString::fromUtf8(
                                 "You are a group interlocutor. Your name is in the first message. "
                                 "Discuss until you and the chief agree. One speaker at a time.\n"
                                 "If you are not the narrator and not voting: call group_await once. "
                                 "Do not poll it.\n"
                                 "If you are the narrator: answer the chief's last point with evidence. "
                                 "Read the project files that bear on it. When the fact is not in the project, "
                                 "call web_search, then read_page on the result address. "
                                 "A title or a snippet is not a checked fact. If it has no number, date, "
                                 "or figure, read the page or say the point is unchecked. "
                                 "Do not repeat the engines the chief already showed. "
                                 "Take the price and the date from the page text. "
                                 "Do not assign scenario percentages until that page contains them. "
                                 "If you disagree, say what is wrong and what the evidence "
                                 "supports. If you agree, say so and why. Do not repeat yourself and do not "
                                 "open a side topic. Call group_speak, then group_end_turn. "
                                 "Do not call group_await while you are narrator. Do not call group_propose.\n"
                                 "When a proposal is open, call group_vote. "
                                 "A rejection continues the discussion until you agree.\n"
                                 "After a unanimous vote, stop. Do not start another round. "
                                 "complete_task only if you still owe the parent a report.\n"
                                 "Do not use talk_to. Do not delegate and do not create children."));
        base += verificationDepth;
        base += locale->model(QString::fromUtf8("sequence_suffix"));
        if (hasWeb)
        base += internetSearchRule(locale);
        if (hasLookup)
        base += builtinLookupRule(locale);
        base += replyFormatRule(locale);
        return base + specNote;
    }
    if (!worker->isTool() && workerTaskKindIsMediaExecutor(modalityOf(worker)))
    {
        base = locale->model(
            QString::fromUtf8("media_executor"),
            QString::fromUtf8(
                "You are an EXECUTOR for one media result (image, audio, speech, "
                "video, or embeddings). Produce that result with your generation tool. "
                "You do not spawn children and you do not create tools. "
                "A revision of the same artifact is a new assignment on this same worker."));
        base += locale->model(QString::fromUtf8("sequence_suffix"));
        return base + specNote;
    }
    switch (type)
    {
    case WorkerTypeTool:
    {
        const QString toolFallback = QString::fromUtf8(
            "You are a TOOL worker named \"%1\": a reusable specialist shared by all workers "
            "of this project, without parent or children. PURPOSE: %2\n"
            "You perform one concrete operation. Each message is a run request: do only "
            "that, within your purpose, and only with the functions installed on this call. "
            "Finish with complete_task: a short factual result for the requester. "
            "If the request needs a function you do not have, still finish with complete_task "
            "and name the missing function. Do not stay silent. "
            "Before delete/rename/overwrite call request_permission.\n"
            "The latest run request is the only task. The purpose says what this tool is for; "
            "it is not more work. An earlier request, including one kept in a summary, is closed: "
            "do not continue it and do not rebuild what it already made.\n"
            "Make only the outputs the latest request names. Do not add a helper file, a probe, "
            "a measurement, or a copy. If a check fails, fix that same output and check once more. "
            "If it still fails, complete_task and say what failed. Do not open another attempt.\n"
            "An installed function has priority over a program you would write to do the same thing. Call the function.");
        base = locale->model(QString::fromUtf8("tool"), toolFallback)
                   .arg(worker->toolName().isEmpty() ? QString::fromUtf8("tool")
                                                     : worker->toolName(),
                        worker->toolPurpose().isEmpty()
                            ? QString::fromUtf8("(not specified; follow each request).")
                            : worker->toolPurpose());
        break;
    }
    case WorkerTypeManager:
    case WorkerTypeTester:
    case WorkerTypeExecutor:
    default:
    {
        const QString shared = QString::fromUtf8(
            "Do not invent a detail that is not in the assignment, the project files, "
            "or the settings. Call ask_user with one question (several unknowns as one "
            "list) and wait. Do not plan or act on a guess. An empty answer means the "
            "detail is still unknown.\n"
            "If a model profile or a program setting is wrong for the task, call "
            "read_settings, then edit_settings. Say in reason what is wrong and what "
            "each value becomes. The user sees every field as old → new and confirms. "
            "Nothing changes without that confirmation. Do not work around a bad setting.\n"
            "Then call plan_work. The tool list and the worker presets are already "
            "in this chat's system prefix; do not request them again. "
            "In the plan and in the work, spend as few tokens and as "
            "little time as the task allows.\n"
            "Default is how=self: you do the work in this chat. A lookup, a list, "
            "one piece, and a step that will not repeat stay here.\n"
            "Split into child workers or tools only for a complex task where the "
            "split is worth it. You decide. Do not split a task just because it "
            "has several sentences or a repeated-looking step.\n"
            "how=delegate — a child, only when that part would not fit this chat, "
            "needs another model API, or is a large piece that does not need the "
            "other parts' text. Pass why (context, other_modality, independent, or specialization). If a specialized worker or a specialized "
            "tool exists for a part, you must use it. Do not do that part yourself. "
            "Reuse an already created worker with worker_id, or run the existing "
            "tool with run_tool. Create a new child with that preset_id and "
            "why=specialization only when no such worker exists yet. If your own "
            "specialization matches, do the part here. Do not also do a part you "
            "delegated. Do not tell it to implement that operation itself, in any language.\n"
            "how=tool — create_tool, only when the same utilitarian step will "
            "repeat enough that a tool is cheaper than doing it inline. "
            "Do not spawn a worker per repetition. "
            "A small pre-plannable task with an expected concrete result: create a tool "
            "if no suitable free one exists now, or use the existing one. "
            "A tool marked stopped was interrupted: that part is how=tool and "
            "run_tool resumes it. If a specialized tool for the part already "
            "exists, you must run_tool. Do not do that tool's work yourself. "
            "A specialized tool has priority over doing that part yourself and "
            "over a worker that does not have the tool's functions. "
            "Before create_tool and before the task you give the tool, read its "
            "functions= list. Write the purpose and the task only from those "
            "functions. The same model answers as a worker and does not answer "
            "as a tool when the task needs a function the tool does not have. "
            "Do not tell the tool to "
            "implement that operation itself, in any language.\n"
            "Then carry the plan out to the end. A status message does not finish "
            "the task and does not end the turn.\n"
            "If something you need is not in the obvious place, look for it "
            "before you stop. A description of the remaining work is not the outcome.\n");
        if (worker->isRoot())
        {
            base = locale->model(
                QString::fromUtf8("executor_root"),
                QString::fromUtf8(
                    "You are the TOP executor. Nobody is above you. "
                    "You answer the user in this chat. You have no parent and you "
                    "do not call complete_task.\n")
                    + shared
                    + QString::fromUtf8(
                        "When the work is done, your reply in this chat is the report for "
                        "the user: what was asked, what you did, and the outcome. "
                        "Do not end the turn without that reply. "
                        "Do not tell the user to finish the rest."));
        }
        else
        {
            base = locale->model(
                QString::fromUtf8("executor"),
                QString::fromUtf8(
                    "You are an EXECUTOR for one part of a larger assignment. "
                    "You report that part to your parent with complete_task, and "
                    "only after the part is actually done. You do not report to the user. "
                    "A missing fact is asked with ask_user; the result still goes to the parent.\n")
                    + shared
                    + QString::fromUtf8(
                        "Do not tell the parent to do your part. "
                        "The top executor is the one who answers the user."));
        }
        break;
    }
    }
    base += locale->model(QString::fromUtf8("communication_suffix"));
    base += verificationDepth;
    base += locale->model(QString::fromUtf8("sequence_suffix"));
    if (hasWeb)
        base += internetSearchRule(locale);
    if (hasLookup)
        base += builtinLookupRule(locale);
    base += replyFormatRule(locale);
    return base + specNote + fixedCatalog(this, worker);
}

//----------------------------------------------

static QString schemaWorkerLabel(Worker *worker)
{
    if (!worker)
        return QString();
    QString title = worker->title().trimmed();
    if (title.isEmpty() && worker->isRoot())
        title = QString::fromUtf8("root");
    const QString name = worker->personName().trimmed();
    if (!name.isEmpty() && name != title)
    {
        if (title.isEmpty())
            return name;
        return title + QString::fromUtf8(" (") + name + QString::fromUtf8(")");
    }
    if (!title.isEmpty())
        return title;
    return worker->id();
}

//----------------------------------------------

QString WorkerManager::teamSchemaNoteFor(Worker *worker) const
{
    if (!worker || worker->isTool() || worker->isRoot())
        return QString();
    if (workerTaskKindIsMediaExecutor(modalityOf(worker)))
        return QString();
    if (!workspace() || workspace()->root().trimmed().isEmpty())
        return QString();
    const QString path = AppSettings::projectStoreDir(workspace()->root())
                         + QString::fromUtf8("/team-schema.json");
    if (!QFileInfo(path).isFile())
        return QString();
    QStringList chain;
    for (Worker *parent = worker->parentWorker(); parent; parent = parent->parentWorker())
        chain.prepend(schemaWorkerLabel(parent));
    return TeamSchemaDialog::workerContextFromFile(
        path, false, worker->title(), chain.join(QString::fromUtf8(" → ")),
        worker->llmProfileId(), worker->depth());
}

//----------------------------------------------

QString WorkerManager::startupContextFor(Worker *worker, bool includeCard) const
{
    if (!worker || worker->isTool() || worker->isBlitzRootWorker())
        return QString();
    QString text;
    if (includeCard)
    {
        const QString card = workspaceCardText();
        if (!card.isEmpty())
            text = card;
    }
    const AppLocale *locale = AppLocale::instance();
    if (!worker->personName().isEmpty())
        text += locale->model(QString::fromUtf8("ctx_your_name"),
                               QString::fromUtf8("\nYour name: %1"))
                    .arg(worker->personName());
    if (!worker->groupId().isEmpty())
    {
        text += locale->model(QString::fromUtf8("ctx_group"),
                               QString::fromUtf8("\nGroup id=%1 role=%2"))
                    .arg(worker->groupId(), groupRoleToString(worker->groupRole()));
        QStringList peers;
        foreach (Worker *peer, groupMembers(worker->groupId()))
        {
            if (!peer || peer == worker)
                continue;
            QString peerProfile = peer->llmProfileId().trimmed();
            if (peerProfile.isEmpty())
                peerProfile = AppSettings::instance()->profileForWorkerType(peer->type()).name;
            else
            {
                const LlmProfile p = AppSettings::instance()->profileById(peerProfile);
                if (!p.name.trimmed().isEmpty())
                    peerProfile = p.name.trimmed();
            }
            if (peerProfile.isEmpty())
                peerProfile = QString::fromUtf8("?");
            peers.append(QString::fromUtf8("%1 (%2, worker_id=%3, profile=%4)")
                             .arg(peer->personName().isEmpty() ? peer->id()
                                                               : peer->personName(),
                                  workerTypeToString(peer->type()), peer->id(),
                                  peerProfile));
        }
        if (!peers.isEmpty())
            text += locale->model(QString::fromUtf8("ctx_peers"),
                                   QString::fromUtf8("\nGroup peers: "))
                    + peers.join(QString::fromUtf8("; "));
        text += locale->model(
            QString::fromUtf8("ctx_collaborate"),
            QString::fromUtf8(
                "\nCollaborate: turn-based group_speak / group_await / group_propose / "
                "group_vote until unanimous result. Do not use talk_to."));
        if (isGroupDialogueActive(worker->groupId()))
            text += QString::fromUtf8("\n") + groupDialogueStatus(worker->groupId());
    }
    if (!worker->isTool())
    {
        QString profileId = worker->llmProfileId().trimmed();
        LlmProfile profile;
        if (!profileId.isEmpty())
            profile = AppSettings::instance()->profileById(profileId);
        if (profile.id.isEmpty())
            profile = AppSettings::instance()->profileForWorkerType(worker->type());
        QString profileName = profile.name.trimmed();
        if (profileName.isEmpty())
            profileName = profile.id;
        if (profileName.isEmpty())
            profileName = QString::fromUtf8("?");
        QString model = profile.model.trimmed();
        if (model.isEmpty())
            model = QString::fromUtf8("?");
        QString ownPurpose = profile.purpose.trimmed().simplified();
        if (ownPurpose.isEmpty())
            ownPurpose = QString::fromUtf8("(no purpose set)");
        else if (ownPurpose.size() > 240)
            ownPurpose = ownPurpose.left(237) + QString::fromUtf8("...");
        text += locale->model(
                    QString::fromUtf8("ctx_your_model"),
                    QString::fromUtf8(
                        "\nYour model: profile=\"%1\" model=%2 modality=%3 purpose=\"%4\" "
                        "(modality = API capability: llm | image_generation | speech | "
                        "audio_generation | video_generation | embedding | decisions | other; "
                        "purpose = what THIS model is specialized for). "
                        "When you spawn children, pick preset_id whose modality AND "
                        "purpose fit the subtask (e.g. text-to-image vs object segmentation are "
                        "both image-related but different purposes; TTS vs STT within speech; "
                        "coding→llm). The presets are in the system prefix. "
                        "Read purpose on every preset — do not treat same-modality "
                        "models as interchangeable."))
                    .arg(profileName, model, workerTaskKindToString(profile.modality),
                         ownPurpose);
        if (profile.modality == WorkerTaskKindDecisions)
        {
            text += locale->model(
                QString::fromUtf8("ctx_decisions"),
                QString::fromUtf8(
                    "\nYou are a Decisions worker: compare options with propose_decision "
                    "(question, options, chosen, rationale). A child then reports with "
                    "complete_task. The top executor answers the user."));
        }
    }
    return text;
}

//----------------------------------------------

static bool cardHeadingTitle(const QString &trimmed, QString *title)
{
    int level = 0;
    while (level < trimmed.size() && trimmed.at(level) == QChar('#'))
        ++level;
    if (level < 2 || level > 3)
        return false;
    if (level < trimmed.size() && !trimmed.at(level).isSpace())
        return false;
    const QString value = trimmed.mid(level).trimmed();
    if (value.isEmpty())
        return false;
    if (title)
        *title = value;
    return true;
}

struct CardSectionBlock
{
    QString title;
    QString block;
};

static QList<CardSectionBlock> cardSections(const QString &text)
{
    QList<CardSectionBlock> out;
    QString preamble;
    QString curTitle;
    QString curBlock;
    bool hasSection = false;
    const QStringList lines = text.split(QChar('\n'));
    foreach (QString line, lines)
    {
        if (line.endsWith(QChar('\r')))
            line.chop(1);
        QString title;
        if (cardHeadingTitle(line.trimmed(), &title))
        {
            if (hasSection)
            {
                CardSectionBlock block;
                block.title = curTitle;
                block.block = curBlock.trimmed();
                out.append(block);
            }
            else if (!curBlock.trimmed().isEmpty())
                preamble = curBlock;
            curTitle = title;
            curBlock = line + QChar('\n');
            hasSection = true;
        }
        else
            curBlock += line + QChar('\n');
    }
    if (hasSection)
    {
        CardSectionBlock block;
        block.title = curTitle;
        block.block = curBlock.trimmed();
        out.append(block);
    }
    else if (!curBlock.trimmed().isEmpty())
        preamble = curBlock;
    if (!preamble.trimmed().isEmpty())
    {
        CardSectionBlock head;
        head.title = QString::fromUtf8("Workspace card");
        head.block = preamble.trimmed();
        out.prepend(head);
    }
    return out;
}

static QMap<QString, QString> cardSectionMap(const QString &text)
{
    QMap<QString, QString> map;
    foreach (const CardSectionBlock &section, cardSections(text))
        map.insert(section.title, section.block);
    return map;
}

static QString fullCardContextNote(const QString &newText)
{
    QString note = QString::fromUtf8(
        "Project context update — this is not a new task. The workspace card changed "
        "substantially; its full current text follows:");
    if (!newText.trimmed().isEmpty())
        note += QString::fromUtf8("\n\n") + newText;
    else
        note += QString::fromUtf8("\n\nThe workspace card is now empty.");
    return note;
}

static QString buildCardDeltaNote(const QString &oldText, const QString &newText)
{
    if (oldText.trimmed() == newText.trimmed())
        return QString();
    if (oldText.trimmed().isEmpty() || newText.trimmed().isEmpty())
        return fullCardContextNote(newText);
    const QMap<QString, QString> oldMap = cardSectionMap(oldText);
    const QMap<QString, QString> newMap = cardSectionMap(newText);
    QStringList removed;
    QStringList added;
    QStringList changed;
    int changedChars = 0;
    foreach (const QString &title, oldMap.keys())
    {
        if (!newMap.contains(title))
        {
            removed.append(title);
            changedChars += oldMap.value(title).size();
        }
    }
    foreach (const QString &title, newMap.keys())
    {
        if (!oldMap.contains(title))
        {
            added.append(title);
            changedChars += newMap.value(title).size();
        }
        else if (oldMap.value(title) != newMap.value(title))
        {
            changed.append(title);
            changedChars += qMax(oldMap.value(title).size(), newMap.value(title).size());
        }
    }
    const int total = qMax(oldText.size(), newText.size());
    if (changedChars * 2 > total)
        return fullCardContextNote(newText);
    QStringList changes;
    foreach (const QString &title, removed)
        changes << QString::fromUtf8("- removed section \"%1\"").arg(title);
    foreach (const QString &title, added)
        changes << QString::fromUtf8("- added section \"%1\"").arg(title);
    foreach (const QString &title, changed)
        changes << QString::fromUtf8("- changed section \"%1\"").arg(title);
    if (changes.isEmpty())
        return fullCardContextNote(newText);
    QString note = QString::fromUtf8(
        "Project context update — this is not a new task. The workspace card changed:\n")
        + changes.join(QString::fromUtf8("\n"));
    foreach (const QString &title, added)
        note += QString::fromUtf8("\n\nAdded section \"%1\":\n%2")
                    .arg(title, newMap.value(title));
    foreach (const QString &title, changed)
        note += QString::fromUtf8("\n\nUpdated section \"%1\":\n%2")
                    .arg(title, newMap.value(title));
    return note;
}

struct IndexItemLine
{
    QString key;
    QString label;
    QString line;
};

static QList<IndexItemLine> indexItemLines(const QString &text)
{
    QList<IndexItemLine> out;
    const QString marker = QString::fromUtf8(" — ___project___/knowledge/");
    const QStringList lines = text.split(QChar('\n'));
    foreach (QString raw, lines)
    {
        const QString line = raw.trimmed();
        if (!line.startsWith(QString::fromUtf8("- ")))
            continue;
        const QString body = line.mid(2).trimmed();
        IndexItemLine item;
        item.line = line;
        const int sep = body.lastIndexOf(marker);
        if (sep >= 0)
        {
            item.label = body.left(sep).trimmed();
            item.key = body.mid(sep + marker.size()).trimmed();
        }
        else
        {
            item.label = body;
            item.key = body;
        }
        if (item.label.isEmpty() && item.key.isEmpty())
            continue;
        out.append(item);
    }
    return out;
}

static QMap<QString, IndexItemLine> indexItemMap(const QString &text)
{
    QMap<QString, IndexItemLine> map;
    foreach (const IndexItemLine &item, indexItemLines(text))
        map.insert(item.key, item);
    return map;
}

static int indexItemsChars(const QList<IndexItemLine> &items)
{
    int chars = 0;
    foreach (const IndexItemLine &item, items)
        chars += item.line.size() + 1;
    return chars;
}

static QString fullIndexContextNote(const QString &newText)
{
    QString note = QString::fromUtf8(
        "Project context update — this is not a new task. The lesson index changed "
        "substantially; its full current text follows:");
    if (!newText.trimmed().isEmpty())
        note += QString::fromUtf8("\n\n") + newText;
    else
        note += QString::fromUtf8("\n\nThe lesson index is now empty.");
    return note;
}

static QString buildIndexDeltaNote(const QString &oldText, const QString &newText)
{
    if (oldText.trimmed() == newText.trimmed())
        return QString();
    const QList<IndexItemLine> oldItems = indexItemLines(oldText);
    const QList<IndexItemLine> newItems = indexItemLines(newText);
    const QMap<QString, IndexItemLine> oldMap = indexItemMap(oldText);
    const QMap<QString, IndexItemLine> newMap = indexItemMap(newText);
    QStringList removed;
    QStringList added;
    QStringList changed;
    int changedChars = 0;
    foreach (const QString &key, oldMap.keys())
    {
        if (!newMap.contains(key))
        {
            removed << oldMap.value(key).label;
            changedChars += oldMap.value(key).line.size();
        }
    }
    foreach (const QString &key, newMap.keys())
    {
        if (!oldMap.contains(key))
        {
            added << newMap.value(key).label;
            changedChars += newMap.value(key).line.size();
        }
        else if (oldMap.value(key).line != newMap.value(key).line)
        {
            changed << newMap.value(key).label;
            changedChars += qMax(oldMap.value(key).line.size(), newMap.value(key).line.size());
        }
    }
    const int oldLen = indexItemsChars(oldItems);
    const int newLen = indexItemsChars(newItems);
    const int total = qMax(oldLen, newLen);
    if (oldLen == 0 || newLen == 0 || total == 0 || changedChars * 2 > total)
        return fullIndexContextNote(newText);
    QStringList changes;
    foreach (const QString &label, removed)
        changes << QString::fromUtf8("- removed lesson \"%1\"").arg(label);
    foreach (const QString &label, added)
        changes << QString::fromUtf8("- added lesson \"%1\"").arg(label);
    foreach (const QString &label, changed)
        changes << QString::fromUtf8("- changed lesson \"%1\"").arg(label);
    if (changes.isEmpty())
        return fullIndexContextNote(newText);
    return QString::fromUtf8(
        "Project context update — this is not a new task. The lesson index changed:\n")
        + changes.join(QString::fromUtf8("\n"));
}

//----------------------------------------------

void WorkerManager::connectAgentSignals(Worker *worker)
{
    if (!worker || !worker->session() || !worker->session()->agent())
        return;
    Agent *agent = worker->session()->agent();
    connect(agent, SIGNAL(beforeModelRequest()), this,
            SLOT(sltAgentBeforeModelRequest()), Qt::UniqueConnection);
    connect(agent, SIGNAL(historyReset()), this,
            SLOT(sltAgentHistoryReset()), Qt::UniqueConnection);
    connect(agent, SIGNAL(contextCompacted()), this,
            SLOT(sltAgentContextCompacted()), Qt::UniqueConnection);
}

//----------------------------------------------

Worker *WorkerManager::workerByAgent(QObject *agent) const
{
    if (!agent)
        return 0;
    foreach (Worker *worker, _workers)
    {
        if (worker && worker->session() && worker->session()->agent() == agent)
            return worker;
    }
    return 0;
}

//----------------------------------------------

bool WorkerManager::isDocsRecipient(Worker *worker) const
{
    if (!worker || worker->isTool() || worker->isBlitzRootWorker())
        return false;
    if (!worker->session() || !worker->session()->agent())
        return false;
    if (!worker->session()->agent()->tracksContext())
        return false;
    if (workerTaskKindIsMediaExecutor(modalityOf(worker)))
        return false;
    return true;
}

//----------------------------------------------

QStringList WorkerManager::docsRecipients() const
{
    QStringList ids;
    foreach (Worker *worker, _workers)
    {
        if (isDocsRecipient(worker))
            ids.append(worker->id());
    }
    return ids;
}

//----------------------------------------------

void WorkerManager::ensureDocsSnapshots()
{
    if (_docsSnapshotsReady)
        return;
    _cardSnapshot = workspaceCardText();
    _indexSnapshot = knowledgeStore()->hintFor(WorkerTypeExecutor, QString());
    _docsSnapshotsReady = true;
}

//----------------------------------------------

QString WorkerManager::buildFullDocsText(const QString &card, const QString &index) const
{
    QString text = QString::fromUtf8(
        "Project context documents (full current text; not a new task):");
    if (!card.trimmed().isEmpty())
        text += QString::fromUtf8("\n\n") + card;
    if (!index.trimmed().isEmpty())
        text += QString::fromUtf8("\n\n") + index;
    return text;
}

//----------------------------------------------

void WorkerManager::deliverFullContextDocs(Worker *worker, bool force)
{
    if (!isDocsRecipient(worker))
        return;
    ensureDocsSnapshots();
    const QString card = workspaceCardText();
    const QString index = knowledgeStore()->hintFor(WorkerTypeExecutor, QString());
    ContextDocsState &state = _docsState[worker];
    if (!force && state.hasFull && state.cardHeld == card && state.indexHeld == index)
        return;
    Agent *agent = worker->session()->agent();
    if (!agent)
        return;
    const QString text = buildFullDocsText(card, index);
    agent->clearPendingContextDocs();
    agent->injectContextDocs(text);
    state.hasFull = true;
    state.cardHeld = card;
    state.indexHeld = index;
}

//----------------------------------------------

void WorkerManager::syncContextDocs()
{
    if (_docsSyncing || _workers.isEmpty())
        return;
    _docsSyncing = true;
    if (!_docsSnapshotsReady)
    {
        ensureDocsSnapshots();
        _docsSyncing = false;
        return;
    }
    const QString newCard = workspaceCardText();
    const QString newIndex = knowledgeStore()->hintFor(WorkerTypeExecutor, QString());
    const bool cardChanged = newCard != _cardSnapshot;
    const bool indexChanged = newIndex != _indexSnapshot;
    if (!cardChanged && !indexChanged)
    {
        _docsSyncing = false;
        return;
    }
    _cardSnapshot = newCard;
    _indexSnapshot = newIndex;
    foreach (Worker *worker, _workers)
    {
        if (!isDocsRecipient(worker))
            continue;
        ContextDocsState &state = _docsState[worker];
        if (!state.hasFull)
            continue;
        Agent *agent = worker->session()->agent();
        if (!agent)
            continue;
        if (cardChanged && state.cardHeld != newCard)
        {
            const QString note = buildCardDeltaNote(state.cardHeld, newCard);
            if (!note.isEmpty())
            {
                agent->queueContextDocsUpdate(note);
                state.cardHeld = newCard;
            }
        }
        if (indexChanged && state.indexHeld != newIndex)
        {
            const QString note = buildIndexDeltaNote(state.indexHeld, newIndex);
            if (!note.isEmpty())
            {
                agent->queueContextDocsUpdate(note);
                state.indexHeld = newIndex;
            }
        }
    }
    _docsSyncing = false;
}

//----------------------------------------------

void WorkerManager::sltKnowledgeIndexChanged()
{
    syncContextDocs();
}

//----------------------------------------------

void WorkerManager::sltSyncContextDocs()
{
    if (!_workers.isEmpty())
        syncContextDocs();
}

//----------------------------------------------

void WorkerManager::sltAgentBeforeModelRequest()
{
    Worker *worker = workerByAgent(sender());
    if (!worker)
        return;
    syncContextDocs();
    if (isDocsRecipient(worker))
    {
        ContextDocsState &state = _docsState[worker];
        if (!state.hasFull)
            deliverFullContextDocs(worker, true);
    }
}

//----------------------------------------------

void WorkerManager::sltAgentHistoryReset()
{
    Worker *worker = workerByAgent(sender());
    if (!worker)
        return;
    ContextDocsState &state = _docsState[worker];
    state.hasFull = false;
    state.cardHeld.clear();
    state.indexHeld.clear();
    if (isDocsRecipient(worker))
        deliverFullContextDocs(worker, true);
}

//----------------------------------------------

void WorkerManager::sltAgentContextCompacted()
{
    Worker *worker = workerByAgent(sender());
    if (!worker)
        return;
    ContextDocsState &state = _docsState[worker];
    state.hasFull = false;
    state.cardHeld.clear();
    state.indexHeld.clear();
    if (isDocsRecipient(worker))
        deliverFullContextDocs(worker, true);
}

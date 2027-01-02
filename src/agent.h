#ifndef AGENT_H
#define AGENT_H

#include "appsettings.h"
#include "contextoptimizer.h"
#include "llmtypes.h"
#include "workertypes.h"
//----------------------------------------------
#include <QJsonArray>
#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QObject>
#include <QStringList>

class AgentTool;
class LlmClient;
class ProjectContext;

//----------------------------------------------

/** Where a user-role message came from (chat feed / journal). */
enum AgentUserIngress
{
    AgentUserIngressHuman      = 0, /**< A real user. */
    AgentUserIngressAssignment = 1, /**< Task from the parent / task start. */
    AgentUserIngressFollowUp   = 2, /**< Clarification from the parent. */
    AgentUserIngressGroup      = 3, /**< A turn in a group discussion. */
    AgentUserIngressSystem     = 4  /**< Service ping (not for the journal). */
};

//----------------------------------------------

/**
 * @brief Agent: dialogue, function calls, and keeping history inside the context window.
 */
class Agent : public QObject
{
    Q_OBJECT
public:
    explicit Agent(QObject *parent = 0);
    virtual ~Agent();

    void setClient(LlmClient *client);
    LlmClient *client() const;

    void addTool(AgentTool *tool);
    void clearTools();
    bool hasTool(QString name) const;
    QStringList toolNames() const;
    /** Drop installed tools whose names are not in the list. */
    void retainTools(const QStringList &names);
    /**
     * @brief Call an installed tool directly (media executor and tests).
     */
    QString invokeTool(QString name, QString argumentsJson, bool *ok);
    /**
     * @brief Installed tool by its exact name for a direct nested call.
     *
     * wait_for uses it to poll a tool without the journal line and the tool
     * call counter of Agent::invokeTool.
     */
    AgentTool *installedTool(const QString &name) const;
    /**
     * @brief Note in the chat/journal (media-tool progress and similar).
     */
    void postNotice(QString text);
    /**
     * @brief Record a media-executor turn in history and the feed without calling the LLM.
     */
    void recordLocalExchange(QString userText, QString assistantText, int ingress = 1);
    void setSystemPrompt(QString prompt);
    QString systemPrompt() const;
    /** Queue a user text for the next request boundary, or send it if the run is over. */
    void queueUserInjection(const QString &text, int ingress);
    /** Pull queued user texts into the history; called between two requests. */
    void drainUserInjections();
    /** The system prompt exactly as the next request sends it (tools included). */
    QString requestSystemPromptText() const { return effectiveSystemPrompt(); }
    /** Write the current system prompt into an already loaded history. */
    void rewriteSystemPrompt();
    void setProjectDirectory(QString path);
    QString projectDirectory() const;
    void setProjectContext(ProjectContext *context);
    ProjectContext *projectContext() const;
    /** Runtime suffix (project directory, answer language, MCP) in the system prompt. */
    void setRuntimeContextEnabled(bool enabled);
    /** Explicit chat id for the append-only tool call log (set by ChatSession). */
    void setChatId(const QString &id);
    QString chatId() const;
    void setMaxToolIterations(int count);
    /**
     * @brief Extra context ceiling (tokens). 0 means the model window.
     */
    void setContextCap(int tokens);
    /**
     * @brief Limits from the model profile: function calls and the context ceiling.
     */
    void applyProfileLimits(const LlmProfile &profile);
    /**
     * @brief Pin the original task wording: context compression keeps it
     *        verbatim in history instead of folding it into the summary.
     */
    void setTaskAnchor(QString text);
    QString taskAnchor() const;

    /**
     * @brief When enabled, each request / each reply is shown via
     *        inspectRequested() before the exchange with the model continues.
     */
    void setInspectIo(bool requests, bool responses);
    bool inspectIo() const;
    /**
     * @brief When false, this agent does not ask the model to reason.
     *        Tools stay off: a long chain of thought is what makes a tool look stuck.
     */
    void setThinkingEnabled(bool enabled);

    bool isBusy() const;
    /**
     * @brief A tool invoke() is on the stack (nested event loop).
     *        The agent must not be deleted at that moment.
     */
    bool isInsideToolCall() const;
    bool hasPendingContinue() const;
    int  estimatedPromptTokens() const;
    int  contextLimit() const;
    /** A media worker does not track a context window: no compression and no counting. */
    bool tracksContext() const;
    QList<LlmMessage> history() const;
    void setHistory(const QList<LlmMessage> &history);
    void requestStopAfterTools();
    /**
     * @brief Ask the user before a stop that did not come from
     *        finish_task/complete_task; enabled for the visible chat session.
     */
    void setAskUserOnUnplannedStop(bool on);
    /**
     * @brief A plain-text reply ends the blitz turn as the answer to the user.
     *
     * The short blitz prompt asks for finish_task, but a model that answered in
     * plain text has already delivered the answer. Sending the same history again
     * only makes it repeat itself (four blind resends were observed), so in a
     * blitz project a non-empty text reply is accepted: no repeat and no question.
     */
    void setPlainTextAnswerIsFinal(bool on);
    /** How many unplanned stops happened in a row; zero after a normal finish. */
    void resetUnplannedStopAttempts();
    /** Raises the in-chat question about ending the cycle. */
    void askAboutUnplannedStop(const QString &reason);
    void appendContextNote(QString text);
    /**
     * @brief Add text to the model history without showing it in the chat.
     */
    void injectContext(QString text);
    /**
     * @brief Append the full project map / lesson index as a service message.
     *        Safe at start, reset and after compaction; never shown in the chat.
     */
    void injectContextDocs(const QString &text);
    /**
     * @brief Queue a context-document change note; it is appended at the next
     *        request boundary, never between a tool call and its result.
     */
    void queueContextDocsUpdate(const QString &text);
    void clearPendingContextDocs();
    bool hasPendingContextDocs() const;
    /**
     * @brief The last assistant reply did not finish the task.
     *        Hide it in the chat and the journal; the model still has it.
     */
    void retractLastAssistant();    /**
     * @brief The reply carried finish_task: its text is the same report and
     *        must not appear as a second, separate message in the chat.
     */
    void hideTextOfFinishTaskReply();
    /** Publishes the finish_task report in the chat exactly once. */
    void deliverTaskReport(const QString &report);
    bool                _replyTextSuppressed;
    bool                _askUserOnUnplannedStop;
    bool                _plainTextAnswerIsFinal;
    int                 _unplannedStopAttempts;
    void holdForExternal();
    /** Pairs with holdForExternal: the wait is over, the loop may go on. */
    void releaseExternal();
    void sealIncompleteToolCalls(QString reason);
    /**
     * @brief Waiting for the user: continue with more calls, or stop.
     */
    bool isWaitingToolBudget() const;
    int  toolBudgetChunk() const;

    /**
     * @brief Source of the last user-role message (journal / feed).
     */
    int lastUserIngress() const;
    /** Who sent the last user turn (short worker name, or the user). */
    QString turnAuthor() const;
    void setTurnAuthor(const QString &name);
    /** Who this worker replies to in the journal: the parent or the user. */
    QString journalReplyTo() const;
    void setJournalReplyTo(const QString &name);

public slots:
    /**
     * @param ingress AgentUserIngress*: Human / Assignment / FollowUp / Group / System.
     */
    void sendUserMessage(QString text, int ingress = 0);
    /**
     * @brief User message with multimodal content (text + image_url and similar).
     * @a text is the caption for the UI and summaries; @a contentParts is sent to the API as content[].
     */
    void sendUserMultimodal(QString text, QJsonArray contentParts, int ingress = 0);
    /**
     * @brief Answer when the function-call limit is exhausted.
     * @param continueWork true — add another chunk of calls and continue;
     *                     false — ask for a final reply / complete_task.
     */
    void resolveToolBudget(bool continueWork);
    /**
     * @brief First fold the accumulated history into a model summary,
     *        then send the message. A child worker then receives a new
     *        parent task with a clean context that has not forgotten the past.
     */
    void sendUserMessageAfterCompact(QString text, int ingress = 0);
    void continueChat();
    void compactContext();
    /**
     * @brief Stop the model dialogue from outside. The reason is written into the
     *        worker chat, because the task is not finished by the model itself.
     */
    void abort(const QString &reason = QString(), bool askUser = true);
    /** Show the reason in the chat and ask the user: continue the run or finish. */
    void askContinueOrFinish(const QString &reason);
    void clearHistory();
    void refreshContextUsage();

signals:
    void userMessage(const QString &text);
    void assistantMessage(const QString &text);
    void reportMessage(const QString &text);
    void assistantRetracted(const QString &text);
    void toolCallStarted(const QString &name, const QString &arguments,
                         const QString &forUser);
    void toolCallFinished(const QString &name, const QString &result, bool ok);
    void notice(const QString &text);
    /** Service note: chat feed only, not the journal. */
    void serviceNotice(const QString &text);
    /** Context forwarded between workers (child reports and similar). */
    void forwardedContext(const QString &text);
    void failed(const QString &error);
    void busyChanged(bool busy);
    /** A model reply is fully handled: the loop is between two requests. */
    void requestCompleted();
    /** Emitted just before the history is sent: a safe boundary to queue updates. */
    void beforeModelRequest();
    /** History was reset to the system prompt only. */
    void historyReset();
    /** The history was rebuilt by compaction; full context documents are re-added. */
    void contextCompacted();
    void compactingChanged(bool compacting);
    void contextUsageChanged(int usedTokens, int limitTokens);
    void usageUpdated(int promptTokens, int completionTokens, int totalTokens,
                      int cachedPromptTokens);
    void inspectRequested(const QString &title, const QString &text, bool isResponse);
    void toolBatchFinished();
    /**
     * @brief Function-call limit reached: ask to continue (+chunk) or stop.
     */
    void toolBudgetExhausted(int chunk);
    /**
     * @brief History changed and should be saved to disk.
     */
    void historyChanged();

    /**
     * @brief The user refused to reset the tool budget: the worker must stop now,
     *        with its last text as the report, instead of waiting for the model.
     */
    void toolBudgetStopRequested();

    /**
     * @brief The run was cut from outside: ask the user whether to continue or finish.
     */
    void interruptionQuestion(const QString &reason);
private slots:
    void sltResponseReceived(const LlmResponse &response);
    void sltClientFailed(const QString &error);

private:
    enum Phase
    {
        PhaseIdle,
        PhaseChat,
        PhaseCompact
    };

    enum CompactMode
    {
        CompactRegular,
        CompactEmergency,
        CompactFull
    };

    void resetHistory();
    void setBusy(bool busy);
    void setPhase(Phase phase);
    void maybeOptimizeThenComplete();
    void runCompact(CompactMode mode);
    void requestNextSummaryChunk();
    void applyCompactResult(QString summary);
    void finishCompactFallback(QString reason);
    void continueAfterCompact();
    void clearCompactState();
    void beginUserTurn(QString text, int ingress, QJsonArray contentParts = QJsonArray());
    QList<LlmMessage> anchorMessages() const;
    bool isAnchorMessage(const LlmMessage &message) const;
    void requestCompletion();
    void emitContextUsage();
    void publishContextUsage();
    QList<LlmTool> toolList() const;
    LlmTool toolDescription(AgentTool *tool) const;
    AgentTool *findTool(QString name) const;
    void handleToolCalls(LlmMessage message);
    void appendToolCallLog(const QString &toolName, const QString &argumentsJson);
    void noteUserTurn(int ingress);
    void beginModelRequest(const LlmRequest &request);
    void finishModelRequest(const LlmResponse &response);
    void failModelRequest(const QString &error);
    void flushPendingNotes();
    void flushPendingContextDocs();
    void ensureToolCallIds(LlmMessage *message) const;
    bool isBrokenToolHistoryError(QString error) const;
    QString effectiveSystemPrompt() const;
    ThinkingLevel currentThinkingLevel() const;
    bool historyIsOnlySystem() const;
    QList<LlmTool> toolsForRequest() const;
    void gateInspect(QString title, QString text, bool isResponse);
    void beginModelWork();
    void endModelWork();
    QString requestAsText(const LlmRequest &request) const;
    QString responseAsText(const LlmResponse &response) const;

    LlmClient         *_client;
    ProjectContext   *_projectContext;
    QList<AgentTool *> _tools;
    QList<LlmMessage>  _history;
    QList<LlmMessage>  _pendingRecent;
    QStringList        _summaryChunks;
    QString            _runningSummary;
    QString            _pendingUserMessage;
    int                _pendingUserIngress;
    int                _lastUserIngress;
    QString            _turnAuthor;
    QString            _journalReplyTo;
    QString            _taskAnchor;
    QString            _followUpAnchor;
    int                _summaryChunkTotal;
    ContextOptimizer   _optimizer;
    QString            _systemPrompt;
    QList<QPair<QString, int> > _queuedInjections;
    bool               _runtimeContextEnabled;
    QString            _chatId;
    QStringList        _pendingContextDocs;
    Phase              _phase;
    int                _maxToolIterations;
    int                _toolBudgetChunk;
    int                _toolIterations;
    int                _contextCap;
    bool               _tracksContext;
    int                _lastEstimated;
    int                _modelWorkId;
    int                _userRequestCounter;
    int                _currentUserRequestNumber;
    QString            _modelProfileId;
    QString            _modelProfileName;
    bool               _modelRequestPending;
    QElapsedTimer      _modelRequestTimer;
    int                _modelRequestChars;
    QString            _modelRequestProfile;
    QString            _modelRequestProfileName;
    QString            _modelRequestModel;
    /** Thinking level sent with the pending request (off/low/medium/high/max). */
    QString            _modelRequestThinking;
    int                _modelRequestUserNumber;
    bool               _busy;
    bool               _compactThenChat;
    bool               _overflowRetried;
    bool               _inspectRequests;
    bool               _inspectResponses;
    bool               _thinkingEnabled;
    bool               _stopAfterTools;
    bool               _heldForExternal;
    bool               _waitingToolBudget;
    bool               _executingTools;
    int                _toolCallDepth;
    bool               _repairedToolHistory;
    bool               _pendingContinueChat;
    bool               _finalAnswerRound;
    QStringList        _pendingNotes;
    mutable bool       _estimateDirty;
    mutable int        _estimateCache;
};

#endif // AGENT_H

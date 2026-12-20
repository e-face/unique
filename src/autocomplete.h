#ifndef AUTOCOMPLETE_H
#define AUTOCOMPLETE_H

#include <QObject>
#include <QPointer>
#include <QString>
#include "llmtypes.h"

class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

/**
 * The full text of the last report of the main (root) worker: the report
 * argument of its last finish_task call (the text the user reads in the chat,
 * see Agent::deliverTaskReport) or the result argument of its last complete_task
 * call. A call without that text (rejected finish_task, an ordinary tool call)
 * is skipped, so the report always comes from the last finished task of this
 * chat. An empty string when no task was finished yet.
 */
QString acMainReportFromHistory(const QList<LlmMessage> &history);

/**
 * @brief Ghost completion of the request the user is typing.
 *
 * A short background request of its own (QNetworkAccessManager, not the chat
 * client): the profile comes from the settings (autocomplete/profileId), the
 * model answers with the continuation of the typed text only. A new request
 * aborts the previous one and its answer is dropped: only the answer of the
 * current input reaches the field. A local profile starts its llama.cpp server
 * first; while the model loads, nothing is shown and the interface is not blocked.
 */
class AutocompleteProvider : public QObject
{
    Q_OBJECT
public:
    static AutocompleteProvider *instance();

    /** Asks for the continuation of @p typed after @p context. */
    void request(const QString &context, const QString &typed, int maxTokens);
    /** Drops the request in flight: the answer will be ignored. */
    void cancel();
    /** Starts the local server of the chosen profile ahead of time: on the
        first key press the weights already load instead of waiting for the
        first request. */
    void warmUp();
    /** A request is waiting for the model. */
    bool busy() const;

    /**
     * The last report of the main (root) worker, the whole text the user got.
     * It goes into the system message of every autocomplete request as it is,
     * for the local and the cloud profiles alike.
     */
    void setMainReport(const QString &report);
    /**
     * The last user request that went to the model of the main worker in this
     * chat. It is the second section of the system message for every profile.
     */
    void setPreviousRequest(const QString &text);

    /** True when a profile is chosen in the settings. */
    bool enabled() const;

signals:
    /** The text to show after the cursor; an empty string means no hint. */
    void completed(QString suggestion);
    /** The request sent to the model (the debug window shows it when asked). */
    void inspectRequest(QString text);
    /** The raw answer of the model (the debug window shows it when asked). */
    void inspectResponse(QString text);

private slots:
    void sltTimeout();
    void sltFinished();
    /** The weights were still loading: ask again in a second and a half. */
    void sltRetry();

private:
    AutocompleteProvider(QObject *parent = 0);
    void send(const QString &context, const QString &typed, int maxTokens, bool retry);

    QNetworkAccessManager *_net;
    QPointer<QNetworkReply> _reply;
    QTimer                *_timeout;
    QTimer                *_retryTimer;
    int                    _serial;
    int                    _activeSerial;
    int                    _retries;
    QString                _typed;
    QString                _retryContext;
    QString                _retryTyped;
    int                    _retryMaxTokens;
    int                    _lastMaxTokens;
    bool                   _retriedNoReasoning;
    bool                   _sentReasoningField;
    bool                   _retriedLocal;     // the local model got the fallback user prompt
    QString                _errorText;        // what the server said on the last failure
    QString                _localError;       // the failure text of the first local attempt
    QString                _context;          // kept for the caller, no longer in the system text
    QString                _previousRequest;  // the last user request sent to the main worker
    QString                _mainReport;       // the last report of the root worker, whole
    QString                _requestBody;      // the body of the request in flight, for the log
};

#endif // AUTOCOMPLETE_H

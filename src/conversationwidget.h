#ifndef CONVERSATIONWIDGET_H
#define CONVERSATIONWIDGET_H

#include "llmtypes.h"
//----------------------------------------------
#include <QColor>
#include <QElapsedTimer>
#include <QFrame>
#include <QList>
#include <QPair>
#include <QString>
#include <QUrl>
#include <QWidget>

class Agent;
class LogoActivity;
class QCheckBox;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QTimer;
class QPlainTextEdit;
class QPushButton;
class QScrollArea;
class QTextBrowser;
class QVBoxLayout;
class QWidget;

//----------------------------------------------

/**
 * @brief One message card: a single HTML document, with no per-line label.
 */
class ChatMessageFrame : public QFrame
{
    Q_OBJECT
public:
    /** The second argument is the source text of the body (Markdown or plain
        text); its HTML is built only when the frame is expanded for the first
        time, never for a bubble that stays collapsed. */
    ChatMessageFrame(QString title, QString sourceText, QString preview,
                     QString objectName, bool alignRight, bool collapsed,
                     QWidget *parent = 0, QString authorKey = QString(),
                     QString imageBase = QString());
    void applyTheme();
    /** True while the frame shows only the header and preview. */
    bool isCollapsed() const { return _collapsed; }
    /** True after the body HTML has been rendered for the first expansion. */
    bool isBodyBuilt() const { return _bodyBuilt; }
    /**
     * @brief Link in the header (for example unique-worker:<id>).
     */
    void setTitleLink(QString url);
    /** Change the caption without recreating the widget (language change). */
    void setCaption(QString title, QString authorKey);
    /**
     * @brief Width of the card: the row fills fullWidth and the bubble takes
     *        sharePercent of it (the rest stays a gap on the opposite side).
     */
    void setBubbleWidths(int fullWidth, int sharePercent);
    /** Text after the header in a collapsed row. An empty string means the header only. */
    void setPreview(QString preview);
    /** Change the collapsed state and refresh the view. */
    void setCollapsed(bool collapsed);
    /**
     * @brief Append a paragraph (escaped text) to an existing message.
     */
    void appendEscapedParagraph(QString text);
    /**
     * @brief Append a ready HTML paragraph to an existing message.
     */
    void appendHtmlParagraph(QString html, QString previewSource);
    /**
     * @brief Append Markdown source to an existing message.
     *
     * A collapsed frame keeps the source unrendered until the first expansion;
     * an expanded frame renders and appends it immediately.
     */
    void appendMarkdownParagraph(QString sourceText);

signals:
    void linkActivated(const QUrl &url);

protected:
    virtual void resizeEvent(QResizeEvent *event);
    virtual bool eventFilter(QObject *watched, QEvent *event);

private slots:
    void sltToggle();
    void sltFitDocumentHeight();
    void sltDocumentSizeChanged();
    void sltAnchorClicked(const QUrl &url);

private:
    enum BodyPartKind
    {
        BodyMarkdown = 0,
        BodyEscaped = 1,
        BodyHtml = 2
    };
    void applyCollapsed();
    void layoutRail();
    void refreshRail();
    void fitDocumentHeight();
    void ensureBodyBuilt();
    QString collapsedHtml() const;
    QString expandedHtml() const;
    QString titleBadgeHtml() const;

    QString      _title;
    QString      _authorKey;
    QString      _titleLink;
    QFrame      *_bubble;
    QFrame      *_rail;
    QString      _bodyHtml;
    QString      _imageBase;
    // Body source fragments in display order: (BodyPartKind, data). The HTML
    // cache above is built from them and rebuilt when theme or font size changes.
    QList<QPair<int, QString> > _bodyParts;
    bool         _bodyBuilt;
    QString      _preview;
    QTextBrowser *_view;
    QPushButton  *_toggle;
    bool          _collapsed;
    bool          _fitting;
    bool          _fitScheduled;
    int           _lastFitWidth;
    int           _lastFitHeight;
    QHBoxLayout  *_row;
    int           _bubbleSharePercent;
};

//----------------------------------------------

/**
 * @brief A unique color for the author's name (stable by name, dark tones).
 */
namespace AuthorBadge
{
QString normalizeKey(QString author);
QColor colorFor(QString authorKey);
QString titleHtml(QString title, QString authorKey = QString(),
                  QString linkUrl = QString());
}

//----------------------------------------------

/**
 * @brief A visual chat-feed item (not necessarily the same as model history).
 */
struct ChatDisplayItem
{
    QString kind;
    QString title;
    QString text;
    QString authorKey;
};

//----------------------------------------------

/**
 * @brief Conversation widget: message feed, context meter, and input.
 *
 * The visual history is not erased when the model context is compressed.
 * The optimizer changes only what is sent to the API.
 */
class ConversationWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ConversationWidget(QWidget *parent = 0);

    void setAgent(Agent *agent);
    void clearMessages();
    QList<ChatDisplayItem> displayLog() const;
    void restoreDisplayLog(const QList<ChatDisplayItem> &items);
    void restoreFromHistory(const QList<LlmMessage> &history);
    void setUserInputEnabled(bool enabled);
    bool userInputEnabled() const;
    /**
     * @brief Author captions in the feed, as in the journal: the user and this worker.
     */
    void setAuthorLabels(QString userAuthor, QString assistantAuthor);
    void showPermissionRequest(QString action, bool offerAlways = false);
    void hidePermissionRequest();
    void showConsoleInput(QString transcript);
    void showUserQuestion(QString question);
    void showContinuationRequest(QString error);
    void showToolBudgetRequest(int chunk);
    void showInterruptionQuestion(QString reason);
    void showSubtreeBudgetRequest(QString text);
    void setStopEnabled(bool enabled);
    void setReportToParentVisible(bool visible);
    void applyTheme();
    bool hasActivePrompt() const;
    /** Readable plan text from a plan_work call. Empty when the call has no plan. */
    static QString formatPlanWorkBody(const QString &arguments);
    /**
     * @brief Worker state that overrides the agent's reading
     *        (waiting for children, permission, or the queue). Empty clears it.
     */
    void setExternalActivity(QString text);
    /** Refresh the activity line and buttons if work started before the chat was opened. */
    void syncRunningState();
    /** Scroll to the end when this chat is pinned to the latest message. */
    void revealEnd();
    /** Hide the chat activity line (the journal has its own line). */
    void setChatLiveActionVisible(bool visible);

signals:
    void sendRequested(const QString &text);
    /** Delivery or forwarded text goes to the debug window instead of the chat. */
    void forwardedContext(QString title, QString text);
    void stopRequested();
    void workerInterruptRequested();
    void reportToParentRequested();
    void compactRequested();
    void permissionAnswered(bool approved, bool always, const QString &comment);
    void consoleInputAnswered(const QString &line, bool sent);
    void continuationAnswered(bool retry);
    void interruptionAnswered(bool continueWork);
    void subtreeBudgetAnswered(bool granted);
    void messageLinkActivated(const QUrl &url);

public slots:
    void retranslateUi();
    void sltBusyChanged(bool busy);
    void sltCompactingChanged(bool compacting);
    /** Bubble with the tool call counters (#7.DEBUG.tool.statistic). */
    void showToolStatistics(const QString &text);

protected:
    virtual bool eventFilter(QObject *watched, QEvent *event);
    virtual void resizeEvent(QResizeEvent *event);

private slots:
    void sltSend();
    void sltUserMessage(const QString &text);
    void sltAssistantMessage(const QString &text);
    void sltReportMessage(const QString &text);
    void sltAssistantRetracted(const QString &text);
    void sltToolCallStarted(const QString &name, const QString &arguments,
                            const QString &forUser);
    void sltToolCallFinished(const QString &name, const QString &result, bool ok);
    void sltNotice(const QString &text);
    void sltForwardedContext(const QString &text);
    void sltFailed(const QString &error);
    void sltScrollToBottom();
    void sltScrollRangeChanged(int min, int max);
    void sltScrollValueChanged(int value);
    void sltPermissionApprove();
    void sltPermissionAlways();
    void sltPermissionReject();
    void sltAutoApproveToggled(bool checked);
    void sltDisplayOptionsChanged();
    void sltToolBudgetExhausted(int chunk);
    void sltInterruptionQuestion(const QString &reason);
    void sltActivityTick();

protected:
    QWidget *addBubble(QString title, QString sourceText, QString preview, QString objectName,
                       bool alignRight, bool collapsed, QString authorKey = QString(),
                       QString imageBase = QString());
    QWidget *addPlainBubble(QString title, QString text, QString objectName, bool alignRight,
                            bool forceCollapsed = false, bool forceExpanded = false,
                            QString authorKey = QString());
    void removeBubble(QWidget *bubble);
    void scheduleScrollToBottom();
    bool isNearBottom() const;
    bool isRestoring() const { return _restoring; }
    void setPinBottom(bool pin) { _pinBottom = pin; }
    bool pinBottom() const { return _pinBottom; }
    QWidget *messagesHost() const { return _messagesHost; }
    QVBoxLayout *messagesLayout() const { return _messagesLayout; }
    void ensureLiveActionAtEnd();
    void applyChatLiveActionStyle();
    /** Keep every bubble within the current width of the feed viewport. */
    void applyBubbleWidthLimit();

private:
    void recordDisplay(QString kind, QString title, QString text,
                       QString authorKey = QString());
    void replayDisplayItem(const ChatDisplayItem &item, bool forceCollapsed);
    /** Consecutive function calls share one collapsed card. */
    void appendServiceToolCall(const QString &kind, const QString &body);
    ChatMessageFrame *lastMessageFrame() const;
    QList<ChatDisplayItem> coalesceFeed(const QList<ChatDisplayItem> &items) const;
    void trimOldBubbles();
    void setActivity(QString text);
    void refreshActivity();
    QString userAuthorLabel() const;
    QString assistantAuthorLabel() const;
    /** Bubble title from a stable kind, so a language change can rebuild it. */
    QString titleForKind(const QString &kind) const;
    /** Normalize the kind of old feed records to a stable code. */
    QString normalizeDisplayKind(const ChatDisplayItem &item) const;
    void refreshDisplayTitles();

    Agent          *_agent;
    QLabel         *_liveActionLine;
    /** The mark and the activity text share one row at the end of the chat. */
    QWidget        *_liveActionRow;
    LogoActivity   *_activityMark;
    QTimer         *_activityTimer;
    QElapsedTimer   _activityClock;
    QString         _activityText;
    QString         _externalActivity;
    QString         _shownActivity;
    QString         _userAuthor;
    QString         _assistantAuthor;
    QScrollArea    *_scroll;
    QWidget        *_messagesHost;
    QVBoxLayout    *_messagesLayout;
    QPlainTextEdit *_input;
    QPushButton    *_sendButton;
    QCheckBox      *_autoApproveBox;
    QPushButton    *_stopButton;
    QPushButton    *_reportButton;
    QWidget        *_reportHost;
    QWidget        *_inputHost;
    QWidget        *_permissionHost;
    QLabel         *_permissionLabel;
    QLineEdit      *_consoleEdit;
    QPushButton    *_approveButton;
    QPushButton    *_alwaysButton;
    QPushButton    *_rejectButton;
    int             _promptMode;
    bool            _pinBottom;
    bool            _reportShown;
    bool            _inReportDelivery = false;
    QString         _pendingToolName;
    QString         _pendingToolArgs;
    QString         _pendingForUser;
    QList<ChatDisplayItem> _displayLog;
    bool            _restoring;
    bool            _userInputEnabled;
    bool            _scrollScheduled;
    bool            _adjustingScroll;
    bool            _scrollRetried;
};

#endif // CONVERSATIONWIDGET_H

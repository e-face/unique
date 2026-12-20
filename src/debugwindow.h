#ifndef DEBUGWINDOW_H
#define DEBUGWINDOW_H

#include <QList>
#include <QString>
#include <QWidget>

class QCheckBox;
class QCloseEvent;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class Worker;
class WorkerManager;

/**
 * @brief A non-modal debug window: the display switches, the worker prefix and
 *        the journal of the shown requests and responses.
 *
 * Opened by the hidden user request #7.DEBUG.window, which never reaches the model.
 * The window is created once, hidden on close and raised again on a repeated command.
 * Four switches pick what the text field shows: the requests of the workers, the
 * responses of the workers, the requests of the autocomplete and its responses.
 * Forwarded context and the worker prefix are shown whatever the switches say.
 */
class DebugWindow : public QWidget
{
    Q_OBJECT

public:
    /** Kind of a journal entry: it picks the switch that shows it. */
    enum InspectKind
    {
        WorkerRequest = 0,
        WorkerResponse,
        ForwardedContext,
        AutoRequest,
        AutoResponse,
        PrefixEntry
    };

    explicit DebugWindow(WorkerManager *manager, QWidget *parent = 0);

    /** The switches, used by MainWindow: worker requests and worker responses. */
    QCheckBox *requestsCheck() const { return _requestsCheck; }
    QCheckBox *responsesCheck() const { return _responsesCheck; }
    QCheckBox *autoRequestsCheck() const { return _autoRequestsCheck; }
    QCheckBox *autoResponsesCheck() const { return _autoResponsesCheck; }
    /** The "Clear" button: empties the field and the journal behind it. */
    QPushButton *clearButton() const { return _clearButton; }

    /** Adds one request or response to the journal and shows it when its switch is on. */
    void showInspect(const QString &title, const QString &text, int kind = WorkerRequest);

    /** Row of the worker list: the name of the worker first, then its task and id. */
    static QString workerLabel(const QString &name, const QString &task, const QString &id);

signals:
    /** The user pressed "Continue": a pending wait ends. */
    void continuePressed();
    /** The window was closed while a wait was pending. */
    void waitingCancelled();

public:
    void closeEvent(QCloseEvent *event);

    void refreshWorkers();
    /** Reapply the application palette: the window must follow a theme change. */
    void applyTheme();

private slots:
    void sltShowPrefix();
    void sltChecksToggled();
    void sltClearJournal();

private:
    struct InspectEntry
    {
        int     kind;
        QString title;
        QString text;
    };

    Worker *selectedWorker() const;
    /** True when the switch of that kind is on (forwarded context and prefix: always). */
    bool kindShown(int kind) const;
    /** Fills the text field from the journal, keeping only the kinds switched on. */
    void rebuildView();
    void appendEntry(int kind, const QString &title, const QString &text);

    WorkerManager  *_manager;
    QCheckBox      *_forwardedCheck;
    QCheckBox      *_requestsCheck;
    QCheckBox      *_responsesCheck;
    QCheckBox      *_autoRequestsCheck;
    QCheckBox      *_autoResponsesCheck;
    QComboBox      *_workersBox;
    QPushButton    *_showButton;
    QLabel         *_lengthLabel;
    QPlainTextEdit *_prefixView;
    QPushButton    *_clearButton;
    QCheckBox      *_confirmCheck;
    QPushButton    *_continueButton;
    bool            _waiting;
    QList<InspectEntry> _entries;
};

#endif // DEBUGWINDOW_H

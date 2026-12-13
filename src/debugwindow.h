#ifndef DEBUGWINDOW_H
#define DEBUGWINDOW_H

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
 * @brief A non-modal debug window: the two display switches and the worker prefix.
 *
 * Opened by the hidden user request #7.DEBUG.window, which never reaches the model.
 * The window is created once, hidden on close and raised again on a repeated command.
 */
class DebugWindow : public QWidget
{
    Q_OBJECT

public:
    explicit DebugWindow(WorkerManager *manager, QWidget *parent = 0);

    /** The "view requests and responses" switch, used by MainWindow as before. */
    QCheckBox *inspectCheck() const { return _inspectCheck; }

    /** Show one request or response here instead of a modal dialog. */
    void showInspect(const QString &title, const QString &text);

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


private:
    Worker *selectedWorker() const;

    WorkerManager  *_manager;
    QCheckBox      *_forwardedCheck;
    QCheckBox      *_inspectCheck;
    QComboBox      *_workersBox;
    QPushButton    *_showButton;
    QLabel         *_lengthLabel;
    QPlainTextEdit *_prefixView;
    QCheckBox      *_confirmCheck;
    QPushButton    *_continueButton;
    bool            _waiting;
};

#endif // DEBUGWINDOW_H

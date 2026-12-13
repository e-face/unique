#include "debugwindow.h"
//----------------------------------------------
#include "appsettings.h"
#include "agent.h"
#include "chatsession.h"
#include "worker.h"
#include "workermanager.h"
//----------------------------------------------
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QEventLoop>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QTimer>
#include <QVBoxLayout>

//----------------------------------------------

DebugWindow::DebugWindow(WorkerManager *manager, QWidget *parent)
    : QWidget(parent, Qt::Window)
    , _manager(manager)
    , _forwardedCheck(0)
    , _inspectCheck(0)
    , _workersBox(0)
    , _showButton(0)
    , _lengthLabel(0)
    , _prefixView(0)
    , _confirmCheck(0)
    , _continueButton(0)
    , _waiting(false)
{
    setWindowTitle(tr("Debug window"));
    resize(760, 560);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(8);

    _forwardedCheck = new QCheckBox(tr("Show forwarded context between workers"), this);
    _forwardedCheck->setChecked(AppSettings::instance()->showForwardedContext());
    connect(_forwardedCheck, SIGNAL(toggled(bool)),
            AppSettings::instance(), SLOT(setShowForwardedContext(bool)));
    root->addWidget(_forwardedCheck);

    _inspectCheck = new QCheckBox(tr("View requests and responses"), this);
    root->addWidget(_inspectCheck);

    QHBoxLayout *row = new QHBoxLayout();
    row->setSpacing(8);
    QLabel *workerLabel = new QLabel(tr("Worker"), this);
    row->addWidget(workerLabel);
    _workersBox = new QComboBox(this);
    _workersBox->setMinimumWidth(260);
    row->addWidget(_workersBox, 1);
    _showButton = new QPushButton(tr("Show prefix"), this);
    connect(_showButton, SIGNAL(clicked()), this, SLOT(sltShowPrefix()));
    row->addWidget(_showButton);
    root->addLayout(row);

    _lengthLabel = new QLabel(QString::fromUtf8("0"), this);
    QLabel *prefixLabel = new QLabel(tr("Worker prefix"), this);
    QHBoxLayout *caption = new QHBoxLayout();
    caption->setSpacing(8);
    caption->addWidget(prefixLabel);
    caption->addWidget(_lengthLabel);
    caption->addStretch(1);
    root->addLayout(caption);

    _prefixView = new QPlainTextEdit(this);
    _prefixView->setReadOnly(true);
    _prefixView->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    root->addWidget(_prefixView, 1);

    _confirmCheck = new QCheckBox(tr("Confirm continuation of work"), this);
    _confirmCheck->setChecked(
        QSettings().value(QString::fromUtf8("ui/inspectConfirm"), false).toBool());
    connect(_confirmCheck, &QCheckBox::toggled, this, [](bool on) {
        QSettings().setValue(QString::fromUtf8("ui/inspectConfirm"), on);
    });
    root->addWidget(_confirmCheck);

    _continueButton = new QPushButton(tr("Continue"), this);
    _continueButton->setEnabled(false);
    connect(_continueButton, SIGNAL(clicked()), this, SIGNAL(continuePressed()));
    QHBoxLayout *bottom = new QHBoxLayout();
    bottom->setSpacing(8);
    bottom->addStretch(1);
    bottom->addWidget(_continueButton);
    root->addLayout(bottom);

    refreshWorkers();
    applyTheme();
}

//----------------------------------------------

void DebugWindow::applyTheme()
{
    AppSettings *settings = AppSettings::instance();
    const QString windowBg = settings->windowColor().name();
    const QString panelBg = settings->panelColor().name();
    const QString inputBg = settings->inputColor().name();
    const QString textFg = settings->textColor().name();
    const QString borderFg = settings->borderColor().name();
    const QString accent = settings->accentColor().name();
    setStyleSheet(QString::fromUtf8(
        "QWidget { background: %1; color: %4; }"
        "QLabel { background: transparent; color: %4; }"
        "QCheckBox { background: transparent; color: %4; }"
        "QComboBox { background: %3; color: %4; border: 1px solid %5;"
        " border-radius: 4px; padding: 3px 6px; }"
        "QComboBox QAbstractItemView { background: %3; color: %4;"
        " selection-background-color: %6; selection-color: %4; }"
        "QPushButton { background: %2; color: %4; border: 1px solid %5;"
        " border-radius: 4px; padding: 4px 12px; }"
        "QPushButton:hover { border: 1px solid %6; }"
        "QPushButton:pressed { background: %3; }"
        "QPlainTextEdit { background: %3; color: %4; border: 1px solid %5;"
        " border-radius: 4px; }")
                      .arg(windowBg, panelBg, inputBg, textFg, borderFg, accent));
}

//----------------------------------------------

void DebugWindow::showInspect(const QString &title, const QString &text)
{
    if (!_prefixView)
        return;
    refreshWorkers();
    const QString body = QString::fromUtf8("=== %1 ===").arg(title)
        + QString::fromUtf8("\n\n") + text;
    _prefixView->setPlainText(body);
    _lengthLabel->setText(QString::number(body.size()));
    show();
    raise();
    activateWindow();
    // Without the switch the text is just shown: nothing waits and the button stays off.
    if (!_confirmCheck || !_confirmCheck->isChecked())
        return;
    // With the switch the agent waits for the button, but never forever: a closed
    // window, a stopped worker or the safety timer all end the wait.
    _waiting = true;
    _continueButton->setEnabled(true);
    QEventLoop loop;
    QTimer safety;
    safety.setSingleShot(true);
    connect(&safety, SIGNAL(timeout()), &loop, SLOT(quit()));
    connect(this, SIGNAL(continuePressed()), &loop, SLOT(quit()));
    connect(this, SIGNAL(waitingCancelled()), &loop, SLOT(quit()));
    safety.start(60000);
    loop.exec();
    _waiting = false;
    _continueButton->setEnabled(false);
}

//----------------------------------------------

void DebugWindow::closeEvent(QCloseEvent *event)
{
    // A pending wait must end here, otherwise a closed window would freeze the agent.
    if (_waiting)
        emit waitingCancelled();
    QWidget::closeEvent(event);
}

//----------------------------------------------

void DebugWindow::refreshWorkers()
{
    if (!_workersBox)
        return;
    const QString previous = _workersBox->currentData().toString();
    _workersBox->clear();
    if (!_manager)
        return;
    // The root comes first: its prefix is the one asked for most often.
    QList<Worker *> order = _manager->roots();
    foreach (Worker *worker, _manager->workers())
    {
        if (!worker || order.contains(worker))
            continue;
        order.append(worker);
    }
    foreach (Worker *worker, order)
    {
        if (!worker)
            continue;
        _workersBox->addItem(QString::fromUtf8("%1 (%2)")
                                 .arg(worker->title(), worker->id()), worker->id());
    }
    if (!previous.isEmpty())
    {
        const int index = _workersBox->findData(previous);
        if (index >= 0)
            _workersBox->setCurrentIndex(index);
    }
}

//----------------------------------------------

Worker *DebugWindow::selectedWorker() const
{
    if (!_manager || !_workersBox)
        return 0;
    const QString id = _workersBox->currentData().toString();
    if (id.isEmpty())
        return 0;
    return _manager->workerById(id);
}

//----------------------------------------------

void DebugWindow::sltShowPrefix()
{
    if (!_prefixView)
        return;
    refreshWorkers();
    Worker *worker = selectedWorker();
    if (!worker)
    {
        _prefixView->setPlainText(QString());
        _lengthLabel->setText(QString::fromUtf8("0"));
        return;
    }
    // The window shows the whole first request: the system prompt of the agent, the
    // worker prefix and the task, each under its own caption.
    QStringList parts;
    Agent *agent = (worker->session() ? worker->session()->agent() : 0);
    parts.append(QString::fromUtf8("=== %1 ===").arg(tr("System prompt")));
    if (agent)
    {
        const QString system = agent->requestSystemPromptText();
        parts.append(system.trimmed().isEmpty()
                          ? tr("The agent has no system prompt yet.")
                          : system);
    }
    else
    {
        parts.append(tr("The agent is not created yet; the system prompt is not available."));
    }
    parts.append(QString::fromUtf8("=== %1 ===").arg(tr("Worker prefix")));
    const QString prefix = worker->composeStartPrefix();
    parts.append(prefix.trimmed().isEmpty() ? tr("The worker prefix is empty.") : prefix);
    const QString text = parts.join(QString::fromUtf8("\n\n"));
    _prefixView->setPlainText(text);
    _lengthLabel->setText(QString::number(text.size()));
}

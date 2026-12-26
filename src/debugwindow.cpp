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
#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QComboBox>
#include <QPalette>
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
    , _requestsCheck(0)
    , _responsesCheck(0)
    , _autoRequestsCheck(0)
    , _autoResponsesCheck(0)
    , _workersBox(0)
    , _showButton(0)
    , _lengthLabel(0)
    , _prefixView(0)
    , _clearButton(0)
    , _confirmCheck(0)
    , _continueButton(0)
    , _waiting(false)
{
    setWindowTitle(tr("Debug window"));
    resize(760, 560);
    // The window only shows what the workers send: it must never take the keyboard
    // focus from the request field of the main window. The attribute alone shows
    // it without activation; the window stays an ordinary Qt::Window (no custom
    // flags), so WindowChrome gives it the usual Unique title bar. Qt::Tool is
    // NOT set: the chrome is skipped for tool windows and the native Windows
    // frame came back. A click on the window still gives it the focus.
    setAttribute(Qt::WA_ShowWithoutActivating, true);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(8);

    _forwardedCheck = new QCheckBox(tr("Show forwarded context between workers"), this);
    _forwardedCheck->setChecked(AppSettings::instance()->showForwardedContext());
    connect(_forwardedCheck, SIGNAL(toggled(bool)),
            AppSettings::instance(), SLOT(setShowForwardedContext(bool)));
    root->addWidget(_forwardedCheck);

    // The worker part: requests (what is sent to the model, the prefix included)
    // and responses (the answers of the model), each with its own switch.
    _requestsCheck = new QCheckBox(tr("View worker requests"), this);
    connect(_requestsCheck, SIGNAL(toggled(bool)), this, SLOT(sltChecksToggled()));
    root->addWidget(_requestsCheck);

    _responsesCheck = new QCheckBox(tr("View worker responses"), this);
    connect(_responsesCheck, SIGNAL(toggled(bool)), this, SLOT(sltChecksToggled()));
    root->addWidget(_responsesCheck);

    // The autocomplete part: its own requests and answers, kept in the same
    // journal with their own captions.
    _autoRequestsCheck = new QCheckBox(tr("View autocomplete requests"), this);
    _autoRequestsCheck->setChecked(AppSettings::instance()->inspectAutoRequests());
    connect(_autoRequestsCheck, SIGNAL(toggled(bool)),
            AppSettings::instance(), SLOT(setInspectAutoRequests(bool)));
    connect(_autoRequestsCheck, SIGNAL(toggled(bool)), this, SLOT(sltChecksToggled()));
    root->addWidget(_autoRequestsCheck);

    _autoResponsesCheck = new QCheckBox(tr("View autocomplete responses"), this);
    _autoResponsesCheck->setChecked(AppSettings::instance()->inspectAutoResponses());
    connect(_autoResponsesCheck, SIGNAL(toggled(bool)),
            AppSettings::instance(), SLOT(setInspectAutoResponses(bool)));
    connect(_autoResponsesCheck, SIGNAL(toggled(bool)), this, SLOT(sltChecksToggled()));
    root->addWidget(_autoResponsesCheck);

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
    // Empties the text field and the journal behind it: old entries must not
    // come back when a switch is toggled.
    _clearButton = new QPushButton(tr("Clear"), this);
    connect(_clearButton, SIGNAL(clicked()), this, SLOT(sltClearJournal()));
    caption->addWidget(_clearButton);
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

    _continueButton = new QPushButton(tr("Continue"), this);
    _continueButton->setEnabled(false);
    connect(_continueButton, SIGNAL(clicked()), this, SIGNAL(continuePressed()));
    // One row: the checkbox on the left, the button on the right, both centred
    // vertically. The stretch between them keeps the button at the right edge.
    QHBoxLayout *bottom = new QHBoxLayout();
    bottom->setSpacing(8);
    bottom->addWidget(_confirmCheck, 0, Qt::AlignVCenter);
    bottom->addStretch(1);
    bottom->addWidget(_continueButton, 0, Qt::AlignVCenter);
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
    const bool lightTheme = settings->isLightTheme();
    const QString comboSelection = lightTheme
        ? QString::fromUtf8("selection-background-color: %1; selection-color: %2;")
              .arg(settings->selectionColor().name(),
                   settings->selectionTextColor().name())
        : QString::fromUtf8("selection-background-color: %1; selection-color: %2;")
              .arg(accent, textFg);
    setStyleSheet(QString::fromUtf8(
        "QWidget { background: %1; color: %4; }"
        "QLabel { background: transparent; color: %4; }"
        "QCheckBox { background: transparent; color: %4; }"
        "QComboBox { background: %3; color: %4; border: 1px solid %5;"
        " border-radius: 4px; padding: 3px 6px; }"
        "QComboBox QAbstractItemView { background: %3; color: %4;"
        " %COMBOSEL% }"
        "QPushButton { background: %2; color: %4; border: 1px solid %5;"
        " border-radius: 4px; padding: 4px 12px; }"
        "QPushButton:hover { border: 1px solid %6; }"
        "QPushButton:pressed { background: %3; }"
        "QPlainTextEdit { background: %3; color: %4; border: 1px solid %5;"
        " border-radius: 4px; }")
                      .arg(windowBg, panelBg, inputBg, textFg, borderFg, accent)
                      .replace(QString::fromUtf8("%COMBOSEL%"), comboSelection));

    const QColor selBg = settings->selectionColor();
    const QColor selText = settings->selectionTextColor();
    QWidget *selectionWidgets[2] = { _workersBox, _prefixView };
    for (int i = 0; i < 2; ++i)
    {
        QWidget *widget = selectionWidgets[i];
        if (!widget)
            continue;
        QPalette palette = widget->palette();
        palette.setColor(QPalette::Highlight, selBg);
        palette.setColor(QPalette::HighlightedText, selText);
        palette.setColor(QPalette::Inactive, QPalette::Highlight, selBg);
        palette.setColor(QPalette::Inactive, QPalette::HighlightedText, selText);
        widget->setPalette(palette);
        if (QAbstractScrollArea *area = qobject_cast<QAbstractScrollArea *>(widget))
        {
            if (area->viewport())
                area->viewport()->setPalette(palette);
        }
    }
    if (_workersBox && _workersBox->view())
    {
        QAbstractItemView *view = _workersBox->view();
        QPalette viewPalette = view->palette();
        viewPalette.setColor(QPalette::Highlight, selBg);
        viewPalette.setColor(QPalette::HighlightedText, selText);
        viewPalette.setColor(QPalette::Inactive, QPalette::Highlight, selBg);
        viewPalette.setColor(QPalette::Inactive, QPalette::HighlightedText, selText);
        view->setPalette(viewPalette);
        if (view->viewport())
            view->viewport()->setPalette(viewPalette);
    }
}

//----------------------------------------------

// The journal keeps the last entries only: the window is a look at the recent
// exchange with the models, not an endless log (the big texts are requests).
static const int kMaxInspectEntries = 60;
static const int kMaxInspectChars = 300000;

bool DebugWindow::kindShown(int kind) const
{
    switch (kind)
    {
    case WorkerRequest:
        return _requestsCheck && _requestsCheck->isChecked();
    case WorkerResponse:
        return _responsesCheck && _responsesCheck->isChecked();
    case AutoRequest:
        return _autoRequestsCheck && _autoRequestsCheck->isChecked();
    case AutoResponse:
        return _autoResponsesCheck && _autoResponsesCheck->isChecked();
    default:
        // Forwarded context between workers and the worker prefix: always shown,
        // they have their own switch (the forwarded one) or are asked directly.
        return true;
    }
}

void DebugWindow::sltChecksToggled()
{
    rebuildView();
}

//----------------------------------------------

void DebugWindow::sltClearJournal()
{
    // Both the text field and the journal behind it: nothing comes back when a
    // switch changes. The switches themselves stay as they are.
    _entries.clear();
    rebuildView();
}

void DebugWindow::appendEntry(int kind, const QString &title, const QString &text)
{
    InspectEntry entry;
    entry.kind = kind;
    entry.title = title;
    entry.text = text;
    _entries.append(entry);
    while (_entries.size() > kMaxInspectEntries)
        _entries.removeFirst();
    int total = 0;
    for (int i = 0; i < _entries.size(); ++i)
        total += _entries.at(i).title.size() + _entries.at(i).text.size();
    while (total > kMaxInspectChars && _entries.size() > 1)
    {
        total -= _entries.first().title.size() + _entries.first().text.size();
        _entries.removeFirst();
    }
}

void DebugWindow::rebuildView()
{
    if (!_prefixView)
        return;
    QStringList blocks;
    for (int i = 0; i < _entries.size(); ++i)
    {
        const InspectEntry &entry = _entries.at(i);
        if (!kindShown(entry.kind))
            continue;
        blocks.append(QString::fromUtf8("=== %1 ===").arg(entry.title)
                      + QString::fromUtf8("\n\n") + entry.text);
    }
    const QString body = blocks.join(QString::fromUtf8("\n\n"));
    _prefixView->setPlainText(body);
    _lengthLabel->setText(QString::number(body.size()));
}

//----------------------------------------------

void DebugWindow::showInspect(const QString &title, const QString &text, int kind)
{
    if (!_prefixView)
        return;
    refreshWorkers();
    // A kind switched off is dropped at once: the agent does not even build its
    // text then, and nothing of it must stay in the journal.
    if (!kindShown(kind))
        return;
    appendEntry(kind, title, text);
    rebuildView();
    // Shown without activation when it was hidden; an already open window only
    // gets the new text. Never raise()/activateWindow() here: the user is typing.
    if (!isVisible())
        show();
    // The autocomplete never waits for a human: that would hang the typing.
    if (kind == AutoRequest || kind == AutoResponse)
        return;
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

QString DebugWindow::workerLabel(const QString &name, const QString &task, const QString &id)
{
    const QString cleanName = name.trimmed();
    if (!cleanName.isEmpty() && !task.isEmpty())
        return QString::fromUtf8("%1 — %2 (%3)").arg(cleanName, task, id);
    if (!cleanName.isEmpty())
        return QString::fromUtf8("%1 (%2)").arg(cleanName, id);
    if (!task.isEmpty())
        return QString::fromUtf8("%1 (%2)").arg(task, id);
    return id;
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
        // The name of the worker comes first; the task title and the id follow.
        _workersBox->addItem(workerLabel(worker->personName(), worker->title(), worker->id()),
                             worker->id());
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
    appendEntry(PrefixEntry, tr("Worker prefix"), text);
    rebuildView();
}

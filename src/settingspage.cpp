#include "settingspage.h"
//----------------------------------------------
#include "applocale.h"
#include "appsettings.h"
#include "modelprofilepresets.h"
#include "openaicompatibleclient.h"
#include "toolcatalog.h"
#include "workermanager.h"
#include "workertypes.h"
//----------------------------------------------
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QItemSelectionModel>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QMessageBox>
#include <QTextEdit>
#include <QVariant>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

//----------------------------------------------

static void setFormLabelText(QFormLayout *form, QWidget *field, const QString &text)
{
    if (!form || !field)
        return;
    QWidget *w = form->labelForField(field);
    if (QLabel *lab = qobject_cast<QLabel *>(w))
        lab->setText(text);
}

//----------------------------------------------

static void fillProfileCombo(QComboBox *combo, const QString &selectId)
{
    if (!combo)
        return;
    const QSignalBlocker blocker(combo);
    combo->clear();
    foreach (const LlmProfile &profile, AppSettings::instance()->profiles())
    {
        QString title = profile.name.trimmed();
        if (title.isEmpty())
            title = profile.id;
        const QString purpose = profile.purpose.trimmed().simplified();
        if (!purpose.isEmpty())
        {
            QString shortPurpose = purpose;
            if (shortPurpose.size() > 48)
                shortPurpose = shortPurpose.left(45) + QString::fromUtf8("...");
            title += QString::fromUtf8(" — ") + shortPurpose;
        }
        combo->addItem(title, profile.id);
    }
    int index = combo->findData(selectId);
    if (index < 0)
        index = 0;
    if (combo->count() > 0)
        combo->setCurrentIndex(index);
}

//----------------------------------------------

static void restoreListSelection(QListWidget *list, const QStringList &ids)
{
    if (!list)
        return;
    QListWidgetItem *first = 0;
    for (int i = 0; i < list->count(); ++i)
    {
        QListWidgetItem *item = list->item(i);
        const bool on = ids.contains(item->data(Qt::UserRole).toString());
        item->setSelected(on);
        if (on && !first)
            first = item;
    }
    if (first)
        list->setCurrentItem(first, QItemSelectionModel::NoUpdate);
    else if (list->count() > 0)
    {
        list->item(0)->setSelected(true);
        list->setCurrentItem(list->item(0), QItemSelectionModel::NoUpdate);
    }
}

//----------------------------------------------

static void selectOnlyId(QListWidget *list, const QString &id)
{
    if (!list)
        return;
    const QSignalBlocker blocker(list);
    list->clearSelection();
    for (int i = 0; i < list->count(); ++i)
    {
        QListWidgetItem *item = list->item(i);
        if (item->data(Qt::UserRole).toString() != id)
            continue;
        item->setSelected(true);
        list->setCurrentItem(item, QItemSelectionModel::NoUpdate);
        list->scrollToItem(item);
        break;
    }
}

//----------------------------------------------

SettingsPage::SettingsPage(SettingsKind kind, QWidget *parent)
    : QScrollArea(parent)
    , _kind(kind)
    , _workers(0)
    , _viewBox(0)
    , _contextBox(0)
    , _apiBox(0)
    , _workersBox(0)
    , _projectBox(0)
    , _securityBox(0)
    , _appearanceBox(0)
    , _languageGroup(0)
    , _languageCombo(0)
    , _modelLanguageCombo(0)
    , _permissionsHeadingLabel(0)
    , _profileForm(0)
    , _presetForm(0)
    , _rootForm(0)
    , _limitsForm(0)
    , _appearanceForm(0)
    , _languageForm(0)
    , _revokeButton(0)
    , _applyAppearanceButton(0)
    , _profileList(0)
    , _profileNameEdit(0)
    , _profileUrlEdit(0)
    , _profileModelEdit(0)
    , _profileTokenEdit(0)
    , _profileModalityCombo(0)
    , _profilePurposeEdit(0)
    , _profileBalanceUrlEdit(0)
    , _profileBalancePathEdit(0)
    , _profileToolIterSpin(0)
    , _profileCapSpin(0)
    , _profileCapHint(0)
    , _profileCapModelButton(0)
    , _addProfileButton(0)
    , _copyProfileButton(0)
    , _editProfileButton(0)
    , _removeProfileButton(0)
    , _profilePreview(0)
    , _presetList(0)
    , _presetTypeCombo(0)
    , _presetProfileCombo(0)
    , _rootPresetCombo(0)
    , _addPresetButton(0)
    , _copyPresetButton(0)
    , _editPresetButton(0)
    , _removePresetButton(0)
    , _presetPreview(0)
    , _maxDepthSpin(0)
    , _maxConcurrentSpin(0)
    , _llmTimeoutSpin(0)
    , _pendingProfileCapWindow(false)
    , _projectPathLabel(0)
    , _inspectCheck(0)
    , _showForwardedCheck(0)
    , _dropLargeFilesCheck(0)
    , _largeFileKbSpin(0)
    , _contextForm(0)
    , _shellControlCheck(0)
    , _outsideFilesControlCheck(0)
    , _systemSettingsControlCheck(0)
    , _permissionsList(0)
    , _fontSpin(0)
    , _textColorButton(0)
    , _windowColorButton(0)
    , _panelColorButton(0)
    , _accentColorButton(0)
    , _chatUserColorButton(0)
    , _chatAssistantColorButton(0)
    , _chatOtherColorButton(0)
    , _updatingProfiles(false)
    , _updatingPresets(false)
    , _presetsReloadTimer(0)
    , _mcpBox(0)
    , _mcpList(0)
    , _mcpAddButton(0)
    , _mcpEditButton(0)
    , _mcpRemoveButton(0)
    , _mcpRefreshButton(0)
{
    setWidgetResizable(true);
    setFrameShape(QFrame::NoFrame);
    setObjectName(QString::fromUtf8("settingsPage"));

    QWidget *host = new QWidget(this);
    host->setObjectName(QString::fromUtf8("settingsHost"));
    host->setAttribute(Qt::WA_StyledBackground, true);
    QVBoxLayout *root = new QVBoxLayout(host);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);
    if (_kind == SettingsKindDefaults)
        root->addWidget(buildLanguageBox());
    if (_kind == SettingsKindDefaults)
        root->addWidget(buildMcpBox());
    if (_kind == SettingsKindDefaults)
        root->addWidget(buildApiBox());
    root->addWidget(buildWorkersBox());
    if (_kind == SettingsKindProject)
        root->addWidget(buildProjectBox());
    else
    {
        _viewBox = new QGroupBox(tr("Display"), this);
        _showForwardedCheck = new QCheckBox(
            tr("Show forwarded context between workers"), _viewBox);
        _showForwardedCheck->setToolTip(
            tr("Child worker reports and other forwarded context "
               "in worker chats and in the log. Does not affect model history."));
        _inspectCheck = new QCheckBox(tr("View requests and responses"), _viewBox);
        _inspectCheck->setToolTip(tr("Every text request and every model response "
                                     "is shown in a modal window. While the window is open, "
                                     "no data is sent to the model."));
        QVBoxLayout *viewLay = new QVBoxLayout(_viewBox);
        viewLay->addWidget(_showForwardedCheck);
        viewLay->addWidget(_inspectCheck);
        root->addWidget(_viewBox);
        connect(_showForwardedCheck, SIGNAL(toggled(bool)),
                this, SLOT(sltShowForwardedToggled(bool)));

        _contextBox = new QGroupBox(tr("Context"), this);
        _dropLargeFilesCheck = new QCheckBox(
            tr("Drop large files from context"), _contextBox);
        _dropLargeFilesCheck->setToolTip(
            tr("The file body is dropped only when the model asks for FILE_DROP "
               "and it is not below the threshold. Small files stay."));
        _largeFileKbSpin = new QSpinBox(_contextBox);
        _largeFileKbSpin->setRange(1, 4096);
        _largeFileKbSpin->setSuffix(tr(" KB"));
        _largeFileKbSpin->setToolTip(
            tr("File body size in context. Smaller fragments are not dropped."));
        _contextForm = new QFormLayout();
        _contextForm->setContentsMargins(0, 0, 0, 0);
        _contextForm->addRow(tr("Size threshold:"), _largeFileKbSpin);
        QVBoxLayout *contextLay = new QVBoxLayout(_contextBox);
        contextLay->addWidget(_dropLargeFilesCheck);
        contextLay->addLayout(_contextForm);
        root->addWidget(_contextBox);
        connect(_dropLargeFilesCheck, SIGNAL(toggled(bool)),
                this, SLOT(sltDropLargeFilesToggled(bool)));
        connect(_largeFileKbSpin, SIGNAL(valueChanged(int)),
                this, SLOT(sltLargeFileKbChanged(int)));
    }
    root->addWidget(buildSecurityBox());
    if (_kind == SettingsKindDefaults)
        root->addWidget(buildAppearanceBox());
    root->addStretch(1);
    setWidget(host);
    reloadAll();

    AppSettings *settings = AppSettings::instance();
    connect(settings, &AppSettings::alwaysCommandsChanged,
            this, &SettingsPage::refreshPermissionsList);
    connect(settings, &AppSettings::controlFlagsChanged,
            this, &SettingsPage::loadControlFlags);
    connect(settings, SIGNAL(projectSettingsChanged()),
            this, SLOT(sltProjectSettingsChanged()));
    // Do not touch profilesChanged: editing a URL or a token must not rebuild the lists.
    connect(settings, SIGNAL(workerPresetsChanged()), this, SLOT(scheduleLoadPresets()));
    connect(OpenAiCompatibleClient::catalogHub(), SIGNAL(contextWindowChanged()),
            this, SLOT(sltCatalogWindowsUpdated()));
    connect(AppLocale::instance(), SIGNAL(languageChanged(QString)),
            this, SLOT(retranslateUi()));
    requestContextCatalogs();
}

//----------------------------------------------

SettingsKind SettingsPage::kind() const
{
    return _kind;
}

//----------------------------------------------

void SettingsPage::setWorkerManager(WorkerManager *manager)
{
    _workers = manager;
}

//----------------------------------------------

void SettingsPage::reloadAll()
{
    const bool ready = (_kind == SettingsKindDefaults)
                       || AppSettings::instance()->hasProjectSettings();
    foreach (QGroupBox *box, findChildren<QGroupBox *>())
    {
        if (box->objectName() != QString::fromUtf8("projectBox"))
            box->setEnabled(ready);
    }
    loadAppearance();
    loadControlFlags();
    refreshPermissionsList();
    loadProfiles();
    loadWorkerLimits();
    if (_showForwardedCheck)
    {
        const QSignalBlocker blocker(_showForwardedCheck);
        _showForwardedCheck->setChecked(AppSettings::instance()->showForwardedContext());
    }
    if (_dropLargeFilesCheck)
    {
        const QSignalBlocker blocker(_dropLargeFilesCheck);
        _dropLargeFilesCheck->setChecked(AppSettings::instance()->dropLargeContextFiles());
    }
    if (_largeFileKbSpin)
    {
        const QSignalBlocker blocker(_largeFileKbSpin);
        _largeFileKbSpin->setValue(AppSettings::instance()->largeContextFileKb());
        _largeFileKbSpin->setEnabled(AppSettings::instance()->dropLargeContextFiles());
    }
}

//----------------------------------------------

void SettingsPage::sltProjectSettingsChanged()
{
    if (_kind != SettingsKindProject)
        return;
    setProjectPath(AppSettings::instance()->projectRoot());
    reloadAll();
}

//----------------------------------------------

QWidget *SettingsPage::buildLanguageBox()
{
    _languageGroup = new QGroupBox(tr("Language"), this);
    _languageForm = new QFormLayout(_languageGroup);
    _languageCombo = new QComboBox(_languageGroup);
    AppLocale *locale = AppLocale::instance();
    const QStringList codes = locale->availableLanguages();
    foreach (const QString &code, codes)
    {
        if (code != QString::fromUtf8("ru")
            && code != QString::fromUtf8("en")
            && code != QString::fromUtf8("zh"))
            continue;
        _languageCombo->addItem(locale->languageDisplayName(code), code);
    }
    const QString current = AppSettings::instance()->uiLanguage();
    const int idx = _languageCombo->findData(current);
    if (idx >= 0)
        _languageCombo->setCurrentIndex(idx);
    _languageForm->addRow(tr("Interface language"), _languageCombo);
    connect(_languageCombo, SIGNAL(currentIndexChanged(int)),
            this, SLOT(sltLanguageComboChanged(int)));

    // The answer language of the model is independent of the interface: the user
    // can keep a Russian UI and still want English answers.
    _modelLanguageCombo = new QComboBox(_languageGroup);
    const QList<AppSettings::ModelLanguage> languages = AppSettings::modelLanguages();
    for (int i = 0; i < languages.size(); ++i)
        _modelLanguageCombo->addItem(languages.at(i).nativeName, languages.at(i).code);
    const int modelIdx = _modelLanguageCombo->findData(AppSettings::instance()->modelLanguage());
    if (modelIdx >= 0)
        _modelLanguageCombo->setCurrentIndex(modelIdx);
    _languageForm->addRow(tr("Model language"), _modelLanguageCombo);
    connect(_modelLanguageCombo, SIGNAL(currentIndexChanged(int)),
            this, SLOT(sltModelLanguageComboChanged(int)));
    return _languageGroup;
}

//----------------------------------------------

void SettingsPage::sltLanguageComboChanged(int index)
{
    if (!_languageCombo || index < 0)
        return;
    const QString code = _languageCombo->itemData(index).toString();
    if (code.isEmpty())
        return;
    if (code == AppLocale::instance()->language())
        return;
    AppSettings::instance()->setUiLanguage(code);
}

//----------------------------------------------

void SettingsPage::sltModelLanguageComboChanged(int index)
{
    if (!_modelLanguageCombo || index < 0)
        return;
    const QString code = _modelLanguageCombo->itemData(index).toString();
    if (code.isEmpty())
        return;
    AppSettings::instance()->setModelLanguage(code);
}

//----------------------------------------------

void SettingsPage::retranslateUi()
{
    if (_languageGroup)
        _languageGroup->setTitle(tr("Language"));
    if (_languageForm && _languageCombo)
        setFormLabelText(_languageForm, _languageCombo, tr("Interface language"));
    if (_languageForm && _modelLanguageCombo)
        setFormLabelText(_languageForm, _modelLanguageCombo, tr("Model language"));
    if (_languageCombo && _languageGroup)
    {
        const QSignalBlocker blocker(_languageCombo);
        const QString current = AppLocale::instance()->language();
        for (int i = 0; i < _languageCombo->count(); ++i)
        {
            const QString code = _languageCombo->itemData(i).toString();
            Q_UNUSED(code);
            _languageCombo->setItemText(i, AppLocale::instance()->languageDisplayName(
                                            _languageCombo->itemData(i).toString()));
        }
        const int idx = _languageCombo->findData(current);
        if (idx >= 0)
            _languageCombo->setCurrentIndex(idx);
    }

    if (_viewBox)
        _viewBox->setTitle(tr("Display"));
    if (_contextBox)
        _contextBox->setTitle(tr("Context"));
    if (_dropLargeFilesCheck)
    {
        _dropLargeFilesCheck->setText(tr("Drop large files from context"));
        _dropLargeFilesCheck->setToolTip(
            tr("The file body is dropped only when the model asks for FILE_DROP "
               "and it is not below the threshold. Small files stay."));
    }
    if (_largeFileKbSpin)
        _largeFileKbSpin->setSuffix(tr(" KB"));
    if (_contextForm && _largeFileKbSpin)
        setFormLabelText(_contextForm, _largeFileKbSpin, tr("Size threshold:"));
    if (_showForwardedCheck)
    {
        _showForwardedCheck->setText(
            tr("Show forwarded context between workers"));
        _showForwardedCheck->setToolTip(
            tr("Child worker reports and other forwarded context "
               "in worker chats and in the log. Does not affect model history."));
    }
    if (_inspectCheck)
    {
        _inspectCheck->setText(tr("View requests and responses"));
        _inspectCheck->setToolTip(
            tr("Every text request and every model response "
               "is shown in a modal window. While the window is open, "
               "no data is sent to the model."));
    }

    if (_apiBox)
        _apiBox->setTitle(tr("Model profiles"));
    if (_profileNameEdit)
        _profileNameEdit->setPlaceholderText(tr("profile name"));
    if (_profileModelEdit)
        _profileModelEdit->setPlaceholderText(tr("model id"));
    if (_profileTokenEdit)
        _profileTokenEdit->setPlaceholderText(tr("API token"));
    if (_profileBalanceUrlEdit)
        _profileBalanceUrlEdit->setPlaceholderText(
            tr("empty = auto; DeepSeek /user/balance, Qwen /api/v1/quotas"));
    if (_profileBalancePathEdit)
        _profileBalancePathEdit->setPlaceholderText(
            tr("opt. JSON path: data.credits or balance_infos.0.total_balance"));
    if (_addProfileButton)
        _addProfileButton->setText(tr("Add"));
    if (_copyProfileButton)
        _copyProfileButton->setText(tr("Copy"));
    if (_editProfileButton)
        _editProfileButton->setText(tr("Edit"));
    if (_removeProfileButton)
        _removeProfileButton->setText(tr("Delete"));
    if (_profileForm)
    {
        setFormLabelText(_profileForm, _profileNameEdit, tr("Profile name:"));
        setFormLabelText(_profileForm, _profileUrlEdit, tr("API address:"));
        setFormLabelText(_profileForm, _profileModelEdit, tr("Model:"));
        setFormLabelText(_profileForm, _profileTokenEdit, tr("Token:"));
        setFormLabelText(_profileForm, _profileModalityCombo, tr("API task class:"));
        setFormLabelText(_profileForm, _profilePurposeEdit, tr("Model purpose:"));
        setFormLabelText(_profileForm, _profileBalanceUrlEdit, tr("Balance URL:"));
        setFormLabelText(_profileForm, _profileBalancePathEdit, tr("Balance JSON path:"));
    }
    if (_profilePurposeEdit)
        _profilePurposeEdit->setPlaceholderText(
            tr("briefly: what task this model is for, e.g. image generation / segmentation"));
    if (_profileModalityCombo)
    {
        const QSignalBlocker blocker(_profileModalityCombo);
        for (int i = 0; i < _profileModalityCombo->count(); ++i)
        {
            const int kind = _profileModalityCombo->itemData(i).toInt();
            QString text;
            switch (WorkerTaskKind(kind))
            {
            case WorkerTaskKindImageGeneration:
                text = tr("Image generation");
                break;
            case WorkerTaskKindSpeech:
                text = tr("Speech (TTS/STT)");
                break;
            case WorkerTaskKindAudioGeneration:
                text = tr("Audio generation");
                break;
            case WorkerTaskKindVideoGeneration:
                text = tr("Video generation");
                break;
            case WorkerTaskKindEmbedding:
                text = tr("Embeddings");
                break;
            case WorkerTaskKindDecisions:
                text = tr("Decisions");
                break;
            case WorkerTaskKindOther:
                text = tr("Other");
                break;
            case WorkerTaskKindLlm:
            default:
                text = tr("LLM (text / agent)");
                break;
            }
            _profileModalityCombo->setItemText(i, text);
        }
    }

    if (_workersBox)
        _workersBox->setTitle(tr("Workers"));
    if (_addPresetButton)
        _addPresetButton->setText(tr("Add"));
    if (_copyPresetButton)
        _copyPresetButton->setText(tr("Copy"));
    if (_editPresetButton)
        _editPresetButton->setText(tr("Edit"));
    if (_removePresetButton)
        _removePresetButton->setText(tr("Delete"));
    if (_presetForm)
    {
        setFormLabelText(_presetForm, _presetTypeCombo, tr("Worker type:"));
        setFormLabelText(_presetForm, _presetProfileCombo, tr("Model profile:"));
    }
    if (_presetTypeCombo)
    {
        const QSignalBlocker blocker(_presetTypeCombo);
        for (int i = 0; i < _presetTypeCombo->count(); ++i)
        {
            const WorkerType type = WorkerType(_presetTypeCombo->itemData(i).toInt());
            QString text;
            switch (type)
            {
            case WorkerTypeTool:
                text = tr("Tool");
                break;
            case WorkerTypeExecutor:
            case WorkerTypeManager:
            case WorkerTypeTester:
            default:
                text = tr("Executor");
                break;
            }
            _presetTypeCombo->setItemText(i, text);
        }
    }
    if (_rootPresetCombo)
    {
        _rootPresetCombo->setToolTip(
            tr("Root executor preset when creating a project and clearing a session. "
               "Only an executor preset can be selected."));
    }
    if (_rootForm && _rootPresetCombo)
        setFormLabelText(_rootForm, _rootPresetCombo, tr("Root executor preset:"));

    if (_maxDepthSpin)
        _maxDepthSpin->setToolTip(tr("The main chat is level 0. "
                                       "At maximum depth the executor no longer creates children."));
    if (_maxConcurrentSpin)
        _maxConcurrentSpin->setToolTip(tr("How many workers call the model at the same time. "
                                          "The rest wait in a queue and start when "
                                          "a slot frees up."));
    if (_llmTimeoutSpin)
    {
        _llmTimeoutSpin->setSuffix(tr(" s"));
        _llmTimeoutSpin->setToolTip(tr("How long to wait for a model answer to one request. "
                                       "If the server stays silent longer, the request is aborted "
                                       "with a timeout error instead of hanging forever."));
    }
    if (_limitsForm)
    {
        setFormLabelText(_limitsForm, _maxDepthSpin, tr("Maximum nesting depth:"));
        setFormLabelText(_limitsForm, _maxConcurrentSpin,
                         tr("Workers running at once:"));
        setFormLabelText(_limitsForm, _llmTimeoutSpin, tr("Model response timeout:"));
    }

    if (_profileForm)
    {
        setFormLabelText(_profileForm, _profileToolIterSpin,
                         tr("Function call limit:"));
        setFormLabelText(_profileForm, _profileCapSpin, tr("Context cap:"));
    }
    if (_profileToolIterSpin)
    {
        _profileToolIterSpin->setToolTip(tr("Maximum function calls per turn (up to 10000). "
                                            "After the limit the worker must finish the task."));
    }
    if (_profileCapSpin)
        _profileCapSpin->setSpecialValueText(tr("model window"));
    if (_profileCapModelButton)
        _profileCapModelButton->setText(tr("model window"));

    if (_projectBox)
        _projectBox->setTitle(tr("Project"));

    if (_securityBox)
        _securityBox->setTitle(tr("Action control"));
    if (_shellControlCheck)
    {
        _shellControlCheck->setText(tr("Command line control"));
        _shellControlCheck->setToolTip(
            tr("Ask for confirmation before running commands. "
               "The \"always\" list applies to this settings scope."));
    }
    if (_outsideFilesControlCheck)
    {
        _outsideFilesControlCheck->setText(
            tr("Control of files outside the working directory"));
        _outsideFilesControlCheck->setToolTip(
            tr("Ask for confirmation when creating, changing, or deleting "
               "files outside the project."));
    }
    if (_systemSettingsControlCheck)
    {
        _systemSettingsControlCheck->setText(tr("Control of system settings changes"));
        _systemSettingsControlCheck->setToolTip(
            tr("Ask for confirmation for commands touching system settings "
               "(reg, netsh, sc, etc.), even if command line control is off."));
    }
    if (_permissionsHeadingLabel)
        _permissionsHeadingLabel->setText(tr("Granted \"always\" permissions:"));
    if (_revokeButton)
        _revokeButton->setText(tr("Revoke permission"));

    if (_appearanceBox)
        _appearanceBox->setTitle(tr("Appearance"));
    if (_applyAppearanceButton)
        _applyAppearanceButton->setText(tr("Apply appearance"));
    if (_appearanceForm)
    {
        if (_themeCombo)
        {
            setFormLabelText(_appearanceForm, _themeCombo, tr("Theme:"));
            const QSignalBlocker themeBlocker(_themeCombo);
            for (int i = 0; i < _themeCombo->count(); ++i)
            {
                const QString raw = _themeCombo->itemData(i).toString();
                if (!raw.isEmpty())
                    _themeCombo->setItemText(i, AppLocale::instance()->sourceText(raw));
            }
        }
        setFormLabelText(_appearanceForm, _fontSpin, tr("Font size:"));
        setFormLabelText(_appearanceForm, _textColorButton, tr("Text color:"));
        setFormLabelText(_appearanceForm, _windowColorButton, tr("Background color:"));
        setFormLabelText(_appearanceForm, _panelColorButton, tr("Panel color:"));
        setFormLabelText(_appearanceForm, _accentColorButton, tr("Accent color:"));
        setFormLabelText(_appearanceForm, _chatUserColorButton,
                         tr("Chat: user messages:"));
        setFormLabelText(_appearanceForm, _chatAssistantColorButton,
                         tr("Chat: assistant messages:"));
        setFormLabelText(_appearanceForm, _chatOtherColorButton,
                         tr("Chat: other messages:"));
    }

    reloadAll();
    updateProfileCapHint();
}

//----------------------------------------------

void SettingsPage::reloadWorkerLimits()
{
    loadWorkerLimits();
}

//----------------------------------------------

void SettingsPage::loadWorkerLimits()
{
    AppSettings *s = AppSettings::instance();
    if (_maxDepthSpin)
    {
        const QSignalBlocker blocker(_maxDepthSpin);
        _maxDepthSpin->setValue(s->maxWorkerDepth(_kind));
    }
    if (_maxConcurrentSpin)
    {
        const QSignalBlocker blocker(_maxConcurrentSpin);
        _maxConcurrentSpin->setValue(s->maxConcurrentWorkers(_kind));
    }
    if (_llmTimeoutSpin)
    {
        const QSignalBlocker blocker(_llmTimeoutSpin);
        _llmTimeoutSpin->setValue(s->llmTimeoutSec(_kind));
    }
}

//----------------------------------------------

void SettingsPage::sltWorkerLimitsChanged()
{
    AppSettings *s = AppSettings::instance();
    if (_maxDepthSpin)
        s->setMaxWorkerDepth(_kind, _maxDepthSpin->value());
    if (_maxConcurrentSpin)
        s->setMaxConcurrentWorkers(_kind, _maxConcurrentSpin->value());
    if (_llmTimeoutSpin)
        s->setLlmTimeoutSec(_kind, _llmTimeoutSpin->value());
}

//----------------------------------------------

void SettingsPage::updateProfileCapHint()
{
    refreshProfilePreview();
    requestContextCatalogs();
    if (_mcpBox)
        _mcpBox->setTitle(tr("MCP servers"));
    if (_mcpAddButton)
        _mcpAddButton->setText(tr("Add"));
    if (_mcpEditButton)
        _mcpEditButton->setText(tr("Edit"));
    if (_mcpRemoveButton)
        _mcpRemoveButton->setText(tr("Delete"));
    if (_mcpRefreshButton)
        _mcpRefreshButton->setText(tr("Refresh"));
    if (_mcpBox)
    {
        _mcpBox->setToolTip(
            tr("Connects external tools via the MCP protocol: "
               "a local program (stdio) or an HTTP address."));
    }
    refreshMcpList();
}

//----------------------------------------------

void SettingsPage::sltUseModelContext()
{
}

//----------------------------------------------

void SettingsPage::requestContextCatalogs()
{
    if (_kind != SettingsKindDefaults)
        return;
    foreach (const LlmProfile &profile, AppSettings::instance()->profiles())
    {
        OpenAiCompatibleClient::fetchContextCatalog(profile.baseUrl, profile.apiKey,
                                                    profile.model);
    }
}

//----------------------------------------------

void SettingsPage::sltCatalogWindowsUpdated()
{
    static bool busy = false;
    if (busy)
        return;
    busy = true;
    _pendingProfileCapWindow = false;
    updateProfileCapHint();
    busy = false;
}

//----------------------------------------------

QCheckBox *SettingsPage::inspectCheck() const
{
    return _inspectCheck;
}

//----------------------------------------------

void SettingsPage::setProjectPath(QString path)
{
    if (!_projectPathLabel)
        return;
    const QString trimmed = path.trimmed();
    if (trimmed.isEmpty())
    {
        _projectPathLabel->setText(
            tr("No project is open. Open or create one via the \"File\" menu."));
        return;
    }
    _projectPathLabel->setText(QDir::toNativeSeparators(trimmed));
}

//----------------------------------------------

void SettingsPage::updateColorButton(QPushButton *button, const QColor &color)
{
    if (!button)
        return;
    button->setStyleSheet(
        QString::fromUtf8("QPushButton { background:%1; color:%2; min-width:92px; }")
            .arg(color.name(),
                 color.lightness() > 140 ? QString::fromUtf8("#222")
                                         : QString::fromUtf8("#fff")));
    button->setText(color.name());
}

//----------------------------------------------

void SettingsPage::loadAppearance()
{
    AppSettings *s = AppSettings::instance();
    if (_fontSpin)
        _fontSpin->setValue(s->fontPointSize());
    updateColorButton(_textColorButton, s->textColor());
    updateColorButton(_windowColorButton, s->windowColor());
    updateColorButton(_panelColorButton, s->panelColor());
    updateColorButton(_accentColorButton, s->accentColor());
    updateColorButton(_chatUserColorButton, s->chatUserColor());
    updateColorButton(_chatAssistantColorButton, s->chatAssistantColor());
    updateColorButton(_chatOtherColorButton, s->chatOtherColor());
}

//----------------------------------------------

QString SettingsPage::currentProfileId() const
{
    if (!_profileList || !_profileList->currentItem())
        return QString();
    return _profileList->currentItem()->data(Qt::UserRole).toString();
}

//----------------------------------------------

void SettingsPage::loadCurrentProfileFields()
{
    updateProfileCapHint();
    updateProfileActionButtons();
}

//----------------------------------------------

void SettingsPage::loadProfiles()
{
    _updatingProfiles = true;
    // A sealed key this computer cannot open looks like an empty field: say it
    // out loud instead of leaving the user guessing where the token went.
    static bool warnedUnreadableKeys = false;
    if (!warnedUnreadableKeys)
    {
        const int unreadable = AppSettings::instance()->unreadableSealedKeyCount();
        if (unreadable > 0)
        {
            warnedUnreadableKeys = true;
            QMessageBox::warning(this, tr("Model keys"),
                                 tr("This computer could not decrypt keys: %1. They were saved on another machine or by another build of the program. Enter the keys again in the model profiles.").arg(unreadable));
        }
    }
    const QStringList keepIds = selectedProfileIds();
    if (_profileList)
    {
        const QSignalBlocker blocker(_profileList);
        _profileList->clear();
        foreach (const LlmProfile &profile, AppSettings::instance()->profiles())
        {
            QString title = profile.name.trimmed();
            if (title.isEmpty())
                title = profile.id;
            QListWidgetItem *item = new QListWidgetItem(title, _profileList);
            item->setData(Qt::UserRole, profile.id);
        }
        restoreListSelection(_profileList, keepIds);
    }
    loadCurrentProfileFields();
    fillPresetProfileCombo();
    _updatingProfiles = false;
    loadPresets();
}

//----------------------------------------------

void SettingsPage::commitCurrentProfile()
{
}

//----------------------------------------------

QWidget *SettingsPage::buildApiBox()
{
    _apiBox = new QGroupBox(tr("Model profiles"), this);
    QGroupBox *box = _apiBox;
    _profileList = new QListWidget(box);
    _profileList->setSelectionMode(QAbstractItemView::ExtendedSelection);
    _profileList->setMinimumWidth(180);
    _profileList->setMinimumHeight(180);

    _profilePreview = new QTextEdit(box);
    _profilePreview->setReadOnly(true);
    _profilePreview->setAcceptRichText(true);
    _profilePreview->setMinimumWidth(280);
    _profilePreview->setMinimumHeight(180);
    _profilePreview->setToolTip(
        tr("Read-only. To edit, double-click or use \"Edit\"."));

    _addProfileButton = new QPushButton(tr("Add"), box);
    _copyProfileButton = new QPushButton(tr("Copy"), box);
    _editProfileButton = new QPushButton(tr("Edit"), box);
    _removeProfileButton = new QPushButton(tr("Delete"), box);
    _copyProfileButton->setEnabled(false);
    _copyProfileButton->setToolTip(
        tr("A new profile with the address, model, token, and other parameters of the selected one."));
    _editProfileButton->setEnabled(false);
    _removeProfileButton->setEnabled(false);

    connect(_profileList, SIGNAL(itemSelectionChanged()),
            this, SLOT(sltProfileSelected()));
    connect(_profileList, &QListWidget::itemDoubleClicked,
            this, &SettingsPage::sltEditProfileItem);
    connect(_addProfileButton, SIGNAL(clicked()), this, SLOT(sltAddProfile()));
    connect(_copyProfileButton, SIGNAL(clicked()), this, SLOT(sltCopyProfile()));
    connect(_editProfileButton, SIGNAL(clicked()), this, SLOT(sltEditProfile()));
    connect(_removeProfileButton, SIGNAL(clicked()), this, SLOT(sltRemoveProfile()));

    QHBoxLayout *buttons = new QHBoxLayout();
    buttons->addWidget(_addProfileButton);
    buttons->addWidget(_copyProfileButton);
    buttons->addWidget(_editProfileButton);
    buttons->addWidget(_removeProfileButton);
    buttons->addStretch();

    QVBoxLayout *left = new QVBoxLayout();
    left->addWidget(_profileList, 1);
    left->addLayout(buttons);

    QHBoxLayout *row = new QHBoxLayout();
    row->addLayout(left, 1);
    row->addWidget(_profilePreview, 2);

    QVBoxLayout *layout = new QVBoxLayout(box);
    layout->addLayout(row);
    return box;
}

//----------------------------------------------

QWidget *SettingsPage::buildWorkersBox()
{
    _workersBox = new QGroupBox(tr("Workers"), this);
    QGroupBox *box = _workersBox;
    QVBoxLayout *layout = new QVBoxLayout(box);

    _presetList = new QListWidget(box);
    _presetList->setSelectionMode(QAbstractItemView::ExtendedSelection);
    _presetList->setMinimumWidth(180);
    _presetList->setMinimumHeight(140);

    _presetPreview = new QTextEdit(box);
    _presetPreview->setReadOnly(true);
    _presetPreview->setAcceptRichText(true);
    _presetPreview->setMinimumWidth(280);
    _presetPreview->setMinimumHeight(140);
    _presetPreview->setToolTip(
        tr("Read-only. To edit, double-click or use \"Edit\"."));

    _addPresetButton = new QPushButton(tr("Add"), box);
    _copyPresetButton = new QPushButton(tr("Copy"), box);
    _editPresetButton = new QPushButton(tr("Edit"), box);
    _removePresetButton = new QPushButton(tr("Delete"), box);
    _copyPresetButton->setEnabled(false);
    _copyPresetButton->setToolTip(
        tr("A new worker with the type and model profile of the selected one."));
    _editPresetButton->setEnabled(false);
    _removePresetButton->setEnabled(false);

    connect(_presetList, SIGNAL(itemSelectionChanged()),
            this, SLOT(sltPresetSelected()));
    connect(_presetList, &QListWidget::itemDoubleClicked,
            this, &SettingsPage::sltEditPresetItem);
    connect(_addPresetButton, SIGNAL(clicked()), this, SLOT(sltAddPreset()));
    connect(_copyPresetButton, SIGNAL(clicked()), this, SLOT(sltCopyPreset()));
    connect(_editPresetButton, SIGNAL(clicked()), this, SLOT(sltEditPreset()));
    connect(_removePresetButton, SIGNAL(clicked()), this, SLOT(sltRemovePreset()));

    QHBoxLayout *presetButtons = new QHBoxLayout();
    presetButtons->addWidget(_addPresetButton);
    presetButtons->addWidget(_copyPresetButton);
    presetButtons->addWidget(_editPresetButton);
    presetButtons->addWidget(_removePresetButton);
    presetButtons->addStretch();

    QVBoxLayout *presetLeft = new QVBoxLayout();
    presetLeft->addWidget(_presetList, 1);
    presetLeft->addLayout(presetButtons);

    QHBoxLayout *presetRow = new QHBoxLayout();
    presetRow->addLayout(presetLeft, 1);
    presetRow->addWidget(_presetPreview, 2);
    layout->addLayout(presetRow);

    if (_kind == SettingsKindDefaults)
    {
        _rootPresetCombo = new QComboBox(box);
        _rootPresetCombo->setMinimumWidth(280);
        _rootPresetCombo->setToolTip(
            tr("Root executor preset when creating a project and clearing a session. "
               "Only an executor preset can be selected."));
        connect(_rootPresetCombo, SIGNAL(currentIndexChanged(int)),
                this, SLOT(sltRootPresetChanged()));
        _rootForm = new QFormLayout();
        _rootForm->addRow(tr("Root executor preset:"), _rootPresetCombo);
        layout->addLayout(_rootForm);
    }

    QFrame *line = new QFrame(box);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    layout->addWidget(line);

    _maxDepthSpin = new QSpinBox(box);
    _maxDepthSpin->setRange(1, 8);
    _maxDepthSpin->setToolTip(tr("The main chat is level 0. "
                                 "At maximum depth the executor no longer creates children."));
    connect(_maxDepthSpin, SIGNAL(valueChanged(int)), this, SLOT(sltWorkerLimitsChanged()));

    _maxConcurrentSpin = new QSpinBox(box);
    _maxConcurrentSpin->setRange(1, 64);
    _maxConcurrentSpin->setToolTip(tr("How many workers call the model at the same time. "
                                      "The rest wait in a queue and start when "
                                      "a slot frees up."));
    connect(_maxConcurrentSpin, SIGNAL(valueChanged(int)),
            this, SLOT(sltWorkerLimitsChanged()));

    _llmTimeoutSpin = new QSpinBox(box);
    _llmTimeoutSpin->setRange(30, 3600);
    _llmTimeoutSpin->setSingleStep(30);
    _llmTimeoutSpin->setSuffix(tr(" s"));
    _llmTimeoutSpin->setToolTip(tr("How long to wait for a model answer to one request. "
                                   "If the server stays silent longer, the request is aborted "
                                   "with a timeout error instead of hanging forever."));
    connect(_llmTimeoutSpin, SIGNAL(valueChanged(int)),
            this, SLOT(sltWorkerLimitsChanged()));

    _limitsForm = new QFormLayout();
    _limitsForm->setContentsMargins(0, 0, 0, 0);
    _limitsForm->addRow(tr("Maximum nesting depth:"), _maxDepthSpin);
    _limitsForm->addRow(tr("Workers running at once:"), _maxConcurrentSpin);
    _limitsForm->addRow(tr("Model response timeout:"), _llmTimeoutSpin);
    layout->addLayout(_limitsForm);
    return box;
}

//----------------------------------------------

QString SettingsPage::currentPresetId() const
{
    if (!_presetList || !_presetList->currentItem())
        return QString();
    return _presetList->currentItem()->data(Qt::UserRole).toString();
}

//----------------------------------------------

QString SettingsPage::presetListLabel(const WorkerPreset &preset) const
{
    QString typeName;
    switch (preset.type)
    {
    case WorkerTypeTool:
        typeName = tr("Tool");
        break;
    case WorkerTypeExecutor:
    case WorkerTypeManager:
    case WorkerTypeTester:
    default:
        typeName = tr("Executor");
        break;
    }
    const LlmProfile profile = AppSettings::instance()->profileById(preset.profileId);
    QString taskName;
    const WorkerTaskKind modality = profile.id.isEmpty()
                                    ? preset.taskKind
                                    : profile.modality;
    switch (modality)
    {
    case WorkerTaskKindImageGeneration:
        taskName = tr("Image");
        break;
    case WorkerTaskKindSpeech:
        taskName = tr("Speech");
        break;
    case WorkerTaskKindAudioGeneration:
        taskName = tr("Audio");
        break;
    case WorkerTaskKindVideoGeneration:
        taskName = tr("Video");
        break;
    case WorkerTaskKindEmbedding:
        taskName = tr("Embedding");
        break;
    case WorkerTaskKindDecisions:
        taskName = tr("Decisions");
        break;
    case WorkerTaskKindOther:
        taskName = tr("Other");
        break;
    case WorkerTaskKindLlm:
    default:
        taskName = tr("LLM");
        break;
    }
    QString profileName = profile.name.trimmed();
    if (profileName.isEmpty())
        profileName = preset.profileId;
    if (profileName.isEmpty())
        profileName = tr("no profile selected");
    QString label = typeName + QString::fromUtf8(" · ") + taskName
                    + QString::fromUtf8(" · ") + profileName;
    QString note = preset.specialization.trimmed().simplified();
    if (note.size() > 48)
        note = note.left(45) + QString::fromUtf8("...");
    if (!note.isEmpty())
        label += QString::fromUtf8(" · ") + note;
    return label;
}

//----------------------------------------------

void SettingsPage::fillPresetProfileCombo()
{
    if (!_presetProfileCombo)
        return;
    fillProfileCombo(_presetProfileCombo, _presetProfileCombo->currentData().toString());
}

//----------------------------------------------

void SettingsPage::scheduleLoadPresets()
{
    if (_updatingPresets || _updatingProfiles)
        return;
    if (!_presetsReloadTimer)
    {
        _presetsReloadTimer = new QTimer(this);
        _presetsReloadTimer->setSingleShot(true);
        connect(_presetsReloadTimer, SIGNAL(timeout()), this, SLOT(loadPresets()));
    }
    _presetsReloadTimer->start(200);
}

//----------------------------------------------

void SettingsPage::loadPresets()
{
    if (!_presetList || _updatingPresets)
        return;

    _updatingPresets = true;
    const QStringList keepIds = selectedPresetIds();
    {
        const QSignalBlocker blocker(_presetList);
        _presetList->clear();
        foreach (const WorkerPreset &preset, AppSettings::instance()->workerPresets(_kind))
        {
            QListWidgetItem *item = new QListWidgetItem(presetListLabel(preset), _presetList);
            item->setData(Qt::UserRole, preset.id);
        }
        restoreListSelection(_presetList, keepIds);
    }

    refreshPresetPreview();
    updatePresetActionButtons();
    fillRootPresetCombo();
    _updatingPresets = false;
}

//----------------------------------------------

void SettingsPage::fillRootPresetCombo()
{
    if (!_rootPresetCombo)
        return;
    AppSettings *s = AppSettings::instance();
    const QString current = s->rootWorkerPresetId(_kind);
    const QSignalBlocker blocker(_rootPresetCombo);
    _rootPresetCombo->clear();
    foreach (const WorkerPreset &preset, s->workerPresets(_kind))
    {
        if (preset.type != WorkerTypeExecutor)
            continue;
        _rootPresetCombo->addItem(presetListLabel(preset), preset.id);
    }
    int index = _rootPresetCombo->findData(current);
    if (index < 0)
        index = 0;
    if (_rootPresetCombo->count() > 0)
        _rootPresetCombo->setCurrentIndex(index);
}

//----------------------------------------------

void SettingsPage::sltRootPresetChanged()
{
    if (_updatingPresets || !_rootPresetCombo)
        return;
    const QString id = _rootPresetCombo->currentData().toString();
    if (!id.isEmpty())
        AppSettings::instance()->setRootWorkerPresetId(_kind, id);
}

//----------------------------------------------

void SettingsPage::sltPresetSelected()
{
    if (_updatingPresets)
        return;
    refreshPresetPreview();
    updatePresetActionButtons();
}

//----------------------------------------------

void SettingsPage::sltPresetFieldChanged()
{
}

//----------------------------------------------

void SettingsPage::sltAddPreset()
{
    const QList<LlmProfile> profiles = AppSettings::instance()->profiles();
    if (profiles.isEmpty())
    {
        QMessageBox box(QMessageBox::Warning, tr("Workers"),
                        tr("First add at least one model profile in the program settings."),
                        QMessageBox::Ok, this);
        box.setButtonText(QMessageBox::Ok, tr("OK"));
        box.exec();
        return;
    }

    WorkerPreset preset;
    preset.type = WorkerTypeExecutor;
    preset.profileId = profiles.first().id;
    if (!runPresetDialog(&preset, true))
        return;
    loadPresets();
    selectOnlyId(_presetList, preset.id);
    refreshPresetPreview();
    updatePresetActionButtons();
}

//----------------------------------------------

void SettingsPage::sltCopyPreset()
{
    const QStringList ids = selectedPresetIds();
    if (ids.size() != 1)
        return;
    const WorkerPreset source = AppSettings::instance()->workerPresetById(_kind, ids.first());
    if (source.id.isEmpty())
        return;
    WorkerPreset copy;
    copy.type = source.type;
    copy.profileId = source.profileId;
    copy.specialization = source.specialization;
    copy.toolIds = source.toolIds;
    copy.toolIdsSet = source.toolIdsSet;
    if (!runPresetDialog(&copy, true))
        return;
    loadPresets();
    selectOnlyId(_presetList, copy.id);
    refreshPresetPreview();
    updatePresetActionButtons();
}

//----------------------------------------------

void SettingsPage::sltRemovePreset()
{
    const QStringList ids = selectedPresetIds();
    if (ids.isEmpty())
        return;

    QStringList labels;
    foreach (const QString &id, ids)
    {
        const WorkerPreset preset = AppSettings::instance()->workerPresetById(_kind, id);
        if (preset.id.isEmpty())
            continue;
        labels << presetListLabel(preset);
    }
    QString text;
    if (ids.size() == 1)
        text = tr("Delete worker \"%1\"?").arg(labels.isEmpty() ? ids.first() : labels.first());
    else
        text = tr("Delete selected workers (%1)?\n\n%2")
                   .arg(ids.size())
                   .arg(labels.join(QString::fromUtf8("\n")));
    QMessageBox box(QMessageBox::Question, tr("Delete workers"), text,
                    QMessageBox::Yes | QMessageBox::No, this);
    box.setDefaultButton(QMessageBox::No);
    box.setButtonText(QMessageBox::Yes, tr("Yes"));
    box.setButtonText(QMessageBox::No, tr("No"));
    if (box.exec() != QMessageBox::Yes)
        return;

    foreach (const QString &id, ids)
        AppSettings::instance()->removeWorkerPreset(_kind, id);
    loadPresets();
}

//----------------------------------------------

void SettingsPage::sltProfileSelected()
{
    if (_updatingProfiles)
        return;
    loadCurrentProfileFields();
}

//----------------------------------------------

void SettingsPage::sltProfileFieldChanged()
{
}

//----------------------------------------------

void SettingsPage::sltAddProfile()
{
    if (_kind != SettingsKindDefaults)
        return;
    LlmProfile profile;
    profile.name = tr("New profile");
    if (!runProfileDialog(&profile, true))
        return;
    if (profile.name.trimmed().isEmpty())
        profile.name = tr("New profile");
    const QString id = AppSettings::instance()->addProfile(profile);
    loadProfiles();
    selectOnlyId(_profileList, id);
    refreshProfilePreview();
    updateProfileActionButtons();
    emit profilesChanged();
}

//----------------------------------------------

void SettingsPage::sltCopyProfile()
{
    if (_kind != SettingsKindDefaults)
        return;
    const QStringList ids = selectedProfileIds();
    if (ids.size() != 1)
        return;
    LlmProfile copy = AppSettings::instance()->profileById(ids.first());
    if (copy.id.isEmpty())
        return;
    copy.id.clear();
    const QString sourceName = copy.name.trimmed().isEmpty()
                               ? tr("Profile")
                               : copy.name.trimmed();
    const QString suffix = tr(" (copy)");
    if (!sourceName.endsWith(suffix))
        copy.name = sourceName + suffix;
    if (!runProfileDialog(&copy, true))
        return;
    if (copy.name.trimmed().isEmpty())
        copy.name = sourceName + suffix;
    const QString id = AppSettings::instance()->addProfile(copy);
    loadProfiles();
    selectOnlyId(_profileList, id);
    refreshProfilePreview();
    updateProfileActionButtons();
    emit profilesChanged();
}

//----------------------------------------------

bool SettingsPage::pickModelProfilePreset(LlmProfile *outProfile)
{
    if (!outProfile)
        return false;

    QDialog dialog(this);
    dialog.setWindowTitle(tr("Model presets"));
    dialog.resize(640, 480);

    QComboBox *filter = new QComboBox(&dialog);
    filter->addItem(tr("All classes"), -1);
    filter->addItem(tr("LLM"), int(WorkerTaskKindLlm));
    filter->addItem(tr("Images"), int(WorkerTaskKindImageGeneration));
    filter->addItem(tr("Speech"), int(WorkerTaskKindSpeech));
    filter->addItem(tr("Audio"), int(WorkerTaskKindAudioGeneration));
    filter->addItem(tr("Video"), int(WorkerTaskKindVideoGeneration));
    filter->addItem(tr("Embeddings"), int(WorkerTaskKindEmbedding));
    filter->addItem(tr("Decisions"), int(WorkerTaskKindDecisions));
    filter->addItem(tr("Other"), int(WorkerTaskKindOther));

    QListWidget *list = new QListWidget(&dialog);
    list->setMinimumHeight(280);
    const QList<ModelProfilePreset> presets = knownModelProfilePresets();

    QLabel *detail = new QLabel(&dialog);
    detail->setWordWrap(true);
    detail->setTextInteractionFlags(Qt::TextSelectableByMouse);

    auto refill = [&]() {
        const int filterMod = filter->currentData().toInt();
        const QString keep = list->currentItem()
                             ? list->currentItem()->data(Qt::UserRole + 1).toString()
                             : QString();
        list->clear();
        QListWidgetItem *custom = new QListWidgetItem(tr("Empty profile (manual)"), list);
        custom->setData(Qt::UserRole, -1);
        custom->setData(Qt::UserRole + 1, QString::fromUtf8("custom"));
        for (int i = 0; i < presets.size(); ++i)
        {
            const ModelProfilePreset &p = presets.at(i);
            if (filterMod >= 0 && int(p.modality) != filterMod)
                continue;
            QListWidgetItem *item = new QListWidgetItem(modelProfilePresetLabel(p), list);
            item->setData(Qt::UserRole, i);
            item->setData(Qt::UserRole + 1,
                          p.provider + QChar('|') + p.name + QChar('|') + p.model);
        }
        int row = 0;
        for (int i = 0; i < list->count(); ++i)
        {
            if (list->item(i)->data(Qt::UserRole + 1).toString() == keep)
            {
                row = i;
                break;
            }
        }
        list->setCurrentRow(row);
    };

    auto updateDetail = [&]() {
        QListWidgetItem *item = list->currentItem();
        if (!item || item->data(Qt::UserRole).toInt() < 0)
        {
            detail->clear();
            return;
        }
        const int index = item->data(Qt::UserRole).toInt();
        if (index < 0 || index >= presets.size())
        {
            detail->clear();
            return;
        }
        const ModelProfilePreset &p = presets.at(index);
        QString text = tr("Provider: %1\nClass: %2\nURL: %3\nModel: %4")
                           .arg(p.provider,
                                workerTaskKindToString(p.modality),
                                p.baseUrl,
                                p.model);
        if (!p.balanceUrl.trimmed().isEmpty())
            text += tr("\nBalance: %1").arg(p.balanceUrl);
        if (!p.purpose.trimmed().isEmpty())
            text += tr("\nPurpose: %1").arg(p.purpose);
        detail->setText(text);
    };

    connect(filter, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            &dialog, [&](int) { refill(); });
    connect(list, &QListWidget::currentItemChanged,
            &dialog, [&](QListWidgetItem *, QListWidgetItem *) { updateDetail(); });
    connect(list, &QListWidget::itemDoubleClicked, &dialog, &QDialog::accept);

    QDialogButtonBox *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    if (QPushButton *ok = buttons->button(QDialogButtonBox::Ok))
        ok->setText(tr("OK"));
    if (QPushButton *cancel = buttons->button(QDialogButtonBox::Cancel))
        cancel->setText(tr("Cancel"));
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    QVBoxLayout *root = new QVBoxLayout(&dialog);
    root->addWidget(filter);
    root->addWidget(filter);
    root->addWidget(list, 1);
    root->addWidget(detail);
    root->addWidget(buttons);
    refill();
    updateDetail();

    if (dialog.exec() != QDialog::Accepted)
        return false;

    QListWidgetItem *item = list->currentItem();
    if (!item || item->data(Qt::UserRole).toInt() < 0)
    {
        outProfile->name = tr("New profile");
        outProfile->modality = WorkerTaskKindLlm;
        return true;
    }
    const int index = item->data(Qt::UserRole).toInt();
    if (index < 0 || index >= presets.size())
        return false;
    const ModelProfilePreset &p = presets.at(index);
    outProfile->name = p.name.trimmed().isEmpty() ? p.provider : p.name;
    if (!p.provider.trimmed().isEmpty()
        && !outProfile->name.contains(p.provider, Qt::CaseInsensitive))
        outProfile->name = p.provider + QString::fromUtf8(" · ") + outProfile->name;
    outProfile->baseUrl = p.baseUrl;
    outProfile->model = p.model;
    outProfile->modality = p.modality;
    outProfile->purpose = p.purpose;
    outProfile->balanceUrl = p.balanceUrl;
    outProfile->balanceJsonPath = p.balanceJsonPath;
    outProfile->apiKey.clear();
    return true;
}

//----------------------------------------------

void SettingsPage::sltRemoveProfile()
{
    if (_kind != SettingsKindDefaults)
        return;
    const QStringList ids = selectedProfileIds();
    if (ids.isEmpty())
        return;

    AppSettings *s = AppSettings::instance();
    QStringList names;
    QStringList depLines;
    int liveTotal = 0;
    foreach (const QString &id, ids)
    {
        const LlmProfile profile = s->profileById(id);
        QString profileName = profile.name.trimmed();
        if (profileName.isEmpty())
            profileName = id;
        names << profileName;
        foreach (const WorkerPreset &preset, s->presetsUsingProfile(id))
            depLines << presetListLabel(preset);
        if (_workers)
            liveTotal += _workers->countWorkersUsingProfile(id);
    }

    QString text;
    if (ids.size() == 1)
        text = tr("Delete profile \"%1\"?").arg(names.first());
    else
        text = tr("Delete selected profiles (%1)?\n\n%2")
                   .arg(ids.size())
                   .arg(names.join(QString::fromUtf8("\n")));
    if (!depLines.isEmpty() || liveTotal > 0)
    {
        text += tr("\n\nThis also deletes worker presets "
                   "that reference these profiles, and live workers "
                   "of the current project with these models.");
        if (!depLines.isEmpty())
            text += QString::fromUtf8("\n\n") + depLines.join(QString::fromUtf8("\n"));
        if (liveTotal > 0)
            text += tr("\n\nLive workers: %1.").arg(liveTotal);
    }
    if (ids.size() >= s->profiles().size())
        text += tr("\n\nThe last profile cannot be deleted.");

    QMessageBox box(QMessageBox::Question, tr("Delete model profile"), text,
                    QMessageBox::Yes | QMessageBox::No, this);
    box.setDefaultButton(QMessageBox::No);
    box.setButtonText(QMessageBox::Yes, tr("Yes"));
    box.setButtonText(QMessageBox::No, tr("No"));
    if (box.exec() != QMessageBox::Yes)
        return;

    foreach (const QString &id, ids)
    {
        if (s->profiles().size() <= 1)
            break;
        const QList<WorkerPreset> used = s->presetsUsingProfile(id);
        const int liveCount = _workers ? _workers->countWorkersUsingProfile(id) : 0;
        if (!used.isEmpty())
            s->removePresetsUsingProfile(id);
        if (!used.isEmpty() || liveCount > 0)
            emit removeWorkersForProfile(id);
        s->removeProfile(id);
    }
    loadProfiles();
    emit profilesChanged();
}

//----------------------------------------------

QStringList SettingsPage::selectedProfileIds() const
{
    QStringList ids;
    if (!_profileList)
        return ids;
    for (int i = 0; i < _profileList->count(); ++i)
    {
        QListWidgetItem *item = _profileList->item(i);
        if (item && item->isSelected())
            ids.append(item->data(Qt::UserRole).toString());
    }
    return ids;
}

//----------------------------------------------

QStringList SettingsPage::selectedPresetIds() const
{
    QStringList ids;
    if (!_presetList)
        return ids;
    for (int i = 0; i < _presetList->count(); ++i)
    {
        QListWidgetItem *item = _presetList->item(i);
        if (item && item->isSelected())
            ids.append(item->data(Qt::UserRole).toString());
    }
    return ids;
}

//----------------------------------------------

QString SettingsPage::workerTypeTitle(WorkerType type) const
{
    switch (type)
    {
    case WorkerTypeTool:
        return tr("Tool");
    case WorkerTypeExecutor:
    case WorkerTypeManager:
    case WorkerTypeTester:
    default:
        return tr("Executor");
    }
}

//----------------------------------------------

QString SettingsPage::modalityTitle(WorkerTaskKind kind) const
{
    switch (kind)
    {
    case WorkerTaskKindImageGeneration:
        return tr("Image generation");
    case WorkerTaskKindSpeech:
        return tr("Speech (TTS/STT)");
    case WorkerTaskKindAudioGeneration:
        return tr("Audio generation");
    case WorkerTaskKindVideoGeneration:
        return tr("Video generation");
    case WorkerTaskKindEmbedding:
        return tr("Embeddings");
    case WorkerTaskKindDecisions:
        return tr("Decisions");
    case WorkerTaskKindOther:
        return tr("Other");
    case WorkerTaskKindLlm:
    default:
        return tr("LLM (text / agent)");
    }
}

//----------------------------------------------

static QString previewField(const QString &label, const QString &value, const QString &muted)
{
    return QString::fromUtf8(
               "<p style=\"margin-top:2px; margin-bottom:8px;\">"
               "<span style=\"color:%1;\">%2</span><br><b>%3</b></p>")
        .arg(muted, label.toHtmlEscaped(), value.toHtmlEscaped());
}

//----------------------------------------------

QString SettingsPage::profilePreviewHtml(const LlmProfile &profile) const
{
    const QString dash = QString::fromUtf8("—");
    const QString name = profile.name.trimmed().isEmpty() ? dash : profile.name.trimmed();
    const QString url = profile.baseUrl.trimmed().isEmpty() ? dash : profile.baseUrl.trimmed();
    const QString modelName = profile.model.trimmed().isEmpty() ? dash : profile.model.trimmed();
    const QString purpose = profile.purpose.trimmed().isEmpty() ? dash : profile.purpose.trimmed();
    const QString balanceUrl = profile.balanceUrl.trimmed().isEmpty()
                               ? dash : profile.balanceUrl.trimmed();
    const QString balancePath = profile.balanceJsonPath.trimmed().isEmpty()
                                ? dash : profile.balanceJsonPath.trimmed();
    const QString token = profile.apiKey.trimmed().isEmpty() ? tr("empty") : tr("set");
    const QString cap = profile.contextCap > 0
                        ? QString::number(profile.contextCap)
                        : tr("model window");

    QString shownModel = profile.model.trimmed();
    if (shownModel.isEmpty())
        shownModel = tr("no model set");
    const int window = OpenAiCompatibleClient::resolvedContextWindow(
                           profile.baseUrl, profile.model);
    const bool fromApi = OpenAiCompatibleClient::hasApiContextWindow(
                             profile.baseUrl, profile.model);
    const QString windowLine = fromApi
        ? tr("%1 tokens (from API /models)").arg(window)
        : tr("%1 tokens (estimate: API does not report the window size)").arg(window);

    const QString muted = AppSettings::instance()->mutedTextColor().name();
    QString html;
    html += previewField(tr("Profile name"), name, muted);
    html += previewField(tr("API address"), url, muted);
    html += previewField(tr("Model"), modelName, muted);
    html += previewField(tr("Token"), token, muted);
    html += previewField(tr("API task class"), modalityTitle(profile.modality), muted);
    html += previewField(tr("Model purpose"), purpose, muted);
    html += previewField(tr("Balance URL"), balanceUrl, muted);
    html += previewField(tr("Balance JSON path"), balancePath, muted);
    if (!profile.requestPath.trimmed().isEmpty())
        html += previewField(tr("Request path"), profile.requestPath.trimmed(), muted);
    if (!profile.taskPath.trimmed().isEmpty())
        html += previewField(tr("Task status path"), profile.taskPath.trimmed(), muted);
    if (!profile.catalogUrl.trimmed().isEmpty())
        html += previewField(tr("Model catalog"), profile.catalogUrl.trimmed(), muted);
    if (!profile.extraBody.trimmed().isEmpty())
        html += previewField(tr("Extra request fields"), profile.extraBody.trimmed(), muted);
    html += previewField(tr("Function call limit"),
                         QString::number(profile.maxToolIterations), muted);
    html += previewField(tr("Context cap"), cap, muted);
    html += previewField(tr("Window %1").arg(shownModel), windowLine, muted);
    return html;
}

//----------------------------------------------

QString SettingsPage::presetPreviewHtml(const WorkerPreset &preset) const
{
    const LlmProfile profile = AppSettings::instance()->profileById(preset.profileId);
    QString profileTitle = profile.name.trimmed();
    if (profileTitle.isEmpty())
        profileTitle = preset.profileId.trimmed();
    if (profileTitle.isEmpty())
        profileTitle = tr("no profile selected");
    const QString purpose = profile.purpose.trimmed().simplified();
    if (!purpose.isEmpty())
    {
        QString shortPurpose = purpose;
        if (shortPurpose.size() > 80)
            shortPurpose = shortPurpose.left(77) + QString::fromUtf8("...");
        profileTitle += QString::fromUtf8(" — ") + shortPurpose;
    }
    const WorkerTaskKind modality = profile.id.isEmpty() ? preset.taskKind : profile.modality;

    const QString muted = AppSettings::instance()->mutedTextColor().name();
    QString html;
    html += previewField(tr("Worker type"), workerTypeTitle(preset.type), muted);
    html += previewField(tr("Model profile"), profileTitle, muted);
    html += previewField(tr("API task class"), modalityTitle(modality), muted);
    if (workerTaskKindUsesAgentChat(modality))
    {
        const QString spec = preset.specialization.trimmed().simplified();
        html += previewField(tr("Specialization"),
                             spec.isEmpty() ? tr("not set") : spec, muted);
        const QString tools = preset.toolIdsSet
                              ? tr("%1 from the list").arg(preset.toolIds.size())
                              : tr("all built-in");
        html += previewField(tr("Tools"), tools, muted);
    }
    return html;
}

//----------------------------------------------

void SettingsPage::setPreviewHtml(QTextEdit *edit, const QString &html)
{
    if (!edit)
        return;
    const QString wrapped = QString::fromUtf8(
                                "<div style=\"color:%1;\">%2</div>")
                                .arg(AppSettings::instance()->textColor().name(), html);
    if (edit->property("previewHtml").toString() == wrapped)
        return;
    edit->setHtml(wrapped);
    edit->setProperty("previewHtml", wrapped);
}

//----------------------------------------------

void SettingsPage::applyTheme()
{
    if (_profilePreview)
        _profilePreview->setProperty("previewHtml", QVariant());
    if (_presetPreview)
        _presetPreview->setProperty("previewHtml", QVariant());
    refreshProfilePreview();
    refreshPresetPreview();
}

//----------------------------------------------

void SettingsPage::refreshProfilePreview()
{
    if (!_profilePreview)
        return;
    const QStringList ids = selectedProfileIds();
    const QString muted = AppSettings::instance()->mutedTextColor().name();
    QString html;
    if (ids.isEmpty())
    {
        html = QString::fromUtf8("<p style=\"color:%1;\"><i>%2</i></p>")
                   .arg(muted, tr("No profiles selected.").toHtmlEscaped());
    }
    else
    {
        int shown = 0;
        foreach (const QString &id, ids)
        {
            const LlmProfile profile = AppSettings::instance()->profileById(id);
            if (profile.id.isEmpty())
                continue;
            if (shown > 0)
                html += QString::fromUtf8("<hr>");
            html += profilePreviewHtml(profile);
            ++shown;
        }
        if (shown == 0)
        {
            html = QString::fromUtf8("<p style=\"color:%1;\"><i>%2</i></p>")
                       .arg(muted, tr("No profiles selected.").toHtmlEscaped());
        }
    }
    setPreviewHtml(_profilePreview, html);
}

//----------------------------------------------

void SettingsPage::refreshPresetPreview()
{
    if (!_presetPreview)
        return;
    const QStringList ids = selectedPresetIds();
    const QString muted = AppSettings::instance()->mutedTextColor().name();
    QString html;
    if (ids.isEmpty())
    {
        html = QString::fromUtf8("<p style=\"color:%1;\"><i>%2</i></p>")
                   .arg(muted, tr("No workers selected.").toHtmlEscaped());
    }
    else
    {
        int shown = 0;
        foreach (const QString &id, ids)
        {
            const WorkerPreset preset = AppSettings::instance()->workerPresetById(_kind, id);
            if (preset.id.isEmpty())
                continue;
            if (shown > 0)
                html += QString::fromUtf8("<hr>");
            html += presetPreviewHtml(preset);
            ++shown;
        }
        if (shown == 0)
        {
            html = QString::fromUtf8("<p style=\"color:%1;\"><i>%2</i></p>")
                       .arg(muted, tr("No workers selected.").toHtmlEscaped());
        }
    }
    setPreviewHtml(_presetPreview, html);
}

//----------------------------------------------

void SettingsPage::updateProfileActionButtons()
{
    const int count = selectedProfileIds().size();
    if (_addProfileButton)
        _addProfileButton->setEnabled(true);
    if (_copyProfileButton)
        _copyProfileButton->setEnabled(count == 1);
    if (_editProfileButton)
        _editProfileButton->setEnabled(count == 1);
    if (_removeProfileButton)
        _removeProfileButton->setEnabled(count >= 1);
}

//----------------------------------------------

void SettingsPage::updatePresetActionButtons()
{
    const int count = selectedPresetIds().size();
    if (_addPresetButton)
        _addPresetButton->setEnabled(true);
    if (_copyPresetButton)
        _copyPresetButton->setEnabled(count == 1);
    if (_editPresetButton)
        _editPresetButton->setEnabled(count == 1);
    if (_removePresetButton)
        _removePresetButton->setEnabled(count >= 1);
}

//----------------------------------------------

void SettingsPage::sltEditProfile()
{
    const QStringList ids = selectedProfileIds();
    if (ids.size() != 1)
        return;
    editProfileById(ids.first());
}

//----------------------------------------------

void SettingsPage::sltEditProfileItem(QListWidgetItem *item)
{
    if (!item)
        return;
    editProfileById(item->data(Qt::UserRole).toString());
}

//----------------------------------------------

void SettingsPage::editProfileById(const QString &id)
{
    if (_kind != SettingsKindDefaults || id.isEmpty())
        return;
    LlmProfile profile = AppSettings::instance()->profileById(id);
    if (profile.id.isEmpty())
        return;
    if (!runProfileDialog(&profile, false))
        return;
    AppSettings::instance()->updateProfile(profile);
    loadProfiles();
    selectOnlyId(_profileList, profile.id);
    refreshProfilePreview();
    updateProfileActionButtons();
}

//----------------------------------------------

void SettingsPage::sltEditPreset()
{
    const QStringList ids = selectedPresetIds();
    if (ids.size() != 1)
        return;
    editPresetById(ids.first());
}

//----------------------------------------------

void SettingsPage::sltEditPresetItem(QListWidgetItem *item)
{
    if (!item)
        return;
    editPresetById(item->data(Qt::UserRole).toString());
}

//----------------------------------------------

void SettingsPage::editPresetById(const QString &id)
{
    if (id.isEmpty())
        return;
    WorkerPreset preset = AppSettings::instance()->workerPresetById(_kind, id);
    if (preset.id.isEmpty())
        return;
    if (!runPresetDialog(&preset, false))
        return;
    loadPresets();
    selectOnlyId(_presetList, preset.id);
    refreshPresetPreview();
    updatePresetActionButtons();
}

//----------------------------------------------

bool SettingsPage::runProfileDialog(LlmProfile *profile, bool isNew)
{
    if (!profile)
        return false;

    QDialog dialog(this);
    dialog.setWindowTitle(isNew ? tr("New profile") : tr("Model profile"));
    dialog.resize(560, 520);

    QLineEdit *nameEdit = new QLineEdit(&dialog);
    nameEdit->setPlaceholderText(tr("profile name"));
    QLineEdit *urlEdit = new QLineEdit(&dialog);
    urlEdit->setPlaceholderText(QString::fromUtf8("https://api.example.com/v1"));
    QLineEdit *modelEdit = new QLineEdit(&dialog);
    modelEdit->setPlaceholderText(tr("model id"));
    QLineEdit *tokenEdit = new QLineEdit(&dialog);
    tokenEdit->setEchoMode(QLineEdit::Password);
    tokenEdit->setPlaceholderText(tr("API token"));

    QComboBox *modalityCombo = new QComboBox(&dialog);
    modalityCombo->addItem(tr("LLM (text / agent)"), int(WorkerTaskKindLlm));
    modalityCombo->addItem(tr("Image generation"), int(WorkerTaskKindImageGeneration));
    modalityCombo->addItem(tr("Speech (TTS/STT)"), int(WorkerTaskKindSpeech));
    modalityCombo->addItem(tr("Audio generation"), int(WorkerTaskKindAudioGeneration));
    modalityCombo->addItem(tr("Video generation"), int(WorkerTaskKindVideoGeneration));
    modalityCombo->addItem(tr("Embeddings"), int(WorkerTaskKindEmbedding));
    modalityCombo->addItem(tr("Decisions"), int(WorkerTaskKindDecisions));
    modalityCombo->addItem(tr("Other"), int(WorkerTaskKindOther));

    QLineEdit *purposeEdit = new QLineEdit(&dialog);
    purposeEdit->setPlaceholderText(
        tr("briefly: what task this model is for, e.g. image generation / segmentation"));
    QLineEdit *balanceUrlEdit = new QLineEdit(&dialog);
    balanceUrlEdit->setPlaceholderText(
        tr("empty = auto; DeepSeek /user/balance, Qwen /api/v1/quotas"));
    QLineEdit *balancePathEdit = new QLineEdit(&dialog);
    balancePathEdit->setPlaceholderText(
        tr("opt. JSON path: data.credits or balance_infos.0.total_balance"));

    QLineEdit *requestPathEdit = new QLineEdit(&dialog);
    requestPathEdit->setPlaceholderText(
        tr("empty = standard path of the task class; otherwise a path from the API address or a full URL"));
    requestPathEdit->setToolTip(
        tr("Where to send the generation request. Needed when the provider has a non-standard path."));
    QLineEdit *taskPathEdit = new QLineEdit(&dialog);
    taskPathEdit->setPlaceholderText(
        tr("empty = link from the response or /tasks/{id}; template with {id}"));
    taskPathEdit->setToolTip(
        tr("Polling an async task. {id} is replaced with the id from the response."));
    QLineEdit *catalogUrlEdit = new QLineEdit(&dialog);
    catalogUrlEdit->setPlaceholderText(
        tr("empty = /models; catalog with the model parameter schema"));
    catalogUrlEdit->setToolTip(
        tr("Where to get allowed model parameters and their values for workers."));
    QLineEdit *extraBodyEdit = new QLineEdit(&dialog);
    extraBodyEdit->setPlaceholderText(
        tr("JSON object added to every generation request: {\"key\": value}"));
    extraBodyEdit->setToolTip(
        tr("Constant request fields for this model. Fields from the worker task take priority."));

    QSpinBox *toolSpin = new QSpinBox(&dialog);
    toolSpin->setMinimum(2);
    toolSpin->setMaximum(10000);
    toolSpin->setSingleStep(10);
    toolSpin->setMinimumWidth(80);

    QSpinBox *capSpin = new QSpinBox(&dialog);
    capSpin->setRange(0, 4000000);
    capSpin->setSingleStep(1024);
    capSpin->setSpecialValueText(tr("model window"));
    capSpin->setMinimumWidth(110);
    capSpin->setToolTip(
        tr("0 — full model window. You can set an exact number, including one equal to the window. "
           "Otherwise history is compressed earlier, at this cap."));

    QPushButton *capButton = new QPushButton(tr("model window"), &dialog);
    capButton->setToolTip(tr("Use the window size obtained from API /models."));

    auto updateCapMode = [&]() {
        const QString baseUrl = urlEdit->text().trimmed();
        const QString modelName = modelEdit->text().trimmed();
        const bool fromApi = OpenAiCompatibleClient::hasApiContextWindow(baseUrl, modelName);
        const int keep = capSpin->value();
        capButton->setEnabled(fromApi);
        if (fromApi)
        {
            capSpin->setRange(0, 4000000);
            capSpin->setSpecialValueText(tr("model window"));
            capSpin->setToolTip(
                tr("0 — full model window. You can set an exact number, including one equal to the window. "
                   "Otherwise history is compressed earlier, at this cap."));
            if (keep > 0)
                capSpin->setValue(keep);
        }
        else
        {
            capSpin->setSpecialValueText(QString());
            capSpin->setRange(1024, 4000000);
            capSpin->setToolTip(
                tr("The API did not report the window size. Set the context cap as a number."));
            if (keep >= 1024)
                capSpin->setValue(keep);
        }
    };

    auto requestCatalog = [&]() {
        const QString baseUrl = urlEdit->text().trimmed();
        const QString modelName = modelEdit->text().trimmed();
        if (!baseUrl.isEmpty() && !modelName.isEmpty())
        {
            OpenAiCompatibleClient::fetchContextCatalog(
                baseUrl, tokenEdit->text().trimmed(), modelName);
        }
        updateCapMode();
    };

    auto applyProfile = [&](const LlmProfile &source) {
        nameEdit->setText(source.name);
        urlEdit->setText(source.baseUrl);
        modelEdit->setText(source.model);
        tokenEdit->setText(source.apiKey);
        int index = modalityCombo->findData(int(source.modality));
        if (index < 0)
            index = 0;
        modalityCombo->setCurrentIndex(index);
        purposeEdit->setText(source.purpose);
        balanceUrlEdit->setText(source.balanceUrl);
        balancePathEdit->setText(source.balanceJsonPath);
        requestPathEdit->setText(source.requestPath);
        taskPathEdit->setText(source.taskPath);
        catalogUrlEdit->setText(source.catalogUrl);
        extraBodyEdit->setText(source.extraBody);
        toolSpin->setValue(qMax(2, source.maxToolIterations));
        capSpin->setValue(source.contextCap);
        requestCatalog();
    };

    connect(capButton, &QPushButton::clicked, &dialog, [&]() {
        if (OpenAiCompatibleClient::hasApiContextWindow(
                urlEdit->text().trimmed(), modelEdit->text().trimmed()))
            capSpin->setValue(0);
    });
    connect(OpenAiCompatibleClient::catalogHub(), &LlmClient::contextWindowChanged,
            &dialog, [&]() { updateCapMode(); });
    connect(urlEdit, &QLineEdit::editingFinished, &dialog, [&]() { requestCatalog(); });
    connect(modelEdit, &QLineEdit::editingFinished, &dialog, [&]() { requestCatalog(); });
    connect(tokenEdit, &QLineEdit::editingFinished, &dialog, [&]() { requestCatalog(); });

    QPushButton *fromPreset = new QPushButton(tr("From preset…"), &dialog);
    connect(fromPreset, &QPushButton::clicked, &dialog, [&]() {
        LlmProfile picked;
        picked.id = profile->id;
        picked.apiKey = tokenEdit->text();
        picked.maxToolIterations = toolSpin->value();
        picked.contextCap = capSpin->value();
        if (!pickModelProfilePreset(&picked))
            return;
        picked.id = profile->id;
        if (picked.apiKey.trimmed().isEmpty())
            picked.apiKey = tokenEdit->text();
        picked.maxToolIterations = toolSpin->value();
        picked.contextCap = capSpin->value();
        applyProfile(picked);
    });

    QFormLayout *form = new QFormLayout();
    if (isNew)
    {
        QComboBox *sourceCombo = new QComboBox(&dialog);
        sourceCombo->addItem(tr("Do not copy"), QString());
        foreach (const LlmProfile &existing, AppSettings::instance()->profiles())
        {
            QString title = existing.name.trimmed();
            if (title.isEmpty())
                title = existing.model.trimmed();
            if (title.isEmpty())
                title = existing.id;
            sourceCombo->addItem(title, existing.id);
        }
        connect(sourceCombo,
                static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
                &dialog, [&](int) {
            const QString sourceId = sourceCombo->currentData().toString().trimmed();
            if (sourceId.isEmpty())
                return;
            LlmProfile source = AppSettings::instance()->profileById(sourceId);
            if (source.id.isEmpty())
                return;
            source.id = profile->id;
            const QString sourceName = source.name.trimmed().isEmpty()
                                       ? tr("Profile")
                                       : source.name.trimmed();
            const QString suffix = tr(" (copy)");
            source.name = sourceName.endsWith(suffix) ? sourceName : sourceName + suffix;
            applyProfile(source);
        });
        form->addRow(tr("Based on:"), sourceCombo);
    }
    form->addRow(tr("Profile name:"), nameEdit);
    form->addRow(tr("API address:"), urlEdit);
    form->addRow(tr("Model:"), modelEdit);
    form->addRow(tr("Token:"), tokenEdit);
    form->addRow(tr("API task class:"), modalityCombo);
    form->addRow(tr("Model purpose:"), purposeEdit);
    form->addRow(tr("Balance URL:"), balanceUrlEdit);
    form->addRow(tr("Balance JSON path:"), balancePathEdit);
    form->addRow(tr("Request path:"), requestPathEdit);
    form->addRow(tr("Task status path:"), taskPathEdit);
    form->addRow(tr("Model catalog:"), catalogUrlEdit);
    form->addRow(tr("Extra request fields:"), extraBodyEdit);
    form->addRow(tr("Function call limit:"), toolSpin);

    QHBoxLayout *capRow = new QHBoxLayout();
    capRow->addWidget(capSpin);
    capRow->addWidget(capButton);
    capRow->addStretch();
    form->addRow(tr("Context cap:"), capRow);

    QDialogButtonBox *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    if (QPushButton *ok = buttons->button(QDialogButtonBox::Ok))
        ok->setText(tr("OK"));
    if (QPushButton *cancel = buttons->button(QDialogButtonBox::Cancel))
        cancel->setText(tr("Cancel"));
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        const QString extra = extraBodyEdit->text().trimmed();
        if (!extra.isEmpty())
        {
            QJsonParseError pe;
            const QJsonDocument doc = QJsonDocument::fromJson(extra.toUtf8(), &pe);
            if (!doc.isObject())
            {
                QMessageBox box(QMessageBox::Warning, tr("Extra request fields"),
                                tr("A JSON object of the form {\"key\": value} is required.\n%1")
                                    .arg(pe.errorString()),
                                QMessageBox::Ok, &dialog);
                box.setButtonText(QMessageBox::Ok, tr("OK"));
                box.exec();
                return;
            }
        }
        profile->name = nameEdit->text().trimmed();
        profile->baseUrl = urlEdit->text().trimmed();
        profile->model = modelEdit->text().trimmed();
        profile->apiKey = tokenEdit->text().trimmed();
        profile->modality = WorkerTaskKind(modalityCombo->currentData().toInt());
        profile->purpose = purposeEdit->text().trimmed();
        profile->balanceUrl = balanceUrlEdit->text().trimmed();
        profile->balanceJsonPath = balancePathEdit->text().trimmed();
        profile->requestPath = requestPathEdit->text().trimmed();
        profile->taskPath = taskPathEdit->text().trimmed();
        profile->catalogUrl = catalogUrlEdit->text().trimmed();
        profile->extraBody = extra;
        profile->maxToolIterations = toolSpin->value();
        profile->contextCap = AppSettings::normalizeProfileContextCap(capSpin->value());
        dialog.accept();
    });

    QHBoxLayout *bottom = new QHBoxLayout();
    bottom->addWidget(fromPreset);
    bottom->addStretch();
    bottom->addWidget(buttons);

    QVBoxLayout *root = new QVBoxLayout(&dialog);
    root->addLayout(form);
    root->addLayout(bottom);
    applyProfile(*profile);
    nameEdit->setFocus();
    return dialog.exec() == QDialog::Accepted;
}

//----------------------------------------------

bool SettingsPage::runPresetDialog(WorkerPreset *preset, bool isNew)
{
    if (!preset)
        return false;

    QDialog dialog(this);
    dialog.setWindowTitle(isNew ? tr("New worker") : tr("Worker"));
    dialog.resize(560, 640);

    QComboBox *typeCombo = new QComboBox(&dialog);
    typeCombo->addItem(tr("Executor"), int(WorkerTypeExecutor));
    typeCombo->addItem(tr("Tool"), int(WorkerTypeTool));
    int typeIndex = typeCombo->findData(int(preset->type));
    if (typeIndex < 0)
        typeIndex = 0;
    typeCombo->setCurrentIndex(typeIndex);

    QComboBox *profileCombo = new QComboBox(&dialog);
    profileCombo->setMinimumWidth(280);
    fillProfileCombo(profileCombo, preset->profileId);
    if (!preset->profileId.isEmpty()
        && profileCombo->findData(preset->profileId) < 0)
    {
        profileCombo->insertItem(0, tr("profile not found"), preset->profileId);
        profileCombo->setCurrentIndex(0);
    }

    QGroupBox *specBox = new QGroupBox(tr("Specialization"), &dialog);
    QLineEdit *specEdit = new QLineEdit(specBox);
    specEdit->setPlaceholderText(tr("briefly: 3D models, office documents, …"));
    QTreeWidget *toolsTree = new QTreeWidget(specBox);
    toolsTree->setHeaderHidden(true);
    toolsTree->setMinimumHeight(220);
    toolsTree->setRootIsDecorated(true);
    toolsTree->setExpandsOnDoubleClick(true);

    auto catalogText = [](const QString &source) {
        if (source.isEmpty())
            return source;
        const QByteArray utf8 = source.toUtf8();
        const QString translated = QCoreApplication::translate(
            "ToolCatalog", utf8.constData());
        return translated.isEmpty() ? source : translated;
    };
    auto toolLabel = [&](const ToolOffer &offer) {
        return catalogText(offer.title);
    };
    auto addHeader = [&](const QString &title) {
        QTreeWidgetItem *header = new QTreeWidgetItem(toolsTree);
        header->setText(0, title);
        header->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
        QFont font = header->font(0);
        font.setBold(true);
        header->setFont(0, font);
        header->setData(0, Qt::UserRole, QString());
        header->setToolTip(0, tr("Check or uncheck all in this section. The arrow collapses the section."));
        header->setExpanded(true);
        return header;
    };
    auto addOffer = [&](QTreeWidgetItem *header, const ToolOffer &offer, bool checked) {
        QTreeWidgetItem *item = new QTreeWidgetItem(header);
        item->setText(0, toolLabel(offer));
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
        item->setCheckState(0, checked ? Qt::Checked : Qt::Unchecked);
        item->setData(0, Qt::UserRole, offer.id);
        QString tip = catalogText(offer.description);
        if (tip.isEmpty())
            tip = catalogText(offer.title);
        if (offer.decisionsOnly)
        {
            const QString only = tr("Decisions class only");
            if (tip.isEmpty())
                tip = only;
            else
                tip += QString::fromUtf8("\n") + only;
        }
        if (!tip.isEmpty())
        {
            item->setToolTip(0, QString::fromUtf8("<p style=\"margin:0\">%1</p>")
                                .arg(tip.toHtmlEscaped().replace(
                                         QString::fromUtf8("\n"),
                                         QString::fromUtf8("<br>"))));
        }
    };
    auto refreshSectionChecks = [&]() {
        const QSignalBlocker blocker(toolsTree);
        for (int i = 0; i < toolsTree->topLevelItemCount(); ++i)
        {
            QTreeWidgetItem *header = toolsTree->topLevelItem(i);
            int checked = 0;
            const int count = header->childCount();
            for (int c = 0; c < count; ++c)
            {
                if (header->child(c)->checkState(0) == Qt::Checked)
                    checked += 1;
            }
            const Qt::CheckState state = checked == 0
                                             ? Qt::Unchecked
                                             : (checked == count ? Qt::Checked
                                                                 : Qt::PartiallyChecked);
            header->setCheckState(0, state);
        }
    };

    const QList<ToolOffer> offers = ToolCatalog::instance()->offers();
    QStringList defaultIds = ToolCatalog::instance()->builtinIds();
    if (preset->toolIdsSet)
        defaultIds = preset->toolIds;
    // Every offer lands in the section named by its library. The built-in tools
    // without a library keep the "Built-in" section, so the browser tools can
    // show up as a separate "Web" category next to it and the MCP servers.
    QString sectionTitle;
    QTreeWidgetItem *section = 0;
    {
        const QSignalBlocker blocker(toolsTree);
        foreach (const ToolOffer &offer, offers)
        {
            const QString title = offer.libraryTitle.trimmed().isEmpty()
                                      ? tr("Built-in")
                                      : catalogText(offer.libraryTitle);
            if (title != sectionTitle)
            {
                sectionTitle = title;
                section = addHeader(sectionTitle);
            }
            if (section)
                addOffer(section, offer, defaultIds.contains(offer.id));
        }
        refreshSectionChecks();
    }
    toolsTree->expandAll();
    specEdit->setText(preset->specialization);
    connect(toolsTree, &QTreeWidget::itemChanged, &dialog,
            [&](QTreeWidgetItem *item, int) {
        if (!item)
            return;
        if (item->parent() == 0)
        {
            if (item->checkState(0) == Qt::PartiallyChecked)
                return;
            const QSignalBlocker blocker(toolsTree);
            const Qt::CheckState state = item->checkState(0);
            for (int i = 0; i < item->childCount(); ++i)
                item->child(i)->setCheckState(0, state);
            return;
        }
        refreshSectionChecks();
    });

    auto applySpecialization = [&](const WorkerPreset &source) {
        specEdit->setText(source.specialization);
        QStringList on = source.toolIdsSet
                         ? source.toolIds
                         : ToolCatalog::instance()->builtinIds();
        const QSignalBlocker blocker(toolsTree);
        for (int i = 0; i < toolsTree->topLevelItemCount(); ++i)
        {
            QTreeWidgetItem *header = toolsTree->topLevelItem(i);
            for (int c = 0; c < header->childCount(); ++c)
            {
                QTreeWidgetItem *item = header->child(c);
                const QString id = item->data(0, Qt::UserRole).toString();
                if (id.isEmpty())
                    continue;
                item->setCheckState(0, on.contains(id) ? Qt::Checked : Qt::Unchecked);
            }
        }
        refreshSectionChecks();
    };
    auto textProfile = [&]() {
        const LlmProfile profile = AppSettings::instance()->profileById(
            profileCombo->currentData().toString());
        return profile.id.isEmpty() || workerTaskKindUsesAgentChat(profile.modality);
    };
    auto updateSpecVisibility = [&]() {
        specBox->setVisible(textProfile());
    };

    QFormLayout *form = new QFormLayout();
    if (isNew)
    {
        QComboBox *sourceCombo = new QComboBox(&dialog);
        sourceCombo->addItem(tr("Do not copy"), QString());
        foreach (const WorkerPreset &existing,
                 AppSettings::instance()->workerPresets(_kind))
            sourceCombo->addItem(presetListLabel(existing), existing.id);
        connect(sourceCombo,
                static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
                &dialog, [&](int) {
            const QString sourceId = sourceCombo->currentData().toString().trimmed();
            if (sourceId.isEmpty())
                return;
            const WorkerPreset source =
                AppSettings::instance()->workerPresetById(_kind, sourceId);
            if (source.id.isEmpty())
                return;
            int index = typeCombo->findData(int(source.type));
            if (index < 0)
                index = 0;
            typeCombo->setCurrentIndex(index);
            int profileIndex = profileCombo->findData(source.profileId);
            if (profileIndex < 0)
            {
                profileCombo->insertItem(0, tr("profile not found"), source.profileId);
                profileIndex = 0;
            }
            profileCombo->setCurrentIndex(profileIndex);
            applySpecialization(source);
            updateSpecVisibility();
        });
        form->addRow(tr("Based on:"), sourceCombo);
    }
    form->addRow(tr("Worker type:"), typeCombo);
    form->addRow(tr("Model profile:"), profileCombo);
    connect(profileCombo,
            static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            &dialog, [&](int) { updateSpecVisibility(); });

    QDialogButtonBox *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    if (QPushButton *ok = buttons->button(QDialogButtonBox::Ok))
        ok->setText(tr("OK"));
    if (QPushButton *cancel = buttons->button(QDialogButtonBox::Cancel))
        cancel->setText(tr("Cancel"));
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        WorkerPreset trial = *preset;
        trial.type = WorkerType(typeCombo->currentData().toInt());
        trial.profileId = profileCombo->currentData().toString();
        if (textProfile())
        {
            trial.specialization = specEdit->text().trimmed();
            trial.toolIdsSet = true;
            trial.toolIds.clear();
            for (int i = 0; i < toolsTree->topLevelItemCount(); ++i)
            {
                QTreeWidgetItem *header = toolsTree->topLevelItem(i);
                for (int c = 0; c < header->childCount(); ++c)
                {
                    QTreeWidgetItem *item = header->child(c);
                    const QString id = item->data(0, Qt::UserRole).toString();
                    if (id.isEmpty() || item->checkState(0) != Qt::Checked)
                        continue;
                    trial.toolIds.append(id);
                }
            }
        }
        else
        {
            trial.specialization.clear();
            trial.toolIdsSet = false;
            trial.toolIds.clear();
        }
        QString error;
        if (isNew)
        {
            const QString id = AppSettings::instance()->addWorkerPreset(_kind, trial, &error);
            if (id.isEmpty())
            {
                QMessageBox box(QMessageBox::Warning, tr("Workers"), error,
                                QMessageBox::Ok, &dialog);
                box.setButtonText(QMessageBox::Ok, tr("OK"));
                box.exec();
                return;
            }
            trial.id = id;
        }
        else
        {
            AppSettings::instance()->updateWorkerPreset(_kind, trial, &error);
            if (!error.isEmpty())
            {
                QMessageBox box(QMessageBox::Warning, tr("Workers"), error,
                                QMessageBox::Ok, &dialog);
                box.setButtonText(QMessageBox::Ok, tr("OK"));
                box.exec();
                return;
            }
        }
        *preset = trial;
        if (_workers)
            _workers->reinstallIdleTools(trial.id);
        dialog.accept();
    });

    QVBoxLayout *specLayout = new QVBoxLayout(specBox);
    specLayout->addWidget(specEdit);
    specLayout->addWidget(toolsTree, 1);

    QVBoxLayout *root = new QVBoxLayout(&dialog);
    root->addLayout(form);
    root->addWidget(specBox, 1);
    root->addWidget(buttons);
    updateSpecVisibility();
    return dialog.exec() == QDialog::Accepted;
}

//----------------------------------------------

QWidget *SettingsPage::buildProjectBox()
{
    _projectBox = new QGroupBox(tr("Project"), this);
    QGroupBox *box = _projectBox;
    box->setObjectName(QString::fromUtf8("projectBox"));
    _projectPathLabel = new QLabel(box);
    _projectPathLabel->setWordWrap(true);
    _projectPathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    setProjectPath(QString());

    QVBoxLayout *layout = new QVBoxLayout(box);
    layout->addWidget(_projectPathLabel);
    return box;
}

//----------------------------------------------

QWidget *SettingsPage::buildSecurityBox()
{
    _securityBox = new QGroupBox(tr("Action control"), this);
    QGroupBox *box = _securityBox;

    _shellControlCheck = new QCheckBox(tr("Command line control"), box);
    _shellControlCheck->setToolTip(
        tr("Ask for confirmation before running commands. "
           "The \"always\" list applies to this settings scope."));
    _outsideFilesControlCheck = new QCheckBox(
        tr("Control of files outside the working directory"), box);
    _outsideFilesControlCheck->setToolTip(
        tr("Ask for confirmation when creating, changing, or deleting files outside the project."));
    _systemSettingsControlCheck = new QCheckBox(
        tr("Control of system settings changes"), box);
    _systemSettingsControlCheck->setToolTip(
        tr("Ask for confirmation for commands touching system settings "
           "(reg, netsh, sc, etc.), even if command line control is off."));

    connect(_shellControlCheck, SIGNAL(toggled(bool)), this, SLOT(sltControlToggled()));
    connect(_outsideFilesControlCheck, SIGNAL(toggled(bool)), this, SLOT(sltControlToggled()));
    connect(_systemSettingsControlCheck, SIGNAL(toggled(bool)), this, SLOT(sltControlToggled()));

    _permissionsList = new QListWidget(box);
    _permissionsList->setMinimumHeight(120);
    _revokeButton = new QPushButton(tr("Revoke permission"), box);
    connect(_revokeButton, SIGNAL(clicked()), this, SLOT(sltRevokePermission()));

    _permissionsHeadingLabel = new QLabel(tr("Granted \"always\" permissions:"), box);

    QVBoxLayout *layout = new QVBoxLayout(box);
    layout->addWidget(_shellControlCheck);
    layout->addWidget(_outsideFilesControlCheck);
    layout->addWidget(_systemSettingsControlCheck);
    layout->addWidget(_permissionsHeadingLabel);
    layout->addWidget(_permissionsList, 1);
    layout->addWidget(_revokeButton);
    return box;
}

//----------------------------------------------

void SettingsPage::loadControlFlags()
{
    AppSettings *s = AppSettings::instance();
    QSignalBlocker b1(_shellControlCheck);
    QSignalBlocker b2(_outsideFilesControlCheck);
    QSignalBlocker b3(_systemSettingsControlCheck);
    if (_shellControlCheck)
        _shellControlCheck->setChecked(s->shellControlEnabled(_kind));
    if (_outsideFilesControlCheck)
        _outsideFilesControlCheck->setChecked(s->outsideFilesControlEnabled(_kind));
    if (_systemSettingsControlCheck)
        _systemSettingsControlCheck->setChecked(s->systemSettingsControlEnabled(_kind));
}

//----------------------------------------------

void SettingsPage::refreshPermissionsList()
{
    if (!_permissionsList)
        return;
    _permissionsList->clear();
    foreach (const PermissionGrant &grant, AppSettings::instance()->permissionGrants(_kind))
    {
        QString line = grant.programKey;
        if (!grant.actionText.isEmpty() && grant.actionText != grant.programKey)
            line += QString::fromUtf8(" — ") + grant.actionText;
        QListWidgetItem *item = new QListWidgetItem(line, _permissionsList);
        item->setData(Qt::UserRole, grant.programKey);
    }
}

//----------------------------------------------

void SettingsPage::sltRevokePermission()
{
    if (!_permissionsList)
        return;
    QListWidgetItem *item = _permissionsList->currentItem();
    if (!item)
        return;
    AppSettings::instance()->removeAlwaysAllowedCommand(
        _kind, item->data(Qt::UserRole).toString());
    refreshPermissionsList();
}

//----------------------------------------------

void SettingsPage::sltControlToggled()
{
    AppSettings *s = AppSettings::instance();
    if (_shellControlCheck)
        s->setShellControlEnabled(_kind, _shellControlCheck->isChecked());
    if (_outsideFilesControlCheck)
        s->setOutsideFilesControlEnabled(_kind, _outsideFilesControlCheck->isChecked());
    if (_systemSettingsControlCheck)
        s->setSystemSettingsControlEnabled(_kind, _systemSettingsControlCheck->isChecked());
}

//----------------------------------------------

void SettingsPage::sltShowForwardedToggled(bool enabled)
{
    AppSettings::instance()->setShowForwardedContext(enabled);
}

//----------------------------------------------

void SettingsPage::sltDropLargeFilesToggled(bool enabled)
{
    AppSettings::instance()->setDropLargeContextFiles(enabled);
    if (_largeFileKbSpin)
        _largeFileKbSpin->setEnabled(enabled);
}

//----------------------------------------------

void SettingsPage::sltLargeFileKbChanged(int kb)
{
    AppSettings::instance()->setLargeContextFileKb(kb);
}

//----------------------------------------------

QWidget *SettingsPage::buildAppearanceBox()
{
    _appearanceBox = new QGroupBox(tr("Appearance"), this);
    QGroupBox *box = _appearanceBox;
    _fontSpin = new QSpinBox(box);
    _fontSpin->setRange(8, 24);
    _fontSpin->setSuffix(QString::fromUtf8(" pt"));
    _textColorButton = new QPushButton(box);
    _windowColorButton = new QPushButton(box);
    _panelColorButton = new QPushButton(box);
    _accentColorButton = new QPushButton(box);
    _chatUserColorButton = new QPushButton(box);
    _chatAssistantColorButton = new QPushButton(box);
    _chatOtherColorButton = new QPushButton(box);
    // The individual color pickers are gone: a theme file sets the palette.
    _textColorButton->hide();
    _windowColorButton->hide();
    _panelColorButton->hide();
    _accentColorButton->hide();
    _chatUserColorButton->hide();
    _chatAssistantColorButton->hide();
    _chatOtherColorButton->hide();
    _applyAppearanceButton = new QPushButton(tr("Apply appearance"), box);
    _themeCombo = new QComboBox(box);
    AppSettings *appearance = AppSettings::instance();
    // The theme name comes from the theme file and is data, not a tr() literal:
    // display it through the by-source translation and keep the raw name in the
    // item data, which is what applyTheme() needs.
    foreach (const QString &themeName, appearance->themeNames())
    {
        const QString shown = AppLocale::instance()->sourceText(themeName);
        _themeCombo->addItem(shown, themeName);
    }
    if (!appearance->currentTheme().isEmpty())
    {
        int index = _themeCombo->findData(appearance->currentTheme());
        if (index < 0)
            index = _themeCombo->findText(appearance->currentTheme(), Qt::MatchFixedString);
        if (index >= 0)
            _themeCombo->setCurrentIndex(index);
    }
    connect(_themeCombo, SIGNAL(activated(QString)), this, SLOT(sltThemeChanged()));
    connect(_textColorButton, SIGNAL(clicked()), this, SLOT(sltPickTextColor()));
    connect(_windowColorButton, SIGNAL(clicked()), this, SLOT(sltPickWindowColor()));
    connect(_panelColorButton, SIGNAL(clicked()), this, SLOT(sltPickPanelColor()));
    connect(_accentColorButton, SIGNAL(clicked()), this, SLOT(sltPickAccentColor()));
    connect(_chatUserColorButton, SIGNAL(clicked()), this, SLOT(sltPickChatUserColor()));
    connect(_chatAssistantColorButton, SIGNAL(clicked()),
            this, SLOT(sltPickChatAssistantColor()));
    connect(_chatOtherColorButton, SIGNAL(clicked()), this, SLOT(sltPickChatOtherColor()));
    connect(_applyAppearanceButton, SIGNAL(clicked()), this, SLOT(sltApplyAppearance()));

    _appearanceForm = new QFormLayout(box);
    _appearanceForm->addRow(tr("Theme:"), _themeCombo);
    _appearanceForm->addRow(tr("Font size:"), _fontSpin);
    _appearanceForm->addRow(QString(), _applyAppearanceButton);
    return box;
}

//----------------------------------------------

void SettingsPage::sltPickTextColor()
{
    const QColor color = QColorDialog::getColor(AppSettings::instance()->textColor(),
                                                this, tr("Text color"));
    if (color.isValid())
        updateColorButton(_textColorButton, color);
}

//----------------------------------------------

void SettingsPage::sltPickWindowColor()
{
    const QColor color = QColorDialog::getColor(AppSettings::instance()->windowColor(),
                                                this, tr("Background color"));
    if (color.isValid())
        updateColorButton(_windowColorButton, color);
}

//----------------------------------------------

void SettingsPage::sltPickPanelColor()
{
    const QColor color = QColorDialog::getColor(AppSettings::instance()->panelColor(),
                                                this, tr("Panel color"));
    if (color.isValid())
        updateColorButton(_panelColorButton, color);
}

//----------------------------------------------

void SettingsPage::sltPickAccentColor()
{
    const QColor color = QColorDialog::getColor(AppSettings::instance()->accentColor(),
                                                this, tr("Accent color"));
    if (color.isValid())
        updateColorButton(_accentColorButton, color);
}

//----------------------------------------------

void SettingsPage::sltPickChatUserColor()
{
    const QColor color = QColorDialog::getColor(AppSettings::instance()->chatUserColor(),
                                                this, tr("User message color"));
    if (color.isValid())
        updateColorButton(_chatUserColorButton, color);
}

//----------------------------------------------

void SettingsPage::sltPickChatAssistantColor()
{
    const QColor color = QColorDialog::getColor(AppSettings::instance()->chatAssistantColor(),
                                                this, tr("Assistant message color"));
    if (color.isValid())
        updateColorButton(_chatAssistantColorButton, color);
}

//----------------------------------------------

void SettingsPage::sltPickChatOtherColor()
{
    const QColor color = QColorDialog::getColor(AppSettings::instance()->chatOtherColor(),
                                                this, tr("Other message color"));
    if (color.isValid())
        updateColorButton(_chatOtherColorButton, color);
}

//----------------------------------------------

void SettingsPage::sltApplyAppearance()
{
    AppSettings *s = AppSettings::instance();
    if (_fontSpin)
        s->setFontPointSize(_fontSpin->value());
    if (_themeCombo && !_themeCombo->currentText().isEmpty())
        s->applyTheme(_themeCombo->currentText());
    s->save();
    emit appearanceApplied();
}

//----------------------------------------------

void SettingsPage::sltThemeChanged()
{
    AppSettings *s = AppSettings::instance();
    if (!_themeCombo)
        return;
    QString theme = _themeCombo->currentData().toString();
    if (theme.isEmpty())
        theme = _themeCombo->currentText();
    if (theme.isEmpty())
        return;
    if (!s->applyTheme(theme))
        return;
    if (_fontSpin)
        s->setFontPointSize(_fontSpin->value());
    s->save();
    emit appearanceApplied();
}

//----------------------------------------------

QWidget *SettingsPage::buildMcpBox()
{
    _mcpBox = new QGroupBox(tr("MCP servers"), this);
    _mcpBox->setToolTip(
        tr("Connects external tools via the MCP protocol: "
           "a local program (stdio) or an HTTP address."));
    _mcpList = new QListWidget(_mcpBox);
    _mcpList->setMinimumHeight(120);
    _mcpAddButton = new QPushButton(tr("Add"), _mcpBox);
    _mcpEditButton = new QPushButton(tr("Edit"), _mcpBox);
    _mcpRemoveButton = new QPushButton(tr("Delete"), _mcpBox);
    _mcpRefreshButton = new QPushButton(tr("Refresh"), _mcpBox);
    QHBoxLayout *buttons = new QHBoxLayout();
    buttons->addWidget(_mcpAddButton);
    buttons->addWidget(_mcpEditButton);
    buttons->addWidget(_mcpRemoveButton);
    buttons->addWidget(_mcpRefreshButton);
    buttons->addStretch();
    QVBoxLayout *lay = new QVBoxLayout(_mcpBox);
    lay->addWidget(_mcpList);
    lay->addLayout(buttons);
    connect(_mcpAddButton, SIGNAL(clicked()), this, SLOT(sltMcpAdd()));
    connect(_mcpEditButton, SIGNAL(clicked()), this, SLOT(sltMcpEdit()));
    connect(_mcpRemoveButton, SIGNAL(clicked()), this, SLOT(sltMcpRemove()));
    connect(_mcpRefreshButton, SIGNAL(clicked()), this, SLOT(sltMcpRefresh()));
    connect(_mcpList, SIGNAL(itemDoubleClicked(QListWidgetItem*)),
            this, SLOT(sltMcpEdit()));
    connect(McpHub::instance(), SIGNAL(changed()), this, SLOT(sltMcpChanged()));
    refreshMcpList();
    return _mcpBox;
}

//----------------------------------------------

void SettingsPage::refreshMcpList()
{
    if (!_mcpList)
        return;
    const QString current = _mcpList->currentItem()
                            ? _mcpList->currentItem()->data(Qt::UserRole).toString()
                            : QString();
    const QSignalBlocker blocker(_mcpList);
    _mcpList->clear();
    foreach (const McpServerConfig &config, McpHub::instance()->servers())
    {
        const QString status = McpHub::instance()->statusText(config.id);
        QListWidgetItem *item = new QListWidgetItem(
            config.name + QString::fromUtf8(" — ") + status, _mcpList);
        item->setData(Qt::UserRole, config.id);
        if (config.id == current)
            _mcpList->setCurrentItem(item);
    }
}

//----------------------------------------------

bool SettingsPage::runMcpDialog(McpServerConfig *config, bool isNew)
{
    if (!config)
        return false;
    QDialog dialog(this);
    dialog.setWindowTitle(tr("MCP server"));
    dialog.resize(520, 460);
    QLineEdit *nameEdit = new QLineEdit(config->name, &dialog);
    QComboBox *transport = new QComboBox(&dialog);
    transport->addItem(QString::fromUtf8("stdio"), QString::fromUtf8("stdio"));
    transport->addItem(QString::fromUtf8("HTTP"), QString::fromUtf8("http"));
    const int transportIndex = transport->findData(config->transport);
    transport->setCurrentIndex(transportIndex < 0 ? 0 : transportIndex);
    QLineEdit *commandEdit = new QLineEdit(config->command, &dialog);
    commandEdit->setPlaceholderText(QString::fromUtf8("npx.cmd"));
    QLineEdit *argsEdit = new QLineEdit(config->arguments, &dialog);
    argsEdit->setPlaceholderText(
        QString::fromUtf8("-y @modelcontextprotocol/server-filesystem C:\\data"));
    QLineEdit *dirEdit = new QLineEdit(config->workDir, &dialog);
    QTextEdit *envEdit = new QTextEdit(&dialog);
    envEdit->setAcceptRichText(false);
    envEdit->setPlainText(config->environment);
    envEdit->setFixedHeight(72);
    QLineEdit *urlEdit = new QLineEdit(config->url, &dialog);
    urlEdit->setPlaceholderText(QString::fromUtf8("http://127.0.0.1:3000/mcp"));
    QTextEdit *headersEdit = new QTextEdit(&dialog);
    headersEdit->setAcceptRichText(false);
    headersEdit->setPlainText(config->headers);
    headersEdit->setFixedHeight(72);
    QCheckBox *enabledCheck = new QCheckBox(tr("Enabled"), &dialog);
    enabledCheck->setChecked(config->enabled);

    QWidget *stdioBox = new QWidget(&dialog);
    QFormLayout *stdioForm = new QFormLayout(stdioBox);
    stdioForm->setContentsMargins(0, 0, 0, 0);
    stdioForm->addRow(tr("Command:"), commandEdit);
    stdioForm->addRow(tr("Arguments:"), argsEdit);
    stdioForm->addRow(tr("Working directory:"), dirEdit);
    stdioForm->addRow(tr("Environment variables:"), envEdit);
    QWidget *httpBox = new QWidget(&dialog);
    QFormLayout *httpForm = new QFormLayout(httpBox);
    httpForm->setContentsMargins(0, 0, 0, 0);
    httpForm->addRow(tr("Address:"), urlEdit);
    httpForm->addRow(tr("Headers:"), headersEdit);

    QLabel *hint = new QLabel(
        tr("Program and arguments for stdio. On Windows use npx.cmd for npm. "
           "Each environment variable is a KEY=value line. "
           "HTTP headers are one \"Name: value\" per line."),
        &dialog);
    hint->setWordWrap(true);

    auto showTransport = [&]() {
        const bool http = transport->currentData().toString() == QString::fromUtf8("http");
        stdioBox->setVisible(!http);
        httpBox->setVisible(http);
    };
    showTransport();
    connect(transport, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            &dialog, [&](int) { showTransport(); });

    QFormLayout *form = new QFormLayout();
    form->addRow(tr("Name:"), nameEdit);
    form->addRow(tr("Transport:"), transport);
    QVBoxLayout *root = new QVBoxLayout(&dialog);
    root->addLayout(form);
    root->addWidget(stdioBox);
    root->addWidget(httpBox);
    root->addWidget(enabledCheck);
    root->addWidget(hint);
    QDialogButtonBox *buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    if (QPushButton *ok = buttons->button(QDialogButtonBox::Ok))
        ok->setText(tr("OK"));
    if (QPushButton *cancel = buttons->button(QDialogButtonBox::Cancel))
        cancel->setText(tr("Cancel"));
    root->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        const QString name = nameEdit->text().trimmed();
        if (name.isEmpty())
        {
            QMessageBox::warning(&dialog, tr("MCP server"), tr("Specify a name."));
            return;
        }
        const bool http = transport->currentData().toString() == QString::fromUtf8("http");
        if (!http && commandEdit->text().trimmed().isEmpty())
        {
            QMessageBox::warning(&dialog, tr("MCP server"), tr("Specify a command."));
            return;
        }
        if (http)
        {
            const QUrl url = QUrl::fromUserInput(urlEdit->text().trimmed());
            if (!url.isValid()
                || (url.scheme() != QString::fromUtf8("http")
                    && url.scheme() != QString::fromUtf8("https")))
            {
                QMessageBox::warning(&dialog, tr("MCP server"),
                                     tr("Specify an http or https address."));
                return;
            }
        }
        config->name = name;
        config->transport = http ? QString::fromUtf8("http") : QString::fromUtf8("stdio");
        config->command = commandEdit->text().trimmed();
        config->arguments = argsEdit->text();
        config->workDir = dirEdit->text().trimmed();
        config->environment = envEdit->toPlainText();
        config->url = urlEdit->text().trimmed();
        config->headers = headersEdit->toPlainText();
        config->enabled = enabledCheck->isChecked();
        dialog.accept();
    });
    Q_UNUSED(isNew);
    return dialog.exec() == QDialog::Accepted;
}

//----------------------------------------------

void SettingsPage::sltMcpAdd()
{
    McpServerConfig config;
    config.enabled = true;
    if (!runMcpDialog(&config, true))
        return;
    McpHub::instance()->addServer(config);
}

//----------------------------------------------

void SettingsPage::sltMcpEdit()
{
    if (!_mcpList || !_mcpList->currentItem())
        return;
    const QString id = _mcpList->currentItem()->data(Qt::UserRole).toString();
    McpServerConfig config;
    bool found = false;
    foreach (const McpServerConfig &item, McpHub::instance()->servers())
    {
        if (item.id != id)
            continue;
        config = item;
        found = true;
        break;
    }
    if (!found)
        return;
    if (!runMcpDialog(&config, false))
        return;
    McpHub::instance()->updateServer(config);
}

//----------------------------------------------

void SettingsPage::sltMcpRemove()
{
    if (!_mcpList || !_mcpList->currentItem())
        return;
    const QString id = _mcpList->currentItem()->data(Qt::UserRole).toString();
    const QString name = _mcpList->currentItem()->text();
    QMessageBox box(QMessageBox::Question, tr("MCP server"),
                    tr("Delete MCP server \"%1\"?").arg(name),
                    QMessageBox::Yes | QMessageBox::No, this);
    box.setButtonText(QMessageBox::Yes, tr("Delete"));
    box.setButtonText(QMessageBox::No, tr("Cancel"));
    if (box.exec() != QMessageBox::Yes)
        return;
    McpHub::instance()->removeServer(id);
}

//----------------------------------------------

void SettingsPage::sltMcpRefresh()
{
    McpHub::instance()->reconnectAll();
}

//----------------------------------------------

void SettingsPage::sltMcpChanged()
{
    refreshMcpList();
    if (_workers)
        _workers->reinstallIdleTools();
}

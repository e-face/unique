#ifndef SETTINGSPAGE_H
#define SETTINGSPAGE_H

#include "appsettings.h"
#include "mcphub.h"
#include "workertypes.h"
//----------------------------------------------
#include <QColor>
#include <QHash>
#include <QKeySequence>
#include <QScrollArea>

class QAction;
class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QTextEdit;
class QFormLayout;
class QPushButton;
class QProgressBar;
class QSpinBox;
class QSpinBox;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;
class WorkerManager;

//----------------------------------------------

/**
 * @brief Settings page of one set: program defaults, or the project.
 *
 * SettingsKindDefaults is config/ next to the executable; full model profiles live only here.
 * SettingsKindProject is ___project___/; presets and limits refer to program
 * profiles by id. UI appearance is only on the defaults page.
 */
class SettingsPage : public QScrollArea
{
    Q_OBJECT
public:
    explicit SettingsPage(SettingsKind kind, QWidget *parent = 0);

    SettingsKind kind() const;
    QCheckBox  *inspectCheck() const;
    void setProjectPath(QString path);
    void setWorkerManager(WorkerManager *manager);

    void loadAppearance();
    void applyTheme();
    void refreshPermissionsList();
    void loadControlFlags();
    void loadProfiles();
    void commitCurrentProfile();
    void reloadAll();
    void reloadWorkerLimits();
    /** Scroll the page to one of its sections by a short id (models, workers, …). */
    bool scrollToSection(const QString &section);

public slots:
    void retranslateUi();

signals:
    void appearanceApplied();
    void profilesChanged();
    /** A key combination of the project was changed, reset or cleared. */
    void hotkeysChanged();
    /** Delete live workers of the current project that used the profile. */
    void removeWorkersForProfile(const QString &profileId);

private slots:
    void sltProjectSettingsChanged();
    void fillAutocompleteProfiles();
    void sltAcProfileChanged(int index);
    void sltAcMaxTokensChanged(int value);
    void sltAcDelayChanged(int value);
    void sltAcContextCharsChanged(int value);
    void sltLocalLaunchModeChanged(int index);
    void refreshLocalLaunchMode();
    void sltPickTextColor();
    void sltPickWindowColor();
    void sltPickPanelColor();
    void sltPickAccentColor();
    void sltPickChatUserColor();
    void sltPickChatAssistantColor();
    void sltPickChatOtherColor();
    void sltApplyAppearance();
    void sltRevokePermission();
    void sltControlToggled();
    void sltShowForwardedToggled(bool enabled);
    void sltDropLargeFilesToggled(bool enabled);
    void sltLargeFileKbChanged(int kb);
    void sltProfileSelected();
    void sltProfileFieldChanged();
    void sltAddProfile();
    void sltCopyProfile();
    void sltRemoveProfile();
    void sltEditProfile();
    void sltEditProfileItem(QListWidgetItem *item);
    void sltWorkerLimitsChanged();
    void sltUseModelContext();
    void sltCatalogWindowsUpdated();
    void sltPresetSelected();
    void sltPresetFieldChanged();
    void sltAddPreset();
    void sltCopyPreset();
    void sltRemovePreset();
    void sltEditPreset();
    void sltEditPresetItem(QListWidgetItem *item);
    void sltRootPresetChanged();
    void sltBlitzPresetChanged();
    void loadPresets();
    void scheduleLoadPresets();
    void fillRootPresetCombo();
    void fillBlitzPresetCombo();
    void sltLanguageComboChanged(int index);
    void sltModelLanguageComboChanged(int index);
    void sltMcpAdd();
    void sltMcpEdit();
    void sltMcpRemove();
    void sltMcpRefresh();
    void sltMcpChanged();
    void sltThemeChanged();
    void sltHotkeyChange();
    void sltHotkeyReset();
    void sltHotkeyResetAll();
    void sltLocalDownload();
    void sltLocalRemove();
    void sltLocalLicense();
    void sltLocalProgress(QString id, int percent);
    void sltLocalFinished(QString id, bool ok, QString error);
    void refreshLocalModels();

protected:
    /** Keys pressed while a combination is being captured. */
    virtual bool eventFilter(QObject *watched, QEvent *event);
    /** Leaving the page drops a capture that is still waiting for keys. */
    virtual void hideEvent(QHideEvent *event);
    /** The height of the hot key rows follows the interface font and the style. */
    virtual void changeEvent(QEvent *event);

private:
    void updateColorButton(QPushButton *button, const QColor &color);
    QWidget *buildLanguageBox();
    QWidget *buildMcpBox();
    void refreshMcpList();
    bool runMcpDialog(McpServerConfig *config, bool isNew);
    QWidget *buildApiBox();
    QWidget *buildWorkersBox();
    QWidget *buildProjectBox();
    QWidget *buildSecurityBox();
    QWidget *buildAppearanceBox();
    QWidget *buildHotkeysBox();
    void reloadHotkeys();
    void updateHotkeyColumns();
    void startHotkeyCapture(const QString &id, bool keepChain);
    void stopHotkeyCapture();
    void takeHotkeyShortcuts();
    void restoreHotkeyShortcuts();
    void applyHotkeyKey(const QString &sequence);
    void showHotkeyPrompt();
    void loadWorkerLimits();
    void updateProfileCapHint();
    void requestContextCatalogs();
    void loadCurrentProfileFields();
    QString currentProfileId() const;
    QStringList selectedProfileIds() const;
    QStringList selectedPresetIds() const;
    void refreshProfilePreview();
    void refreshPresetPreview();
    void updateProfileActionButtons();
    void updatePresetActionButtons();
    QString profilePreviewHtml(const LlmProfile &profile) const;
    QString presetPreviewHtml(const WorkerPreset &preset) const;
    void setPreviewHtml(QTextEdit *edit, const QString &html);
    QString modalityTitle(WorkerTaskKind kind) const;
    QString workerTypeTitle(WorkerType type) const;
    bool runProfileDialog(LlmProfile *profile, bool isNew);
    bool runPresetDialog(WorkerPreset *preset, bool isNew);
    void editProfileById(const QString &id);
    void editPresetById(const QString &id);
    bool pickModelProfilePreset(LlmProfile *outProfile);
    void fillPresetProfileCombo();
    QString currentPresetId() const;
    QString presetListLabel(const WorkerPreset &preset) const;

    SettingsKind _kind;
    WorkerManager *_workers;
    QGroupBox   *_viewBox;
    QGroupBox   *_contextBox;
    QGroupBox   *_apiBox;
    QGroupBox   *_workersBox;
    QGroupBox   *_projectBox;
    QGroupBox   *_securityBox;
    QGroupBox   *_appearanceBox;
    QGroupBox   *_languageGroup;
    QComboBox   *_languageCombo;
    QComboBox   *_modelLanguageCombo;
    QLabel      *_permissionsHeadingLabel;
    QFormLayout *_profileForm;
    QFormLayout *_presetForm;
    QFormLayout *_rootForm;
    QFormLayout *_limitsForm;
    QFormLayout *_appearanceForm;
    QFormLayout *_languageForm;
    QPushButton *_revokeButton;
    QPushButton *_applyAppearanceButton;
    QListWidget *_profileList;
    QLineEdit   *_profileNameEdit;
    QLineEdit   *_profileUrlEdit;
    QLineEdit   *_profileModelEdit;
    QLineEdit   *_profileTokenEdit;
    QComboBox   *_profileModalityCombo;
    QLineEdit   *_profilePurposeEdit;
    QLineEdit   *_profileBalanceUrlEdit;
    QLineEdit   *_profileBalancePathEdit;
    QSpinBox    *_profileToolIterSpin;
    QSpinBox    *_profileCapSpin;
    QLabel      *_profileCapHint;
    QPushButton *_profileCapModelButton;
    QPushButton *_addProfileButton;
    QPushButton *_copyProfileButton;
    QPushButton *_editProfileButton;
    QPushButton *_removeProfileButton;
    QTextEdit   *_profilePreview;
    QListWidget *_presetList;
    QComboBox   *_presetTypeCombo;
    QComboBox   *_presetProfileCombo;
    QComboBox   *_rootPresetCombo;
    QComboBox   *_blitzPresetCombo;
    QPushButton *_addPresetButton;
    QPushButton *_copyPresetButton;
    QPushButton *_editPresetButton;
    QPushButton *_removePresetButton;
    QTextEdit   *_presetPreview;
    QSpinBox    *_maxDepthSpin;
    QSpinBox    *_maxConcurrentSpin;
    QSpinBox    *_llmTimeoutSpin;
    bool         _pendingProfileCapWindow;
    QLabel      *_projectPathLabel;
    QCheckBox   *_inspectCheck;
    QCheckBox   *_showForwardedCheck;
    QCheckBox   *_dropLargeFilesCheck;
    QSpinBox    *_largeFileKbSpin;
    QFormLayout *_contextForm;
    QCheckBox   *_shellControlCheck;
    QCheckBox   *_outsideFilesControlCheck;
    QCheckBox   *_systemSettingsControlCheck;
    QListWidget *_permissionsList;
    QSpinBox    *_fontSpin;
    QComboBox   *_themeCombo = 0;
    QPushButton *_textColorButton;
    QPushButton *_windowColorButton;
    QPushButton *_panelColorButton;
    QPushButton *_accentColorButton;
    QPushButton *_chatUserColorButton;
    QPushButton *_chatAssistantColorButton;
    QPushButton *_chatOtherColorButton;
    bool         _updatingProfiles;
    bool         _updatingPresets;
    QTimer      *_presetsReloadTimer;
    QGroupBox   *_mcpBox;
    QListWidget *_mcpList;
    QPushButton *_mcpAddButton;
    QPushButton *_mcpEditButton;
    QPushButton *_mcpRemoveButton;
    QPushButton *_mcpRefreshButton;
    QGroupBox   *_hotkeysBox;
    QTreeWidget *_hotkeysTree;
    QPushButton *_hotkeysResetAllButton;
    /** Id of the action whose combination is being captured; empty — none. */
    QString      _hotkeyCaptureId;
    /** Actions already asked about while one chain of conflicts is resolved. */
    QStringList  _hotkeyChain;
    /** Combinations of the window actions, taken away while keys are captured. */
    QList<QPair<QAction *, QKeySequence> > _hotkeySavedShortcuts;

    // Section "Local models": one row per catalog entry.
    QWidget *buildLocalModelsBox();
    /** Section "Request autocomplete": profile, length and delay of the hint. */
    QWidget *buildAutocompleteBox();
    QGroupBox   *_autocompleteBox = 0;
    QFormLayout *_acForm = 0;             // labels of the autocomplete section
    QComboBox   *_acProfileCombo = 0;
    QSpinBox    *_acMaxTokensSpin = 0;
    QSpinBox    *_acDelaySpin = 0;
    QSpinBox    *_acContextSpin = 0;
    QComboBox   *_localLaunchCombo = 0;
    QLabel      *_localLaunchLabel = 0;
    QLabel      *_localModelsMissing = 0;
    QLabel      *_localGpuLabel = 0;
    QGroupBox   *_localModelsBox = 0;
    QScrollArea *_localModelsScroll = 0;
    /** Ids of the local model rows in the order they are shown (by size). */
    QStringList  _localModelOrder;
    QHash<QString, QLabel *>       _localModelState;
    QHash<QString, QLabel *>       _localModelProfile;
    QHash<QString, QProgressBar *> _localModelBar;
    QHash<QString, QPushButton *>  _localModelDownload;
    QHash<QString, QPushButton *>  _localModelRemove;
    QHash<QString, QPushButton *>  _localModelLicenseButton;
    /** Creates the profile of a downloaded model once and keeps it in step. */
    void ensureLocalProfile(const QString &id);
};

#endif // SETTINGSPAGE_H

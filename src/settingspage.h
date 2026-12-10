#ifndef SETTINGSPAGE_H
#define SETTINGSPAGE_H

#include "appsettings.h"
#include "mcphub.h"
#include "workertypes.h"
//----------------------------------------------
#include <QColor>
#include <QScrollArea>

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
class QSpinBox;
class QTimer;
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

public slots:
    void retranslateUi();

signals:
    void appearanceApplied();
    void profilesChanged();
    /** Delete live workers of the current project that used the profile. */
    void removeWorkersForProfile(const QString &profileId);

private slots:
    void sltProjectSettingsChanged();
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
    void loadPresets();
    void scheduleLoadPresets();
    void fillRootPresetCombo();
    void sltLanguageComboChanged(int index);
    void sltModelLanguageComboChanged(int index);
    void sltMcpAdd();
    void sltMcpEdit();
    void sltMcpRemove();
    void sltMcpRefresh();
    void sltMcpChanged();
    void sltThemeChanged();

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
    QComboBox   *_themeCombo;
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
};

#endif // SETTINGSPAGE_H

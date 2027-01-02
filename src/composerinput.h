#ifndef COMPOSERINPUT_H
#define COMPOSERINPUT_H

#include "requesthistory.h"
#include "llmtypes.h"
//----------------------------------------------
#include <QFrame>
#include <QList>
#include <QPixmap>
#include <QString>
#include <QStringList>

class ComposerEditor;
class QCheckBox;
class QComboBox;
class QEvent;
class QHBoxLayout;
class QHideEvent;
class QKeyEvent;
class QLabel;
class QListWidget;
class QMimeData;
class QMoveEvent;
class QMouseEvent;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QResizeEvent;
class QScrollArea;
class QToolButton;
class QVBoxLayout;
class QWidget;

//----------------------------------------------

/**
 * @brief Chat-composer input: attachment previews inside the frame,
 *        a plus button, Send/Stop, drag-and-drop files, and paste from the clipboard.
 */
class ComposerInput : public QFrame
{
    Q_OBJECT
public:
    explicit ComposerInput(QWidget *parent = 0);

    QPlainTextEdit *editor() const;
    QString text() const;
    void clearText();
    /** Replaces the typed request without treating it as user input: no
        history change, no autocomplete request, no focus change. */
    void setDraftText(const QString &text);
    /** The minimum height of the frame from its visible contents, so a splitter
        cannot squeeze the editor, attachments and toolbar over each other. */
    virtual QSize minimumSizeHint() const;
    void setPlaceholder(QString text);
    void setCapsHint(QString text, QString toolTip = QString());
    void setAttachments(const QStringList &relativePaths,
                        const QList<QPixmap> &thumbs);
    /** True while the list of the sent requests is shown above the field. */
    bool isHistoryListShown() const;
    void activateAttachment(int index);
    void setSendEnabled(bool on);
    void setStopEnabled(bool on);
    bool isSendEnabled() const;
    void setComposerEnabled(bool on);
    void setSchemaAvailable(bool on);
    /** Enables or disables the thinking level button for the active model. */
    void setThinkingAvailable(bool on);
    void setVersionControl(bool visible, QString branch, bool enabled);
    void setReadOnly(bool on);
    /** Narrow fill under the editor. No caption. Hidden when @p visible is false. */
    void setContextUsage(int usedTokens, int limitTokens, bool visible);
    void applyTheme(QString panel, QString input, QString text, QString border,
                    QString muted, QString accent);
    void retranslateUi();
    /** Recent chat text sent to the model along with the typed request. */
    void setAutocompleteContext(const QString &context);
    /** Restarts the completion timer after a settings change. */
    void refreshAutocompleteSettings();
    /** Finish voice input and keep the recognized words in the editor. */
    void commitSpeech();

signals:
    void sendClicked();
    void stopClicked();
    void plusClicked();
    void schemaClicked();
    void vcsActionRequested(QString actionId);
    void removeAttachmentRequested(int index);
    void filesDropped(const QStringList &absolutePaths);
    void pasteHint(QString text, bool force);
    void attachmentOpenRequested(QString relativePath);
    /** A request was taken from the history: these files replace the attached ones. */
    void historyAttachmentsChosen(QStringList relativePaths);

protected:
    virtual bool eventFilter(QObject *watched, QEvent *event);
    virtual void dragEnterEvent(QDragEnterEvent *event);
    virtual void dragMoveEvent(QDragMoveEvent *event);
    virtual void dragLeaveEvent(QDragLeaveEvent *event);
    virtual void dropEvent(QDropEvent *event);
    virtual void paintEvent(QPaintEvent *event);
    /** The list of the history keeps the place above the field when the frame moves or grows. */
    virtual void resizeEvent(QResizeEvent *event);
    virtual void moveEvent(QMoveEvent *event);
    /** A click in the field closes the list of the history. */
    virtual void mousePressEvent(QMouseEvent *event);
    /** Leaving the screen closes the list of the history. */
    virtual void hideEvent(QHideEvent *event);
    virtual void changeEvent(QEvent *event);

private slots:
    void sltRemoveChip();
    void sltCommandsClicked();
    void sltUpdateCommandsButton();
    void sltAutoApproveToggled(bool checked);
    void sltThinkingClicked();
    void sltDisplayOptionsChanged();
    void sltVcsActivated(int index);
    void sltMicClicked();
    void sltSpeechTranscript(QString text);
    void sltSpeechFailed(QString message);
    void sltSpeechListening(bool on);
    /** Typing, pasting and undo drop the list of the history. */
    void sltComposerContentsChanged();
    /** A moved caret leaves the ghost behind. */
    void sltComposerCursorMoved();
    /** The delay after the last keystroke has passed: ask the model. */
    void sltAutoTimeout();
    /** The model answered: show the continuation as a ghost text. */
    void sltAutoCompleted(QString suggestion);

private:
    friend class ComposerEditor;

    void rebuildChips(const QStringList &relativePaths, const QList<QPixmap> &thumbs);
    bool handlePasteMime(const QMimeData *mime);
    bool acceptDrop(const QMimeData *mime) const;
    QStringList absolutePathsFromMime(const QMimeData *mime) const;
    void updateAttachStripVisible();
    int editorMinimumHeight() const;
    int computedMinimumHeight() const;
    void updateMinimumHeightFromContents();
    /** A parent for the history panel that is not a QSplitter pane. */
    QWidget *historyHost() const;
    void setDropHighlight(bool on);
    bool handleChildDrag(QEvent *event);
    void applySpeechText(const QString &said);
    void updateMicAppearance();
    void refreshContextMeter();
    void scheduleAutocomplete();
    //--- list of the repository actions of the "Actions" combo
    void styleVcsActions();
    //--- history of the sent requests (the panel above the field)
    void ensureHistoryPanel();
    void styleHistoryPanel();
    void positionHistoryPanel();
    //--- thinking level slider popup
    void closeThinkingPopup();
    void refreshThinkingButton();
    void applyThinkingLevel(ThinkingLevel level);
    QString thinkingLevelName(ThinkingLevel level) const;
    void fillHistoryPanel();
    bool showHistoryList();
    void hideHistoryList();
    bool isHistoryListVisible() const;
    void moveHistorySelection(int delta);
    void applyHistoryEntry(int index);
    /** The cursor stands on the first visual line of the request. */
    bool isCursorOnFirstLine() const;
    bool historyKeyPressed(QKeyEvent *key);

    QWidget        *_attachHost;
    QHBoxLayout    *_attachLayout;
    QHBoxLayout    *_toolbarLayout;
    QScrollArea    *_attachScroll;
    QPlainTextEdit *_editor;
    QProgressBar   *_contextMeter;
    int             _contextUsed;
    int             _contextLimit;
    bool            _contextVisible;
    QLabel         *_capsHint;
    QToolButton    *_plusButton;
    QToolButton    *_commandsButton;
    QPushButton    *_schemaButton;
    QLabel         *_vcsBranch;
    QComboBox      *_vcsActions;
    QCheckBox      *_autoApproveBox;
    QPushButton    *_thinkingButton;
    QWidget        *_thinkingPopup;
    bool            _thinkingSupported;
    bool            _composerEnabled;
    QPushButton    *_stopButton;
    QPushButton    *_micButton;
    QPushButton    *_sendButton;
    class SpeechInput *_speech;
    QString         _speechPrefix;
    QString         _micIdleColor;
    QString         _micLiveColor;
    bool            _dropHighlight;
    QStringList     _attachmentPaths;
    //--- history of the sent requests
    QListWidget             *_historyPanel;
    //--- autocomplete of the request
    class QTimer           *_autoTimer;
    QString                 _autoContext;
    QList<RequestHistoryItem> _historyItems;
    int                      _historyIndex;
    int                      _historyRowHeight;
    bool                     _settingDraft;
    QString                  _themePanel;
    QString                  _themeInput;
    QString                  _themeText;
    QString                  _themeBorder;
    QString                  _themeMuted;
    QString                  _themeAccent;
};

#endif // COMPOSERINPUT_H

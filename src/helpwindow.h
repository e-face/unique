#ifndef HELPWINDOW_H
#define HELPWINDOW_H

#include <QStringList>
#include <QWidget>

class QHideEvent;
class QLabel;
class QLineEdit;
class QPushButton;
class QSplitter;
class QTimer;
class QStackedWidget;
class QTextBrowser;
class QTreeWidget;
class QTreeWidgetItem;

//----------------------------------------------

/**
 * @brief The built-in help: contents tree, search with fragments, page view.
 *
 * A separate window, not a tab. Links of the unique:// scheme are parsed here
 * and sent to the main window: it knows the real tabs, docks and dialogs.
 */
class HelpWindow : public QWidget
{
    Q_OBJECT
public:
    explicit HelpWindow(QWidget *parent = 0);
    virtual ~HelpWindow();

    /** Show the window on a page by id. Empty keeps the current page. */
    void showHelp(const QString &pageId = QString());
    void openPage(const QString &pageId);
    void applyTheme();
    void retranslateUi();

signals:
    /** unique://page/<id>: show a page of the main window and hide the help. */
    void requestOpenPage(const QString &target);
    /** unique://dialog/<id>[/<arg>]: open a dialog or a panel of Unique. */
    void requestOpenDialog(const QString &dialog, const QString &arg);
    /** unique://menu/<menu>[/<item>]: pop up that menu of the main window. */
    void requestOpenMenu(const QString &menu, const QString &item);

protected:
    virtual void changeEvent(QEvent *event);
    virtual void hideEvent(QHideEvent *event);

private slots:
    void sltSearchChanged(const QString &text);
    void sltContentsClicked(QTreeWidgetItem *item, int column);
    void sltHitClicked(QTreeWidgetItem *item, int column);
    void sltAnchorClicked(const QUrl &url);
    void sltBack();
    void sltForward();

private:
    void showPage(const QString &pageId, bool remember);
    void fillContents();
    void fillResults(const QString &query);
    void updateHistoryButtons();
    void markMatch(const QString &query, int occurrence);
    /** Explain where the help was expected when the index gave no pages. */
    void showMissingHelp();
    /** Keep the current item of the contents tree on the open page. */
    void syncContentsSelection();
    QString currentPage() const;
    void saveSplitterState();

    QLabel         *_leftTitle;
    QLineEdit      *_search;
    QTreeWidget    *_contents;
    QTreeWidget    *_results;
    QStackedWidget *_left;
    QTextBrowser   *_view;
    QPushButton    *_back;
    QPushButton    *_forward;
    QStringList     _history;
    int             _historyPos;
    QString         _page;
    QString         _query;
    QSplitter      *_splitter;
    QTimer         *_splitterSaveTimer;
};

#endif // HELPWINDOW_H

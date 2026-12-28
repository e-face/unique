#include "helpwindow.h"

#include <QApplication>
#include <QAbstractTextDocumentLayout>
#include <QDir>
#include <QEvent>
#include <QHideEvent>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPalette>
#include <QPushButton>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSplitter>
#include <QSplitterHandle>
#include <QStackedWidget>
#include <QStyledItemDelegate>
#include <QStyle>
#include <QTextBrowser>
#include <QTextDocument>
#include <QTextEdit>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QUrl>
#include <QVBoxLayout>

#include "appsettings.h"
#include "helpstore.h"

//----------------------------------------------

/**
 * Background of a selected row: the accent colour of the theme.
 *
 * It is taken from the theme on every call and never from the system highlight
 * (or from the selection colour of the main window), so both lists of the help
 * window look the same from the first paint and after any theme change.
 */
static QColor helpSelectionBackground()
{
    AppSettings *s = AppSettings::instance();
    return s->accentColor();
}

/**
 * Text colour on the selection background: the theme colour that contrasts
 * with it. A light accent takes the darker of the two theme colours, a dark
 * accent the lighter one, so the rule holds in a dark and in a light theme.
 */
static QColor helpSelectionText(const QColor &background)
{
    AppSettings *s = AppSettings::instance();
    if (s->isLightTheme() && background == s->selectionColor())
        return s->selectionTextColor();
    const QColor text = s->textColor();
    const QColor window = s->windowColor();
    return background.lightness() >= 128
               ? (text.lightness() <= window.lightness() ? text : window)
               : (text.lightness() >= window.lightness() ? text : window);
}

//----------------------------------------------

/**
 * The cross at the right end of the search field of the help window.
 *
 * QLineEdit::setClearButtonEnabled() takes the size of the cross from the
 * height of the field: QLineEditPrivate::sideWidgetParameters() gives 16 px
 * for a field lower than 34 px and 32 px from 34 px on
 * (qtbase/src/widgets/widgets/qlineedit_p.cpp:436). With the interface font of
 * the settings the field of the help window is higher than that, so its cross
 * came out twice the size of the one in the main window. This button draws the
 * same 16 px icon as the field of the main window and only follows the
 * geometry of the field.
 */
class HelpSearchClearButton : public QToolButton
{
public:
    explicit HelpSearchClearButton(QLineEdit *field)
        : QToolButton(field)
        , _field(field)
    {
        setObjectName(QString::fromUtf8("helpSearchClear"));
        setCursor(Qt::ArrowCursor);
        setFocusPolicy(Qt::NoFocus);
        setIconSize(QSize(16, 16));
        setFixedSize(20, 20);
        refreshIcon();
        hide();
        field->installEventFilter(this);
        QObject::connect(this, &QToolButton::clicked, this, [this]() {
            _field->clear();
            _field->setFocus();
        });
        QObject::connect(field, &QLineEdit::textChanged, this, [this](const QString &text) {
            setVisible(!text.isEmpty());
            place();
        });
    }

    /** The icon belongs to the style and its palette, so it follows the theme. */
    void refreshIcon()
    {
        setIcon(_field->style()->standardIcon(QStyle::SP_LineEditClearButton, 0, _field));
    }

protected:
    virtual bool eventFilter(QObject *watched, QEvent *event)
    {
        if (watched == _field
                && (event->type() == QEvent::Resize || event->type() == QEvent::Show))
            place();
        return QToolButton::eventFilter(watched, event);
    }

    virtual void paintEvent(QPaintEvent *)
    {
        // Painted here and not by the style: the style sheet of the main window
        // puts a padding on every QToolButton, which would shrink the cross.
        QPainter p(this);
        p.setOpacity(isDown() ? 0.6 : 1.0);
        const QPixmap pixmap = icon().pixmap(iconSize(),
                                            isEnabled() ? QIcon::Normal : QIcon::Disabled);
        p.drawPixmap((width() - pixmap.width()) / 2,
                     (height() - pixmap.height()) / 2, pixmap);
    }

private:
    /** Keeps the button at the right end of the field, in the middle of it. */
    void place()
    {
        // 1 px border and 8 px right padding of QLineEdit#helpSearch.
        const int margin = 9;
        setGeometry(_field->width() - width() - margin,
                    (_field->height() - height()) / 2, width(), height());
    }

    QLineEdit *_field;
};

//----------------------------------------------

/**
 * Handle of the splitter between the columns of the help window.
 *
 * The handle is painted here instead of by the style: the style sheet of the
 * main window is inherited by this window and its rules, taken together with
 * the system handle, gave a bright bar in the accent colour. A plain strip in
 * the border colour of the theme is what the separators of the docks of the
 * main window draw (QMainWindow::separator, src/mainwindow.cpp:7346), so both
 * separators look the same.
 */
class HelpSplitterHandle : public QSplitterHandle
{
public:
    explicit HelpSplitterHandle(Qt::Orientation orientation, QSplitter *parent)
        : QSplitterHandle(orientation, parent)
    {
    }

protected:
    virtual void paintEvent(QPaintEvent *)
    {
        QPainter p(this);
        p.fillRect(rect(), AppSettings::instance()->borderColor());
    }
};

/**
 * @brief The splitter of the help window with the handle painted in the theme.
 */
class HelpSplitter : public QSplitter
{
public:
    explicit HelpSplitter(Qt::Orientation orientation, QWidget *parent = 0)
        : QSplitter(orientation, parent)
    {
    }

protected:
    virtual QSplitterHandle *createHandle()
    {
        return new HelpSplitterHandle(orientation(), this);
    }
};

//----------------------------------------------

/**
 * @brief One search result painted as a block of rich text in a single column.
 *
 * A tree row cannot hold HTML, so the delegate draws a QTextDocument itself:
 * the page title in bold on the first line and the fragment under it, wrapped
 * by the width of the list. There is no second column at all.
 */
class HelpResultDelegate : public QStyledItemDelegate
{
public:
    explicit HelpResultDelegate(QObject *parent = 0)
        : QStyledItemDelegate(parent)
    {
    }

    virtual void paint(QPainter *painter, const QStyleOptionViewItem &option,
                       const QModelIndex &index) const
    {
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);
        opt.text.clear();
        const bool selected = (opt.state & QStyle::State_Selected) != 0;
        QStyle *style = opt.widget ? opt.widget->style() : QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, opt.widget);

        // The background of a selected row is painted here with the accent of
        // the theme. The style alone is not enough: the style sheet of the main
        // window is inherited by this window and it paints a selected item with
        // its own colour (selectionColor) until the help style is set again.
        // Overpainting here makes the look independent of that cascade.
        if (selected && painter)
        {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            painter->setPen(Qt::NoPen);
            painter->setBrush(helpSelectionBackground());
            painter->drawRoundedRect(opt.rect.adjusted(0, 1, 0, -1), 6, 6);
            painter->restore();
        }

        // A selected row lies on the accent colour of the theme, so it gets
        // the markup variant with contrasting colours (see fillResults).
        const QString html = index.data(selected ? Qt::UserRole + 4
                                                : Qt::UserRole + 3).toString();
        if (html.isEmpty() || !painter)
            return;
        QTextDocument doc;
        doc.setDocumentMargin(4);
        doc.setDefaultFont(opt.font);
        doc.setHtml(html);
        const int width = qMax(80, opt.rect.width() - 14);
        doc.setTextWidth(width);
        painter->save();
        painter->setClipRect(QRect(opt.rect.left(), opt.rect.top(),
                                   opt.rect.width(), opt.rect.height()));
        painter->translate(opt.rect.left() + 7, opt.rect.top() + 5);
        QAbstractTextDocumentLayout::PaintContext ctx;
        ctx.palette = opt.palette;
        doc.documentLayout()->draw(painter, ctx);
        painter->restore();
    }
};

//----------------------------------------------

/**
 * @brief A browser that finds the pictures of a page next to the help files.
 *
 * A page writes <img src="images/foo.png">: the path is relative to the help
 * directory of the language, not to the current working directory of Unique.
 */
class HelpTextView : public QTextBrowser
{
public:
    explicit HelpTextView(QWidget *parent = 0)
        : QTextBrowser(parent)
    {
    }

protected:
    virtual QVariant loadResource(int type, const QUrl &name)
    {
        if (type == QTextDocument::ImageResource)
        {
            const QString raw = name.path().isEmpty() ? name.toString() : name.path();
            if (!raw.isEmpty())
            {
                HelpStore *store = HelpStore::instance();
                QStringList tries;
                tries << QDir(store->helpDir()).filePath(raw)
                      << QDir(store->helpDir()).filePath(QString::fromUtf8("pages/") + raw)
                      << QDir(store->helpRoot()).filePath(QString::fromUtf8("en/") + raw);
                foreach (const QString &path, tries)
                {
                    const QImage image(path);
                    if (!image.isNull())
                        return image;
                }
            }
        }
        return QTextBrowser::loadResource(type, name);
    }
};

//----------------------------------------------

HelpWindow::HelpWindow(QWidget *parent)
    : QWidget(parent, Qt::Window)
    , _leftTitle(0)
    , _search(0)
    , _contents(0)
    , _results(0)
    , _left(0)
    , _view(0)
    , _back(0)
    , _forward(0)
    , _history()
    , _historyPos(-1)
    , _page()
    , _query()
    , _splitter(0)
    , _splitterSaveTimer(0)
{
    setObjectName(QString::fromUtf8("helpWindow"));
    setWindowTitle(tr("Help"));
    resize(980, 700);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(8);

    QHBoxLayout *row = new QHBoxLayout();
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(8);

    // Left column: the search field and the list that is either the contents
    // tree or the fragments of a search.
    QWidget *leftHost = new QWidget(this);
    leftHost->setObjectName(QString::fromUtf8("helpLeft"));
    QVBoxLayout *leftLayout = new QVBoxLayout(leftHost);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(6);

    _leftTitle = new QLabel(tr("Contents"), leftHost);
    _leftTitle->setObjectName(QString::fromUtf8("helpLeftTitle"));
    leftLayout->addWidget(_leftTitle);

    _search = new QLineEdit(leftHost);
    _search->setObjectName(QString::fromUtf8("helpSearch"));
    _search->setPlaceholderText(tr("Search"));
    // The clear button of QLineEdit grows to 32 px in a field of 34 px or more,
    // so the cross is a button of our own (see HelpSearchClearButton).
    new HelpSearchClearButton(_search);
    _search->setTextMargins(0, 0, 24, 0);
    connect(_search, SIGNAL(textChanged(QString)), this, SLOT(sltSearchChanged(QString)));
    leftLayout->addWidget(_search);

    _left = new QStackedWidget(leftHost);
    _contents = new QTreeWidget(_left);
    _contents->setObjectName(QString::fromUtf8("helpContents"));
    _contents->setHeaderHidden(true);
    _contents->setColumnCount(1);
    connect(_contents, SIGNAL(itemClicked(QTreeWidgetItem*, int)),
            this, SLOT(sltContentsClicked(QTreeWidgetItem*, int)));
    _left->addWidget(_contents);

    _results = new QTreeWidget(_left);
    _results->setObjectName(QString::fromUtf8("helpResults"));
    _results->setHeaderHidden(true);
    // One column: the title and the fragment are one block of rich text, drawn
    // by the delegate, so the wrap follows the width of the list.
    _results->setColumnCount(1);
    _results->setRootIsDecorated(false);
    _results->setIndentation(0);
    _results->setUniformRowHeights(false);
    _results->setWordWrap(false);
    _results->setItemDelegate(new HelpResultDelegate(_results));
    connect(_results, SIGNAL(itemClicked(QTreeWidgetItem*, int)),
            this, SLOT(sltHitClicked(QTreeWidgetItem*, int)));
    _left->addWidget(_results);
    leftLayout->addWidget(_left, 1);

    // Right column: back and forward over the page history, then the page.
    QWidget *rightHost = new QWidget(this);
    rightHost->setObjectName(QString::fromUtf8("helpRight"));
    QVBoxLayout *rightLayout = new QVBoxLayout(rightHost);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(6);

    QHBoxLayout *nav = new QHBoxLayout();
    nav->setContentsMargins(0, 0, 0, 0);
    nav->setSpacing(6);
    _back = new QPushButton(tr("Back"), rightHost);
    _back->setObjectName(QString::fromUtf8("helpBack"));
    connect(_back, SIGNAL(clicked()), this, SLOT(sltBack()));
    nav->addWidget(_back);
    _forward = new QPushButton(tr("Forward"), rightHost);
    _forward->setObjectName(QString::fromUtf8("helpForward"));
    connect(_forward, SIGNAL(clicked()), this, SLOT(sltForward()));
    nav->addWidget(_forward);
    nav->addStretch(1);
    rightLayout->addLayout(nav);

    _view = new HelpTextView(rightHost);
    _view->setObjectName(QString::fromUtf8("helpView"));
    _view->setOpenLinks(false);
    _view->setOpenExternalLinks(false);
    _view->setFrameShape(QFrame::NoFrame);
    _view->setSearchPaths(QStringList() << HelpStore::instance()->helpDir());
    connect(_view, SIGNAL(anchorClicked(QUrl)), this, SLOT(sltAnchorClicked(QUrl)));
    rightLayout->addWidget(_view, 1);

    row->addWidget(leftHost, 0);
    row->addWidget(rightHost, 1);

    HelpSplitter *splitter = new HelpSplitter(Qt::Horizontal, this);
    splitter->setObjectName(QString::fromUtf8("helpSplitter"));
    // The width of the separators of the docks of the main window: the handle
    // paints itself in the border colour of the theme (see HelpSplitterHandle).
    splitter->setHandleWidth(4);
    splitter->setChildrenCollapsible(false);
    splitter->addWidget(leftHost);
    splitter->addWidget(rightHost);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes(QList<int>() << 260 << 700);
    _splitter = splitter;
    _splitterSaveTimer = new QTimer(this);
    _splitterSaveTimer->setSingleShot(true);
    _splitterSaveTimer->setInterval(200);
    connect(_splitterSaveTimer, &QTimer::timeout, this, &HelpWindow::saveSplitterState);
    connect(splitter, &QSplitter::splitterMoved, this, [this](int, int) {
        if (_splitterSaveTimer)
            _splitterSaveTimer->start();
    });
    const QByteArray savedSplitter = AppSettings::instance()->splitterState(
        QString::fromUtf8("helpSplitter"));
    if (!savedSplitter.isEmpty()) {
        if (!splitter->restoreState(savedSplitter)) {
            splitter->setSizes(QList<int>() << 260 << 700);
        } else {
            const QList<int> restored = splitter->sizes();
            if (restored.size() < 2 || restored.at(0) <= 0 || restored.at(1) <= 0)
                splitter->setSizes(QList<int>() << 260 << 700);
        }
    }
    root->addWidget(splitter, 1);

    fillContents();
    applyTheme();
    if (HelpStore::instance()->pages().isEmpty())
        showMissingHelp();
}

//----------------------------------------------

void HelpWindow::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event && event->type() == QEvent::LanguageChange)
        retranslateUi();
}

//----------------------------------------------

HelpWindow::~HelpWindow()
{
    saveSplitterState();
}

//----------------------------------------------

void HelpWindow::hideEvent(QHideEvent *event)
{
    saveSplitterState();
    QWidget::hideEvent(event);
}

//----------------------------------------------

void HelpWindow::saveSplitterState()
{
    if (!_splitter)
        return;
    const QList<int> sizes = _splitter->sizes();
    if (sizes.size() < 2 || sizes.at(0) + sizes.at(1) <= 0)
        return;
    AppSettings::instance()->setSplitterState(QString::fromUtf8("helpSplitter"),
                                              _splitter->saveState());
}

//----------------------------------------------

void HelpWindow::retranslateUi()
{
    setWindowTitle(tr("Help"));
    if (_leftTitle)
        _leftTitle->setText(tr("Contents"));
    if (_search)
        _search->setPlaceholderText(tr("Search"));
    if (_back)
        _back->setText(tr("Back"));
    if (_forward)
        _forward->setText(tr("Forward"));
    // The pages are stored per language and the store keeps the language it
    // chose on the first load: it has to be loaded again, or the text of a page
    // stays in the old language while the window labels change.
    HelpStore::instance()->reload();
    fillContents();
    const QList<HelpPage> pages = HelpStore::instance()->pages();
    if (pages.isEmpty())
    {
        showMissingHelp();
        return;
    }
    QString pageId = _page;
    if (pageId.isEmpty() || !HelpStore::instance()->hasPage(pageId))
        pageId = pages.first().id;
    showPage(pageId, false);
    if (!_query.isEmpty())
        fillResults(_query);
}

//----------------------------------------------

void HelpWindow::applyTheme()
{
    AppSettings *s = AppSettings::instance();
    const QString window = s->windowColor().name();
    const QString panel = s->panelColor().name();
    const QString text = s->textColor().name();
    const QString border = s->borderColor().name();
    const QString accent = s->accentColor().name();
    const QString muted = s->mutedTextColor().name();
    const QString scroll = s->scrollbarColor().name();
    // Both lists select with the accent of the theme and a contrasting text:
    // the same colours go into the style sheet, into the palette and into the
    // markup of a result row, so nothing depends on the inherited style sheet
    // of the main window (it paints a selected item with selectionColor).
    const QColor selBg = helpSelectionBackground();
    const QColor selText = helpSelectionText(selBg);
    setStyleSheet(QString::fromUtf8(
                      "QWidget#helpWindow { background:%1; color:%2; }"
                      "QWidget#helpLeft, QWidget#helpRight, QSplitter#helpSplitter {"
                      "  background:%1; border:none; }"
                      "QLabel#helpLeftTitle { color:%6; font-weight:600; }"
                      "QLineEdit#helpSearch { background:%3; color:%2; border:1px solid %4;"
                      "  border-radius:6px; padding:4px 8px;"
                      "  selection-background-color:%TEXTSELBG%; selection-color:%TEXTSELTEXT%; }"
                      "QLineEdit#helpSearch:focus { border:1px solid %5; }"
                      "QTreeWidget#helpContents, QTreeWidget#helpResults {"
                      "  background:%3; color:%2; border:1px solid %4; border-radius:6px;"
                      "  outline:0; }"
                      "QWidget#helpWindow QTreeWidget#helpContents::item:selected,"
                      " QWidget#helpWindow QTreeWidget#helpResults::item:selected {"
                      "  background:%8; color:%9; }"
                      "QTreeWidget#helpContents::branch { background:transparent; }"
                      "QPushButton#helpBack, QPushButton#helpForward { background:%3; color:%2;"
                      "  border:1px solid %4; border-radius:6px; padding:4px 12px; }"
                      "QPushButton#helpBack:hover, QPushButton#helpForward:hover {"
                      "  border:1px solid %5; }"
                      "QPushButton#helpBack:disabled, QPushButton#helpForward:disabled {"
                      "  color:%6; }"
                      // Scroll bars of the page and of both lists follow the rules
                      // of the main window instead of the system style.
                      "QScrollBar:vertical { background:transparent; width:10px; margin:2px; }"
                      "QScrollBar::handle:vertical { background:%7; min-height:24px;"
                      "  border-radius:5px; }"
                      "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {"
                      "  height:0; }"
                      "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {"
                      "  background:none; }"
                      "QScrollBar:horizontal { background:transparent; height:10px;"
                      "  margin:2px; }"
                      "QScrollBar::handle:horizontal { background:%7; min-width:24px;"
                      "  border-radius:5px; }"
                      "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {"
                      "  width:0; }"
                      "QTextBrowser#helpView { background:%1; color:%2; border:none;"
                      "  selection-background-color:%TEXTSELBG%; selection-color:%TEXTSELTEXT%; }")
                      .arg(window, text, panel, border, accent, muted, scroll)
                      .arg(selBg.name(), selText.name())
                      .replace(QString::fromUtf8("%TEXTSELBG%"),
                               s->selectionColor().name())
                      .replace(QString::fromUtf8("%TEXTSELTEXT%"),
                               s->selectionTextColor().name()));
    // The palette carries the same selection colours: even a path that ignores
    // the style sheet cannot fall back to the system highlight.
    QPalette selectionPalette = palette();
    selectionPalette.setColor(QPalette::Highlight, s->selectionColor());
    selectionPalette.setColor(QPalette::HighlightedText, s->selectionTextColor());
    selectionPalette.setColor(QPalette::Inactive, QPalette::Highlight,
                              s->selectionColor());
    selectionPalette.setColor(QPalette::Inactive, QPalette::HighlightedText,
                              s->selectionTextColor());
    setPalette(selectionPalette);
    if (_search)
        _search->setPalette(selectionPalette);
    if (_view)
    {
        _view->setPalette(selectionPalette);
        if (_view->viewport())
            _view->viewport()->setPalette(selectionPalette);
    }
    QPalette listPalette = palette();
    listPalette.setColor(QPalette::Highlight, selBg);
    listPalette.setColor(QPalette::HighlightedText, selText);
    listPalette.setColor(QPalette::Inactive, QPalette::Highlight, selBg);
    listPalette.setColor(QPalette::Inactive, QPalette::HighlightedText, selText);
    QTreeWidget *lists[2] = { _contents, _results };
    for (int i = 0; i < 2; ++i)
    {
        if (!lists[i])
            continue;
        lists[i]->setPalette(listPalette);
        if (lists[i]->viewport())
            lists[i]->viewport()->setPalette(listPalette);
    }
    // The cross of the search field belongs to the style and the splitter
    // handle is painted in the border colour: both follow the theme.
    if (_search)
    {
        QToolButton *clear = _search->findChild<QToolButton *>(
            QString::fromUtf8("helpSearchClear"));
        if (clear)
        {
            static_cast<HelpSearchClearButton *>(clear)->refreshIcon();
            clear->update();
        }
    }
    if (QSplitter *splitter = findChild<QSplitter *>(QString::fromUtf8("helpSplitter")))
    {
        for (int i = 1; i < splitter->count(); ++i)
            if (QWidget *handle = splitter->handle(i))
                handle->update();
    }
    // The text of a page, of the contents tree and of the search hits follows
    // the interface font size of the program (the same clamp as the chat
    // bubbles). The page <style> carries the same base size, so the document
    // font here and the HTML agree.
    const int base = qBound(8, AppSettings::instance()->fontPointSize(), 24);
    QFont docFont = font();
    docFont.setPointSize(base);
    setFont(docFont);
    if (_view)
    {
        _view->setFont(docFont);
        if (_view->document())
            _view->document()->setDefaultFont(docFont);
    }
    if (_contents)
        _contents->setFont(docFont);
    if (_results)
        _results->setFont(docFont);
    if (_search)
        _search->setFont(docFont);
    fillContents();
    // The page carries its own <style>: show it again so the colours match.
    if (!_page.isEmpty())
        showPage(_page, false);
    else
        syncContentsSelection();
    if (!_query.isEmpty())
        fillResults(_query);
}

//----------------------------------------------

void HelpWindow::showHelp(const QString &pageId)
{
    if (HelpStore::instance()->pages().isEmpty())
    {
        showMissingHelp();
        show();
        raise();
        activateWindow();
        return;
    }
    if (!pageId.trimmed().isEmpty())
        openPage(pageId.trimmed());
    else if (_page.isEmpty())
    {
        const QList<HelpPage> all = HelpStore::instance()->pages();
        if (!all.isEmpty())
            showPage(all.first().id, true);
    }
    show();
    raise();
    activateWindow();
}

//----------------------------------------------

void HelpWindow::openPage(const QString &pageId)
{
    showPage(pageId.trimmed(), true);
    show();
    raise();
    activateWindow();
}

//----------------------------------------------

void HelpWindow::showMissingHelp()
{
    HelpStore *store = HelpStore::instance();
    const QString dir = store->helpDir();
    const QString index = dir + QString::fromUtf8("/index.ini");
    // An empty window hides the fault: name the directory and the index file.
    _view->setHtml(QString::fromUtf8(
                       "<html><head>%1</head><body><h2>%2</h2><p>%3</p>"
                       "<p class=\"path\">%4</p><p class=\"path\">%5</p></body></html>")
                       .arg(store->themeStyle(),
                            tr("No help pages were found."),
                            tr("The help is read from the directory next to the program. "
                               "Check that these paths exist:"),
                            tr("Expected directory: %1").arg(dir.toHtmlEscaped()),
                            tr("Expected index file: %1").arg(index.toHtmlEscaped())));
    _page.clear();
}

//----------------------------------------------

QString HelpWindow::currentPage() const
{
    return _page;
}

//----------------------------------------------

void HelpWindow::fillContents()
{
    if (!_contents)
        return;
    _contents->clear();
    HelpStore *store = HelpStore::instance();
    const QStringList sections = store->sections();
    foreach (const QString &section, sections)
    {
        QTreeWidgetItem *top = new QTreeWidgetItem(_contents);
        top->setText(0, section);
        top->setFlags(Qt::ItemIsEnabled);
        QFont bold = top->font(0);
        bold.setBold(true);
        top->setFont(0, bold);
        top->setData(0, Qt::UserRole, QString());
        const QList<HelpPage> pages = store->pagesOfSection(section);
        foreach (const HelpPage &page, pages)
        {
            QTreeWidgetItem *child = new QTreeWidgetItem(top);
            child->setText(0, page.title);
            child->setData(0, Qt::UserRole, page.id);
        }
        top->setExpanded(true);
    }
    syncContentsSelection();
}

//----------------------------------------------

void HelpWindow::fillResults(const QString &query)
{
    if (!_results)
        return;
    _results->clear();
    const QList<HelpHit> hits = HelpStore::instance()->search(query);
    if (hits.isEmpty())
    {
        QTreeWidgetItem *none = new QTreeWidgetItem(_results);
        none->setText(0, tr("Nothing found"));
        none->setFlags(Qt::ItemIsEnabled);
        none->setData(0, Qt::UserRole, QString());
        return;
    }
    AppSettings *s = AppSettings::instance();
    const QColor textColor = s->textColor();
    const QColor accentColor = s->accentColor();
    const QColor windowColor = s->windowColor();
    const QString text = textColor.name();
    const QString accent = accentColor.name();
    const QString window = windowColor.name();
    // The selection background is the accent colour of the theme, the text on
    // it is the contrasting theme colour: the same pair the style sheet, the
    // palette and the delegate use (see helpSelectionText()).
    const QColor selectedText = helpSelectionText(helpSelectionBackground());
    const QString selected = selectedText.name();
    // The page title of a hit is a heading: a little larger than the base text,
    // and it grows together with the interface font size.
    const int baseSize = qBound(8, s->fontPointSize(), 24);
    const QString titleStyle = QString::fromUtf8("font-size:%1pt; font-weight:700;")
                                   .arg(qRound(baseSize * 1.2));
    const QColor accentText = helpSelectionText(accentColor);
    // In a selected row the found word keeps its own background but swaps the
    // colours: the theme text colour behind, the selection colour as letters.
    const QString highlightSelected = QString::fromUtf8(
        "style=\"background-color:%1; color:%2;\"").arg(text, accent);
    // The width of the list decides the wrap, so the height is measured here.
    const int wrapWidth = qMax(160, _results->viewport()->width() - 20);
    foreach (const HelpHit &hit, hits)
    {
        const QString title = hit.title.toHtmlEscaped();
        // The match is highlighted with the same colours as in the page itself.
        QString fragment = hit.snippet;
        fragment.replace(
            QString::fromUtf8("class=\"hl\""),
            QString::fromUtf8("style=\"background-color:%1; color:%2;\"").arg(accent,
                                                                                 accentText.name()));
        QString fragmentSelected = hit.snippet;
        fragmentSelected.replace(QString::fromUtf8("class=\"hl\""), highlightSelected);
        const QString html = QString::fromUtf8(
                                 "<div style=\"color:%1;\">"
                                 "<span style=\"%4\">%2</span>"
                                 "</div><div style=\"color:%1;\">%3</div>")
                                 .arg(text, title, fragment, titleStyle);
        const QString htmlSelected = QString::fromUtf8(
                                         "<div style=\"color:%1;\">"
                                         "<span style=\"%4\">%2</span>"
                                         "</div><div style=\"color:%1;\">%3</div>")
                                         .arg(selected, title, fragmentSelected, titleStyle);

        QTreeWidgetItem *item = new QTreeWidgetItem(_results);
        item->setText(0, hit.title);
        item->setData(0, Qt::UserRole, hit.pageId);
        item->setData(0, Qt::UserRole + 1, hit.matched);
        item->setData(0, Qt::UserRole + 2, hit.occurrence);
        item->setData(0, Qt::UserRole + 3, html);
        item->setData(0, Qt::UserRole + 4, htmlSelected);

        QTextDocument probe;
        probe.setDocumentMargin(4);
        probe.setDefaultFont(font());
        probe.setHtml(html);
        probe.setTextWidth(wrapWidth);
        item->setSizeHint(0, QSize(wrapWidth,
                                   int(probe.size().height()) + 12));
    }
}

//----------------------------------------------

void HelpWindow::showPage(const QString &pageId, bool remember)
{
    HelpStore *store = HelpStore::instance();
    if (pageId.isEmpty() || !store->hasPage(pageId))
    {
        // An unknown page must not break anything: the reader sees a note and
        // keeps the window.
        _view->setHtml(QString::fromUtf8("<html><head>%1</head><body><h2>%2</h2>"
                                         "<p>%3</p></body></html>")
                           .arg(store->themeStyle(), tr("Page not found"),
                                pageId.toHtmlEscaped()));
        return;
    }
    _page = pageId;
    _view->setHtml(store->pageHtml(pageId));
    _view->moveCursor(QTextCursor::Start);
    _view->verticalScrollBar()->setValue(0);
    setWindowTitle(QString::fromUtf8("%1 — %2").arg(tr("Help"), store->pageTitle(pageId)));
    if (remember)
    {
        while (_history.size() > _historyPos + 1)
            _history.removeLast();
        if (_history.isEmpty() || _history.last() != pageId)
        {
            _history.append(pageId);
            _historyPos = _history.size() - 1;
        }
    }
    syncContentsSelection();
    updateHistoryButtons();
}

//----------------------------------------------

void HelpWindow::syncContentsSelection()
{
    if (!_contents)
        return;
    QTreeWidgetItem *wanted = 0;
    for (int i = 0; i < _contents->topLevelItemCount() && !wanted; ++i)
    {
        QTreeWidgetItem *top = _contents->topLevelItem(i);
        for (int j = 0; j < top->childCount(); ++j)
        {
            QTreeWidgetItem *child = top->child(j);
            if (child->data(0, Qt::UserRole).toString() == _page)
            {
                wanted = child;
                break;
            }
        }
    }
    if (!wanted)
        return;
    // The selection follows the open page on every path: a link, a search
    // result, back and forward. The blocker keeps the change from being taken
    // for a click on the tree, which would open the page a second time.
    const QSignalBlocker blocker(_contents);
    _contents->setCurrentItem(wanted);
    if (!wanted->isSelected())
        wanted->setSelected(true);
    _contents->scrollToItem(wanted);
}

//----------------------------------------------

void HelpWindow::updateHistoryButtons()
{
    if (_back)
        _back->setEnabled(_historyPos > 0);
    if (_forward)
        _forward->setEnabled(_historyPos + 1 < _history.size());
}

//----------------------------------------------

void HelpWindow::sltBack()
{
    if (_historyPos <= 0)
        return;
    _historyPos -= 1;
    showPage(_history.at(_historyPos), false);
}

//----------------------------------------------

void HelpWindow::sltForward()
{
    if (_historyPos + 1 >= _history.size())
        return;
    _historyPos += 1;
    showPage(_history.at(_historyPos), false);
}

//----------------------------------------------

void HelpWindow::sltContentsClicked(QTreeWidgetItem *item, int column)
{
    Q_UNUSED(column);
    if (!item)
        return;
    const QString id = item->data(0, Qt::UserRole).toString();
    if (id.isEmpty())
        return;
    showPage(id, true);
}

//----------------------------------------------

void HelpWindow::sltHitClicked(QTreeWidgetItem *item, int column)
{
    Q_UNUSED(column);
    if (!item)
        return;
    const QString id = item->data(0, Qt::UserRole).toString();
    if (id.isEmpty())
        return;
    const QString matched = item->data(0, Qt::UserRole + 1).toString();
    const int occurrence = item->data(0, Qt::UserRole + 2).toInt();
    showPage(id, true);
    markMatch(matched, occurrence);
}

//----------------------------------------------

void HelpWindow::markMatch(const QString &query, int occurrence)
{
    if (query.isEmpty() || !_view)
        return;
    QTextCursor cursor = _view->textCursor();
    cursor.movePosition(QTextCursor::Start);
    _view->setTextCursor(cursor);
    bool found = false;
    for (int i = 0; i <= occurrence; ++i)
    {
        found = _view->find(query);
        if (!found)
            break;
    }
    if (!found)
        return;
    // QTextDocument::find() selects the match; the selection is highlighted by
    // the theme accent and the page is scrolled to it.
    QList<QTextEdit::ExtraSelection> marks;
    QTextEdit::ExtraSelection mark;
    mark.cursor = _view->textCursor();
    mark.format.setBackground(AppSettings::instance()->accentColor());
    mark.format.setForeground(helpSelectionText(AppSettings::instance()->accentColor()));
    marks.append(mark);
    _view->setExtraSelections(marks);
    _view->ensureCursorVisible();
}

//----------------------------------------------

void HelpWindow::sltSearchChanged(const QString &text)
{
    _query = text.trimmed();
    if (_query.isEmpty())
    {
        fillContents();
        if (_left)
            _left->setCurrentWidget(_contents);
        return;
    }
    fillResults(_query);
    if (_left)
        _left->setCurrentWidget(_results);
}

//----------------------------------------------

void HelpWindow::sltAnchorClicked(const QUrl &url)
{
    const QString scheme = url.scheme().toLower();
    if (scheme == QString::fromUtf8("unique"))
    {
        const QString host = url.host().toLower();
        const QString path = url.path();
        const QStringList parts = path.split(QLatin1Char('/'), QString::SkipEmptyParts);
        if (host == QString::fromUtf8("help"))
        {
            if (!parts.isEmpty())
                showPage(parts.first(), true);
            else if (!url.host().isEmpty())
                showPage(url.host(), true);
            return;
        }
        if (host == QString::fromUtf8("page"))
        {
            if (!parts.isEmpty())
                emit requestOpenPage(parts.first());
            return;
        }
        if (host == QString::fromUtf8("dialog"))
        {
            if (parts.isEmpty())
                return;
            const QString dialog = parts.first();
            const QString arg = parts.size() > 1 ? parts.at(1) : QString();
            emit requestOpenDialog(dialog, arg);
            return;
        }
        if (host == QString::fromUtf8("menu"))
        {
            // unique://menu/<menu>[/<item>]: the menu of the main window is
            // popped up under its own button, an item is only highlighted.
            if (parts.isEmpty())
                return;
            const QString menu = parts.first();
            const QString item = parts.size() > 1 ? parts.at(1) : QString();
            emit requestOpenMenu(menu, item);
            return;
        }
        // A known scheme with an unknown target: the page stays, the jump is
        // skipped with a clear note instead of a crash.
        _view->setHtml(HelpStore::instance()->pageHtml(_page));
        return;
    }
    if (url.hasFragment() && url.path().isEmpty())
    {
        _view->scrollToAnchor(url.fragment());
        return;
    }
    // A plain file name of another page: help/opening.html or opening.html
    QString name = url.fileName();
    if (name.endsWith(QString::fromUtf8(".html")))
        name = name.left(name.size() - 5);
    if (!name.isEmpty() && HelpStore::instance()->hasPage(name))
    {
        showPage(name, true);
        return;
    }
}

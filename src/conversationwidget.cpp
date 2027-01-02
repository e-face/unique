#include "conversationwidget.h"
//----------------------------------------------
#include "agent.h"
#include "applocale.h"
#include "appsettings.h"
#include "logoactivity.h"
#include "markdownformatter.h"
#include "pathlinker.h"
//----------------------------------------------
#include <QAbstractScrollArea>
#include <QAbstractTextDocumentLayout>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QColor>
#include <QContextMenuEvent>
#include <QDesktopServices>
#include <QFileInfo>
#include <QMenu>
#include <QMouseEvent>
#include <QPalette>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QDir>
#include <QElapsedTimer>
#include <QEvent>
#include <QFile>
#include <QFont>
#include <QCursor>
#include <QHBoxLayout>
#include <QLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegExp>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QSizePolicy>
#include <QStringList>
#include <QTextBrowser>
#include <QTextDocument>
#include <QTextEdit>
#include <QImage>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QtGlobal>
#include <QtMath>

//----------------------------------------------

// Every feed record stored on disk is restored into the chat: the old tail-only
// cut (last 250 bubbles) made older messages look lost after a project reload,
// though the journal still had them. The log keeps a generous cap instead.
static const int kMaxDisplayLogItems = 6000;
static const int kLiveActionHeight   = 24;

//----------------------------------------------

// Selection colours go to the widget itself and to the viewport of a scroll
// area: QTextBrowser paints its selected text through this palette, not QSS.
static void applySelectionPalette(QWidget *widget, const QColor &background,
                                  const QColor &foreground)
{
    if (!widget)
        return;
    QPalette palette = widget->palette();
    palette.setColor(QPalette::Highlight, background);
    palette.setColor(QPalette::HighlightedText, foreground);
    palette.setColor(QPalette::Inactive, QPalette::Highlight, background);
    palette.setColor(QPalette::Inactive, QPalette::HighlightedText, foreground);
    widget->setPalette(palette);
    if (QAbstractScrollArea *area = qobject_cast<QAbstractScrollArea *>(widget))
    {
        if (area->viewport())
            area->viewport()->setPalette(palette);
    }
}

//----------------------------------------------

static QString firstPhrase(QString text)
{
    QString t = text.trimmed();
    t.replace(QChar('\r'), QChar('\n'));
    const int nl = t.indexOf(QChar('\n'));
    if (nl > 0)
        t = t.left(nl);
    t.replace(QRegExp(QString::fromUtf8("\\s+")), QString::fromUtf8(" "));
    t = t.trimmed();
    if (t.size() > 140)
        t = t.left(137) + QString::fromUtf8("…");
    return t;
}

//----------------------------------------------

static bool isContextDropNotice(const QString &text)
{
    const QString trimmed = text.trimmed();
    return trimmed.startsWith(QString::fromUtf8("Убрал из контекста файлы:"))
           || trimmed.startsWith(QString::fromUtf8("Removed files from context:"))
           || trimmed.startsWith(QString::fromUtf8("已从上下文移除文件："));
}

//----------------------------------------------

static bool isToolCallLine(const QString &line)
{
    const int open = line.indexOf(QChar('('));
    if (open <= 0 || !line.endsWith(QChar(')')))
        return false;
    const QString name = line.left(open).trimmed();
    if (name.isEmpty())
        return false;
    for (int i = 0; i < name.size(); ++i)
    {
        const QChar c = name.at(i);
        if (!c.isLetterOrNumber() && c != QChar('_'))
            return false;
    }
    return true;
}

//----------------------------------------------

static QString toolSegmentBody(const QString &segment, QString *headerNote)
{
    if (headerNote)
        headerNote->clear();
    const int nl = segment.indexOf(QChar('\n'));
    if (nl <= 0)
        return segment;
    const QString first = segment.left(nl).trimmed();
    if (first.isEmpty() || isToolCallLine(first))
        return segment;
    if (headerNote)
        *headerNote = first;
    return segment.mid(nl + 1);
}

//----------------------------------------------

static QString toolRunSeparator()
{
    return QString::fromUtf8("\n\x1e\n");
}

//----------------------------------------------

static bool isPlanReportText(const QString &text)
{
    const QString trimmed = text.trimmed();
    return trimmed.startsWith(QString::fromUtf8("# "))
           || trimmed.startsWith(QString::fromUtf8("## "));
}

//----------------------------------------------

static bool isServiceToolKind(const QString &kind)
{
    return kind == QString::fromUtf8("tool")
           || kind == QString::fromUtf8("tool_error");
}

//----------------------------------------------

static bool isUserRequestKind(const QString &kind)
{
    return kind == QString::fromUtf8("user")
           || kind == QString::fromUtf8("assignment")
           || kind == QString::fromUtf8("followup")
           || kind == QString::fromUtf8("group");
}

//----------------------------------------------

//----------------------------------------------

QString AuthorBadge::normalizeKey(QString author)
{
    QString key = author.trimmed();
    if (key.isEmpty())
        return QString::fromUtf8("?");
    // Every variant that comes from the user uses one color.
    if (key == QString::fromUtf8("Вы")
        || key == QString::fromUtf8("Задача")
        || key.startsWith(QString::fromUtf8("Пользователь")))
        return QString::fromUtf8("Пользователь");
    // "Name · Created" / "Name · Error" takes its color from the name.
    const int sep = key.indexOf(QString::fromUtf8(" \xC2\xB7 "));
    if (sep > 0)
        key = key.left(sep).trimmed();
    return key;
}

//----------------------------------------------

QColor AuthorBadge::colorFor(QString authorKey)
{
    // Dark shades aligned with the blue accent and the worker-graph palette.
    static const int kHues[] = {
        210, 160, 355, 280, 190, 25, 240, 330, 145, 40, 200, 300
    };
    const QString key = normalizeKey(authorKey);
    const uint h = qHash(key);
    const int hue = kHues[h % 12];
    const int sat = 52 + int((h >> 4) % 18);   // 52..69 %
    const bool light = AppSettings::instance()->isLightTheme();
    // On a light theme they stay dark; on a dark theme they are a bit lighter so they stay readable.
    const int lit = light
        ? (26 + int((h >> 8) % 12))            // 26..37 %
        : (52 + int((h >> 8) % 12));           // 52..63 %
    return QColor::fromHsl(hue,
                           qBound(0, int(sat * 255 / 100), 255),
                           qBound(0, int(lit * 255 / 100), 255));
}

//----------------------------------------------

class ChatTextView : public QTextBrowser
{
public:
    explicit ChatTextView(QWidget *parent)
        : QTextBrowser(parent)
        , _imageMaxWidth(0)
    {
    }

    /** Widest inline image the bubble can show; 0 keeps the default cap. */
    void setImageMaxWidth(int width) { _imageMaxWidth = qMax(0, width); }
    int imageMaxWidth() const { return _imageMaxWidth; }

protected:
    /** Source of the image under the point, empty when there is none. */
    QString imageSourceAt(const QPoint &pos) const
    {
        const int at = cursorForPosition(pos).position();
        for (int delta = -1; delta <= 2; ++delta)
        {
            const int probe = at + delta;
            if (probe < 0)
                continue;
            QTextCursor cursor(document());
            cursor.setPosition(probe);
            const QTextCharFormat format = cursor.charFormat();
            if (format.isImageFormat())
                return format.toImageFormat().name();
        }
        return QString();
    }

    void showImageMenu(const QString &src, const QPoint &globalPos)
    {
        const QUrl url(src);
        const bool remote = url.scheme() == QString::fromUtf8("http")
                            || url.scheme() == QString::fromUtf8("https");
        const QString path = url.isLocalFile() ? url.toLocalFile() : QString();
        const QFileInfo info(path);
        const bool onDisk = !path.isEmpty() && info.exists();
        const bool embedded = src.startsWith(QString::fromUtf8("data:image/"));

        QMenu menu(this);
        QAction *openAct = menu.addAction(QCoreApplication::translate(
            "ChatTextView", "Open"));
        QAction *whereAct = menu.addAction(QCoreApplication::translate(
            "ChatTextView", "Location"));
        menu.addSeparator();
        QAction *copyPathAct = menu.addAction(QCoreApplication::translate(
            "ChatTextView", "Copy path"));
        QAction *copyImageAct = menu.addAction(QCoreApplication::translate(
            "ChatTextView", "Copy"));
        openAct->setEnabled(onDisk || remote);
        whereAct->setEnabled(onDisk);
        copyImageAct->setEnabled(onDisk || embedded);

        QAction *chosen = menu.exec(globalPos);
        if (!chosen)
            return;
        if (chosen == openAct)
        {
            if (onDisk)
                QDesktopServices::openUrl(QUrl::fromLocalFile(info.absoluteFilePath()));
            else if (remote)
                QDesktopServices::openUrl(url);
        }
        else if (chosen == whereAct)
        {
            QDesktopServices::openUrl(QUrl::fromLocalFile(info.absolutePath()));
        }
        else if (chosen == copyPathAct)
        {
            QApplication::clipboard()->setText(onDisk ? info.absoluteFilePath() : src);
        }
        else if (chosen == copyImageAct)
        {
            QImage image;
            if (onDisk)
                image.load(info.absoluteFilePath());
            else if (embedded)
            {
                const int comma = src.indexOf(QLatin1Char(','));
                if (comma > 0)
                    image = QImage::fromData(
                        QByteArray::fromBase64(src.mid(comma + 1).toLatin1()));
            }
            if (!image.isNull())
                QApplication::clipboard()->setImage(image);
        }
    }

    virtual void mouseReleaseEvent(QMouseEvent *event)
    {
        if (event->button() == Qt::LeftButton)
        {
            const QString src = imageSourceAt(event->pos());
            if (!src.isEmpty())
            {
                const QUrl url(src);
                if (url.isLocalFile())
                {
                    const QFileInfo info(url.toLocalFile());
                    if (info.exists())
                    {
                        QDesktopServices::openUrl(QUrl::fromLocalFile(info.absoluteFilePath()));
                        event->accept();
                        return;
                    }
                }
                else if (url.scheme() == QString::fromUtf8("http")
                         || url.scheme() == QString::fromUtf8("https"))
                {
                    QDesktopServices::openUrl(url);
                    event->accept();
                    return;
                }
            }
        }
        QTextBrowser::mouseReleaseEvent(event);
    }

    virtual void contextMenuEvent(QContextMenuEvent *event)
    {
        const QString image = imageSourceAt(event->pos());
        if (!image.isEmpty())
        {
            showImageMenu(image, event->globalPos());
            event->accept();
            return;
        }
        const QString href = anchorAt(event->pos());
        const QUrl url(href);
        if (href.isEmpty() || url.scheme() != QString::fromUtf8("file"))
        {
            QTextBrowser::contextMenuEvent(event);
            return;
        }
        const QString path = url.toLocalFile();
        const QFileInfo info(path);
        QMenu menu(this);
        QAction *openAct = menu.addAction(QCoreApplication::translate(
            "ChatTextView", "Open file"));
        QAction *whereAct = menu.addAction(QCoreApplication::translate(
            "ChatTextView", "Location"));
        menu.addSeparator();
        QAction *copyAct = menu.addAction(QCoreApplication::translate(
            "ChatTextView", "Copy path"));
        if (!info.exists())
        {
            openAct->setEnabled(false);
            whereAct->setEnabled(false);
        }
        QAction *chosen = menu.exec(event->globalPos());
        event->accept();
        if (!chosen)
            return;
        if (chosen == openAct)
            QDesktopServices::openUrl(QUrl::fromLocalFile(info.absoluteFilePath()));
        else if (chosen == whereAct)
        {
            const QString target = info.isDir() ? info.absoluteFilePath() : info.absolutePath();
            QDesktopServices::openUrl(QUrl::fromLocalFile(target));
        }
        else if (chosen == copyAct)
            QApplication::clipboard()->setText(info.absoluteFilePath());
    }

    QVariant loadResource(int type, const QUrl &name)
    {
        if (type == QTextDocument::ImageResource)
        {
            QString path;
            if (name.isLocalFile())
                path = name.toLocalFile();
            else if (name.scheme().isEmpty())
                path = name.toLocalFile();
            QImage image(path);
            if (!image.isNull())
            {
                int maxWidth = 720;
                if (_imageMaxWidth > 0 && _imageMaxWidth < maxWidth)
                    maxWidth = _imageMaxWidth;
                if (image.width() > maxWidth)
                    image = image.scaledToWidth(maxWidth, Qt::SmoothTransformation);
                return image;
            }
        }
        return QTextBrowser::loadResource(type, name);
    }

private:
    int _imageMaxWidth;
};

//----------------------------------------------

static void logUiFreeze(const QString &line)
{
    const QString root = AppSettings::instance()->projectRoot();
    if (root.trimmed().isEmpty())
        return;
    QFile f(QDir(root).filePath(QString::fromUtf8("___project___/tmp/ui_freeze.log")));
    if (f.open(QIODevice::Append | QIODevice::Text))
    {
        f.write(line.toUtf8());
        f.close();
    }
}

static QString imageBaseFor(const Agent *agent)
{
    if (!agent)
        return QString();
    return agent->projectDirectory();
}

//----------------------------------------------

QString AuthorBadge::titleHtml(QString title, QString authorKey, QString linkUrl)
{
    const QString shown = title.trimmed().isEmpty() ? QString::fromUtf8("?") : title.trimmed();
    const QColor color = colorFor(authorKey.isEmpty() ? shown : authorKey);
    const QString escaped = MarkdownFormatter::escapeHtml(shown);
    if (linkUrl.trimmed().isEmpty())
    {
        return QString::fromUtf8(
                   "<span style=\"font-weight:700; color:%1;\">%2</span>")
            .arg(color.name(), escaped);
    }
    return QString::fromUtf8(
               "<a href=\"%1\" style=\"font-weight:700; color:%2; "
               "text-decoration:underline;\">%3</a>")
        .arg(MarkdownFormatter::escapeHtml(linkUrl.trimmed()), color.name(), escaped);
}

//----------------------------------------------

ChatMessageFrame::ChatMessageFrame(QString title, QString sourceText, QString preview,
                                   QString objectName, bool alignRight, bool collapsed,
                                   QWidget *parent, QString authorKey, QString imageBase)
    : QFrame(parent)
    , _title(title)
    , _authorKey(authorKey.trimmed().isEmpty() ? title : authorKey)
    , _titleLink()
    , _bubble(0)
    , _rail(0)
    , _bodyHtml()
    , _imageBase(imageBase)
    , _bodyParts()
    , _bodyBuilt(false)
    , _preview(firstPhrase(preview))
    , _view(new ChatTextView(this))
    , _toggle(new QPushButton(this))
    , _collapsed(collapsed)
    , _fitting(false)
    , _fitScheduled(false)
    , _lastFitWidth(-1)
    , _lastFitHeight(-1)
    , _row(0)
    , _bubbleSharePercent(90)
{
    setObjectName(objectName);
    setFrameShape(QFrame::NoFrame);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    _toggle->setFixedSize(22, 22);
    _toggle->setFlat(true);
    _toggle->setCursor(Qt::PointingHandCursor);
    _toggle->setToolTip(tr("Collapse / expand"));
    connect(_toggle, SIGNAL(clicked()), this, SLOT(sltToggle()));

    _view->setFrameShape(QFrame::NoFrame);
    _view->setOpenExternalLinks(false);
    _view->setOpenLinks(false);
    _view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    _view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    _view->setUndoRedoEnabled(false);
    _view->setLineWrapMode(QTextEdit::WidgetWidth);
    _view->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    _view->document()->setDocumentMargin(2);
    connect(_view, SIGNAL(anchorClicked(QUrl)), this, SLOT(sltAnchorClicked(QUrl)));
    if (_view->document()->documentLayout())
    {
        connect(_view->document()->documentLayout(),
                SIGNAL(documentSizeChanged(QSizeF)),
                this, SLOT(sltDocumentSizeChanged()));
    }

    QHBoxLayout *inner = new QHBoxLayout();
    inner->setContentsMargins(12, 8, 12, 8);
    inner->setSpacing(6);
    inner->addWidget(_toggle, 0, Qt::AlignTop);
    inner->addWidget(_view, 1);

    QFrame *bubble = new QFrame(this);
    bubble->setObjectName(QString::fromUtf8("bubble"));
    bubble->setLayout(inner);
    // The strip sits inside the bubble over the existing left padding, so the
    // text keeps its place: the layout is not changed.
    _bubble = bubble;
    _rail = new QFrame(bubble);
    _rail->setCursor(Qt::PointingHandCursor);
    _rail->setToolTip(tr("Collapse / expand"));
    _rail->installEventFilter(this);
    bubble->installEventFilter(this);
    bubble->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    QHBoxLayout *row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);
    if (alignRight)
        row->addStretch(1);
    row->addWidget(bubble, 3);
    if (!alignRight)
        row->addStretch(1);
    _row = row;

    // The body keeps source fragments only; HTML is a theme-dependent cache.
    _bodyParts.append(qMakePair(int(BodyMarkdown), sourceText));
    applyTheme();
}

//----------------------------------------------

void ChatMessageFrame::applyTheme()
{
    AppSettings *s = AppSettings::instance();
    const QString text = s->textColor().name();
    const QString accent = s->accentColor().name();
    const QString linkColor = s->isLightTheme()
                              ? QColor(s->accentColor()).darker(180).name()
                              : accent;
    const QString muted = s->mutedTextColor().name();
    if (_toggle)
    {
        _toggle->setStyleSheet(QString::fromUtf8(
            "QPushButton { background:transparent; border:none; color:%1; padding:0; }")
                                   .arg(muted));
    }
    if (_rail)
    {
        const QString hover = QColor(accent).lighter(135).name();
        _rail->setStyleSheet(QString::fromUtf8(
            "QFrame { background: transparent; border-left: 3px solid %1;"
            "         border-radius: 2px; }"
            "QFrame:hover { border-left: 3px solid %2; }")
                                 .arg(accent, hover));
    }
    refreshRail();
    if (_view)
    {
        const QColor selBg = s->selectionColor();
        const QColor selText = s->selectionTextColor();
        _view->setStyleSheet(QString::fromUtf8(
            "QTextBrowser { background: transparent; border: none; padding: 0; color:%1;"
            " selection-background-color:%2; selection-color:%3; }")
                                 .arg(text, selBg.name(), selText.name()));
        applySelectionPalette(_view, selBg, selText);
        QFont docFont = _view->document()->defaultFont();
        docFont.setPointSize(qBound(8, s->fontPointSize(), 24));
        _view->document()->setDefaultFont(docFont);
        _view->document()->setDefaultStyleSheet(QString::fromUtf8(
            "p { margin: 0 0 12px 0; color: %1; }"
            "pre { margin: 8px 0 12px 0; }"
            "ul, ol { margin: 4px 0 12px 18px; }"
            "h2, h3, h4 { margin: 16px 0 6px 0; color: %1; }"
            "a { color: %2; font-size: %3pt; }")
                                                    .arg(text, linkColor,
                                                         QString::number(qBound(8, s->fontPointSize(), 24))));
    }
    // The body HTML embeds theme colors (inline code and pre blocks) and font
    // sizes. Treat it as a cache: drop it and rebuild from the source fragments
    // when expanded; a collapsed bubble stays lazy and builds nothing here.
    _bodyBuilt = false;
    _bodyHtml.clear();
    // Rebuild the caption HTML: the author color depends on the light or dark theme.
    applyCollapsed();
}

//----------------------------------------------

QString ChatMessageFrame::titleBadgeHtml() const
{
    return AuthorBadge::titleHtml(_title, _authorKey, _titleLink);
}

//----------------------------------------------

void ChatMessageFrame::setTitleLink(QString url)
{
    const QString next = url.trimmed();
    if (_titleLink == next)
        return;
    _titleLink = next;
    applyCollapsed();
}

//----------------------------------------------

void ChatMessageFrame::setCaption(QString title, QString authorKey)
{
    const QString key = authorKey.trimmed().isEmpty() ? title : authorKey.trimmed();
    if (_title == title && _authorKey == key)
        return;
    _title = title;
    _authorKey = key;
    applyCollapsed();
}

//----------------------------------------------

void ChatMessageFrame::setPreview(QString preview)
{
    const QString next = preview.trimmed();
    if (_preview == next)
        return;
    _preview = next;
    // The preview appears only in the collapsed header. An expanded frame keeps
    // the same HTML, so skip the expensive setHtml + documentSize pass.
    if (_collapsed)
        applyCollapsed();
}

//----------------------------------------------

void ChatMessageFrame::setBubbleWidths(int fullWidth, int sharePercent)
{
    if (fullWidth <= 0)
        return;
    const int share = qBound(50, sharePercent, 100);
    const int target = qMax(64, fullWidth * share / 100);
    bool changed = false;
    if (minimumWidth() != fullWidth || maximumWidth() != fullWidth)
    {
        // The row fills the free feed width so the share is measured from it;
        // the stretch in _row holds the gap on the opposite side.
        setFixedWidth(fullWidth);
        changed = true;
    }
    if (_bubble && _bubble->width() != target)
    {
        _bubble->setFixedWidth(target);
        changed = true;
    }
    // Widest inline picture the text column can show: bubble padding 12+12,
    // the collapse button 22, the spacing 6, the view padding and the document
    // margin 2 px on each side.
    const int imageWidth = qMax(80, target - 64);
    ChatTextView *view = static_cast<ChatTextView *>(_view);
    if (view && view->imageMaxWidth() != imageWidth)
    {
        view->setImageMaxWidth(imageWidth);
        changed = true;
        if (!_collapsed && _bodyBuilt && _bodyHtml.contains(QString::fromUtf8("<img")))
        {
            // Inline pictures were requested at the old cap: rebuild the view
            // so the document asks for them again at the new width.
            applyCollapsed();
            changed = false;
        }
    }
    _bubbleSharePercent = share;
    if (changed && !_fitScheduled)
    {
        _fitScheduled = true;
        QTimer::singleShot(0, this, SLOT(sltFitDocumentHeight()));
    }
}

//----------------------------------------------

void ChatMessageFrame::sltAnchorClicked(const QUrl &url)
{
    if (!url.isValid())
        return;
    if (url.scheme() == QString::fromUtf8("unique-worker"))
    {
        emit linkActivated(url);
        return;
    }
    // Only URLs with a real target reach the shell. A model-written link such as
    // "\\" or "/" would otherwise make Windows show its own "cannot find" dialog.
    if (url.isLocalFile())
    {
        const QString path = url.toLocalFile();
        if (path.isEmpty() || !QFileInfo(path).exists())
        {
            qWarning("ChatMessageFrame: local link skipped, no such file: \"%s\"",
                     qPrintable(url.toString()));
            return;
        }
        QDesktopServices::openUrl(url);
        return;
    }
    const QString scheme = url.scheme().toLower();
    if (scheme == QString::fromUtf8("http") || scheme == QString::fromUtf8("https")
        || scheme == QString::fromUtf8("mailto") || scheme == QString::fromUtf8("ftp"))
    {
        QDesktopServices::openUrl(url);
        return;
    }
    qWarning("ChatMessageFrame: link skipped, unsupported target: \"%s\"",
             qPrintable(url.toString()));
}

//----------------------------------------------

void ChatMessageFrame::ensureBodyBuilt()
{
    if (_bodyBuilt)
        return;
    QString html;
    for (int i = 0; i < _bodyParts.size(); ++i)
    {
        const int kind = _bodyParts.at(i).first;
        const QString &data = _bodyParts.at(i).second;
        if (kind == BodyMarkdown)
        {
            html += MarkdownFormatter::toHtml(data, _imageBase);
        }
        else if (kind == BodyEscaped)
        {
            html += QString::fromUtf8("<p style=\"white-space:pre-wrap;\">");
            html += MarkdownFormatter::escapeHtml(data);
            html += QString::fromUtf8("</p>");
        }
        else
        {
            html += data;
        }
    }
    _bodyHtml = html;
    _bodyBuilt = true;
}

//----------------------------------------------

void ChatMessageFrame::appendEscapedParagraph(QString text)
{
    _bodyParts.append(qMakePair(int(BodyEscaped), text));
    if (_bodyBuilt)
    {
        QString chunk = QString::fromUtf8("<p style=\"white-space:pre-wrap;\">");
        chunk += MarkdownFormatter::escapeHtml(text);
        chunk += QString::fromUtf8("</p>");
        _bodyHtml += chunk;
    }
    applyCollapsed();
}

//----------------------------------------------

void ChatMessageFrame::appendHtmlParagraph(QString html, QString previewSource)
{
    Q_UNUSED(previewSource);
    // Ready HTML is kept verbatim as an HTML source part; it is not rendered
    // from Markdown, so a theme change keeps it unchanged.
    _bodyParts.append(qMakePair(int(BodyHtml), html));
    if (_bodyBuilt)
        _bodyHtml += html;
    applyCollapsed();
}

//----------------------------------------------

void ChatMessageFrame::appendMarkdownParagraph(QString sourceText)
{
    _bodyParts.append(qMakePair(int(BodyMarkdown), sourceText));
    if (_bodyBuilt)
        _bodyHtml += MarkdownFormatter::toHtml(sourceText, _imageBase);
    applyCollapsed();
}

//----------------------------------------------

QString ChatMessageFrame::collapsedHtml() const
{
    QString line = titleBadgeHtml();
    if (!_preview.isEmpty())
    {
        line += QString::fromUtf8(" - ");
        line += MarkdownFormatter::escapeHtml(_preview);
    }
    return QString::fromUtf8("<p>%1</p>").arg(line);
}

//----------------------------------------------

QString ChatMessageFrame::expandedHtml() const
{
    QString html = QString::fromUtf8("<p>%1</p>").arg(titleBadgeHtml());
    html += _bodyHtml;
    return html;
}

//----------------------------------------------

void ChatMessageFrame::applyCollapsed()
{
    QElapsedTimer t;
    t.start();
    _toggle->setText(_collapsed ? QString::fromUtf8("▸") : QString::fromUtf8("▾"));
    if (_collapsed)
    {
        // A collapsed bubble draws only the short header and preview; the body
        // source stays as text and is not rendered or put into the view.
        _view->setHtml(collapsedHtml());
    }
    else
    {
        ensureBodyBuilt();
        _view->setHtml(expandedHtml());
    }
    const qint64 setHtmlMs = t.restart();
    _lastFitWidth = -1;
    _lastFitHeight = -1;
    fitDocumentHeight();
    const qint64 fitMs = t.restart();
    updateGeometry();
    if (setHtmlMs > 100 || fitMs > 100)
        logUiFreeze(QString::fromUtf8("frame sethtml=%1 fit=%2\n").arg(setHtmlMs).arg(fitMs));
}

//----------------------------------------------

void ChatMessageFrame::fitDocumentHeight()
{
    if (_fitting || !_view)
        return;
    _fitting = true;

    int inner = 0;
    if (_view->viewport())
        inner = _view->viewport()->width();
    if (inner < 40)
        inner = qMax(40, width() - 48);

    if (inner != _lastFitWidth)
    {
        _lastFitWidth = inner;
        _view->document()->setTextWidth(inner);
    }

    // documentSize() finishes lazy layout; otherwise the height is only
    // the already visible piece, and expanded text stays clipped.
    qreal docH = _view->document()->documentLayout()
                     ? _view->document()->documentLayout()->documentSize().height()
                     : _view->document()->size().height();
    int chrome = 0;
    if (_view->viewport())
        chrome = _view->height() - _view->viewport()->height();
    if (chrome < 0)
        chrome = 0;
    const int h = qMax(_collapsed ? 22 : 28, qCeil(docH) + chrome + 2);
    if (h != _lastFitHeight)
    {
        _lastFitHeight = h;
        _view->setFixedHeight(h);
    }
    _fitting = false;
}

//----------------------------------------------

void ChatMessageFrame::setCollapsed(bool collapsed)
{
    if (_collapsed == collapsed)
        return;
    _collapsed = collapsed;
    applyCollapsed();
    refreshRail();
}

//----------------------------------------------

void ChatMessageFrame::sltToggle()
{
    setCollapsed(!_collapsed);
}

//----------------------------------------------

bool ChatMessageFrame::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == _bubble && event->type() == QEvent::Resize)
    {
        layoutRail();
        return false;
    }
    if (watched == _rail && event->type() == QEvent::MouseButtonRelease)
    {
        sltToggle();
        return true;
    }
    return QFrame::eventFilter(watched, event);
}

//----------------------------------------------

void ChatMessageFrame::layoutRail()
{
    if (!_rail || !_bubble)
        return;
    const int height = qMax(24, _bubble->height() - 12);
    _rail->setGeometry(1, 6, 12, height);
    _rail->raise();
}

//----------------------------------------------

void ChatMessageFrame::refreshRail()
{
    if (!_rail)
        return;
    // Every card that can be folded carries the strip, and only while it is
    // unfolded: a collapsed row is not folded again by the strip.
    _rail->setVisible(!_collapsed);
    if (_rail->isVisible())
        layoutRail();
}

//----------------------------------------------

void ChatMessageFrame::sltFitDocumentHeight()
{
    _fitScheduled = false;
    fitDocumentHeight();
}

//----------------------------------------------

void ChatMessageFrame::sltDocumentSizeChanged()
{
    if (_fitting || _fitScheduled)
        return;
    // applyCollapsed() refits right after setHtml(), so a height change at the
    // same width is already handled. Only a width change needs another pass.
    int inner = 0;
    if (_view && _view->viewport())
        inner = _view->viewport()->width();
    if (inner < 40)
        inner = qMax(40, width() - 48);
    if (inner == _lastFitWidth)
        return;
    _fitScheduled = true;
    QTimer::singleShot(0, this, SLOT(sltFitDocumentHeight()));
}

//----------------------------------------------

void ChatMessageFrame::resizeEvent(QResizeEvent *event)
{
    QFrame::resizeEvent(event);
    if (_fitting || _fitScheduled)
        return;
    _fitScheduled = true;
    QTimer::singleShot(0, this, SLOT(sltFitDocumentHeight()));
}

//----------------------------------------------

ConversationWidget::ConversationWidget(QWidget *parent)
    : QWidget(parent)
    , _agent(0)
    , _reportShown(false)
    , _liveActionLine(0)
    , _activityTimer(0)
    , _scroll(0)
    , _messagesHost(0)
    , _messagesLayout(0)
    , _input(0)
    , _sendButton(0)
    , _autoApproveBox(0)
    , _stopButton(0)
    , _reportButton(0)
    , _reportHost(0)
    , _inputHost(0)
    , _permissionHost(0)
    , _permissionLabel(0)
    , _consoleEdit(0)
    , _approveButton(0)
    , _alwaysButton(0)
    , _rejectButton(0)
    , _promptMode(0)
    , _pinBottom(true)
    , _restoring(false)
    , _userInputEnabled(true)
    , _scrollScheduled(false)
    , _adjustingScroll(false)
    , _scrollRetried(false)
{
    _activityTimer = new QTimer(this);
    _activityTimer->setInterval(1000);
    connect(_activityTimer, SIGNAL(timeout()), this, SLOT(sltActivityTick()));

    _messagesHost = new QWidget(this);
    _messagesHost->setObjectName(QString::fromUtf8("messagesHost"));
    _messagesHost->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    _messagesLayout = new QVBoxLayout(_messagesHost);
    _messagesLayout->setContentsMargins(12, 4, 12, 8);
    _messagesLayout->setSpacing(8);
    _messagesLayout->addStretch(1);

    _liveActionLine = new QLabel(_messagesHost);
    _liveActionLine->setObjectName(QString::fromUtf8("chatLiveAction"));
    _liveActionLine->setWordWrap(false);
    // The line changes on every tool call and every tick. With the default policy
    // its sizeHint (the whole text width) would widen the scroll host and, with it,
    // every bubble of the feed: it must not take part in the host width at all.
    _liveActionLine->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    _liveActionLine->setTextInteractionFlags(Qt::NoTextInteraction);
    _liveActionLine->setFixedHeight(kLiveActionHeight);
    _liveActionLine->setMinimumHeight(kLiveActionHeight);
    _liveActionLine->setMaximumHeight(kLiveActionHeight);
    _liveActionLine->setContentsMargins(12, 0, 12, 0);
    _liveActionLine->setContentsMargins(0, 0, 0, 0);
    _liveActionLine->setText(QString::fromUtf8(" "));
    _liveActionLine->show();

    // The waiting mark opens the row, then the text that says what is happening now.
    _liveActionRow = new QWidget(_messagesHost);
    _liveActionRow->setObjectName(QString::fromUtf8("chatLiveActionRow"));
    QHBoxLayout *liveRow = new QHBoxLayout(_liveActionRow);
    liveRow->setContentsMargins(12, 0, 12, 0);
    liveRow->setSpacing(6);
    _activityMark = new LogoActivity(_liveActionRow);
    _activityMark->hide();
    liveRow->addWidget(_activityMark, 0, Qt::AlignLeft | Qt::AlignVCenter);
    // The label has an ignored horizontal size hint, so a horizontal alignment
    // (AlignLeft) would give it the width of that hint - zero - and the action
    // text would never be drawn. It must take the free width of the row with a
    // stretch, and the row keeps it inside the viewport (see
    // applyBubbleWidthLimit); the long text is elided in sltActivityTick.
    liveRow->addWidget(_liveActionLine, 1, Qt::AlignVCenter);
    liveRow->addStretch(1);
    _messagesLayout->addWidget(_liveActionRow, 0, Qt::AlignTop);

    _scroll = new QScrollArea(this);
    _scroll->setWidgetResizable(true);
    _scroll->setFrameShape(QFrame::NoFrame);
    _scroll->setWidget(_messagesHost);
    _scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // The viewport narrows when the vertical scrollbar appears: the bubble
    // share must follow that width too, not only the widget resize.
    if (_scroll->viewport())
        _scroll->viewport()->installEventFilter(this);
    connect(_scroll->verticalScrollBar(), SIGNAL(rangeChanged(int,int)),
            this, SLOT(sltScrollRangeChanged(int,int)));
    connect(_scroll->verticalScrollBar(), SIGNAL(valueChanged(int)),
            this, SLOT(sltScrollValueChanged(int)));

    _input = new QPlainTextEdit(this);
    _input->setPlaceholderText(tr("Message…  Enter — send, Shift+Enter — new line"));
    _input->setMaximumHeight(110);
    _input->installEventFilter(this);

    _sendButton = new QPushButton(tr("Send"), this);
    _autoApproveBox = new QCheckBox(tr("Auto-approve"), this);
    _autoApproveBox->setToolTip(
        tr("Approve confirmation requests from models without asking"));
    _autoApproveBox->setChecked(AppSettings::instance()->autoApprovePermissions());
    _stopButton = new QPushButton(tr("Stop"), this);
    _stopButton->setEnabled(false);
    _stopButton->setToolTip(tr("Stop work in all chats"));
    connect(_sendButton, SIGNAL(clicked()), this, SLOT(sltSend()));
    connect(_stopButton, SIGNAL(clicked()), this, SIGNAL(stopRequested()));
    connect(_autoApproveBox, SIGNAL(toggled(bool)),
            this, SLOT(sltAutoApproveToggled(bool)));
    connect(AppSettings::instance(), SIGNAL(displayOptionsChanged()),
            this, SLOT(sltDisplayOptionsChanged()));

    QHBoxLayout *stopRow = new QHBoxLayout();
    stopRow->setContentsMargins(0, 0, 0, 0);
    stopRow->setSpacing(8);
    stopRow->addWidget(_autoApproveBox);
    stopRow->addWidget(_stopButton);

    QVBoxLayout *buttons = new QVBoxLayout();
    buttons->addWidget(_sendButton);
    buttons->addLayout(stopRow);
    buttons->addStretch();

    QHBoxLayout *inputRow = new QHBoxLayout();
    inputRow->setContentsMargins(0, 0, 0, 0);
    inputRow->addWidget(_input, 1);
    inputRow->addLayout(buttons);

    _inputHost = new QWidget(this);
    _inputHost->setLayout(inputRow);
    _inputHost->hide();

    _permissionLabel = new QLabel(this);
    _permissionLabel->setWordWrap(true);
    _consoleEdit = new QLineEdit(this);
    _consoleEdit->setPlaceholderText(tr("Console input…"));
    _consoleEdit->hide();
    connect(_consoleEdit, SIGNAL(returnPressed()),
            this, SLOT(sltPermissionApprove()));
    _approveButton = new QPushButton(tr("Allow"), this);
    _alwaysButton = new QPushButton(tr("Always"), this);
    _alwaysButton->setToolTip(tr("Allow this program across the whole app, "
                                  "while the paths and action stay inside the project directory"));
    _rejectButton = new QPushButton(tr("Deny"), this);
    connect(_approveButton, SIGNAL(clicked()), this, SLOT(sltPermissionApprove()));
    connect(_alwaysButton, SIGNAL(clicked()), this, SLOT(sltPermissionAlways()));
    connect(_rejectButton, SIGNAL(clicked()), this, SLOT(sltPermissionReject()));

    QHBoxLayout *permissionButtons = new QHBoxLayout();
    permissionButtons->addStretch();
    permissionButtons->addWidget(_approveButton);
    permissionButtons->addWidget(_alwaysButton);
    permissionButtons->addWidget(_rejectButton);

    QVBoxLayout *permissionLayout = new QVBoxLayout();
    permissionLayout->setContentsMargins(12, 10, 12, 10);
    permissionLayout->setSpacing(8);
    permissionLayout->addWidget(_permissionLabel);
    permissionLayout->addWidget(_consoleEdit);
    permissionLayout->addLayout(permissionButtons);

    _permissionHost = new QWidget(this);
    _permissionHost->setObjectName(QString::fromUtf8("permissionHost"));
    _permissionHost->setLayout(permissionLayout);
    _permissionHost->hide();

    QVBoxLayout *root = new QVBoxLayout(this);
    // The window border is a resize zone: keep the content a few pixels away
    // from it so the scrollbar and the composer buttons stay reachable.
    root->setContentsMargins(0, 0, 4, 4);
    root->addWidget(_scroll, 1);
    root->addWidget(_permissionHost);
    root->addWidget(_inputHost);

    applyTheme();
}

//----------------------------------------------

void ConversationWidget::retranslateUi()
{
    if (_reportButton)
    {
        _reportButton->setText(tr("Report to parent"));
        _reportButton->setToolTip(tr("Interrupt work and immediately send the current report "
                                     "to the parent."));
    }
    if (_sendButton)
        _sendButton->setText(tr("Send"));
    if (_autoApproveBox)
    {
        _autoApproveBox->setText(tr("Auto-approve"));
        _autoApproveBox->setToolTip(
            tr("Approve confirmation requests from models without asking"));
    }
    if (_stopButton)
    {
        _stopButton->setText(tr("Stop"));
        _stopButton->setToolTip(tr("Stop work in all chats"));
    }
    if (_input)
        _input->setPlaceholderText(
            tr("Message…  Enter — send, Shift+Enter — new line"));
    if (_approveButton)
        _approveButton->setText(tr("Allow"));
    if (_alwaysButton)
    {
        _alwaysButton->setText(tr("Always"));
        _alwaysButton->setToolTip(tr("Allow this program across the whole app, "
                                      "while the paths and action stay inside the project directory"));
    }
    if (_rejectButton)
        _rejectButton->setText(tr("Deny"));
    if (_consoleEdit)
        _consoleEdit->setPlaceholderText(tr("Console input…"));
    if (_promptMode == 5)
    {
        if (_approveButton)
            _approveButton->setText(tr("Send"));
        if (_rejectButton)
            _rejectButton->setText(tr("Skip"));
    }

    // Bubble captions follow kind, not the language saved with the record.
    refreshDisplayTitles();
}

//----------------------------------------------

void ConversationWidget::setAgent(Agent *agent)
{
    if (_agent == agent)
        return;
    if (_agent)
        disconnect(_agent, 0, this, 0);

    _agent = agent;
    if (!_agent)
        return;

    connect(_agent, SIGNAL(userMessage(QString)),
            this, SLOT(sltUserMessage(QString)));
    connect(_agent, SIGNAL(assistantMessage(QString)),
            this, SLOT(sltAssistantMessage(QString)));
    connect(_agent, SIGNAL(reportMessage(QString)),
            this, SLOT(sltReportMessage(QString)));
    connect(_agent, SIGNAL(assistantRetracted(QString)),
            this, SLOT(sltAssistantRetracted(QString)));
    connect(_agent, SIGNAL(toolCallStarted(QString,QString,QString)),
            this, SLOT(sltToolCallStarted(QString,QString,QString)));
    connect(_agent, SIGNAL(toolCallFinished(QString,QString,bool)),
            this, SLOT(sltToolCallFinished(QString,QString,bool)));
    connect(_agent, SIGNAL(notice(QString)),
            this, SLOT(sltNotice(QString)));
    connect(_agent, SIGNAL(serviceNotice(QString)),
            this, SLOT(sltNotice(QString)));
    connect(_agent, SIGNAL(interruptionQuestion(QString)),
            this, SLOT(sltInterruptionQuestion(QString)));
    connect(_agent, SIGNAL(forwardedContext(QString)),
            this, SLOT(sltForwardedContext(QString)));
    connect(_agent, SIGNAL(failed(QString)),
            this, SLOT(sltFailed(QString)));
    connect(_agent, SIGNAL(busyChanged(bool)),
            this, SLOT(sltBusyChanged(bool)));
    connect(_agent, SIGNAL(compactingChanged(bool)),
            this, SLOT(sltCompactingChanged(bool)));
    connect(_agent, SIGNAL(toolBudgetExhausted(int)),
            this, SLOT(sltToolBudgetExhausted(int)));
    _agent->refreshContextUsage();
    if (_agent->isWaitingToolBudget())
        showToolBudgetRequest(_agent->toolBudgetChunk());
    syncRunningState();
}

//----------------------------------------------

void ConversationWidget::clearMessages()
{
    if (_messagesLayout)
    {
        for (int i = _messagesLayout->count() - 1; i >= 0; --i)
        {
            QLayoutItem *item = _messagesLayout->itemAt(i);
            if (!item || !item->widget())
                continue;
            // Only message bubbles: service rows (chat and journal)
            // and the layout stretch must not be touched.
            if (!qobject_cast<ChatMessageFrame *>(item->widget()))
                continue;
            _messagesLayout->takeAt(i);
            item->widget()->deleteLater();
            delete item;
        }
    }
    ensureLiveActionAtEnd();
    if (!_restoring)
        _displayLog.clear();
}

//----------------------------------------------

QList<ChatDisplayItem> ConversationWidget::displayLog() const
{
    return _displayLog;
}

//----------------------------------------------

void ConversationWidget::restoreDisplayLog(const QList<ChatDisplayItem> &items)
{
    _restoring = true;
    clearMessages();
    _displayLog = coalesceFeed(items);
    // Everything before the last user request is shown collapsed: the header
    // and preview are enough to see what happened, and the bodies are built
    // only when the user expands a bubble. The last request and all following
    // answers stay in their usual state.
    int lastUser = -1;
    for (int i = 0; i < _displayLog.size(); ++i)
    {
        if (isUserRequestKind(_displayLog.at(i).kind))
            lastUser = i;
    }
    // The whole feed goes back on screen: everything before the last request is
    // collapsed (header and preview only), so the conversation stays readable
    // from the first message and nothing stored on disk disappears from it.
    for (int i = 0; i < _displayLog.size(); ++i)
        replayDisplayItem(_displayLog.at(i), i < lastUser);
    _restoring = false;
    _pinBottom = true;
    scheduleScrollToBottom();
    QTimer::singleShot(50, this, SLOT(sltScrollToBottom()));
}

//----------------------------------------------

static bool looksLikeInjectedStartupContext(const QString &text)
{
    // Old chats without hide_in_ui: the worker's service prefix.
    return text.startsWith(QString::fromUtf8("Worker tree limits:"))
           || text.startsWith(QString::fromUtf8("You are a shared tool outside"))
           || text.contains(QString::fromUtf8("Available worker presets (pick preset_id"))
           || text.startsWith(QString::fromUtf8("Before any other action call"))
           || text.startsWith(QString::fromUtf8("You stopped in the middle"))
           || text.startsWith(QString::fromUtf8("Previous model request failed"))
           || text.startsWith(QString::fromUtf8("You still have not called complete_task"));
}

//----------------------------------------------

void ConversationWidget::restoreFromHistory(const QList<LlmMessage> &history)
{
    QList<ChatDisplayItem> items;
    bool skipFirstSystem = true;
    QList<LlmToolCall> pendingCalls;

    foreach (const LlmMessage &message, history)
    {
        if (message.hideInUi)
            continue;

        if (message.role == LlmRoleSystem)
        {
            // The first system message is the prompt, a later one is the folded
            // summary of a compacted chat (ContextOptimizer::makeSummaryMessage).
            // Neither is a chat message: the feed holds the dialogue only.
            if (skipFirstSystem)
                skipFirstSystem = false;
            continue;
        }

        if (message.role == LlmRoleUser)
        {
            if (looksLikeInjectedStartupContext(message.content.trimmed()))
                continue;
            ChatDisplayItem item;
            item.kind = QString::fromUtf8("user");
            item.title = titleForKind(item.kind);
            item.authorKey = item.kind;
            item.text = message.content;
            items.append(item);
            continue;
        }

        if (message.role == LlmRoleAssistant)
        {
            pendingCalls = message.toolCalls;
            if (!message.content.trimmed().isEmpty())
            {
                ChatDisplayItem item;
                item.kind = QString::fromUtf8("assistant");
                item.title = titleForKind(item.kind);
                item.authorKey = item.title;
                item.text = message.content;
                items.append(item);
            }
            continue;
        }

        if (message.role == LlmRoleTool)
        {
            QString args;
            QString name = message.name;
            for (int i = 0; i < pendingCalls.size(); ++i)
            {
                if (pendingCalls.at(i).id == message.toolCallId
                    || (message.toolCallId.isEmpty() && pendingCalls.at(i).name == name))
                {
                    if (name.isEmpty())
                        name = pendingCalls.at(i).name;
                    args = pendingCalls.at(i).arguments;
                    pendingCalls.removeAt(i);
                    break;
                }
            }
            if (name == QString::fromUtf8("plan_work"))
            {
                const QString plan = formatPlanWorkBody(args);
                if (!plan.isEmpty())
                {
                    ChatDisplayItem planItem;
                    planItem.kind = QString::fromUtf8("assistant");
                    planItem.title = titleForKind(planItem.kind);
                    planItem.authorKey = planItem.title;
                    planItem.text = plan;
                    items.append(planItem);
                    continue;
                }
            }
            QString note;
            QJsonParseError noteError;
            const QJsonDocument noteDoc = QJsonDocument::fromJson(args.toUtf8(), &noteError);
            if (noteError.error == QJsonParseError::NoError && noteDoc.isObject()
                && noteDoc.object().contains(QString::fromUtf8("for_user")))
            {
                QJsonObject noteObject = noteDoc.object();
                note = noteObject.value(QString::fromUtf8("for_user")).toString().trimmed();
                noteObject.remove(QString::fromUtf8("for_user"));
                args = QString::fromUtf8(QJsonDocument(noteObject).toJson(QJsonDocument::Compact));
            }
            ChatDisplayItem item;
            item.kind = QString::fromUtf8("tool");
            item.title = titleForKind(item.kind);
            item.authorKey = item.kind;
            if (!args.isEmpty())
                item.text = QString::fromUtf8("%1(%2)\n%3").arg(name, args, message.content);
            else
                item.text = QString::fromUtf8("%1\n%2").arg(name, message.content);
            if (!note.isEmpty())
                item.text = note + QString::fromUtf8("\n") + item.text;
            items.append(item);
        }
    }

    restoreDisplayLog(items);
}

//----------------------------------------------

void ConversationWidget::setUserInputEnabled(bool enabled)
{
    _userInputEnabled = enabled;
    if (_inputHost)
        _inputHost->hide();
}

//----------------------------------------------

bool ConversationWidget::userInputEnabled() const
{
    return _userInputEnabled;
}

//----------------------------------------------

void ConversationWidget::setAuthorLabels(QString userAuthor, QString assistantAuthor)
{
    const QString user = userAuthor.trimmed();
    const QString assistant = assistantAuthor.trimmed();
    if (user == _userAuthor && assistant == _assistantAuthor)
        return;
    _userAuthor = user;
    _assistantAuthor = assistant;
    // Bubble captions of the feed already on screen follow the labels, as in
    // the journal: a renamed or restored worker must not fall back to the role.
    refreshDisplayTitles();
}

//----------------------------------------------

QString ConversationWidget::userAuthorLabel() const
{
    if (!_userAuthor.isEmpty())
        return _userAuthor;
    return tr("You");
}

//----------------------------------------------

QString ConversationWidget::assistantAuthorLabel() const
{
    QString label = _assistantAuthor.trimmed();
    if (label.isEmpty())
        return tr("Assistant");
    // The task title is a short description. It belongs in a collapsed
    // header, not in the caption of an open message.
    const QString dash = QString::fromUtf8(" \xE2\x80\x94 ");
    const int at = label.indexOf(dash);
    if (at > 0)
        label = label.left(at).trimmed();
    return label;
}

//----------------------------------------------

QString ConversationWidget::titleForKind(const QString &kind) const
{
    if (kind == QString::fromUtf8("assignment"))
        return tr("Task");
    if (kind == QString::fromUtf8("followup"))
        return tr("Clarification");
    if (kind == QString::fromUtf8("group"))
        return tr("Group");
    if (kind == QString::fromUtf8("user"))
        return userAuthorLabel();
    if (kind == QString::fromUtf8("assistant"))
        return assistantAuthorLabel();
    if (kind == QString::fromUtf8("tool"))
        return tr("Function");
    if (kind == QString::fromUtf8("tool_error"))
        return tr("Function (error)");
    if (kind == QString::fromUtf8("notice"))
        return tr("Note");
    if (kind == QString::fromUtf8("forwarded"))
        return tr("Context");
    if (kind == QString::fromUtf8("error"))
        return tr("Error");
    return QString();
}

//----------------------------------------------

QString ConversationWidget::normalizeDisplayKind(const ChatDisplayItem &item) const
{
    const QString kind = item.kind.trimmed();
    if (kind == QString::fromUtf8("assignment")
        || kind == QString::fromUtf8("followup")
        || kind == QString::fromUtf8("group")
        || kind == QString::fromUtf8("user")
        || kind == QString::fromUtf8("assistant")
        || kind == QString::fromUtf8("tool")
        || kind == QString::fromUtf8("tool_error")
        || kind == QString::fromUtf8("notice")
        || kind == QString::fromUtf8("forwarded")
        || kind == QString::fromUtf8("error"))
        return kind;

    const QString title = item.title.trimmed();
    const QString key = item.authorKey.trimmed();
    const QString probe = key.isEmpty() ? title : key;
    if (probe == QString::fromUtf8("Задание") || probe == QString::fromUtf8("Task")
        || probe == QString::fromUtf8("任务") || title == tr("Task"))
        return QString::fromUtf8("assignment");
    if (probe == QString::fromUtf8("Уточнение") || probe == QString::fromUtf8("Clarification")
        || probe == QString::fromUtf8("澄清") || title == tr("Clarification"))
        return QString::fromUtf8("followup");
    if (probe == QString::fromUtf8("Группа") || probe == QString::fromUtf8("Group")
        || probe == QString::fromUtf8("群组") || title == tr("Group"))
        return QString::fromUtf8("group");
    if (title == QString::fromUtf8("Функция (ошибка)")
        || title == QString::fromUtf8("Function (error)")
        || title == QString::fromUtf8("函数（错误）")
        || title == tr("Function (error)"))
        return QString::fromUtf8("tool_error");
    if (title == QString::fromUtf8("Функция") || title == QString::fromUtf8("Function")
        || title == QString::fromUtf8("函数") || title == tr("Function")
        || kind == QString::fromUtf8("tool"))
        return QString::fromUtf8("tool");
    if (title == QString::fromUtf8("Заметка") || title == QString::fromUtf8("Note")
        || title == QString::fromUtf8("备注") || title == tr("Note"))
        return QString::fromUtf8("notice");
    if (title == QString::fromUtf8("Контекст") || title == QString::fromUtf8("Context")
        || title == QString::fromUtf8("上下文") || title == tr("Context"))
        return QString::fromUtf8("forwarded");
    if (title == QString::fromUtf8("Ошибка") || title == QString::fromUtf8("Error")
        || title == QString::fromUtf8("错误") || title == tr("Error")
        || kind == QString::fromUtf8("error"))
        return QString::fromUtf8("error");
    if (kind == QString::fromUtf8("assistant"))
        return QString::fromUtf8("assistant");
    if (kind == QString::fromUtf8("user"))
        return QString::fromUtf8("user");
    return kind;
}

//----------------------------------------------

void ConversationWidget::refreshDisplayTitles()
{
    if (_displayLog.isEmpty())
        return;
    for (int i = 0; i < _displayLog.size(); ++i)
    {
        ChatDisplayItem &item = _displayLog[i];
        const QString kind = normalizeDisplayKind(item);
        item.kind = kind;
        const QString fresh = titleForKind(kind);
        if (!fresh.isEmpty())
            item.title = fresh;
        if (kind == QString::fromUtf8("assignment")
            || kind == QString::fromUtf8("followup")
            || kind == QString::fromUtf8("group")
            || kind == QString::fromUtf8("tool")
            || kind == QString::fromUtf8("tool_error")
            || kind == QString::fromUtf8("notice")
            || kind == QString::fromUtf8("forwarded")
            || kind == QString::fromUtf8("error"))
            item.authorKey = kind;
        else if (kind == QString::fromUtf8("assistant"))
            item.authorKey = assistantAuthorLabel();
        else if (kind == QString::fromUtf8("user"))
            item.authorKey = userAuthorLabel();
    }

    QList<ChatMessageFrame *> frames;
    if (_messagesLayout)
    {
        for (int i = 0; i < _messagesLayout->count(); ++i)
        {
            QLayoutItem *layoutItem = _messagesLayout->itemAt(i);
            if (!layoutItem)
                continue;
            ChatMessageFrame *frame = qobject_cast<ChatMessageFrame *>(layoutItem->widget());
            if (frame)
                frames.append(frame);
        }
    }
    if (frames.size() != _displayLog.size())
    {
        restoreDisplayLog(_displayLog);
        return;
    }
    for (int i = 0; i < frames.size(); ++i)
        frames.at(i)->setCaption(_displayLog.at(i).title,
                                 _displayLog.at(i).authorKey);
}

//----------------------------------------------

void ConversationWidget::showPermissionRequest(QString action, bool offerAlways)
{
    _promptMode = 1;
    if (_permissionLabel)
        _permissionLabel->setText(tr("Allow this action?\n%1").arg(action));
    if (_approveButton)
        _approveButton->setText(tr("Allow"));
    if (_alwaysButton)
    {
        _alwaysButton->setVisible(offerAlways);
        _alwaysButton->setText(tr("Always"));
    }
    if (_rejectButton)
        _rejectButton->setText(tr("Deny"));
    if (_consoleEdit)
        _consoleEdit->hide();
    if (_permissionHost)
        _permissionHost->show();
}

//----------------------------------------------

void ConversationWidget::hidePermissionRequest()
{
    _promptMode = 0;
    if (_consoleEdit)
        _consoleEdit->hide();
    if (_permissionHost)
        _permissionHost->hide();
}

//----------------------------------------------

void ConversationWidget::showConsoleInput(QString transcript)
{
    _promptMode = 5;
    QString tail = transcript;
    if (tail.size() > 1200)
        tail = tail.right(1200);
    if (_permissionLabel)
        _permissionLabel->setText(tr("The command is waiting for console input:\n%1").arg(tail));
    if (_consoleEdit)
    {
        _consoleEdit->clear();
        _consoleEdit->setPlaceholderText(tr("Console input…"));
        _consoleEdit->show();
        _consoleEdit->setFocus();
    }
    if (_approveButton)
        _approveButton->setText(tr("Send"));
    if (_alwaysButton)
        _alwaysButton->setVisible(false);
    if (_rejectButton)
        _rejectButton->setText(tr("Skip"));
    if (_permissionHost)
        _permissionHost->show();
}

//----------------------------------------------

void ConversationWidget::showUserQuestion(QString question)
{
    _promptMode = 6;
    if (_permissionLabel)
        _permissionLabel->setText(tr("Clarification:\n%1").arg(question));
    if (_consoleEdit)
    {
        _consoleEdit->clear();
        _consoleEdit->setPlaceholderText(tr("Answer…"));
        _consoleEdit->show();
        _consoleEdit->setFocus();
    }
    if (_approveButton)
        _approveButton->setText(tr("Answer"));
    if (_alwaysButton)
        _alwaysButton->setVisible(false);
    if (_rejectButton)
        _rejectButton->setText(tr("Cancel"));
    if (_permissionHost)
        _permissionHost->show();
}

//----------------------------------------------

void ConversationWidget::showContinuationRequest(QString error)
{
    _promptMode = 2;
    if (_permissionLabel)
        _permissionLabel->setText(
            tr("Work was interrupted. You can continue or finish this worker.\n%1")
                .arg(error));
    if (_approveButton)
        _approveButton->setText(tr("Continue"));
    if (_alwaysButton)
    {
        _alwaysButton->setVisible(true);
        _alwaysButton->setText(tr("Always"));
    }
    if (_rejectButton)
        _rejectButton->setText(tr("Finish"));
    if (_consoleEdit)
        _consoleEdit->hide();
    if (_permissionHost)
        _permissionHost->show();
}

//----------------------------------------------

void ConversationWidget::showToolBudgetRequest(int chunk)
{
    _promptMode = 3;
    const int n = chunk > 0 ? chunk : 0;
    if (_permissionLabel)
        _permissionLabel->setText(
            tr("Function call budget exhausted (%1).\n"
               "Reset the limits and continue or finish?")
                .arg(n));
    if (_approveButton)
        _approveButton->setText(tr("Reset limits"));
    if (_alwaysButton)
        _alwaysButton->setVisible(false);
    if (_rejectButton)
        _rejectButton->setText(tr("Finish"));
    if (_consoleEdit)
        _consoleEdit->hide();
    if (_permissionHost)
        _permissionHost->show();
}

//----------------------------------------------

void ConversationWidget::showSubtreeBudgetRequest(QString text)
{
    _promptMode = 4;
    if (_permissionLabel)
        _permissionLabel->setText(text);
    if (_approveButton)
        _approveButton->setText(tr("Reset limits"));
    if (_alwaysButton)
        _alwaysButton->setVisible(false);
    if (_rejectButton)
        _rejectButton->setText(tr("Forbid"));
    if (_consoleEdit)
        _consoleEdit->hide();
    if (_permissionHost)
        _permissionHost->show();
}

//----------------------------------------------

void ConversationWidget::showInterruptionQuestion(QString reason)
{
    _promptMode = 7;
    if (_permissionLabel)
        _permissionLabel->setText(reason);
    if (_approveButton)
        _approveButton->setText(tr("Continue"));
    if (_alwaysButton)
        _alwaysButton->setVisible(false);
    if (_rejectButton)
        _rejectButton->setText(tr("Finish"));
    if (_consoleEdit)
        _consoleEdit->hide();
    if (_permissionHost)
        _permissionHost->show();
}

//----------------------------------------------

void ConversationWidget::sltInterruptionQuestion(const QString &reason)
{
    showInterruptionQuestion(reason);
}

//----------------------------------------------

void ConversationWidget::sltToolBudgetExhausted(int chunk)
{
    showToolBudgetRequest(chunk);
}

//----------------------------------------------

void ConversationWidget::sltPermissionApprove()
{
    const int mode = _promptMode;
    QString line;
    if ((mode == 5 || mode == 6) && _consoleEdit)
        line = _consoleEdit->text();
    hidePermissionRequest();
    if (mode == 5 || mode == 6)
    {
        emit consoleInputAnswered(line, true);
        return;
    }
    if (mode == 4)
    {
        emit subtreeBudgetAnswered(true);
        return;
    }
    if (mode == 3)
    {
        if (_agent)
            _agent->resolveToolBudget(true);
        return;
    }
    if (mode == 7)
    {
        emit interruptionAnswered(true);
        return;
    }
    if (mode == 2)
        emit continuationAnswered(true);
    else
        emit permissionAnswered(true, false, QString());
}

//----------------------------------------------

void ConversationWidget::sltPermissionAlways()
{
    const int mode = _promptMode;
    QString line;
    if ((mode == 5 || mode == 6) && _consoleEdit)
        line = _consoleEdit->text();
    hidePermissionRequest();
    if (mode == 5 || mode == 6)
    {
        emit consoleInputAnswered(line, true);
        return;
    }
    if (mode == 4)
    {
        emit subtreeBudgetAnswered(true);
        return;
    }
    if (mode == 3)
    {
        if (_agent)
            _agent->resolveToolBudget(true);
        return;
    }
    if (mode == 7)
    {
        emit interruptionAnswered(true);
        return;
    }
    if (mode == 2)
        emit continuationAnswered(true);
    else
        emit permissionAnswered(true, true, QString());
}

//----------------------------------------------

void ConversationWidget::sltPermissionReject()
{
    const int mode = _promptMode;
    hidePermissionRequest();
    if (mode == 5 || mode == 6)
    {
        emit consoleInputAnswered(QString(), false);
        return;
    }
    if (mode == 4)
    {
        emit subtreeBudgetAnswered(false);
        return;
    }
    if (mode == 3)
    {
        if (_agent)
            _agent->resolveToolBudget(false);
        return;
    }
    if (mode == 7)
    {
        emit interruptionAnswered(false);
        return;
    }
    if (mode == 2)
        emit continuationAnswered(false);
    else
        emit permissionAnswered(false, false, QString());
}

//----------------------------------------------

QList<ChatDisplayItem> ConversationWidget::coalesceFeed(
    const QList<ChatDisplayItem> &items) const
{
    QList<ChatDisplayItem> out;
    for (int i = 0; i < items.size(); ++i)
    {
        ChatDisplayItem row = items.at(i);
        row.kind = normalizeDisplayKind(row);
        if (row.kind == QString::fromUtf8("notice") && isContextDropNotice(row.text))
            continue;
        if (row.kind == QString::fromUtf8("tool") && isPlanReportText(row.text))
        {
            row.kind = QString::fromUtf8("assistant");
            row.title = titleForKind(row.kind);
            row.authorKey = row.title;
            out.append(row);
            continue;
        }
        if (isServiceToolKind(row.kind) && !out.isEmpty()
            && isServiceToolKind(out.last().kind))
        {
            ChatDisplayItem &prev = out.last();
            prev.text += toolRunSeparator() + row.text;
            prev.kind = row.kind;
            prev.title = titleForKind(row.kind);
            prev.authorKey = row.kind;
            continue;
        }
        const QString fresh = titleForKind(row.kind);
        if (!fresh.isEmpty())
            row.title = fresh;
        // The colour key of a dialogue bubble is its author label (the worker
        // name), not the bare role saved by older builds.
        if (row.kind == QString::fromUtf8("assistant")
            || row.kind == QString::fromUtf8("user"))
            row.authorKey = row.title;
        out.append(row);
    }
    return out;
}

//----------------------------------------------

ChatMessageFrame *ConversationWidget::lastMessageFrame() const
{
    if (!_messagesLayout)
        return 0;
    for (int i = _messagesLayout->count() - 1; i >= 0; --i)
    {
        QLayoutItem *layoutItem = _messagesLayout->itemAt(i);
        if (!layoutItem)
            continue;
        ChatMessageFrame *frame = qobject_cast<ChatMessageFrame *>(layoutItem->widget());
        if (frame)
            return frame;
    }
    return 0;
}

//----------------------------------------------

void ConversationWidget::appendServiceToolCall(const QString &kind, const QString &body)
{
    const QString title = titleForKind(kind);
    ChatMessageFrame *frame = lastMessageFrame();
    const bool extend = frame
                        && frame->objectName() == QString::fromUtf8("toolMsg")
                        && !_displayLog.isEmpty()
                        && isServiceToolKind(_displayLog.last().kind);
    QString headerNote;
    const QString shown = toolSegmentBody(body, &headerNote);
    const QString preview = headerNote.isEmpty() ? firstPhrase(shown) : headerNote;
    if (extend)
    {
        ChatDisplayItem &last = _displayLog.last();
        last.kind = kind;
        last.title = title;
        last.authorKey = kind;
        last.text += toolRunSeparator() + body;
        frame->appendEscapedParagraph(shown);
        frame->setPreview(firstPhrase(preview));
        frame->setCaption(title, kind);
        if (!_restoring && _pinBottom)
            scheduleScrollToBottom();
        return;
    }
    recordDisplay(kind, title, body, kind);
    QWidget *bubble = addPlainBubble(title, shown, QString::fromUtf8("toolMsg"), false,
                                     false, false, kind);
    ChatMessageFrame *created = qobject_cast<ChatMessageFrame *>(bubble);
    if (created)
        created->setPreview(firstPhrase(preview));
}

//----------------------------------------------

void ConversationWidget::recordDisplay(QString kind, QString title, QString text,
                                        QString authorKey)
{
    if (_restoring)
        return;
    ChatDisplayItem item;
    item.kind = kind;
    item.title = title;
    item.text = text;
    item.authorKey = authorKey.trimmed().isEmpty() ? title : authorKey;
    _displayLog.append(item);
    while (_displayLog.size() > kMaxDisplayLogItems)
        _displayLog.removeFirst();
}

//----------------------------------------------

void ConversationWidget::replayDisplayItem(const ChatDisplayItem &item, bool forceCollapsed)
{
    const QString kind = normalizeDisplayKind(item);
    const QString localized = titleForKind(kind);
    const QString title = localized.isEmpty() ? item.title : localized;
    const QString key = item.authorKey.isEmpty() ? title : item.authorKey;
    if (isUserRequestKind(kind))
        addPlainBubble(title, item.text, QString::fromUtf8("userMsg"), true,
                       forceCollapsed, false, key);
    else if (kind == QString::fromUtf8("assistant"))
        addBubble(title, item.text, item.text,
                  QString::fromUtf8("assistantMsg"), false, forceCollapsed, key,
                  imageBaseFor(_agent));
    else if (kind == QString::fromUtf8("tool")
             || kind == QString::fromUtf8("tool_error"))
    {
        const QStringList parts = item.text.split(toolRunSeparator());
        QString firstNote;
        const QString firstBody = toolSegmentBody(parts.isEmpty() ? item.text : parts.first(),
                                                  &firstNote);
        QWidget *bubble = addPlainBubble(title, firstBody, QString::fromUtf8("toolMsg"), false,
                                         forceCollapsed, false, key);
        ChatMessageFrame *frame = qobject_cast<ChatMessageFrame *>(bubble);
        if (frame)
        {
            QString lastNote = firstNote;
            QString lastBody = firstBody;
            for (int i = 1; i < parts.size(); ++i)
            {
                QString note;
                const QString shown = toolSegmentBody(parts.at(i), &note);
                frame->appendEscapedParagraph(shown);
                lastNote = note;
                lastBody = shown;
            }
            const QString preview = lastNote.isEmpty() ? firstPhrase(lastBody) : lastNote;
            frame->setPreview(firstPhrase(preview));
        }
    }
    else if (kind == QString::fromUtf8("error"))
        addPlainBubble(title, item.text, QString::fromUtf8("errorMsg"), false,
                       forceCollapsed, false, key);
    else if (kind == QString::fromUtf8("forwarded"))
    {
        if (!AppSettings::instance()->showForwardedContext())
            return;
        addPlainBubble(title, item.text, QString::fromUtf8("noticeMsg"), false,
                       forceCollapsed, false, key);
    }
    else
        addPlainBubble(title, item.text, QString::fromUtf8("noticeMsg"), false,
                       forceCollapsed, false, key);
}

//----------------------------------------------

void ConversationWidget::setStopEnabled(bool enabled)
{
    if (_stopButton)
        _stopButton->setEnabled(enabled);
}

//----------------------------------------------

void ConversationWidget::setReportToParentVisible(bool visible)
{
    // The action moved to the Worker menu; the chat has no such button.
    Q_UNUSED(visible);
}

//----------------------------------------------

bool ConversationWidget::hasActivePrompt() const
{
    return _promptMode != 0 && _permissionHost && _permissionHost->isVisible();
}

//----------------------------------------------

void ConversationWidget::applyTheme()
{
    AppSettings *s = AppSettings::instance();
    const QString text = s->textColor().name();
    const QString chatBg = s->chatBackgroundColor().name();
    const QString bubble = s->isLightTheme()
                           ? QString::fromUtf8("#e8e9eb")
                           : s->panelColor().lighter(114).name();
    const QString input = s->inputColor().name();
    const QString user = s->chatUserColor().name();
    const QString assistant = s->chatAssistantColor().name();
    const QString other = s->chatOtherColor().name();
    const QString border = s->borderColor().name();
    const QString muted = s->mutedTextColor().name();
    const QString hover = s->isLightTheme()
                          ? QColor(s->windowColor()).darker(104).name()
                          : bubble;
    const QString permBg = s->isLightTheme()
                           ? QString::fromUtf8("#f2e7e7")
                           : QString::fromUtf8("#b44532");
    const QString permBorder = s->isLightTheme()
                               ? QString::fromUtf8("#fca5a5")
                               : QString::fromUtf8("#e06a4f");
    const QString permBtn = s->isLightTheme()
                            ? QString::fromUtf8("#f3f3f3")
                            : QString::fromUtf8("#8f3424");
    setStyleSheet(QString::fromUtf8(
        "ConversationWidget { background:%1; color:%2; }"
        "QScrollArea { background:%1; border:none; }"
        "QWidget#messagesHost { background:%1; }"
        "QFrame#userMsg QFrame#bubble { background:%4; border:1px solid %7;"
        "  border-radius:12px; }"
        "QFrame#assistantMsg QFrame#bubble { background:%5; border:1px solid %7;"
        "  border-radius:12px; }"
        "QFrame#toolMsg QFrame#bubble { background:%6; border:1px solid %7;"
        "  border-radius:10px; }"
        "QFrame#noticeMsg QFrame#bubble { background:%6; border:1px solid %7;"
        "  border-radius:10px; }"
        "QFrame#errorMsg QFrame#bubble { background:%6; border:1px solid %7;"
        "  border-radius:10px; }"
        "QWidget#permissionHost { background:%PERMBG%; border-top:1px solid %PERMBORDER%; }"
        "QWidget#permissionHost QLabel { color:%2; }"
        "QWidget#permissionHost QPushButton { background:%PERMBTN%; color:%2;"
        "  border:1px solid %PERMBORDER%; border-radius:8px; }"
        "QLabel { color:%2; background:transparent; }"
        "QTextBrowser { color:%2; background:transparent; border:none;"
        "  padding:0; margin:0; selection-background-color:%SELBG%; selection-color:%SELTEXT%; }"
        "QPlainTextEdit { background:%3; color:%2; border:1px solid %7;"
        "  border-radius:10px; padding:8px; selection-background-color:%SELBG%;"
        "  selection-color:%SELTEXT%; }"
        "QPushButton { background:%PANEL%; color:%2; border:1px solid %7;"
        "  border-radius:8px; padding:6px 14px; }"
        "QPushButton:hover { background:%HOVER%; }"
        "QPushButton:disabled { color:%MUTED%; }")
                      .arg(chatBg, text, input, user, assistant, other, border)
                      .replace(QString::fromUtf8("%MUTED%"), muted)
                      .replace(QString::fromUtf8("%HOVER%"), hover)
                      .replace(QString::fromUtf8("%PANEL%"), s->panelColor().name())
                      .replace(QString::fromUtf8("%PERMBG%"), permBg)
                      .replace(QString::fromUtf8("%PERMBORDER%"), permBorder)
                      .replace(QString::fromUtf8("%PERMBTN%"), permBtn)
                      .replace(QString::fromUtf8("%SELBG%"), s->selectionColor().name())
                      .replace(QString::fromUtf8("%SELTEXT%"), s->selectionTextColor().name()));

    applySelectionPalette(this, s->selectionColor(), s->selectionTextColor());
    applySelectionPalette(_input, s->selectionColor(), s->selectionTextColor());
    applySelectionPalette(_consoleEdit, s->selectionColor(), s->selectionTextColor());

    applyChatLiveActionStyle();

    if (_messagesLayout)
    {
        for (int i = 0; i < _messagesLayout->count(); ++i)
        {
            QLayoutItem *item = _messagesLayout->itemAt(i);
            ChatMessageFrame *frame = item
                                      ? qobject_cast<ChatMessageFrame *>(item->widget())
                                      : 0;
            if (frame)
                frame->applyTheme();
        }
    }
}

//----------------------------------------------

void ConversationWidget::syncRunningState()
{
    if (!_agent)
        return;
    sltBusyChanged(_agent->isBusy());
}

//----------------------------------------------

void ConversationWidget::sltBusyChanged(bool busy)
{
    // A busy agent must not lock the field: a clarification typed now is queued and
    // delivered at the next request boundary.
    _sendButton->setEnabled(_userInputEnabled);
    _input->setReadOnly(!_userInputEnabled);
    if (_reportButton)
        _reportButton->setEnabled(true);
    if (busy)
    {
        if (_activityText.isEmpty())
            setActivity(tr("Waiting for model response"));
    }
    else
        setActivity(QString());
}

//----------------------------------------------

void ConversationWidget::setExternalActivity(QString text)
{
    if (_externalActivity == text)
        return;
    _externalActivity = text;
    refreshActivity();
}

//----------------------------------------------

void ConversationWidget::setActivity(QString text)
{
    if (_activityText == text)
        return;
    _activityText = text;
    refreshActivity();
}

//----------------------------------------------

void ConversationWidget::refreshActivity()
{
    if (!_liveActionLine || !_activityTimer)
        return;
    const QString shown = _externalActivity.isEmpty() ? _activityText : _externalActivity;
    if (shown != _shownActivity)
    {
        _shownActivity = shown;
        _activityClock.restart();
    }
    if (shown.isEmpty())
    {
        _activityTimer->stop();
        _liveActionLine->setText(QString::fromUtf8(" "));
        if (_activityMark)
            _activityMark->setActive(false);
        applyChatLiveActionStyle();
        return;
    }
    if (!_activityTimer->isActive())
        _activityTimer->start();
    if (_activityMark)
        _activityMark->setActive(true);
    sltActivityTick();
}

//----------------------------------------------

/**
 * @brief A bubble is never wider than the feed viewport it lives in.
 *
 * The feed is a scroll area with widgetResizable: one child with a wide sizeHint
 * widens the whole host, and every bubble together with it. The limit is taken
 * from the viewport each time, so the width follows the widget and cannot jump
 * when the live action line or a single message changes.
 */
void ConversationWidget::applyBubbleWidthLimit()
{
    if (!_scroll || !_scroll->viewport() || !_messagesLayout)
        return;
    // The layout keeps 12 px on each side; the vertical scrollbar is outside the
    // viewport, so the viewport width is already the free width.
    const int avail = _scroll->viewport()->width() - 24;
    if (avail < 120)
        return;
    // A narrow chat gives the bubble the whole free width; a wider one 90% and
    // keeps the remaining tenth as a gap on the opposite side.
    const int share = width() < 400 ? 100 : 90;
    for (int i = 0; i < _messagesLayout->count(); ++i)
    {
        QLayoutItem *item = _messagesLayout->itemAt(i);
        QWidget *widget = item ? item->widget() : 0;
        if (!widget)
            continue;
        ChatMessageFrame *frame = qobject_cast<ChatMessageFrame *>(widget);
        if (frame)
            frame->setBubbleWidths(avail, share);
    }
    if (_liveActionRow)
        _liveActionRow->setMaximumWidth(avail);
}

//----------------------------------------------

void ConversationWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    applyBubbleWidthLimit();
    if (!_shownActivity.isEmpty() && _liveActionLine && _activityTimer)
        sltActivityTick();
}

//----------------------------------------------

void ConversationWidget::sltActivityTick()
{
    if (!_liveActionLine || _shownActivity.isEmpty())
        return;
    const qint64 seconds = _activityClock.isValid() ? _activityClock.elapsed() / 1000 : 0;
    QString elapsed;
    if (seconds >= 60)
        elapsed = tr("%1 min %2 s").arg(seconds / 60).arg(seconds % 60, 2, 10, QChar('0'));
    else
        elapsed = tr("%1 s").arg(seconds);
    const QString full = QString::fromUtf8("%1 \xC2\xB7 %2").arg(_shownActivity, elapsed);
    // The line is one fixed-height row: a long action is cut, never widened.
    const int room = _liveActionLine->width() - 8;
    _liveActionLine->setText(room > 60
                                 ? _liveActionLine->fontMetrics().elidedText(
                                       full, Qt::ElideRight, room)
                                 : full);
    applyChatLiveActionStyle();
}

//----------------------------------------------

void ConversationWidget::ensureLiveActionAtEnd()
{
    if (!_liveActionLine || !_messagesLayout || !_liveActionRow)
        return;
    _messagesLayout->removeWidget(_liveActionRow);
    _messagesLayout->addWidget(_liveActionRow, 0, Qt::AlignTop);
    _liveActionLine->setFixedHeight(kLiveActionHeight);
    _liveActionLine->show();
}

//----------------------------------------------

void ConversationWidget::applyChatLiveActionStyle()
{
    if (!_liveActionLine)
        return;
    AppSettings *s = AppSettings::instance();
    QColor c = s->mutedTextColor();
    if (_shownActivity.isEmpty())
        c.setAlpha(0);
    _liveActionLine->setStyleSheet(
        QString::fromUtf8(
            "QLabel#chatLiveAction { color:rgba(%1,%2,%3,%4); font-style:italic; "
            "background:transparent; border:none; min-height:%5px; max-height:%5px; }")
            .arg(c.red())
            .arg(c.green())
            .arg(c.blue())
            .arg(c.alpha())
            .arg(kLiveActionHeight));
}

//----------------------------------------------

void ConversationWidget::setChatLiveActionVisible(bool visible)
{
    if (!_liveActionLine)
        return;
    if (visible)
    {
        _liveActionLine->setFixedHeight(kLiveActionHeight);
        _liveActionLine->show();
        if (_activityMark)
            _activityMark->setActive(!_shownActivity.isEmpty());
    }
    else
    {
        _liveActionLine->hide();
        if (_activityMark)
            _activityMark->setActive(false);
    }
}

//----------------------------------------------

void ConversationWidget::sltCompactingChanged(bool compacting)
{
    if (compacting)
        setActivity(tr("Compressing context"));
    else if (_agent && _agent->isBusy())
        setActivity(tr("Waiting for model response"));
    else
        setActivity(QString());
}

//----------------------------------------------

bool ConversationWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (_scroll && _scroll->viewport() && watched == _scroll->viewport()
        && event->type() == QEvent::Resize)
    {
        applyBubbleWidthLimit();
        return false;
    }
    if (watched == _input && event->type() == QEvent::KeyPress)
    {
        QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter)
        {
            if (!(keyEvent->modifiers() & Qt::ShiftModifier))
            {
                sltSend();
                return true;
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

//----------------------------------------------

void ConversationWidget::sltSend()
{
    if (!_userInputEnabled)
        return;
    const QString text = _input->toPlainText().trimmed();
    if (text.isEmpty())
        return;
    if (_promptMode == 3)
        hidePermissionRequest();
    _input->clear();
    emit sendRequested(text);
}

//----------------------------------------------

void ConversationWidget::sltUserMessage(const QString &text)
{
    const int ingress = _agent ? _agent->lastUserIngress() : AgentUserIngressHuman;
    if (ingress == AgentUserIngressSystem)
        return;
    // Reports gathered from child workers are model context, not a human message:
    // they go to the debug window and never to the chat.
    if (text.startsWith(QString::fromUtf8("All child workers have answered")))
    {
        const QString contextKind = QString::fromUtf8("forwarded");
        recordDisplay(contextKind, titleForKind(contextKind), text, contextKind);
        emit forwardedContext(tr("Child worker answer"), text);
        return;
    }
    _reportShown = false;

    QString kind = QString::fromUtf8("user");
    QString body = text;
    if (ingress == AgentUserIngressAssignment)
        kind = QString::fromUtf8("assignment");
    else if (ingress == AgentUserIngressFollowUp)
    {
        kind = QString::fromUtf8("followup");
        if (body.startsWith(QString::fromUtf8("Follow-up from your parent worker.")))
        {
            const int sep = body.indexOf(QString::fromUtf8("\n\n"));
            if (sep >= 0)
                body = body.mid(sep + 2).trimmed();
        }
    }
    else if (ingress == AgentUserIngressGroup)
    {
        kind = QString::fromUtf8("group");
        if (body.startsWith(QString::fromUtf8("[Your turn as narrator]")))
            body = tr("Your turn in the discussion");
        else if (body.startsWith(QString::fromUtf8("[Group VOTE required]")))
            body = tr("A vote is required");
        else if (body.startsWith(QString::fromUtf8("[Group dialogue DONE]")))
            body = tr("The group reached a decision");
        else if (body.startsWith(QString::fromUtf8("[Waiting]"))
                 || body.startsWith(QString::fromUtf8("[Waiting for other votes]")))
            body = tr("Waiting for a turn");
    }

    const QString title = titleForKind(kind);
    const QString colorKey = kind;
    recordDisplay(kind, title, body, colorKey);
    // A new request belongs at the end of that chat, even if the feed
    // was scrolled up or the previous scroll had not landed yet.
    _pinBottom = true;
    addPlainBubble(title, body, QString::fromUtf8("userMsg"), true, false, false, colorKey);
}

//----------------------------------------------

void ConversationWidget::sltAssistantMessage(const QString &text)
{
    // The report of this turn may arrive before the reply text (queued signals).
    // The reply is then the same content the report already shows: skip it.
    // The report itself must pass: it is the one bubble the user needs.
    if (_reportShown && !_inReportDelivery)
        return;
    const QString kind = QString::fromUtf8("assistant");
    const QString title = titleForKind(kind);
    // One bubble per turn: the reply text and the report of the same turn arrive
    // as two messages, in either order. When the new text repeats what the last
    // assistant bubble already says, that bubble is replaced, not doubled.
    if (!_displayLog.isEmpty())
    {
        const ChatDisplayItem &last = _displayLog.last();
        const QString prev = last.text.trimmed();
        const QString next = text.trimmed();
        const bool longEnough = prev.length() >= 40 && next.length() >= 40;
        const bool same = last.kind == kind && longEnough
                          && (prev == next
                              || prev.left(40) == next.left(40)
                              || (prev.length() >= 80 && next.length() >= 80
                                  && (prev.contains(next) || next.contains(prev))));
        if (same)
        {
            // Keep the fuller variant: the reply text carries headings and lists,
            // the report argument is often plainer. The richer one stays visible.
            if (prev.length() >= next.length())
            {
                _displayLog.last().text = last.text;
                return;
            }
            _displayLog.removeLast();
            if (_messagesLayout)
            {
                for (int i = _messagesLayout->count() - 1; i >= 0; --i)
                {
                    QLayoutItem *layoutItem = _messagesLayout->itemAt(i);
                    ChatMessageFrame *frame = layoutItem
                                              ? qobject_cast<ChatMessageFrame *>(layoutItem->widget())
                                              : 0;
                    if (frame)
                    {
                        removeBubble(frame);
                        break;
                    }
                }
            }
        }
    }
    recordDisplay(kind, title, text, title);
    QElapsedTimer t;
    t.start();
    addBubble(title, text, text, QString::fromUtf8("assistantMsg"), false, false, title,
              imageBaseFor(_agent));
    const qint64 bubbleMs = t.elapsed();
    if (bubbleMs > 100)
        logUiFreeze(QString::fromUtf8("assist bubble=%1\n").arg(bubbleMs));
}

//----------------------------------------------

void ConversationWidget::sltReportMessage(const QString &text)
{
    _reportShown = true;
    const bool wasDelivering = _inReportDelivery;
    _inReportDelivery = true;
    // The reply of this turn may already be visible: it is streamed before the
    // finish_task tool runs. The report replaces every trailing assistant bubble
    // of the current turn, so the chat never shows reply + report together.
    const QString kind = QString::fromUtf8("assistant");
    while (!_displayLog.isEmpty() && _displayLog.last().kind == kind)
    {
        _displayLog.removeLast();
        if (_messagesLayout)
        {
            for (int i = _messagesLayout->count() - 1; i >= 0; --i)
            {
                QLayoutItem *layoutItem = _messagesLayout->itemAt(i);
                ChatMessageFrame *frame = layoutItem
                                          ? qobject_cast<ChatMessageFrame *>(layoutItem->widget())
                                          : 0;
                if (frame)
                {
                    removeBubble(frame);
                    break;
                }
            }
        }
    }
    sltAssistantMessage(text);
    _inReportDelivery = wasDelivering;
}

//----------------------------------------------

void ConversationWidget::sltAssistantRetracted(const QString &text)
{
    const QString wanted = text.trimmed();
    if (wanted.isEmpty())
        return;
    int found = -1;
    for (int i = _displayLog.size() - 1; i >= 0; --i)
    {
        const ChatDisplayItem &item = _displayLog.at(i);
        if (item.kind == QString::fromUtf8("assistant") && item.text.trimmed() == wanted)
        {
            found = i;
            break;
        }
    }
    if (found < 0)
    {
        // The retraction always belongs to the reply of the current turn. When
        // the stored text and the live bubble differ, drop the last assistant
        // bubble rather than leaving the reply next to the report.
        for (int i = _displayLog.size() - 1; i >= 0; --i)
        {
            if (_displayLog.at(i).kind == QString::fromUtf8("assistant"))
            {
                found = i;
                break;
            }
        }
    }
    if (found < 0)
        return;
    if (found >= 0 && _messagesLayout)
    {
        const int frameIndex = found;
        int seen = 0;
        for (int i = 0; i < _messagesLayout->count(); ++i)
        {
            QLayoutItem *layoutItem = _messagesLayout->itemAt(i);
            ChatMessageFrame *frame = layoutItem
                                      ? qobject_cast<ChatMessageFrame *>(layoutItem->widget())
                                      : 0;
            if (!frame)
                continue;
            if (seen == frameIndex)
            {
                removeBubble(frame);
                break;
            }
            ++seen;
        }
    }
    _displayLog.removeAt(found);
}

//----------------------------------------------

void ConversationWidget::sltToolCallStarted(const QString &name, const QString &arguments,
                                            const QString &forUser)
{
    _pendingToolName = name;
    _pendingToolArgs = arguments;
    _pendingForUser = forUser.trimmed();
    setActivity(tr("Running function %1").arg(name));
    if (name == QString::fromUtf8("plan_work"))
        return;
    ChatMessageFrame *frame = lastMessageFrame();
    if (!frame || frame->objectName() != QString::fromUtf8("toolMsg"))
        return;
    frame->setCaption(titleForKind(QString::fromUtf8("tool")), QString::fromUtf8("tool"));
    const QString header = _pendingForUser.isEmpty()
                           ? QString::fromUtf8("%1(%2)").arg(name, arguments)
                           : _pendingForUser;
    frame->setPreview(firstPhrase(header));
}

//----------------------------------------------

static QString planHowLabel(const QString &how)
{
    if (how == QString::fromUtf8("delegate"))
        return QObject::tr("delegate");
    if (how == QString::fromUtf8("tool"))
        return QObject::tr("tool");
    return QObject::tr("self");
}

//----------------------------------------------

QString ConversationWidget::formatPlanWorkBody(const QString &arguments)
{
    const QJsonDocument doc = QJsonDocument::fromJson(arguments.toUtf8());
    if (!doc.isObject())
        return QString();
    const QJsonObject object = doc.object();
    const QString title = object.value(QString::fromUtf8("title")).toString().trimmed();
    const QString architecture = object.value(QString::fromUtf8("architecture")).toString().trimmed();
    const QJsonArray subtasks = object.value(QString::fromUtf8("subtasks")).toArray();
    if (title.isEmpty() && architecture.isEmpty() && subtasks.isEmpty())
        return QString();

    QStringList lines;
    lines << QString::fromUtf8("# ")
                 + (title.isEmpty() ? QObject::tr("Action plan") : title);
    if (!architecture.isEmpty())
    {
        lines << QString();
        lines << architecture;
    }
    if (!subtasks.isEmpty())
    {
        lines << QString();
        lines << QString::fromUtf8("## ") + QObject::tr("Steps");
    }
    for (int i = 0; i < subtasks.size(); ++i)
    {
        const QJsonObject item = subtasks.at(i).toObject();
        const QString name = item.value(QString::fromUtf8("name")).toString().trimmed();
        const QString task = item.value(QString::fromUtf8("task")).toString().trimmed();
        const QString how = item.value(QString::fromUtf8("how")).toString().trimmed();
        const QString reason = item.value(QString::fromUtf8("reason")).toString().trimmed();
        QString line = QString::fromUtf8("- ");
        if (!name.isEmpty())
            line += QString::fromUtf8("**") + name + QString::fromUtf8("**");
        else
            line += task;
        if (!how.isEmpty())
            line += QString::fromUtf8(" — ") + planHowLabel(how);
        if (!name.isEmpty() && !task.isEmpty())
            line += QString::fromUtf8(". ") + task;
        if (!reason.isEmpty())
            line += QString::fromUtf8(" ") + QObject::tr("Why: %1").arg(reason);
        lines << line;
    }
    return lines.join(QString::fromUtf8("\n"));
}

//----------------------------------------------

void ConversationWidget::sltToolCallFinished(const QString &name, const QString &result, bool ok)
{
    QString plan;
    if (ok && name == QString::fromUtf8("plan_work"))
        plan = formatPlanWorkBody(_pendingToolArgs);
    if (!plan.isEmpty())
    {
        const QString kind = QString::fromUtf8("assistant");
        const QString title = titleForKind(kind);
        recordDisplay(kind, title, plan, title);
        addBubble(title, plan, plan, QString::fromUtf8("assistantMsg"), false, false, title,
                  imageBaseFor(_agent));
    }
    else
    {
        QString body = QString::fromUtf8("%1(%2)").arg(name, _pendingToolArgs);
        body += QChar('\n');
        body += result;
        if (!_pendingForUser.isEmpty())
            body = _pendingForUser + QString::fromUtf8("\n") + body;
        const QString kind = ok ? QString::fromUtf8("tool")
                                : QString::fromUtf8("tool_error");
        appendServiceToolCall(kind, body);
    }
    _pendingToolName.clear();
    _pendingForUser.clear();
    _pendingToolArgs.clear();
    // A media executor calls invokeTool without setBusy; otherwise the
    // running-function timer keeps ticking after completion.
    if (_agent && _agent->isBusy())
        setActivity(tr("Waiting for model response"));
    else
        setActivity(QString());
}

//----------------------------------------------

void ConversationWidget::sltNotice(const QString &text)
{
    const QString kind = QString::fromUtf8("notice");
    if (!_displayLog.isEmpty())
    {
        const ChatDisplayItem &last = _displayLog.last();
        if (last.kind == kind && last.text == text)
            return;
    }
    const QString title = titleForKind(kind);
    recordDisplay(kind, title, text, kind);
    addPlainBubble(title, text, QString::fromUtf8("noticeMsg"), false,
                   false, false, kind);
}

//----------------------------------------------

void ConversationWidget::showToolStatistics(const QString &text)
{
    // Same look as a note, but no dedupe: the numbers may repeat unchanged.
    const QString kind = QString::fromUtf8("notice");
    const QString title = titleForKind(kind);
    recordDisplay(kind, title, text, kind);
    addPlainBubble(title, text, QString::fromUtf8("toolStatsMsg"), false,
                   false, false, kind);
}

//----------------------------------------------

void ConversationWidget::sltAutoApproveToggled(bool checked)
{
    AppSettings::instance()->setAutoApprovePermissions(checked);
}

//----------------------------------------------

void ConversationWidget::sltDisplayOptionsChanged()
{
    if (!_autoApproveBox)
        return;
    const bool on = AppSettings::instance()->autoApprovePermissions();
    if (_autoApproveBox->isChecked() == on)
        return;
    _autoApproveBox->blockSignals(true);
    _autoApproveBox->setChecked(on);
    _autoApproveBox->blockSignals(false);
}

//----------------------------------------------

void ConversationWidget::sltForwardedContext(const QString &text)
{
    const QString kind = QString::fromUtf8("forwarded");
    const QString title = titleForKind(kind);
    recordDisplay(kind, title, text, kind);
    if (!AppSettings::instance()->showForwardedContext())
        return;
    // The switch now controls the debug window, not the chat.
    emit forwardedContext(tr("Forwarded context between workers"), text);
}

//----------------------------------------------

void ConversationWidget::sltFailed(const QString &error)
{
    const QString kind = QString::fromUtf8("error");
    const QString title = titleForKind(kind);
    recordDisplay(kind, title, error, kind);
    addPlainBubble(title, error, QString::fromUtf8("errorMsg"), false,
                   false, false, kind);
}

//----------------------------------------------

void ConversationWidget::sltScrollToBottom()
{
    _scrollScheduled = false;
    if (!_scroll || !_pinBottom)
        return;
    QScrollBar *bar = _scroll->verticalScrollBar();
    _adjustingScroll = true;
    bar->setValue(bar->maximum());
    _adjustingScroll = false;
    if (bar->value() >= bar->maximum() - 2)
    {
        _scrollRetried = false;
        return;
    }
    if (_scrollRetried || bar->maximum() <= 0)
        return;
    _scrollRetried = true;
    _scrollScheduled = true;
    QTimer::singleShot(0, this, SLOT(sltScrollToBottom()));
}

//----------------------------------------------

bool ConversationWidget::isNearBottom() const
{
    if (!_scroll)
        return true;
    QScrollBar *bar = _scroll->verticalScrollBar();
    if (!bar)
        return true;
    // A small threshold: a slight lag from the edge still counts as being at the end.
    return bar->value() >= bar->maximum() - 48;
}

//----------------------------------------------

void ConversationWidget::scheduleScrollToBottom()
{
    if (!_pinBottom || _scrollScheduled)
        return;
    _scrollScheduled = true;
    QTimer::singleShot(0, this, SLOT(sltScrollToBottom()));
}

//----------------------------------------------

void ConversationWidget::revealEnd()
{
    if (!_pinBottom || !_scroll)
        return;
    _scrollRetried = false;
    _scrollScheduled = false;
    scheduleScrollToBottom();
}

//----------------------------------------------

void ConversationWidget::trimOldBubbles()
{
    if (!_messagesLayout)
        return;
    // The layout has a stretch and service rows; remove only
    // the oldest ChatMessageFrame bubble, and never below the feed log:
    // frames follow the log one to one, so a restored chat keeps every message.
    // The journal keeps its records in its own list and does not fill the feed log,
    // so an empty log means "no log" and only the hard cap of frames applies there.
    const int allowed = _displayLog.isEmpty() ? kMaxDisplayLogItems : _displayLog.size();
    for (;;)
    {
        int frameCount = 0;
        for (int i = 0; i < _messagesLayout->count(); ++i)
        {
            QLayoutItem *probe = _messagesLayout->itemAt(i);
            if (probe && qobject_cast<ChatMessageFrame *>(probe->widget()))
                ++frameCount;
        }
        if (frameCount <= allowed)
            break;
        int index = -1;
        for (int i = 0; i < _messagesLayout->count(); ++i)
        {
            QLayoutItem *probe = _messagesLayout->itemAt(i);
            if (probe && qobject_cast<ChatMessageFrame *>(probe->widget()))
            {
                index = i;
                break;
            }
        }
        if (index < 0)
            break;
        QLayoutItem *item = _messagesLayout->takeAt(index);
        if (!item)
            break;
        if (item->widget())
        {
            item->widget()->hide();
            item->widget()->deleteLater();
        }
        delete item;
    }
}

//----------------------------------------------

void ConversationWidget::sltScrollRangeChanged(int, int)
{
    if (!_pinBottom)
        return;
    _scrollRetried = false;
    sltScrollToBottom();
}

//----------------------------------------------

void ConversationWidget::sltScrollValueChanged(int)
{
    // While a deferred scroll-to-bottom is pending, value is not yet at the edge.
    // Do not clear _pinBottom, or the feed will unstick.
    if (_scrollScheduled || _adjustingScroll)
        return;
    _pinBottom = isNearBottom();
}

//----------------------------------------------

QWidget *ConversationWidget::addBubble(QString title, QString sourceText, QString preview,
                                       QString objectName, bool alignRight, bool collapsed,
                                       QString authorKey, QString imageBase)
{
    // Keep an explicit pin (a new request). Only stick to the end from
    // the scrollbar when the feed was not already pinned.
    if (!_restoring && !_pinBottom)
        _pinBottom = isNearBottom();

    ChatMessageFrame *frame = new ChatMessageFrame(title, sourceText, preview, objectName,
                                                   alignRight, collapsed, _messagesHost,
                                                   authorKey, imageBase);
    connect(frame, SIGNAL(linkActivated(QUrl)), this, SIGNAL(messageLinkActivated(QUrl)));
    _messagesLayout->addWidget(frame, 0, Qt::AlignTop);
    applyBubbleWidthLimit();
    ensureLiveActionAtEnd();
    trimOldBubbles();
    if (!_restoring && _pinBottom)
        scheduleScrollToBottom();
    return frame;
}

//----------------------------------------------

QWidget *ConversationWidget::addPlainBubble(QString title, QString text, QString objectName,
                                            bool alignRight, bool forceCollapsed,
                                            bool forceExpanded, QString authorKey)
{
    bool collapsed = (objectName != QString::fromUtf8("userMsg")
                      && objectName != QString::fromUtf8("assistantMsg"));
    if (forceCollapsed)
        collapsed = true;
    if (forceExpanded)
        collapsed = false;
    // One formatting path for every bubble: the markdown renderer. The plain
    // escape + pre-wrap variant is gone, so a text looks the same in any card.
    // The renderer is called lazily by the frame on the first expansion.
    return addBubble(title, text, text, objectName, alignRight, collapsed, authorKey,
                     imageBaseFor(_agent));
}

//----------------------------------------------

void ConversationWidget::removeBubble(QWidget *bubble)
{
    if (!bubble || !_messagesLayout)
        return;
    for (int i = 0; i < _messagesLayout->count(); ++i)
    {
        QLayoutItem *item = _messagesLayout->itemAt(i);
        if (!item || item->widget() != bubble)
            continue;
        _messagesLayout->takeAt(i);
        delete item;
        break;
    }
    bubble->hide();
    bubble->deleteLater();
}

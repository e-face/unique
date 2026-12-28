#include "helpstore.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QSettings>
#include <QTextStream>

#include "appsettings.h"

//----------------------------------------------

HelpStore::HelpStore()
    : _loaded(false)
    , _language()
    , _root()
    , _dir()
    , _order()
{
}

//----------------------------------------------

HelpStore *HelpStore::instance()
{
    static HelpStore *store = new HelpStore();
    return store;
}

//----------------------------------------------

void HelpStore::reload()
{
    _loaded = false;
    _order.clear();
    _pages.clear();
    _html.clear();
    _text.clear();
}

//----------------------------------------------

QString HelpStore::helpRoot() const
{
    return QDir::cleanPath(AppSettings::bundledConfigDir()
                           + QString::fromUtf8("/help"));
}

//----------------------------------------------

QString HelpStore::language()
{
    ensureLoaded();
    return _language.isEmpty() ? QString::fromUtf8("en") : _language;
}

//----------------------------------------------

QString HelpStore::helpDir()
{
    ensureLoaded();
    return _dir;
}

//----------------------------------------------

QString HelpStore::pickLanguage() const
{
    const QString root = helpRoot();
    QString code = AppSettings::instance()->uiLanguage().trimmed().toLower();
    const int dash = code.indexOf(QLatin1Char('_'));
    if (dash > 0)
        code = code.left(dash);
    if (!code.isEmpty() && QDir(root + QLatin1Char('/') + code).exists())
        return code;
    // No help in the interface language: English is the fallback.
    if (QDir(root + QString::fromUtf8("/en")).exists())
        return QString::fromUtf8("en");
    const QStringList found = QDir(root).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    return found.isEmpty() ? QString::fromUtf8("en") : found.first();
}

//----------------------------------------------

/**
 * @brief One string value of index.ini, whatever QSettings made of it.
 *
 * QSettings reads "a,b,c" as a QStringList, and QStringList::toString() of a
 * variant with two or more elements is an empty string: pages and keywords
 * would come back empty. A list is joined back with commas here, so both kinds
 * of a value are read the same way.
 */
static QString helpIniString(const QSettings &ini, const QString &key)
{
    const QVariant value = ini.value(key);
    if (value.type() == QVariant::StringList)
        return value.toStringList().join(QString::fromUtf8(", "));
    if (value.type() == QVariant::List)
    {
        QStringList parts;
        foreach (const QVariant &item, value.toList())
            parts.append(item.toString());
        return parts.join(QString::fromUtf8(", "));
    }
    return value.toString();
}

//----------------------------------------------

void HelpStore::ensureLoaded()
{
    if (_loaded)
        return;
    _loaded = true;
    _root = helpRoot();
    _language = pickLanguage();
    _dir = _root + QLatin1Char('/') + _language;
    _order.clear();
    _pages.clear();
    _html.clear();
    _text.clear();

    const QString indexPath = _dir + QString::fromUtf8("/index.ini");
    if (!QFileInfo::exists(indexPath))
        return;
    QSettings ini(indexPath, QSettings::IniFormat);
    ini.setIniCodec("UTF-8");
    const QString line = helpIniString(ini, QString::fromUtf8("index/pages"));
    const QStringList ids = line.split(QLatin1Char(','), QString::SkipEmptyParts);
    foreach (const QString &rawId, ids)
    {
        const QString id = rawId.trimmed();
        if (id.isEmpty())
            continue;
        HelpPage page;
        page.id = id;
        page.title = helpIniString(ini, id + QString::fromUtf8("/title")).trimmed();
        if (page.title.isEmpty())
            page.title = id;
        page.section = helpIniString(ini, id + QString::fromUtf8("/section")).trimmed();
        page.keywords = helpIniString(ini, id + QString::fromUtf8("/keywords")).trimmed();
        page.file = helpIniString(ini, id + QString::fromUtf8("/file")).trimmed();
        if (page.file.isEmpty())
            page.file = QString::fromUtf8("pages/%1.html").arg(id);
        if (!QFileInfo::exists(_dir + QLatin1Char('/') + page.file))
            continue;
        _order.append(id);
        _pages.insert(id, page);
    }
}

//----------------------------------------------

QList<HelpPage> HelpStore::pages()
{
    ensureLoaded();
    QList<HelpPage> list;
    foreach (const QString &id, _order)
        list.append(_pages.value(id));
    return list;
}

//----------------------------------------------

QStringList HelpStore::sections()
{
    ensureLoaded();
    QStringList list;
    foreach (const QString &id, _order)
    {
        const QString section = _pages.value(id).section;
        if (!list.contains(section))
            list.append(section);
    }
    return list;
}

//----------------------------------------------

QList<HelpPage> HelpStore::pagesOfSection(const QString &section)
{
    ensureLoaded();
    QList<HelpPage> list;
    foreach (const QString &id, _order)
    {
        const HelpPage page = _pages.value(id);
        if (page.section == section)
            list.append(page);
    }
    return list;
}

//----------------------------------------------

bool HelpStore::hasPage(const QString &id)
{
    ensureLoaded();
    return _pages.contains(id);
}

//----------------------------------------------

QString HelpStore::pageTitle(const QString &id)
{
    ensureLoaded();
    if (_pages.contains(id))
        return _pages.value(id).title;
    return QString();
}

//----------------------------------------------

QString HelpStore::pagePath(const QString &id)
{
    ensureLoaded();
    if (!_pages.contains(id))
        return QString();
    return QDir(_dir).filePath(_pages.value(id).file);
}

//----------------------------------------------

QString HelpStore::pageHtml(const QString &id)
{
    ensureLoaded();
    if (!_pages.contains(id))
        return QString();
    QString body = _html.value(id);
    if (body.isEmpty())
    {
        QFile file(pagePath(id));
        if (file.open(QIODevice::ReadOnly))
            body = QString::fromUtf8(file.readAll());
        _html.insert(id, body);
    }
    // The page body is a fragment: the theme style is put in front of it on
    // every show, so a change of the theme only needs another pageHtml().
    return QString::fromUtf8("<html><head>%1</head><body>%2</body></html>")
        .arg(themeStyle(), body);
}

//----------------------------------------------

QString HelpStore::plainText(const QString &id)
{
    ensureLoaded();
    if (_text.contains(id))
        return _text.value(id);
    QString html = _html.value(id);
    if (html.isEmpty())
    {
        QFile file(pagePath(id));
        if (file.open(QIODevice::ReadOnly))
            html = QString::fromUtf8(file.readAll());
        _html.insert(id, html);
    }
    const QString text = stripHtml(html);
    _text.insert(id, text);
    return text;
}

//----------------------------------------------

QString HelpStore::escaped(const QString &text)
{
    return text.toHtmlEscaped();
}

//----------------------------------------------

QString HelpStore::stripHtml(const QString &html)
{
    QString out;
    out.reserve(html.size());
    const int n = html.size();
    int i = 0;
    while (i < n)
    {
        const QChar c = html.at(i);
        if (c != QLatin1Char('<'))
        {
            out += c;
            ++i;
            continue;
        }
        const int close = html.indexOf(QLatin1Char('>'), i);
        if (close < 0)
            break;
        const QString tag = html.mid(i + 1, close - i - 1).trimmed().toLower();
        if (tag.startsWith(QString::fromUtf8("style"))
            || tag.startsWith(QString::fromUtf8("script")))
        {
            // The rules are not text: jump over the whole element.
            const QString end = QString::fromUtf8("</%1").arg(tag.section(QLatin1Char(' '), 0, 0).section(QLatin1Char('/'), 0, 0));
            const int stop = html.indexOf(end, close, Qt::CaseInsensitive);
            i = stop < 0 ? n : html.indexOf(QLatin1Char('>'), stop) + 1;
            continue;
        }
        if (tag.startsWith(QString::fromUtf8("br"))
            || tag.startsWith(QString::fromUtf8("/p"))
            || tag.startsWith(QString::fromUtf8("p"))
            || tag.startsWith(QString::fromUtf8("/li"))
            || tag.startsWith(QString::fromUtf8("li"))
            || tag.startsWith(QString::fromUtf8("/div"))
            || tag.startsWith(QString::fromUtf8("div"))
            || tag.startsWith(QString::fromUtf8("/tr"))
            || tag.startsWith(QString::fromUtf8("/h"))
            || tag.startsWith(QString::fromUtf8("h1"))
            || tag.startsWith(QString::fromUtf8("h2"))
            || tag.startsWith(QString::fromUtf8("h3"))
            || tag.startsWith(QString::fromUtf8("h4"))
            || tag.startsWith(QString::fromUtf8("table"))
            || tag.startsWith(QString::fromUtf8("/table")))
            out += QLatin1Char('\n');
        else if (tag.startsWith(QString::fromUtf8("td"))
                 || tag.startsWith(QString::fromUtf8("th")))
            out += QLatin1Char(' ');
        i = close + 1;
    }
    out.replace(QString::fromUtf8("&nbsp;"), QString::fromUtf8(" "));
    out.replace(QString::fromUtf8("&lt;"), QString::fromUtf8("<"));
    out.replace(QString::fromUtf8("&gt;"), QString::fromUtf8(">"));
    out.replace(QString::fromUtf8("&quot;"), QString::fromUtf8("\""));
    out.replace(QString::fromUtf8("&#39;"), QString::fromUtf8("'"));
    out.replace(QString::fromUtf8("&amp;"), QString::fromUtf8("&"));
    out.replace(QString::fromUtf8("&mdash;"), QString::fromUtf8("\xE2\x80\x94"));
    out.replace(QString::fromUtf8("&ndash;"), QString::fromUtf8("\xE2\x80\x93"));
    out.replace(QString::fromUtf8("&hellip;"), QString::fromUtf8("\xE2\x80\xA6"));
    out.replace(QString::fromUtf8("&laquo;"), QString::fromUtf8("\xC2\xAB"));
    out.replace(QString::fromUtf8("&raquo;"), QString::fromUtf8("\xC2\xBB"));
    // Runs of spaces inside a line are one space in the page, and empty lines
    // carry no text for a search.
    QStringList lines;
    const QStringList raw = out.split(QLatin1Char('\n'));
    foreach (const QString &rawLine, raw)
    {
        QString line = rawLine;
        line.replace(QLatin1Char('\t'), QLatin1Char(' '));
        while (line.contains(QString::fromUtf8("  ")))
            line.replace(QString::fromUtf8("  "), QString::fromUtf8(" "));
        line = line.trimmed();
        if (!line.isEmpty())
            lines.append(line);
    }
    return lines.join(QString::fromUtf8("\n"));
}

//----------------------------------------------

QString HelpStore::snippetAround(const QString &text, int at, int length,
                                 const QStringList &terms)
{
    const int n = text.size();
    int start = qMax(0, at - 60);
    int end = qMin(n, at + length + 60);
    // Cut at word boundaries, so a fragment does not start in the middle of a word.
    if (start > 0)
    {
        while (start < at && !text.at(start).isSpace())
            ++start;
    }
    if (end < n)
    {
        while (end > at + length && !text.at(end - 1).isSpace())
            --end;
    }

    QString out;
    int i = start;
    while (i < end)
    {
        int bestAt = -1;
        int bestLen = 0;
        foreach (const QString &term, terms)
        {
            if (term.isEmpty())
                continue;
            const int found = text.indexOf(term, i, Qt::CaseInsensitive);
            if (found >= 0 && found < end && (bestAt < 0 || found < bestAt))
            {
                bestAt = found;
                bestLen = term.size();
            }
        }
        if (bestAt < 0 || bestAt >= end)
        {
            out += escaped(text.mid(i, end - i));
            break;
        }
        if (bestAt > i)
            out += escaped(text.mid(i, bestAt - i));
        out += QString::fromUtf8("<span class=\"hl\">%1</span>")
                   .arg(escaped(text.mid(bestAt, bestLen)));
        i = bestAt + bestLen;
    }
    if (start > 0)
        out.prepend(QString::fromUtf8("\xE2\x80\xA6 "));
    if (end < n)
        out += QString::fromUtf8(" \xE2\x80\xA6");
    return out;
}

//----------------------------------------------

QList<HelpHit> HelpStore::search(const QString &query)
{
    ensureLoaded();
    QList<HelpHit> hits;
    const QString raw = query.trimmed();
    if (raw.isEmpty())
        return hits;

    QStringList terms;
    terms.append(raw.toLower());
    foreach (const QString &word, raw.simplified().split(QLatin1Char(' '), QString::SkipEmptyParts))
    {
        const QString low = word.toLower();
        if (!low.isEmpty() && !terms.contains(low))
            terms.append(low);
    }

    QSet<QString> seen;
    int order = 0;
    foreach (const QString &id, _order)
    {
        const HelpPage page = _pages.value(id);
        const QString text = plainText(id);
        const QString titleLow = page.title.toLower();
        const QString keysLow = page.keywords.toLower();
        const int pageOrder = order++;

        foreach (const QString &term, terms)
        {
            if (term.isEmpty())
                continue;
            const bool inTitle = titleLow.contains(term);
            const bool inKeys = keysLow.contains(term);
            // The heading and the keywords count as a stronger match than the body.
            int weight = 3;
            if (inKeys)
                weight = 6;
            if (inTitle)
                weight = 10;

            int occurrence = 0;
            int from = 0;
            while (true)
            {
                const int at = text.indexOf(term, from, Qt::CaseInsensitive);
                if (at < 0)
                    break;
                const QString key = id + QLatin1Char('#') + QString::number(at);
                if (!seen.contains(key))
                {
                    seen.insert(key);
                    HelpHit hit;
                    hit.pageId = id;
                    hit.title = page.title;
                    hit.matched = text.mid(at, term.size());
                    hit.occurrence = occurrence;
                    hit.position = at;
                    hit.score = weight * 1000 - pageOrder;
                    hit.snippet = snippetAround(text, at, term.size(), terms);
                    hits.append(hit);
                }
                ++occurrence;
                from = at + qMax(1, term.size());
            }
        }
    }

    // Best matches first, keeping the built-in order of hits of one page.
    QList<HelpHit> sorted;
    QList<int> taken;
    foreach (const HelpHit &probe, hits)
    {
        int pos = sorted.size();
        for (int i = 0; i < sorted.size(); ++i)
        {
            if (probe.score > sorted.at(i).score
                || (probe.score == sorted.at(i).score
                    && probe.position < sorted.at(i).position))
            {
                pos = i;
                break;
            }
        }
        sorted.insert(pos, probe);
    }
    return sorted;
}

//----------------------------------------------

QString HelpStore::themeStyle()
{
    AppSettings *s = AppSettings::instance();
    const QString window = s->windowColor().name();
    const QString panel = s->panelColor().name();
    const QString text = s->textColor().name();
    const QString border = s->borderColor().name();
    const QString accent = s->accentColor().name();
    const bool light = s->isLightTheme();
    const QString link = light ? QColor(accent).darker(180).name() : accent;
    const QString textOnAccent =
            QColor(accent).lightness() >= 128
                ? (QColor(text).lightness() <= QColor(window).lightness() ? text : window)
                : (QColor(text).lightness() >= QColor(window).lightness() ? text : window);
    const QString muted = s->mutedTextColor().name();
    // Everything comes from the theme, nothing is a fixed colour of the page.
    const QString warn = light ? QString::fromUtf8("#b45309") : QString::fromUtf8("#ffb454");
    const QString ok = light ? QString::fromUtf8("#15803d") : QString::fromUtf8("#56d364");
    // The text of a page follows the interface font size of the program, the
    // same clamp the chat bubbles use; every other size is a multiple of it,
    // so nothing stays fixed while the rest grows.
    const int base = qBound(8, s->fontPointSize(), 24);
    const int h1 = qRound(base * 1.5);
    const int h2 = qRound(base * 1.35);
    const int h3 = qRound(base * 1.2);
    const int h4 = base + 1;
    const int small = qMax(8, base - 1);
    return QString::fromUtf8(
               "<style>"
               "body { background:%1; color:%2; font-size:%9pt; }"
               // Headings keep the text colour of the theme: the accent is for
               // links, not for the titles of a page.
               "h1, h2, h3, h4, h5, h6 { color:%2; }"
               "h1 { font-size:%10pt; }"
               "h2 { font-size:%11pt; }"
               "h3 { font-size:%12pt; }"
               "h4 { font-size:%13pt; }"
               "h5, h6 { font-size:%9pt; }"
               "p, li { color:%2; }"
               "a { color:%LINK%; }"
               "hr { color:%4; }"
               "table { border-collapse:collapse; font-size:%9pt; }"
               "th, td { border:1px solid %4; padding:4px 8px; color:%2; }"
               "th { background:%3; color:%2; }"
               ".note { color:%6; }"
               ".warn { color:%7; font-weight:600; }"
               ".ok { color:%8; font-weight:600; }"
               ".kbd { background:%3; color:%LINK%; border:1px solid %4; }"
               ".code { background:%3; color:%2; font-size:%14pt; }"
               ".hl { background:%5; color:%ONACCENT%; }"
               ".path { color:%6; }"
               "</style>")
        .arg(window, text, panel, border, accent, muted, warn, ok)
        .arg(base)
        .arg(h1)
        .arg(h2)
        .arg(h3)
        .arg(h4)
        .arg(small)
        .replace(QString::fromUtf8("%LINK%"), link)
        .replace(QString::fromUtf8("%ONACCENT%"), textOnAccent);
}

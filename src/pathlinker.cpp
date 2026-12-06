#include "pathlinker.h"
//----------------------------------------------
#include <QDir>
#include <QFileInfo>
#include <QUrl>

//----------------------------------------------

static bool isPathChar(const QChar &c)
{
    if (c.isLetterOrNumber())
        return true;
    switch (c.unicode())
    {
    case '_':
    case '-':
    case '.':
    case '/':
    case '\\':
    case ':':
        return true;
    default:
        return false;
    }
}

//----------------------------------------------

/** Resolve a token against the project root unless it is already absolute. */
static QString resolvePath(const QString &token, const QString &baseDir)
{
    if (token.size() >= 3 && token.at(0).isLetter() && token.at(1) == QLatin1Char(':')
        && (token.at(2) == QLatin1Char('/') || token.at(2) == QLatin1Char('\\')))
        return QString(token).replace(QLatin1Char('\\'), QLatin1Char('/'));
    if (token.startsWith(QString::fromUtf8("//")))
        return QString(token).replace(QLatin1Char('\\'), QLatin1Char('/'));
    if (baseDir.trimmed().isEmpty())
        return QString();
    return QDir(baseDir).absoluteFilePath(token);
}

//----------------------------------------------

QString PathLinker::anchorFor(const QString &token, const QString &baseDir)
{
    QString text = token;
    while (!text.isEmpty())
    {
        const QString resolved = resolvePath(text, baseDir);
        if (!resolved.isEmpty())
        {
            QFileInfo info(resolved);
            if (info.exists())
            {
                const QString href = QUrl::fromLocalFile(info.absoluteFilePath()).toString();
                return QString::fromUtf8("<a href=\"%1\">%2</a>")
                    .arg(href.toHtmlEscaped(), text);
            }
        }
        // A sentence may end right after the path: drop trailing marks and
        // retry until the remainder is a real file or nothing is left.
        const QChar last = text.at(text.size() - 1);
        if (QString::fromUtf8(".,;:)]}>\"'").contains(last))
            text.chop(1);
        else
            return token;
    }
    return token;
}

//----------------------------------------------

QString PathLinker::linkifyRun(const QString &run, const QString &baseDir)
{
    if (run.isEmpty())
        return run;

    QString out;
    out.reserve(run.size() + 32);
    int i = 0;
    while (i < run.size())
    {
        if (!isPathChar(run.at(i)))
        {
            out += run.at(i);
            ++i;
            continue;
        }
        int end = i;
        while (end < run.size() && isPathChar(run.at(end)))
            ++end;
        const QString token = run.mid(i, end - i);
        const bool candidate = token.contains(QLatin1Char('/')) || token.contains(QLatin1Char('\\'))
                               || token.contains(QLatin1Char('.'));
        out += candidate ? anchorFor(token, baseDir) : token;
        i = end;
    }
    return out;
}

//----------------------------------------------

QString PathLinker::linkifyHtml(const QString &html, const QString &baseDir)
{
    if (html.isEmpty())
        return html;

    QString out;
    out.reserve(html.size() + 64);

    bool skip = false;   // inside an existing link or a code block
    int i = 0;
    while (i < html.size())
    {
        const int lt = html.indexOf(QLatin1Char('<'), i);
        const QString textRun = (lt < 0) ? html.mid(i) : html.mid(i, lt - i);
        out += skip ? textRun : linkifyRun(textRun, baseDir);
        if (lt < 0)
            break;

        const int gt = html.indexOf(QLatin1Char('>'), lt);
        if (gt < 0)
        {
            out += html.mid(lt);
            break;
        }
        const QString tag = html.mid(lt, gt - lt + 1);
        const QString low = tag.toLower();
        if (low.startsWith(QString::fromUtf8("<a ")) || low.startsWith(QString::fromUtf8("<pre")))
            skip = true;
        else if (low.startsWith(QString::fromUtf8("</pre")) || low.startsWith(QString::fromUtf8("</a")))
            skip = false;
        out += tag;
        i = gt + 1;
    }
    return out;
}

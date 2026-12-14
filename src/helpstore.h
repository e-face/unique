#ifndef HELPSTORE_H
#define HELPSTORE_H

#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

//----------------------------------------------

/** One page of the built-in help: the metadata from index.ini. */
struct HelpPage
{
    QString id;
    QString title;
    QString section;
    QString keywords;
    QString file;
};

//----------------------------------------------

/** One place where the query was found. */
struct HelpHit
{
    QString pageId;
    QString title;
    QString snippet;      // a fragment of the page text, the match wrapped in a span
    QString matched;      // the matched words themselves, for highlighting in the page
    int     occurrence;   // which match of the query in the page, from zero
    int     position;     // character offset in the plain text of the page
    int     score;        // title and keywords weigh more than the body
};

//----------------------------------------------

/**
 * @brief The built-in help: the index, the pages, the search and the theme.
 *
 * No widgets here, only files and text: the window and any other caller see
 * one and the same store. The directory is the shipped one next to the
 * executable (config/help/<lang>), with a fallback to English.
 */
class HelpStore
{
public:
    static HelpStore *instance();

    void reload();
    QString language();
    QString helpDir();
    QString helpRoot() const;

    QList<HelpPage> pages();
    QStringList sections();
    QList<HelpPage> pagesOfSection(const QString &section);
    bool hasPage(const QString &id);
    QString pageTitle(const QString &id);
    QString pagePath(const QString &id);
    QString pageHtml(const QString &id);
    QString plainText(const QString &id);

    /** Every place the query was found, best matches first. */
    QList<HelpHit> search(const QString &query);

    /** The <style> block built from the current AppSettings colours. */
    QString themeStyle();

private:
    HelpStore();
    void ensureLoaded();
    QString pickLanguage() const;
    static QString stripHtml(const QString &html);
    static QString escaped(const QString &text);
    static QString snippetAround(const QString &text, int at, int length,
                                 const QStringList &terms);

    bool    _loaded;
    QString _language;
    QString _root;
    QString _dir;
    QStringList _order;
    QMap<QString, HelpPage> _pages;
    QMap<QString, QString>  _html;
    QMap<QString, QString>  _text;
};

#endif // HELPSTORE_H

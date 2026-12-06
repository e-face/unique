#ifndef PATHLINKER_H
#define PATHLINKER_H

//----------------------------------------------
#include <QString>

//----------------------------------------------

/**
 * @brief Turns file paths inside already escaped chat HTML into links.
 *
 * A token becomes a link only when the file or folder really exists, so plain
 * prose is never turned into a dead link. Paths inside an existing <a> element
 * or inside a <pre> block stay untouched.
 */
class PathLinker
{
public:
    static QString linkifyHtml(const QString &html, const QString &baseDir);
    static QString linkifyRun(const QString &run, const QString &baseDir);
    static QString anchorFor(const QString &token, const QString &baseDir);
};

#endif // PATHLINKER_H

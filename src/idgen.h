#ifndef IDGEN_H
#define IDGEN_H
//----------------------------------------------
#include <QSet>
#include <QString>
#include <QStringList>

/** One identifier for the whole program: ten characters, digits and Latin letters
    in both cases (0-9A-Za-z), no dashes and no braces. */
QString uniqueNewId();

/** The same, but the id is generated again while it is already present in taken. */
QString uniqueNewId(const QSet<QString> &taken);
QString uniqueNewId(const QStringList &taken);

#endif // IDGEN_H

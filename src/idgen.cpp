#include "idgen.h"
#include <QDateTime>
#include <QtGlobal>

namespace
{
const char kIdAlphabet[] =
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
const int kIdLength = 10;
const int kIdAlphabetSize = 62;

// qrand() without a seed gives the same sequence in every run, so two launches would
// issue the same identifiers. Seed once, from the clock mixed with the address.
void ensureSeeded()
{
    static bool seeded = false;
    if (seeded)
        return;
    const quint64 mix = quint64(QDateTime::currentMSecsSinceEpoch())
                        ^ quint64(reinterpret_cast<quintptr>(&seeded));
    qsrand(uint(mix & 0xffffffffu));
    seeded = true;
}

QString makeId()
{
    ensureSeeded();
    QString id;
    id.reserve(kIdLength);
    for (int i = 0; i < kIdLength; ++i)
        id.append(QChar::fromLatin1(kIdAlphabet[qrand() % kIdAlphabetSize]));
    return id;
}
}

QString uniqueNewId()
{
    return makeId();
}

QString uniqueNewId(const QSet<QString> &taken)
{
    QString id = makeId();
    while (taken.contains(id))
        id = makeId();
    return id;
}

QString uniqueNewId(const QStringList &taken)
{
    QString id = makeId();
    while (taken.contains(id))
        id = makeId();
    return id;
}

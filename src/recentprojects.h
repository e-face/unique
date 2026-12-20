#ifndef RECENTPROJECTS_H
#define RECENTPROJECTS_H

#include <QDir>
#include <QFileInfo>
#include <QString>
#include <QStringList>

//----------------------------------------------

/**
 * @brief The list of the recent projects of the File menu.
 *
 * The list is kept newest first: the first entry is the project opened last and
 * the menu shows it at the top. A project that is already in the list is never
 * repeated: its older entry is removed and the project is added again as the
 * newest one (at the end of the chronological order, the top of the menu).
 */
namespace RecentProjects
{
    /** How many projects the list keeps. */
    inline int limit()
    {
        return 16;
    }

    /**
     * Comparison key of a project folder: the canonical path when the folder
     * exists, so D:\Proj, d:\proj\ and a link to the same folder are one
     * project; otherwise the cleaned path. Windows ignores the case of a path,
     * other systems keep it: /home/A and /home/a are two different folders there.
     */
    inline QString key(const QString &path)
    {
        const QString cleaned = QDir::cleanPath(path.trimmed());
        if (cleaned.isEmpty())
            return cleaned;
        const QString canonical = QFileInfo(cleaned).canonicalFilePath();
        QString result = canonical.isEmpty() ? cleaned : canonical;
#if defined(Q_OS_WIN)
        result = result.toLower();
#endif
        return result;
    }

    /** Adds the project as the newest one after removing its older entry. */
    inline void remember(QStringList *list, const QString &path)
    {
        if (!list)
            return;
        const QString cleaned = QDir::cleanPath(path.trimmed());
        if (cleaned.isEmpty())
            return;
        const QString wanted = key(cleaned);
        for (int i = list->size() - 1; i >= 0; --i)
        {
            if (key(list->at(i)) == wanted)
                list->removeAt(i);
        }
        list->prepend(cleaned);
        while (list->size() > limit())
            list->removeLast();
    }

    /** Removes every entry of that project, whatever form its path has. */
    inline void forget(QStringList *list, const QString &path)
    {
        if (!list)
            return;
        const QString wanted = key(path);
        if (wanted.isEmpty())
            return;
        for (int i = list->size() - 1; i >= 0; --i)
        {
            if (key(list->at(i)) == wanted)
                list->removeAt(i);
        }
    }

    /**
     * Drops the empty entries and the duplicates of a stored list. The newest
     * occurrence stays: it is the first one in this order. Then the limit is
     * applied and the oldest entries are dropped.
     */
    inline void prune(QStringList *list)
    {
        if (!list)
            return;
        QStringList kept;
        QStringList keys;
        for (int i = 0; i < list->size(); ++i)
        {
            const QString cleaned = QDir::cleanPath(list->at(i).trimmed());
            if (cleaned.isEmpty())
                continue;
            const QString wanted = key(cleaned);
            if (keys.contains(wanted))
                continue;
            keys.append(wanted);
            kept.append(cleaned);
        }
        while (kept.size() > limit())
            kept.removeLast();
        *list = kept;
    }
}

#endif // RECENTPROJECTS_H

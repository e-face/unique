#ifndef BLITZPROJECTS_H
#define BLITZPROJECTS_H

#include <QList>
#include <QString>

//----------------------------------------------

/**
 * @brief Blitz projects: ordinary projects that live in the user profile.
 *
 * The blitz folder is <AppDataLocation>/blitz; every project is a subfolder
 * (its root) with the usual ___project___ store inside. The store's project.ini
 * carries the flag blitz=1 and the display name blitzName, so a blitz stays
 * recognizable when it is opened by path or copied elsewhere. Blitz projects
 * are never added to the recent projects list.
 *
 * Name rule (one source for the list, the Project menu and the chat tab):
 *   blitzNameFixed=1 -> the user's fixed blitzName is never overwritten;
 *   otherwise root worker title (blitzNameWorker=1) wins;
 *   otherwise the auto name "Empty N" allocated once (blitzEmptyNumber=N).
 */
struct BlitzProjectInfo
{
    BlitzProjectInfo() {}
    QString id;
    QString root;
    QString name;
};

namespace BlitzProjects
{
    /** The folder that holds all blitz projects: <AppDataLocation>/blitz. */
    QString rootDir();

    /** True when root is a direct subfolder of the blitz folder. */
    bool isInsideRootDir(const QString &root);

    /** True when root is a blitz project: inside the blitz folder or flagged in project.ini. */
    bool isBlitzRoot(const QString &root);

    /** True when storeDir/project.ini has blitz=1. */
    bool isBlitzStore(const QString &storeDir);

    /** Display name stored in project.ini (blitzName), or the folder name. */
    QString nameForRoot(const QString &root);

    /** True when the user fixed the name (blitzNameFixed=1). */
    bool isNameFixed(const QString &root);

    /** Translated auto name "Empty %1" (Пустой %1). */
    QString emptyNameFor(int number);

    /** Smallest positive auto number not used by another unassigned blitz. */
    int nextEmptyNumber(const QString &excludeRoot = QString());

    /**
     * Recalculates the blitz display name by the rule and stores it in
     * project.ini only when the value really changes. Returns the name.
     */
    QString syncName(const QString &root, const QString &rootWorkerTitle,
                     bool *changed = 0);

    /** Fixes the user's name: blitzNameFixed=1. Empty names are rejected. */
    bool setFixedName(const QString &root, const QString &name, QString *error = 0);

    /** Writes blitz=1 and blitzName into root/___project___/project.ini. */
    bool writeFlag(const QString &root, const QString &displayName, QString *error = 0);

    /**
     * Creates a new blitz folder with an empty ___project___ store, its flag
     * and the next free auto name "Empty N". Returns the clean project root,
     * or an empty string on failure.
     */
    QString createRoot(QString *error = 0);

    /** All blitz folders on disk, newest first. */
    QList<BlitzProjectInfo> list();

    /** Removes the whole blitz folder (only inside the blitz directory). */
    bool removeRoot(const QString &root, QString *error = 0);
}

#endif // BLITZPROJECTS_H

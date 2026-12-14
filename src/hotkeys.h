#ifndef HOTKEYS_H
#define HOTKEYS_H

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

//----------------------------------------------

/**
 * @brief One command that can be called by a key combination.
 *
 * The id is the stable ascii key under which a change is stored in the
 * project; the label is the name of the action in the interface language; the
 * combination is kept in the portable text form of QKeySequence ("Ctrl+O").
 * An empty combination means the action is not called by keys at all.
 */
struct HotkeyAction
{
    QString id;
    QString group;
    QString label;
    QString defaultKey;
    QString key;
};

//----------------------------------------------

/**
 * @brief Registry of the commands with a key combination and their changes.
 *
 * The table of commands itself lives in hotkeys.cpp and is the same for the
 * whole program. The changes are general program settings: they are stored in
 * config/settings.ini (AppSettings::hotkeyOverrides()) and are in force with or
 * without an open project. A combination belongs to one command only, so
 * assigning it takes it away from the previous holder.
 */
class Hotkeys : public QObject
{
    Q_OBJECT
public:
    static Hotkeys *instance();

    /** Every command in the order of the settings list, labels translated. */
    QList<HotkeyAction> actions() const;
    /** Group ids in the order of the list. */
    QStringList groups() const;
    /** Translated title of a group. */
    QString groupTitle(const QString &group) const;
    /** Translated name of the action; the id itself when it is unknown. */
    QString labelOf(const QString &id) const;
    /** Default combination of the action in portable text. */
    QString defaultKeyOf(const QString &id) const;

    /** Combination now in force; empty when the action has none. */
    QString keyOf(const QString &id) const;
    /** Id of the action that holds this combination now; empty when it is free. */
    QString holderOf(const QString &key, const QString &exceptId = QString()) const;
    /** True when the combination differs from the program default. */
    bool isChanged(const QString &id) const;

    /** Give the combination to the action; the previous holder loses it. */
    void assign(const QString &id, const QString &key);
    /** Take the combination away from the action: it stays unassigned. */
    void clearKey(const QString &id);
    /** Back to the default combination of the program. */
    void resetKey(const QString &id);
    /** Drop every change of the open project. */
    void resetAll();

    /** Read the changes of the open project again and translate the labels. */
    void reload();

    /** Portable text of a combination; empty when the text means nothing. */
    static QString normalizeKey(const QString &text);

signals:
    /** A combination was changed, reset or cleared. */
    void changed();

private:
    explicit Hotkeys(QObject *parent = 0);
    QList<HotkeyAction> _actions;
};

//----------------------------------------------

#endif // HOTKEYS_H

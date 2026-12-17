#ifndef TOOLLIMITS_H
#define TOOLLIMITS_H

//----------------------------------------------
#include <QObject>
#include <QHash>
#include <QString>

//----------------------------------------------

/**
 * @brief Numeric limits of the agent tools, read from config/tool_limits.ini.
 *
 * The tracked file assets/defaults/tool_limits.ini is the source of truth: it
 * has one section per tool and one key per limit. Every number a tool uses, and
 * every number its description shows to the model, comes from here, so editing
 * the ini changes the behaviour and the text without a rebuild.
 *
 * A missing file, a missing key, a value that is not a number, or a value
 * outside the allowed range falls back to the default kept in the table in the
 * .cpp file. The file is watched: saving it reloads the values.
 */
class ToolLimits : public QObject
{
    Q_OBJECT
public:
    /** The single instance; loads the file on first use. */
    static ToolLimits *instance();

    /** Working copy: <config>/tool_limits.ini. */
    static QString filePath();

    /** Re-read the file. Safe to call at any time. */
    void load();

    /** Value of "section/key"; the default when missing or broken. */
    int value(const QString &key) const;

    /** Built-in default of "section/key", 0 for an unknown key. */
    static int defaultValue(const QString &key);

signals:
    /** Emitted after a reload that changed at least one value. */
    void limitsChanged();

public slots:
    /** Watcher and settings hook: reload and tell the tools. */
    void sltReload();

private:
    explicit ToolLimits(QObject *parent = 0);
    void watchFile();

    QHash<QString, int> _values;
};

//----------------------------------------------

/** Shorthand for the current value of a key, for example
 *  TOOL_LIMIT("search_files", "maxHitsDefault"). */
#define TOOL_LIMIT(section, key) \
    ToolLimits::instance()->value(QString::fromUtf8(section "/" key))

#endif // TOOLLIMITS_H

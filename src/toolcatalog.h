#ifndef TOOLCATALOG_H
#define TOOLCATALOG_H

#include <QList>
#include <QString>
#include <QStringList>

class Agent;
class QObject;

//----------------------------------------------

/**
 * @brief One tool a text worker can be given.
 *        Built-in tools and tools from plugins/ share this list.
 */
struct ToolOffer
{
    ToolOffer()
        : builtin(false)
        , decisionsOnly(false)
    {
    }

    QString id;
    /** Russian source label for a built-in tool, or the plugin's own title. */
    QString title;
    /**
     * Russian source description for a built-in tool, or the plugin's own text.
     * Shown as the checkbox tooltip.
     */
    QString description;
    QString libraryId;
    QString libraryTitle;
    bool    builtin;
    bool    decisionsOnly;
};

//----------------------------------------------

/**
 * @brief Built-in text-worker tools plus tool libraries from plugins/.
 */
class ToolCatalog
{
public:
    static ToolCatalog *instance();

    void ensureLoaded();
    QList<ToolOffer> offers();
    QStringList builtinIds();

    /**
     * @brief Add plugin tools whose ids are enabled and not already installed.
     */
    void addPlugins(Agent *agent, const QStringList &enabledIds);

    /**
     * @brief Pass the interface language to every loaded plugin library and
     *        read its title, tool titles, descriptions and schemas again.
     *
     * Called when AppLocale::languageChanged fires. A library without
     * unique_plugin_set_language keeps its English strings and is skipped.
     */
    void refreshPluginTexts();

    /**
     * @brief Invoke a loaded plugin tool by its id with already prepared
     *        arguments JSON (project_root and max_paths included by the caller).
     * @return the tool reply; ok is false when the tool is missing or failed.
     */
    QString invokePluginTool(const QString &id, const QString &argumentsJson, bool *ok);

private:
    ToolCatalog();

    QList<ToolOffer> _offers;
    QString          _loadedLang;
    bool             _loaded;
};

#endif // TOOLCATALOG_H

#ifndef AGENTTOOL_H
#define AGENTTOOL_H

#include <QJsonObject>
#include <QJsonArray>
#include <QObject>
#include <QString>

//----------------------------------------------

/**
 * @brief A tool (function) the agent can run when the model asks.
 */
class AgentTool : public QObject
{
public:
    explicit AgentTool(QObject *parent = 0)
        : QObject(parent)
    {
    }

    virtual ~AgentTool()
    {
    }

    virtual QString     name() const = 0;
    virtual QString     description() const = 0;
    virtual QJsonObject parametersSchema() const = 0;

    /**
     * @brief false when the tool localizes its own texts.
     *
     * A plugin tool brings its own translations (src/toolplugin.h), so the
     * host must not run its own translations over its description or its
     * parameter descriptions.
     */
    virtual bool hostTranslatesText() const
    {
        return true;
    }

    /**
     * @brief true when invoke() must run in the GUI thread.
     *
     * The tool still gets its own call thread; that thread posts a queued
     * event to the GUI thread and waits for the result. Use it for tools that
     * create QWidget objects or call QObject singletons with GUI affinity.
     */
    virtual bool requiresMainThread() const
    {
        return false;
    }

    /**
     * @brief Run the function.
     * @param argumentsJson JSON object of arguments from the model.
     * @param ok false if the call failed (the error text is the return value).
     */
    virtual QString invoke(QString argumentsJson, bool *ok) = 0;

    /**
     * @brief Multimodal blocks for the tool message (text + image_url).
     *        Empty means the string from invoke() is the whole result.
     *        The array is taken once.
     */
    virtual QJsonArray takeResultParts()
    {
        return QJsonArray();
    }

    /**
     * @brief Interrupt a stuck call (a command or a nested loop).
     */
    virtual void interrupt()
    {
    }
};

#endif // AGENTTOOL_H

#ifndef LLMTYPES_H
#define LLMTYPES_H

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QMetaType>
#include <QString>

//----------------------------------------------

/**
 * @brief Role of a message in the dialogue with the language model.
 */
enum LlmRole
{
    LlmRoleSystem,
    LlmRoleUser,
    LlmRoleAssistant,
    LlmRoleTool
};

//----------------------------------------------

/**
 * @brief A function call requested by the model.
 */
struct LlmToolCall
{
    LlmToolCall()
    {
    }

    QString id;
    QString name;
    QString arguments;
};

//----------------------------------------------

/**
 * @brief A dialogue message.
 *
 * @a content is the text (UI, summaries, token heuristic).
 * @a contentParts is multimodal content for Chat Completions (text / image_url);
 *                   if non-empty, the API receives a parts array instead of the content string.
 */
struct LlmMessage
{
    LlmMessage()
        : role(LlmRoleUser)
        , hideInUi(false)
    {
    }

    LlmRole            role;
    QString            content;
    QJsonArray         contentParts;
    QString            name;
    QString            toolCallId;
    QString            reasoningContent;
    QList<LlmToolCall> toolCalls;
    /**
     * @brief Service context for the model (injectContext): it goes to the API
     *        and is not shown in the chat feed.
     */
    bool               hideInUi;
};

//----------------------------------------------

/**
 * @brief Description of a tool (function) for the model.
 *
 * The @a parameters field is a JSON Schema of the arguments object.
 */
struct LlmTool
{
    LlmTool()
    {
    }

    QString     name;
    QString     description;
    QJsonObject parameters;
};

//----------------------------------------------

/**
 * @brief Depth of the model's reasoning before the answer.
 *
 * Stored as a string name (off/low/medium/high/max).
 */
enum ThinkingLevel
{
    ThinkingOff = 0,
    ThinkingLow = 1,
    ThinkingMedium = 2,
    ThinkingHigh = 3,
    ThinkingMax = 4
};

//----------------------------------------------

inline QString thinkingLevelToString(ThinkingLevel level)
{
    switch (level)
    {
    case ThinkingOff:    return QString::fromUtf8("off");
    case ThinkingLow:    return QString::fromUtf8("low");
    case ThinkingMedium: return QString::fromUtf8("medium");
    case ThinkingHigh:   return QString::fromUtf8("high");
    case ThinkingMax:    return QString::fromUtf8("max");
    }
    return QString::fromUtf8("medium");
}

//----------------------------------------------

inline ThinkingLevel thinkingLevelFromString(const QString &text,
                                             ThinkingLevel fallback = ThinkingMedium)
{
    const QString s = text.trimmed().toLower();
    if (s == QString::fromUtf8("off") || s == QString::fromUtf8("0"))
        return ThinkingOff;
    if (s == QString::fromUtf8("low") || s == QString::fromUtf8("min")
        || s == QString::fromUtf8("minimal") || s == QString::fromUtf8("1"))
        return ThinkingLow;
    if (s == QString::fromUtf8("medium") || s == QString::fromUtf8("2"))
        return ThinkingMedium;
    if (s == QString::fromUtf8("high") || s == QString::fromUtf8("3"))
        return ThinkingHigh;
    if (s == QString::fromUtf8("max") || s == QString::fromUtf8("maximum")
        || s == QString::fromUtf8("4"))
        return ThinkingMax;
    return fallback;
}

//----------------------------------------------

/**
 * @brief A request to the language model.
 *
 * @a temperature below 0 means the parameter is not sent.
 * @a maxTokens of 0 means no explicit limit.
 */
struct LlmRequest
{
    LlmRequest()
        : temperature(-1.0)
        , maxTokens(0)
        , thinking(ThinkingOff)
    {
    }

    QList<LlmMessage> messages;
    QList<LlmTool>    tools;
    QString           model;
    double            temperature;
    int               maxTokens;
    /** Reasoning depth selected by the user for this request. */
    ThinkingLevel     thinking;
};

//----------------------------------------------

/**
 * @brief Token accounting in the provider response.
 */
struct LlmUsage
{
    LlmUsage()
        : promptTokens(0)
        , completionTokens(0)
        , totalTokens(0)
        , cachedPromptTokens(0)
    {
    }

    int promptTokens;
    int completionTokens;
    int totalTokens;
    /** Part of the prompt tokens served by the provider from the prefix cache (cheaper). */
    int cachedPromptTokens;
};

//----------------------------------------------

/**
 * @brief The language model's reply.
 */
struct LlmResponse
{
    LlmResponse()
    {
    }

    LlmMessage message;
    QString    finishReason;
    LlmUsage   usage;
};

//----------------------------------------------

inline QString llmRoleToString(LlmRole role)
{
    switch (role)
    {
    case LlmRoleSystem:
        return QString::fromUtf8("system");
    case LlmRoleUser:
        return QString::fromUtf8("user");
    case LlmRoleAssistant:
        return QString::fromUtf8("assistant");
    case LlmRoleTool:
        return QString::fromUtf8("tool");
    }
    return QString::fromUtf8("user");
}

//----------------------------------------------

inline LlmRole llmRoleFromString(QString role)
{
    if (role == QString::fromUtf8("system"))
        return LlmRoleSystem;
    if (role == QString::fromUtf8("assistant"))
        return LlmRoleAssistant;
    if (role == QString::fromUtf8("tool"))
        return LlmRoleTool;
    return LlmRoleUser;
}

//----------------------------------------------

/** True when the endpoint/model pair is known to accept a reasoning depth. */
inline bool thinkingEndpointSupports(const QString &baseUrl, const QString &model)
{
    const QString url = baseUrl.toLower();
    const QString m = model.toLower();
    if (url.contains(QString::fromUtf8("deepseek"))
        || m.contains(QString::fromUtf8("deepseek")))
        return true;
    if (url.contains(QString::fromUtf8("dashscope"))
        || url.contains(QString::fromUtf8("aliyuncs"))
        || m.contains(QString::fromUtf8("qwen")))
        return true;
    if (m.contains(QString::fromUtf8("grok"))
        || url.contains(QString::fromUtf8("x.ai"))
        || url.contains(QString::fromUtf8("xai")))
        return true;
    const bool openai = url.contains(QString::fromUtf8("openai.com"))
                        || url.contains(QString::fromUtf8("api.openai"));
    return openai && (m.startsWith(QString::fromUtf8("gpt-5"))
                      || m.startsWith(QString::fromUtf8("gpt-6"))
                      || m.startsWith(QString::fromUtf8("o1"))
                      || m.startsWith(QString::fromUtf8("o3"))
                      || m.startsWith(QString::fromUtf8("o4")));
}

//----------------------------------------------

inline QString thinkingReasoningEffort(ThinkingLevel level)
{
    switch (level)
    {
    case ThinkingOff:    return QString::fromUtf8("none");
    case ThinkingLow:    return QString::fromUtf8("low");
    case ThinkingMedium: return QString::fromUtf8("medium");
    case ThinkingHigh:   return QString::fromUtf8("high");
    case ThinkingMax:    return QString::fromUtf8("xhigh");
    }
    return QString::fromUtf8("medium");
}

//----------------------------------------------

inline int thinkingQwenBudget(ThinkingLevel level)
{
    switch (level)
    {
    case ThinkingLow:    return 1024;
    case ThinkingMedium: return 4096;
    case ThinkingHigh:   return 16384;
    case ThinkingMax:    return 32768;
    default:             return 0;
    }
}

//----------------------------------------------

/**
 * @brief Writes the provider-specific reasoning fields for @p level.
 *
 * The fields go after extraBody, so the chosen level wins over the default
 * switch of the model. Qwen also carries the nested chat_template_kwargs switch
 * of llama.cpp. budget is sent only for a remote Qwen endpoint.
 */
inline void applyThinkingLevelToBody(QJsonObject *body, const QString &baseUrl,
                                     const QString &model, ThinkingLevel level,
                                     bool includeBudget)
{
    if (!body)
        return;
    const QString url = baseUrl.toLower();
    const QString m = model.toLower();
    const bool deepseek = url.contains(QString::fromUtf8("deepseek"))
                          || m.contains(QString::fromUtf8("deepseek"));
    const bool qwen = url.contains(QString::fromUtf8("dashscope"))
                      || url.contains(QString::fromUtf8("aliyuncs"))
                      || m.contains(QString::fromUtf8("qwen"));
    const bool grok = m.contains(QString::fromUtf8("grok"))
                      || url.contains(QString::fromUtf8("x.ai"))
                      || url.contains(QString::fromUtf8("xai"));
    const bool openai = (url.contains(QString::fromUtf8("openai.com"))
                         || url.contains(QString::fromUtf8("api.openai")))
                        && (m.startsWith(QString::fromUtf8("gpt-5"))
                            || m.startsWith(QString::fromUtf8("gpt-6"))
                            || m.startsWith(QString::fromUtf8("o1"))
                            || m.startsWith(QString::fromUtf8("o3"))
                            || m.startsWith(QString::fromUtf8("o4")));
    if (deepseek)
    {
        QJsonObject thinking;
        thinking.insert(QString::fromUtf8("type"), level != ThinkingOff
                       ? QString::fromUtf8("enabled")
                       : QString::fromUtf8("disabled"));
        body->insert(QString::fromUtf8("thinking"), thinking);
    }
    if (qwen)
    {
        const bool on = level != ThinkingOff;
        body->insert(QString::fromUtf8("enable_thinking"), on);
        if (includeBudget)
        {
            if (on)
                body->insert(QString::fromUtf8("thinking_budget"), thinkingQwenBudget(level));
            else
                body->remove(QString::fromUtf8("thinking_budget"));
        }
        if (!includeBudget || body->contains(QString::fromUtf8("chat_template_kwargs")))
        {
            QJsonObject kwargs = body->value(QString::fromUtf8("chat_template_kwargs")).toObject();
            kwargs.insert(QString::fromUtf8("enable_thinking"), on);
            body->insert(QString::fromUtf8("chat_template_kwargs"), kwargs);
        }
    }
    if (grok)
    {
        QString effort = QString::fromUtf8("low");
        if (level == ThinkingMedium)
            effort = QString::fromUtf8("medium");
        else if (level == ThinkingHigh || level == ThinkingMax)
            effort = QString::fromUtf8("high");
        body->insert(QString::fromUtf8("reasoning_effort"), effort);
    }
    if (openai)
        body->insert(QString::fromUtf8("reasoning_effort"), thinkingReasoningEffort(level));
}

//----------------------------------------------

/**
 * @brief Placeholder for the future thinking instruction block of the system prompt.
 *        Empty until the block is designed.
 */
inline QString thinkingPromptBlock(ThinkingLevel level)
{
    Q_UNUSED(level);
    return QString();
}

//----------------------------------------------

Q_DECLARE_METATYPE(LlmToolCall)
Q_DECLARE_METATYPE(LlmMessage)
Q_DECLARE_METATYPE(LlmResponse)

#endif // LLMTYPES_H

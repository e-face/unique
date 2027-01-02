#include "autocomplete.h"
#include "autocompleteprefix.h"
#include "appsettings.h"
#include "localserver.h"
#include "modelstore.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QStringList>
#include <QTextStream>
#include <QTimer>
#include <QUrl>
#include <QtGlobal>

//----------------------------------------------

static const int kAutocompleteTimeoutMs = 20000;       // a network profile
static const int kAutocompleteTimeoutMsLocal = 90000;  // a local model: load + prompt on the CPU
static const int kAutocompleteLogBytes = 256 * 1024;   // the log rotates past this size

//----------------------------------------------

// One line per request in %APPDATA%\Unique\Unique\logs\autocomplete.log:
// time, profile, HTTP code, duration, the raw answer of the model and the text
// shown in the field. Without it the reason of a missing hint can only be guessed.
static QString autocompleteLogPath()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty())
        base = QDir::homePath() + QString::fromUtf8("/.unique");
    const QString dir = QDir::cleanPath(base + QString::fromUtf8("/logs"));
    QDir().mkpath(dir);
    return QDir::cleanPath(dir + QString::fromUtf8("/autocomplete.log"));
}

static QString flatLine(const QString &text)
{
    QString out = text;
    out.replace(QChar('\n'), QString::fromUtf8("\\n"));
    out.replace(QChar('\r'), QString::fromUtf8("\\r"));
    return out;
}

// The user message of the fallback layout of a local model. Measured live on
// Qwen3.5-0.8B: its chat template closes the assistant message with <|im_end|>
// right after the typed prefill (one token generated, finish_reason stop) and
// raises "No user query found in messages." when the conversation has no user
// message at all (HTTP 500 in 19 ms). A user message with the fragment and the
// words that follow it gives a continuation: "set me up with the correct" →
// "The code and run the tests." (http 200).
static QString localFragmentPrompt(const QString &typed)
{
    return QString::fromUtf8(
               "You finish an unfinished message and reply only with the words "
               "that come after its fragment. Never repeat the fragment, never "
               "answer it.\n\n"
               "Fragment: build win32 after editing\n"
               "Continuation: the code and run the tests.\n\n"
               "Fragment: \u0442\u0430\u043a \u043f\u043e\u0447\u0435\u043c\u0443 \u0431\u0443\u043a\u0432\u044b\n"
               "Continuation: \u0401 \u0438 \u0419 \u0441\u0447\u0438\u0442\u0430\u044e\u0442\u0441\u044f \u043d\u0435\u043f\u0440\u0430\u0432\u0438\u043b\u044c\u043d\u043e?\n\n"
               "Fragment: ")
           + typed + QString::fromUtf8("\nContinuation:");
}

// What the server said when the request failed: the message of the error object
// of llama-server (a Jinja exception, a context overflow, a busy slot) or the
// body as it came, flattened to one line and cut to a readable length.
static QString serverErrorText(int httpCode, const QByteArray &body)
{
    QString text = QString::fromUtf8(body).trimmed();
    const QJsonDocument doc = QJsonDocument::fromJson(body);
    const QJsonObject error = doc.object().value(QString::fromUtf8("error")).toObject();
    const QString message = error.value(QString::fromUtf8("message")).toString().trimmed();
    if (!message.isEmpty())
        text = message;
    text = text.simplified();
    if (text.size() > 800)
        text = text.left(800) + QString::fromUtf8("...");
    if (text.isEmpty())
        text = httpCode > 0 ? QString::fromUtf8("HTTP %1, the server sent no text").arg(httpCode)
                            : QString::fromUtf8("the server did not answer");
    return text;
}

static void appendAutocompleteLog(const QString &line)
{
    const QString path = autocompleteLogPath();
    const QFileInfo info(path);
    if (info.exists() && info.size() > kAutocompleteLogBytes)
    {
        const QString old = path + QString::fromUtf8(".old");
        QFile::remove(old);
        QFile::rename(path, old);
    }
    QFile file(path);
    if (!file.open(QIODevice::Append | QIODevice::Text))
        return;
    QTextStream out(&file);
    out.setCodec("UTF-8");
    out << line << "\n";
}

//----------------------------------------------

AutocompleteProvider *AutocompleteProvider::instance()
{
    static AutocompleteProvider *provider = 0;
    if (!provider)
        provider = new AutocompleteProvider();
    return provider;
}

//----------------------------------------------

AutocompleteProvider::AutocompleteProvider(QObject *parent)
    : QObject(parent)
    , _net(0)
    , _timeout(0)
    , _retryTimer(0)
    , _serial(0)
    , _activeSerial(0)
    , _retries(0)
    , _retryMaxTokens(24)
    , _retriedNoReasoning(false)
    , _sentReasoningField(false)
    , _retriedLocal(false)
{
    _net = new QNetworkAccessManager(this);
    _timeout = new QTimer(this);
    _timeout->setSingleShot(true);
    connect(_timeout, SIGNAL(timeout()), this, SLOT(sltTimeout()));
    _retryTimer = new QTimer(this);
    _retryTimer->setSingleShot(true);
    connect(_retryTimer, SIGNAL(timeout()), this, SLOT(sltRetry()));
}

//----------------------------------------------

void AutocompleteProvider::sltRetry()
{
    // Only while the same model is still loading: the hint waits for it.
    send(QString(), _retryTyped, _retryMaxTokens, false);
}

//----------------------------------------------

void AutocompleteProvider::request(const QString &context, const QString &typed, int maxTokens)
{
    _context = context;
    _retries = 0;
    _retriedNoReasoning = false;
    _retriedLocal = false;
    _errorText.clear();
    _localError.clear();
    send(QString(), typed, maxTokens, false);
}

//----------------------------------------------

void AutocompleteProvider::warmUp()
{
    const QString profileId = AppSettings::instance()->autocompleteProfileId().trimmed();
    if (profileId.isEmpty())
        return;
    const LlmProfile profile = AppSettings::instance()->profileById(profileId);
    if (profile.localModelId.trimmed().isEmpty())
        return;
    // The weights load in the background while the user is still typing.
    QString error;
    LocalServer::instance()->ensureRunningAsync(profile.localModelId, &error);
    LocalServer::instance()->touch(profile.localModelId);
}

//----------------------------------------------

bool AutocompleteProvider::enabled() const
{
    return !AppSettings::instance()->autocompleteProfileId().trimmed().isEmpty();
}

bool AutocompleteProvider::busy() const
{
    return !_reply.isNull();
}

//----------------------------------------------

void AutocompleteProvider::setMainReport(const QString &report)
{
    _mainReport = report.trimmed();
}

//----------------------------------------------

void AutocompleteProvider::setPreviousRequest(const QString &text)
{
    _previousRequest = text.trimmed();
}

//----------------------------------------------

QString acMainReportFromHistory(const QList<LlmMessage> &history)
{
    for (int i = history.size() - 1; i >= 0; --i)
    {
        const LlmMessage &message = history.at(i);
        for (int j = message.toolCalls.size() - 1; j >= 0; --j)
        {
            const LlmToolCall &call = message.toolCalls.at(j);
            // finish_task carries the full report in "report" (the text the chat
            // shows, Agent::deliverTaskReport); its "result" is only a short
            // outcome line. complete_task of a worker carries the full text in
            // "result". A call without that text (a rejected finish_task) is
            // skipped, the search goes on to the previous finished task.
            const bool finish = (call.name == QString::fromUtf8("finish_task"));
            const bool complete = (call.name == QString::fromUtf8("complete_task"));
            if (!finish && !complete)
                continue;
            const QJsonDocument doc = QJsonDocument::fromJson(call.arguments.toUtf8());
            if (!doc.isObject())
                continue;
            const QJsonObject args = doc.object();
            const QString text = (finish ? args.value(QString::fromUtf8("report")).toString()
                                         : args.value(QString::fromUtf8("result")).toString())
                                 .trimmed();
            if (!text.isEmpty())
                return text;
        }
    }
    return QString();
}

//----------------------------------------------

/**
 * The fixed fragment of the autocomplete prompt, config/acprefix.txt next to
 * the program. Its source of truth is assets/defaults/acprefix.txt, copied
 * into bin\config by tools\sync-config.cmd. It lies outside config/ai on
 * purpose: config/ai holds the user profiles and never travels in a package.
 * The older place config/ai/acprefix.txt is still read when the new one is
 * missing. The file is read anew on every request and a missing file is
 * skipped silently.
 */
static QString acPrefixText()
{
    const QString dir = QCoreApplication::applicationDirPath()
                        + QString::fromUtf8("/config");
    const QStringList places = QStringList()
            << dir + QString::fromUtf8("/acprefix.txt")
            << dir + QString::fromUtf8("/ai/acprefix.txt");
    for (int i = 0; i < places.size(); ++i)
    {
        QFile file(places.at(i));
        if (file.open(QIODevice::ReadOnly))
            return QString::fromUtf8(file.readAll()).trimmed();
    }
    return QString();
}

//----------------------------------------------

void AutocompleteProvider::cancel()
{
    ++_serial;              // the answer of the request in flight is stale now
    _activeSerial = 0;
    if (!_reply.isNull())
    {
        QNetworkReply *reply = _reply;
        _reply = 0;
        reply->abort();
        reply->deleteLater();
    }
    _timeout->stop();
    _retryTimer->stop();
}

//----------------------------------------------

void AutocompleteProvider::send(const QString &context, const QString &typed, int maxTokens,
                                bool withoutReasoning)
{
    // @p context is kept in the signature for the callers; the system message
    // takes the previous user request from setPreviousRequest instead.
    Q_UNUSED(context);
    cancel();
    const QString profileId = AppSettings::instance()->autocompleteProfileId().trimmed();
    if (profileId.isEmpty() || typed.trimmed().isEmpty())
        return;
    const LlmProfile profile = AppSettings::instance()->profileById(profileId);
    if (profile.id.isEmpty() || profile.baseUrl.trimmed().isEmpty())
    {
        qWarning("Unique: autocomplete profile %s is not found", qPrintable(profileId));
        emit completed(QString());
        return;
    }
    // The length comes from the settings (autocomplete/maxTokens) and is sent
    // as it is; only a missing or broken value falls back to the default.
    if (maxTokens < 1)
        maxTokens = 24;
    _lastMaxTokens = maxTokens;

    // A local model: the server must answer first. The check never waits: while
    // the weights load, the hint is simply skipped and the field stays free.
    const bool localProfile = !profile.localModelId.trimmed().isEmpty();
    if (localProfile)
    {
        // Every keystroke keeps the server alive: the idle timer must not stop
        // it while the user is still typing.
        LocalServer::instance()->touch(profile.localModelId);
        QString serverError;
        if (!LocalServer::instance()->ensureRunningAsync(profile.localModelId, &serverError))
        {
            qWarning("Unique: autocomplete: the local server of %s is not ready: %s",
                     qPrintable(profile.localModelId), qPrintable(serverError));
            if (LocalServer::instance()->running(profile.localModelId) && _retries < 40)
            {
                // The weights load now: try again shortly, the hint will come late.
                ++_retries;
                _retryTyped = typed;
                _retryMaxTokens = maxTokens;
                _retryTimer->start(1500);
                return;
            }
            emit completed(QString());
            return;
        }
        LocalServer::instance()->touch(profile.localModelId);
    }

    // The system message is always English, whatever the interface language or
    // the profile is: one text for a local model and for a cloud one. Measured on
    // the live DeepSeek (wordings A–I, 3 inputs, repeated runs): a plain "continue
    // the reply" still makes the model answer a question. The author's unfinished
    // quote in the user message plus a system that bans the answer-like openings
    // works: "Этот калькулятор умеет работать с 64-битными числами и показывает все
    // четыре системы счисления одновременно?" → "А если ввести отрицательное
    // число, оно тоже корректно отобразится во всех четырёх системах"; "А как
    // будет проходить компиляция" → "…если в проекте подключены несколько
    // библиотек с одинаковыми названиями функций?"; "Надо ещё добавить в
    // калькулятор" → "возможность считать проценты от числа, а то сейчас приходится
    // вручную умножать".
    const QString instruction = QString::fromUtf8(
        "You are the author of this message and are typing it yourself. "
        "You do not answer your own words: you continue your message with "
        "the next thought or the next question. Never start the "
        "continuation with \"Yes\", \"No\", \"Sure\", \"Exactly\", do not explain "
        "or comment. Reply with the continuation text only.");
    // The tail of the main conversation goes before the instruction. Without a
    // fragment (or with the setting at 0) the system message is just the instruction.
    // A local model pays for every prompt token on the processor (measured: about
    // 23 tokens/s on two threads with LFM2.5-230M, so a 135-token prompt costs
    // about 6 s): the fragment of the conversation is skipped there. The
    // instruction and the typed text are enough to continue the sentence.
    // The sections go in this strict order for every profile (local and cloud);
    // an empty section is skipped without a heading:
    //  (a) the fixed fragment of config/ai/acprefix.txt next to the program;
    //  (b) the previous user request that went to the main worker in this chat;
    //  (c) the full last report of the main (root) worker, never cut;
    //  (d) the instruction above.
    // The old fragment of the whole conversation is gone: the previous request
    // alone is the context, and the conversation tail repeated it a second time.
    QStringList parts;
    const QString acPrefix = acPrefixText();
    // A local model pays for every prompt token on the processor: Qwen3.5-0.8B
    // evaluated 830 tokens of this system text in 122 s (6.8 tokens/s on this
    // machine) and the first request of the app ran into its 45 s timeout. A
    // local profile keeps the whole system text within a budget of characters:
    // the report of the main worker is cut first (with a note), the fragment of
    // instructions, the previous request and the instruction stay whole. A cloud
    // profile gets the full report, untrimmed.
    static const int kLocalSystemBudgetChars = 1500;
    QString report = _mainReport;
    if (localProfile && !report.isEmpty())
    {
        const QString headAc = QString::fromUtf8("Project instruction fragment (acprefix):\n");
        const QString headPrev = QString::fromUtf8("Previous user request:\n");
        const QString headRep = QString::fromUtf8("Last report of the main worker:\n");
        int fixed = instruction.size() + 6;
        if (!acPrefix.isEmpty())
            fixed += headAc.size() + acPrefix.size();
        if (!_previousRequest.isEmpty())
            fixed += headPrev.size() + _previousRequest.size();
        fixed += headRep.size();
        const int allowed = kLocalSystemBudgetChars - fixed;
        if (report.size() > allowed)
        {
            const QString cutNote = QString::fromUtf8("\n[... report cut to fit the local model]");
            if (allowed <= cutNote.size() + 80)
                report.clear();          // nothing worth keeping: the section is skipped
            else
                report = report.left(allowed - cutNote.size()).trimmed() + cutNote;
        }
    }
    if (!acPrefix.isEmpty())
        parts << QString::fromUtf8("Project instruction fragment (acprefix):\n") + acPrefix;
    if (!_previousRequest.isEmpty())
        parts << QString::fromUtf8("Previous user request:\n") + _previousRequest;
    if (!report.isEmpty())
        parts << QString::fromUtf8("Last report of the main worker:\n") + report;
    parts << instruction;
    const QString systemText = parts.join(QString::fromUtf8("\n\n"));

    QJsonArray messages;
    {
        QJsonObject systemMessage;
        systemMessage.insert(QString::fromUtf8("role"), QString::fromUtf8("system"));
        systemMessage.insert(QString::fromUtf8("content"), systemText);
        messages.append(systemMessage);
    }
    if (localProfile && _retriedLocal)
    {
        // The second attempt: a user message with the fragment and the words
        // that follow it. Needed for a template that closes the assistant turn
        // right after the prefill (Qwen3.5) or refuses a conversation without a
        // user message at all ("No user query found in messages.", HTTP 500).
        QJsonObject userMessage;
        userMessage.insert(QString::fromUtf8("role"), QString::fromUtf8("user"));
        userMessage.insert(QString::fromUtf8("content"), localFragmentPrompt(typed));
        messages.append(userMessage);
    }
    else if (localProfile)
    {
        // A small local model takes the quoted draft for text to copy: measured
        // live, LFM2.5-230M answered "hi, how are " to "hi, how are " and
        // Qwen3-0.6B answered "Привет, меня!" to "привет меня" (the echo was cut
        // and nothing was left). The draft given as the beginning of the assistant
        // message is continued instead: "привет меня! Как могу помочь вам?",
        // "build win32 after editing the code." The cut of the echo removes the
        // repeated beginning.
        QJsonObject assistantMessage;
        assistantMessage.insert(QString::fromUtf8("role"), QString::fromUtf8("assistant"));
        assistantMessage.insert(QString::fromUtf8("content"), typed);
        messages.append(assistantMessage);
    }
    else
    {
        // The user message stays last and single: the typed text inside an unclosed
        // quote, so the model goes on writing the author's own sentence. The
        // introduction is English for every profile (local and cloud): only the
        // author's own phrase is put in as it was typed.
        const QString prompt = QString::fromUtf8("Continue the message the person is typing: \"")
                               + typed;
        QJsonObject userMessage;
        userMessage.insert(QString::fromUtf8("role"), QString::fromUtf8("user"));
        userMessage.insert(QString::fromUtf8("content"), prompt);
        messages.append(userMessage);
    }

    QJsonObject body;
    body.insert(QString::fromUtf8("model"), profile.model);
    body.insert(QString::fromUtf8("stream"), false);
    body.insert(QString::fromUtf8("temperature"), 0.2);
    body.insert(QString::fromUtf8("max_tokens"), maxTokens);
    QJsonArray stop;
    stop.append(QString::fromUtf8("\n"));
    body.insert(QString::fromUtf8("stop"), stop);
    body.insert(QString::fromUtf8("messages"), messages);

    // The fields of the request: first from the catalog entry of the model (a
    // Qwen3 model switches its reasoning off there: chat_template_kwargs
    // {"enable_thinking": false}), then the profile's own fields, which win.
    // Without this a profile created by hand asked Qwen3 and got only "<think>".
    const QString fields[2] = {
        localProfile ? ModelStore::instance()->model(profile.localModelId).extraBody.trimmed()
                     : QString(),
        profile.extraBody.trimmed()
    };
    for (int i = 0; i < 2; ++i)
    {
        if (fields[i].isEmpty())
            continue;
        const QJsonDocument extraDoc = QJsonDocument::fromJson(fields[i].toUtf8());
        if (!extraDoc.isObject())
            continue;
        const QJsonObject object = extraDoc.object();
        for (QJsonObject::const_iterator it = object.constBegin();
             it != object.constEnd(); ++it)
            body.insert(it.key(), it.value());
    }

    // Autocomplete always thinks as little as possible: the level is Off.
    // A provider that rejects the field gets the same request once more without it.
    _sentReasoningField = false;
    if (!withoutReasoning && AppSettings::profileSupportsThinking(profile))
    {
        applyThinkingLevelToBody(&body, profile.baseUrl, profile.model,
                                 ThinkingOff, !localProfile);
        _sentReasoningField = body.contains(QString::fromUtf8("thinking"))
            || body.contains(QString::fromUtf8("reasoning_effort"))
            || body.contains(QString::fromUtf8("thinking_budget"))
            || body.contains(QString::fromUtf8("enable_thinking"))
            || body.contains(QString::fromUtf8("chat_template_kwargs"));
    }

    QString base = profile.baseUrl.trimmed();
    while (base.endsWith(QChar('/')))
        base.chop(1);
    const QUrl url(base + QString::fromUtf8("/chat/completions"));
    QNetworkRequest http(url);
    http.setHeader(QNetworkRequest::ContentTypeHeader, QString::fromUtf8("application/json"));
    if (!profile.apiKey.trimmed().isEmpty())
    {
        http.setRawHeader("Authorization",
                          QByteArray("Bearer ") + profile.apiKey.trimmed().toUtf8());
    }

    ++_serial;
    _activeSerial = _serial;
    _typed = typed;
    const QByteArray payload = QJsonDocument(body).toJson(QJsonDocument::Compact);
    _requestBody = flatLine(QString::fromUtf8(payload).left(1200));
    if (AppSettings::instance()->inspectAutoRequests())
    {
        // What actually goes to the model: the system message carries the
        // instruction and the conversation fragment, the user message the typed text.
        QString text = QString::fromUtf8("model: %1\nmax_tokens: %2\n")
                           .arg(profile.model).arg(maxTokens);
        for (int i = 0; i < messages.size(); ++i)
        {
            const QJsonObject message = messages.at(i).toObject();
            text += QString::fromUtf8("\n[%1]\n%2\n")
                        .arg(message.value(QString::fromUtf8("role")).toString(),
                             message.value(QString::fromUtf8("content")).toString());
        }
        emit inspectRequest(text);
    }
    _reply = _net->post(http, payload);
    connect(_reply, SIGNAL(finished()), this, SLOT(sltFinished()));
    // A local model loads its weights and then generates on the CPU: the local
    // profile gets 45 seconds, a network profile keeps 20.
    _timeout->start(localProfile ? kAutocompleteTimeoutMsLocal : kAutocompleteTimeoutMs);
}

//----------------------------------------------

void AutocompleteProvider::sltTimeout()
{
    if (_reply.isNull())
        return;
    const int limitMs = _timeout->interval();
    qWarning("Unique: autocomplete: the model did not answer in %d ms", limitMs);
    const QString profileId = AppSettings::instance()->autocompleteProfileId().trimmed();
    QString line = QDateTime::currentDateTime().toString(Qt::ISODate);
    line += QString::fromUtf8(" profile=") + profileId;
    line += QString::fromUtf8(" http=0");
    line += QString::fromUtf8(" ms=") + QString::number(limitMs);
    line += QString::fromUtf8(" raw=[timeout] shown=[]");
    line += QString::fromUtf8(" body=[") + _requestBody + QString::fromUtf8("]");
    appendAutocompleteLog(line);
    cancel();
    emit completed(QString());
}

//----------------------------------------------

void AutocompleteProvider::sltFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;
    if (reply != _reply)
    {
        // An answer of an aborted or replaced request: ignore it.
        reply->deleteLater();
        return;
    }
    _reply = 0;
    const int elapsedMs = _timeout->isActive()
                              ? (_timeout->interval() - _timeout->remainingTime())
                              : 0;
    _timeout->stop();
    const QString profileId = AppSettings::instance()->autocompleteProfileId().trimmed();
    const LlmProfile profile = AppSettings::instance()->profileById(profileId);
    if (!profile.localModelId.trimmed().isEmpty())
        LocalServer::instance()->touch(profile.localModelId);

    QString answer;
    int httpCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    QByteArray errorBody;
    if (reply->error() == QNetworkReply::NoError)
    {
        errorBody = reply->readAll();
        const QJsonDocument doc = QJsonDocument::fromJson(errorBody);
        const QJsonArray choices = doc.object().value(QString::fromUtf8("choices")).toArray();
        if (!choices.isEmpty())
        {
            const QJsonObject message = choices.at(0).toObject()
                                            .value(QString::fromUtf8("message")).toObject();
            answer = message.value(QString::fromUtf8("content")).toString();
        }
    }
    else
    {
        errorBody = reply->readAll();
        qWarning("Unique: autocomplete request failed: %s", qPrintable(reply->errorString()));
    }

    // The text of the server: llama-server explains every refusal in the body
    // (a Jinja exception, a context overflow, a busy slot). Without it the debug
    // window showed only "(empty answer)" and the reason had to be guessed.
    _errorText = (httpCode == 0 || httpCode >= 400)
                     ? serverErrorText(httpCode, errorBody)
                     : QString();

    // A provider that does not know the reasoning switch answers 400: the same
    // request goes once more without the field.
    if (httpCode == 400 && _sentReasoningField && !_retriedNoReasoning)
    {
        reply->deleteLater();
        if (_activeSerial != _serial)
            return;
        _retriedNoReasoning = true;
        qWarning("Unique: autocomplete: 400 with a thinking field: %s",
                 errorBody.left(300).constData());
        send(QString(), _typed, _lastMaxTokens, true);
        return;
    }

    reply->deleteLater();
    if (_activeSerial != _serial)
        return;

    // No filters: the answer of the model is the hint. Only line breaks become
    // spaces and the edges are trimmed. The part that repeats the typed text is
    // cut off word by word: the draft and the answer differ in blanks and
    // punctuation ("Hi !" against "Hi!"), a comparison by characters misses it.
    QString hint = AcPrefix::dropThink(answer);
    hint.replace(QChar('\n'), QString::fromUtf8(" "));
    hint.replace(QChar('\r'), QString::fromUtf8(" "));
    hint = hint.trimmed();
    hint = AcPrefix::strip(hint, _typed);
    // An answer that only repeats the typed request (after blanks are removed it
    // is empty or sits inside the request) is no continuation: no hint then.
    if (AcPrefix::isEcho(hint, _typed))
        hint.clear();

    // A local model whose prefill layout failed (HTTP 4xx/5xx: the Qwen3.5
    // template answered 500 "No user query found in messages." in 19 ms; or a
    // template that closed the assistant turn right after the prefill and left
    // no hint) gets one more attempt with the fragment prompt in a user message.
    const bool localNow = !profile.localModelId.trimmed().isEmpty();
    if (localNow && !_retriedLocal
        && (httpCode == 0 || httpCode >= 400 || hint.isEmpty()))
    {
        if (_activeSerial != _serial)
            return;
        _retriedLocal = true;
        _localError = _errorText.isEmpty()
                          ? QString::fromUtf8("http %1, no hint").arg(httpCode)
                          : _errorText;
        qWarning("Unique: autocomplete: local %s failed (%s); retry with the fragment prompt",
                 qPrintable(profile.localModelId), qPrintable(_localError));
        send(QString(), _typed, _lastMaxTokens, false);
        return;
    }

    QString line = QDateTime::currentDateTime().toString(Qt::ISODate);
    line += QString::fromUtf8(" profile=") + profileId;
    line += QString::fromUtf8(" http=") + QString::number(httpCode);
    line += QString::fromUtf8(" ms=") + QString::number(elapsedMs);
    line += QString::fromUtf8(" raw=[") + flatLine(answer).left(300) + QString::fromUtf8("]");
    line += QString::fromUtf8(" stripped=[") + flatLine(hint).left(300) + QString::fromUtf8("]");
    if (!_errorText.isEmpty())
        line += QString::fromUtf8(" err=[") + flatLine(_errorText).left(400) + QString::fromUtf8("]");
    line += QString::fromUtf8(" body=[") + _requestBody + QString::fromUtf8("]");
    appendAutocompleteLog(line);
    if (AppSettings::instance()->inspectAutoResponses())
    {
        QString text = QString::fromUtf8("profile: %1\nhttp: %2\nms: %3\n\n")
                           .arg(profileId).arg(httpCode).arg(elapsedMs);
        if (!_errorText.isEmpty())
            // The server refused the request: show its own words, not an empty answer.
            text += QString::fromUtf8("server error: ") + _errorText;
        else
            text += answer.trimmed().isEmpty() ? QString::fromUtf8("(empty answer)") : answer;
        if (_retriedLocal && !_localError.isEmpty())
            text += QString::fromUtf8("\n\n[first attempt, prefill layout]\n") + _localError;
        if (!hint.isEmpty())
            text += QString::fromUtf8("\n\n[hint]\n") + hint;
        emit inspectResponse(text);
    }
    emit completed(hint);
}

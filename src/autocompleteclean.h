#ifndef AUTOCLEANCLEAN_H
#define AUTOCLEANCLEAN_H

#include <QChar>
#include <QString>
#include <QStringList>
#include <QtGlobal>

/**
 * @brief Rules of the autocomplete request and of the ghost hint.
 *
 * Header-only and free of other project files: the same code is compiled into
 * the application and into the small cleanup test (___project___/tmp/acclean).
 *
 * The request carries no labels: the typed text goes as the message of the
 * user, the chat context as a separate message before it. A small model (for
 * example LFM2.5-230M) copies whatever it sees in the prompt, so every label
 * of the prompt comes back in the answer and is rejected here.
 */
namespace AcClean
{

/** Labels of a prompt: an answer that contains one of them is an echo. */
inline QStringList labels()
{
    QStringList list;
    list << QString::fromUtf8("typed so far")
         << QString::fromUtf8("recent chat")
         << QString::fromUtf8("chat text")
         << QString::fromUtf8("continuation")
         << QString::fromUtf8("assistant:")
         << QString::fromUtf8("user:")
         << QString::fromUtf8("Продолжение")
         << QString::fromUtf8("Продолжи")
         << QString::fromUtf8("Набрано");
    return list;
}

/** The first stop sequence: the answer is one line only. */
inline bool isCyrillic(const QChar &c)
{
    const ushort u = c.unicode();
    return u >= 0x0400 && u <= 0x04FF;
}

inline bool hasCyrillic(const QString &s)
{
    for (int i = 0; i < s.size(); ++i)
        if (isCyrillic(s.at(i)))
            return true;
    return false;
}

inline bool hasLatinLetter(const QString &s)
{
    for (int i = 0; i < s.size(); ++i)
    {
        const ushort u = s.at(i).unicode();
        if ((u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z'))
            return true;
    }
    return false;
}

/** 1 — Cyrillic, 2 — Latin, 0 — neither. Cyrillic wins in mixed text. */
inline int languageOf(const QString &s)
{
    if (hasCyrillic(s))
        return 1;
    if (hasLatinLetter(s))
        return 2;
    return 0;
}

inline bool hasLabel(const QString &s)
{
    const QStringList list = labels();
    for (int i = 0; i < list.size(); ++i)
        if (s.contains(list.at(i), Qt::CaseInsensitive))
            return true;
    return false;
}

/** Cut at the first quote: a hint never keeps a quoted fragment. */
inline QString cutAtQuote(const QString &s)
{
    for (int i = 0; i < s.size(); ++i)
    {
        const QChar c = s.at(i);
        if (c == QChar('"') || c == QChar('\'') || c == QChar(0x00AB) || c == QChar(0x00BB)
            || c == QChar(0x2018) || c == QChar(0x2019) || c == QChar(0x201C)
            || c == QChar(0x201D))
            return s.left(i);
    }
    return s;
}

/**
 * Turns a raw model answer into the text that may be shown as the ghost.
 * An empty string means no hint at all.
 */
/** Lower-case words longer than two letters. */
inline QStringList words(const QString &s)
{
    QStringList out;
    QString cur;
    for (int i = 0; i < s.size(); ++i)
    {
        const QChar c = s.at(i);
        if (c.isLetterOrNumber())
        {
            cur += c.toLower();
        }
        else
        {
            if (cur.size() > 2)
                out << cur;
            cur.clear();
        }
    }
    if (cur.size() > 2)
        out << cur;
    return out;
}

/** True when two words of @p inWords stand next to each other in @p hintWords. */
inline bool hasWordPair(const QStringList &hintWords, const QStringList &inWords)
{
    if (hintWords.size() < 2 || inWords.size() < 2)
        return false;
    for (int i = 0; i + 1 < inWords.size(); ++i)
        for (int j = 0; j + 1 < hintWords.size(); ++j)
            if (hintWords.at(j) == inWords.at(i) && hintWords.at(j + 1) == inWords.at(i + 1))
                return true;
    return false;
}

/**
 * "Правилният, что умеешь?" for "Привет, что умеешь?": the model answers with
 * the typed text almost word for word. Such a hint is a repeat, not a
 * continuation. Rejected when most words of the hint come from the input
 * (>= 0.6), when a pair of neighbouring input words appears in the hint, and
 * when the hint is about as long as the input and shares words with it.
 */
inline bool isNearRepeat(const QString &hint, const QString &typed)
{
    const QStringList inWords = words(typed);
    const QStringList hintWords = words(hint);
    if (inWords.isEmpty() || hintWords.isEmpty())
        return false;
    int shared = 0;
    for (int i = 0; i < hintWords.size(); ++i)
        if (inWords.contains(hintWords.at(i)))
            ++shared;
    if (shared * 10 >= hintWords.size() * 6)
        return true;
    if (hasWordPair(hintWords, inWords))
        return true;
    const int lengthDelta = qAbs(hint.size() - typed.trimmed().size());
    if (lengthDelta <= 3 && shared > 0)
        return true;
    return false;
}

/** Lower-case words of any length: the units of the degeneration rules. */
inline QStringList allWords(const QString &s)
{
    QStringList out;
    QString cur;
    for (int i = 0; i < s.size(); ++i)
    {
        const QChar c = s.at(i);
        if (c.isLetterOrNumber())
        {
            cur += c.toLower();
        }
        else
        {
            if (!cur.isEmpty())
                out << cur;
            cur.clear();
        }
    }
    if (!cur.isEmpty())
        out << cur;
    return out;
}

/**
 * A degenerate answer of a small model: "hi! hi! hi! my hi! hi! hi! hi!".
 * - no letters or digits at all: only punctuation and repeated symbols;
 * - the same word three or more times in a row;
 * - the same pair of words twice in a row ("a b a b");
 * - fewer than 0.6 different words in a hint of six words or more.
 */
inline bool isDegenerate(const QString &hint)
{
    const QStringList w = allWords(hint);
    if (w.isEmpty())
        return true;
    for (int i = 0; i + 2 < w.size(); ++i)
        if (w.at(i) == w.at(i + 1) && w.at(i) == w.at(i + 2))
            return true;
    for (int i = 0; i + 3 < w.size(); ++i)
        if (w.at(i) == w.at(i + 2) && w.at(i + 1) == w.at(i + 3))
            return true;
    if (w.size() >= 6)
    {
        QStringList unique;
        for (int i = 0; i < w.size(); ++i)
            if (!unique.contains(w.at(i)))
                unique << w.at(i);
        if (unique.size() * 10 < w.size() * 6)
            return true;
    }
    return false;
}

/** Cuts the hint at a word boundary to @p maxWords words. */
inline QString cutWords(const QString &hint, int maxWords)
{
    if (maxWords < 1)
        return QString();
    int words = 0;
    bool inWord = false;
    for (int i = 0; i < hint.size(); ++i)
    {
        const bool letter = hint.at(i).isLetterOrNumber();
        if (letter && !inWord)
        {
            ++words;
            if (words > maxWords)
                return hint.left(i).trimmed();
        }
        inWord = letter;
    }
    return hint;
}

/**
 * Turns a raw model answer into the text that may be shown as the ghost.
 * An empty string means no hint at all; @p reason receives a short code of the
 * verdict for the log: ok, empty, label, repeat, near_repeat, short, length,
 * language.
 */
inline QString clean(const QString &answer, const QString &typed, int maxTokens,
                     QString *reason = 0)
{
    if (reason)
        *reason = QString::fromUtf8("ok");
    if (answer.trimmed().isEmpty())
    {
        if (reason)
            *reason = QString::fromUtf8("empty");
        return QString();
    }
    QString text = answer;
    // One line only.
    int cut = text.indexOf(QChar('\n'));
    if (cut >= 0)
        text = text.left(cut);
    cut = text.indexOf(QChar('\r'));
    if (cut >= 0)
        text = text.left(cut);
    // A label of the prompt in the answer: the model echoed the request.
    if (hasLabel(text))
    {
        if (reason)
            *reason = QString::fromUtf8("label");
        return QString();
    }
    text = cutAtQuote(text);

    const QString trimmedTyped = typed.trimmed();
    const QString trimmedText = text.trimmed();
    if (!trimmedTyped.isEmpty())
    {
        if (trimmedText.compare(trimmedTyped, Qt::CaseInsensitive) == 0)
        {
            if (reason)
                *reason = QString::fromUtf8("repeat");
            return QString();             // the answer is the typed text itself
        }
        if (trimmedText.startsWith(trimmedTyped, Qt::CaseInsensitive))
        {
            // The model repeated the draft: keep only what follows it.
            const int at = text.indexOf(trimmedTyped, 0, Qt::CaseInsensitive);
            text = (at >= 0) ? text.mid(at + trimmedTyped.size()) : QString();
        }
        else if (trimmedText.contains(trimmedTyped, Qt::CaseInsensitive))
        {
            if (reason)
                *reason = QString::fromUtf8("repeat");
            return QString();             // the typed text is repeated again
        }
    }

    text = text.trimmed();
    if (text.size() < 2)
    {
        if (reason)
            *reason = QString::fromUtf8("short");
        return QString();
    }
    // A degenerate answer of a small model: "hi! hi! hi! my hi! hi! hi! hi!".
    if (isDegenerate(text))
    {
        if (reason)
            *reason = QString::fromUtf8("degenerate");
        return QString();
    }
    // Too many words: at most 12 and not more than twice the typed length, but
    // never fewer than 4 words. The rest is cut at a word boundary.
    const int typedWords = allWords(typed).size();
    int wordLimit = 12;
    if (typedWords > 0)
        wordLimit = qMin(wordLimit, qMax(4, typedWords * 2));
    if (allWords(text).size() > wordLimit)
    {
        text = cutWords(text, wordLimit);
        if (reason)
            *reason = QString::fromUtf8("toolong");
        if (text.size() < 2)
        {
            if (reason)
                *reason = QString::fromUtf8("toolong");
            return QString();
        }
    }
    // Longer than the configured length allows: not a hint but a new message.
    if (maxTokens > 0 && text.size() > maxTokens * 4)
    {
        if (reason)
            *reason = QString::fromUtf8("length");
        return QString();
    }
    // Small debris: the hint starts with a word of the input and is shorter.
    {
        const QStringList inAll = allWords(typed);
        const QStringList hintAll = allWords(text);
        if (!inAll.isEmpty() && !hintAll.isEmpty() && inAll.contains(hintAll.at(0))
            && text.trimmed().size() < typed.trimmed().size())
        {
            if (reason)
                *reason = QString::fromUtf8("repeat");
            return QString();
        }
    }
    // The hint must be in the language of the input.
    const int inputLanguage = languageOf(typed);
    const int hintLanguage = languageOf(text);
    if ((inputLanguage == 1 && hintLanguage != 1) || (inputLanguage == 2 && hintLanguage == 1))
    {
        if (reason)
            *reason = QString::fromUtf8("language");
        return QString();
    }
    // Almost the same words as the input: a paraphrase of the draft.
    if (isNearRepeat(text, typed))
    {
        if (reason)
            *reason = QString::fromUtf8("near_repeat");
        return QString();
    }

    // A continuation starts after the typed text: no double space.
    if (!typed.isEmpty() && !typed.endsWith(QChar(' ')) && !text.startsWith(QChar(' '))
        && !text.startsWith(QChar(',')) && !text.startsWith(QChar('.'))
        && !text.startsWith(QChar(':')) && !text.startsWith(QChar(';')))
        text = QString::fromUtf8(" ") + text;
    return text;
}

/** The system message of the request: short, in the language of the input. */
inline QString systemPrompt(bool cyrillicInput)
{
    if (cyrillicInput)
        return QString::fromUtf8("Продолжи текст пользователя на том же языке. "
                                 "Верни только продолжение, без кавычек и пояснений, "
                                 "одной строкой.");
    return QString::fromUtf8("Continue the text of the user in the same language. "
                             "Return only the continuation, without quotes or explanations, "
                             "on one line.");
}

/** Stop sequences of the request: a new line and the labels of older prompts.
    The typed text is NOT a stop sequence: measured on LFM2.5-230M, the model
    starts its answer with the typed text, the stop fires at once and the
    answer comes back empty — that was the reason of the missing hint. */
inline QStringList stops(const QString &typed)
{
    Q_UNUSED(typed);
    QStringList list;
    list << QString::fromUtf8("\n")
         << QString::fromUtf8("Typed so far")
         << QString::fromUtf8("Recent chat")
         << QString::fromUtf8("Continuation")
         << QString::fromUtf8("Продолжение");
    return list;
}

} // namespace AcClean

#endif // AUTOCLEANCLEAN_H

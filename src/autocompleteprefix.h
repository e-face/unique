#ifndef AUTOCPREFIX_H
#define AUTOCPREFIX_H

#include <QChar>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QtGlobal>

/**
 * @brief Cuts the part of an autocomplete answer that repeats the typed text.
 *
 * The comparison is word by word, not character by character: the typed text
 * and the answer come from different sources and differ in blanks and
 * punctuation ("Hi !" against "Hi!"). A word is a run of letters and digits;
 * punctuation and blanks only separate words, the case does not matter. The
 * last typed word may be the beginning of the answer word (the draft stops
 * mid-word, "посл" against "после"): such a word counts as matched and is cut
 * off whole. When not a single word matched, the answer is returned unchanged.
 *
 * Header-only: the same code is covered by the small test
 * (___project___/tmp/acprefix).
 */
namespace AcPrefix
{

/** A quote that only wraps text: `"`, `'`, «», “”, „, ‘’, ‹›, `. */
inline bool isQuoteChar(const QChar &c)
{
    const ushort u = c.unicode();
    return u == '"' || u == '\'' || u == 0x00AB || u == 0x00BB || u == 0x201C
           || u == 0x201D || u == 0x201E || u == 0x2018 || u == 0x2019
           || u == 0x2039 || u == 0x203A || u == 0x0060;
}

/** Levenshtein distance of two strings of characters. */
inline int distance(const QString &left, const QString &right)
{
    const int n = left.size();
    const int m = right.size();
    QVector<int> previous(m + 1);
    QVector<int> current(m + 1);
    for (int j = 0; j <= m; ++j)
        previous[j] = j;
    for (int i = 1; i <= n; ++i)
    {
        current[0] = i;
        for (int j = 1; j <= m; ++j)
        {
            const int replace = previous[j - 1]
                                + (left.at(i - 1) == right.at(j - 1) ? 0 : 1);
            current[j] = qMin(qMin(previous[j] + 1, current[j - 1] + 1), replace);
        }
        for (int j = 0; j <= m; ++j)
            previous[j] = current[j];
    }
    return previous[m];
}

/** The overlap at the seam of a word: a model often begins its answer with the
    last letters of the draft ("…оптимиз" + "зированно" gives "зированно", "…и"
    + "ированно" gives "ированно"). Returns the largest k (1..min of the two
    lengths) with answer[0..k-1] equal, case ignored, to the last k characters
    of @p typed. Only letters and digits may take part in the overlap: a blank,
    a comma or a quote is never cut off as an overlap (", продолжение" after a
    draft that ends with a comma gives 0). */
inline int seamOverlap(const QString &answer, const QString &typed)
{
    const int maxK = qMin(answer.size(), typed.size());
    int best = 0;
    for (int k = 1; k <= maxK; ++k)
    {
        if (!answer.at(k - 1).isLetterOrNumber())
            break;                      // a longer overlap would include it
        bool same = true;
        for (int i = 0; i < k; ++i)
        {
            const QChar t = typed.at(typed.size() - k + i);
            if (!t.isLetterOrNumber() || t.toLower() != answer.at(i).toLower())
            {
                same = false;
                break;
            }
        }
        if (same)
            best = k;
    }
    return best;
}

/** What stays of @p answer after the repeated part of @p typed is cut off.
 *
 * First the seam overlap is removed (see seamOverlap): the letters at the start
 * of the answer that repeat the tail of the draft are taken off, so "…оптимиз"
 * against "зированно, без лишних проходов" gives "ированно, без лишних
 * проходов" and the accepted text reads "оптимизированно". An answer that is
 * nothing but such a tail gives an empty hint (the model said nothing new).
 *
 * Then every character keeps its original position: the blanks are dropped from
 * both strings but the numbers of the rest stay as they were, then both are
 * lowered with QString::toLower (Unicode: Cyrillic, Latin, German, Chinese).
 * The prepared answer is then compared with the prepared input with a
 * tolerance: the distance of Levenshtein is measured between the input of
 * length N and the prefixes of the answer of length N-2 .. N+2, the prefix
 * length k with the smallest distance wins (the longer one of two equal
 * results). A distance not above the tolerance max(2, N/10) means that the
 * beginning matched: the cut is made strictly at the index right after the
 * last matched character of the ORIGINAL answer, so the blank, line break or
 * punctuation mark that follows the repeated prefix stays as the first
 * character of the hint ("Так почему буквы" against "Так почему буквы Ё/Й
 * включены?" gives " Ё/Й включены?" with the leading blank kept; a word glued
 * to the draft, "буквыЁ/Й", gives "Ё/Й включены?" — no blank is invented).
 * A greater distance gives the answer back unchanged (k = 0 means nothing
 * matched); nothing left after the cut gives an empty hint.
 */
inline QString strip(const QString &answer, const QString &typed)
{
    // The seam overlap goes first: after it the rest is the new answer.
    const int overlap = seamOverlap(answer, typed);
    const QString text = (overlap > 0) ? answer.mid(overlap) : answer;
    if (text.isEmpty())
        return QString();               // the whole answer repeated the draft tail
    QString typedChars;                 // the typed text without blanks, lowered
    for (int i = 0; i < typed.size(); ++i)
    {
        const QChar c = typed.at(i);
        if (!c.isSpace())
            typedChars.append(c);
    }
    typedChars = typedChars.toLower();
    QString answerChars;                // the answer without blanks, lowered
    QVector<int> answerPos;             // its original position in the answer
    for (int i = 0; i < text.size(); ++i)
    {
        const QChar c = text.at(i);
        if (c.isSpace())
            continue;
        answerChars.append(c);
        answerPos.append(i);
    }
    answerChars = answerChars.toLower();
    if (typedChars.isEmpty() || answerChars.isEmpty())
        return text;

    const int n = typedChars.size();
    const int tolerance = qMax(2, n / 10);
    const int low = qMax(0, n - 2);
    const int high = qMin(answerChars.size(), n + 2);
    if (high < low)
        return text;

    int bestK = -1;
    int bestD = -1;
    for (int k = low; k <= high; ++k)
    {
        const int d = distance(typedChars, answerChars.left(k));
        if (bestD < 0 || d < bestD || (d == bestD && k > bestK))
        {
            bestD = d;
            bestK = k;
        }
    }
    if (bestD < 0 || bestD > tolerance)
        return text;
    if (bestK <= 0)
        return text;                    // nothing matched: the answer stays whole
    if (bestK >= answerChars.size())
        return QString();
    // The cut is strictly at the index right after the last matched character:
    // the blank (line break, punctuation mark) that follows the repeated prefix
    // belongs to the hint. Never cut at answerPos.at(bestK) — that would eat the
    // separator and glue the hint to the last typed word.
    const int cut = answerPos.at(bestK - 1) + 1;
    QString rest = text.mid(cut);
    // The model often closes the quote of the prompt before its own words: a
    // quote at the very start belongs to the echoed prompt, not to the hint.
    while (!rest.isEmpty() && isQuoteChar(rest.at(0)))
        rest.remove(0, 1);
    return rest;
}

/** True when the rest of the hint (@p rest) brings nothing new: with the blanks
    and quotes removed and the text lowered on both sides it is empty, has no
    letter or digit at all (a stray quote or a comma of the prompt), or it is
    found anywhere inside @p typed. Such an answer only repeats the request. */
inline bool isEcho(const QString &rest, const QString &typed)
{
    QString preparedRest;
    bool meaningful = false;
    for (int i = 0; i < rest.size(); ++i)
    {
        const QChar c = rest.at(i);
        if (c.isSpace() || isQuoteChar(c))
            continue;
        preparedRest.append(c);
        if (c.isLetterOrNumber())
            meaningful = true;
    }
    preparedRest = preparedRest.toLower();
    if (preparedRest.isEmpty() || !meaningful)
        return true;
    QString preparedTyped;
    for (int i = 0; i < typed.size(); ++i)
    {
        const QChar c = typed.at(i);
        if (c.isSpace() || isQuoteChar(c))
            continue;
        preparedTyped.append(c);
    }
    preparedTyped = preparedTyped.toLower();
    if (preparedTyped.isEmpty())
        return false;
    return preparedTyped.contains(preparedRest);
}

/** The answer without its reasoning block: everything up to the last closing
    tag goes away, an answer that stopped inside its reasoning (an opening tag
    left without the closing one) brings nothing at all. */
inline QString dropThink(const QString &answer)
{
    QString rest = answer;
    const QString close = QString::fromUtf8("</think>");
    const int at = rest.lastIndexOf(close);
    if (at >= 0)
        rest = rest.mid(at + close.size());
    const int strayClose = rest.indexOf(close);
    if (strayClose >= 0)
        rest = rest.mid(strayClose + close.size());
    if (rest.contains(QString::fromUtf8("<think>")))
        return QString();               // never got past the reasoning
    return rest;
}

} // namespace AcPrefix

#endif // AUTOCPREFIX_H

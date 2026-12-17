#ifndef TS_LANGUAGES_H
#define TS_LANGUAGES_H

/**
 * @brief Parsers compiled into the plugin.
 *
 * One row per grammar. A new language is added by cloning its grammar into
 * 3rdparty/tree-sitter/grammars, adding a wrapper in plugins/treesitter/grammars
 * and a row here (see plugins/treesitter/README.md).
 */
struct TSLanguage;

struct TsLanguageRow
{
    /** Parser id used in the "language" argument of file_schema. */
    const char *id;
    /** tree_sitter_<lang> of the grammar. */
    const TSLanguage *(*language)();
};

int tsLanguageCount();
const TsLanguageRow *tsLanguageRow(int index);

/** Parser for an id, or 0 when the id is unknown. */
const TSLanguage *tsLanguageById(const char *id);

/** "cpp, c, python, ..." for the error text of an unknown language. */
const char *tsLanguageIdList();

#endif // TS_LANGUAGES_H

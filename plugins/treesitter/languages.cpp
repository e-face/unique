#include "languages.h"
//----------------------------------------------
#include <tree_sitter/api.h>
//----------------------------------------------
#include <string>
#include <string.h>

//----------------------------------------------

// The C entry points of the grammars (plugins/treesitter/grammars/g_*.c).
extern "C" {
const TSLanguage *tree_sitter_cpp(void);
const TSLanguage *tree_sitter_c(void);
const TSLanguage *tree_sitter_python(void);
const TSLanguage *tree_sitter_javascript(void);
const TSLanguage *tree_sitter_typescript(void);
const TSLanguage *tree_sitter_c_sharp(void);
const TSLanguage *tree_sitter_java(void);
const TSLanguage *tree_sitter_go(void);
const TSLanguage *tree_sitter_rust(void);
const TSLanguage *tree_sitter_bash(void);
const TSLanguage *tree_sitter_json(void);
const TSLanguage *tree_sitter_xml(void);
const TSLanguage *tree_sitter_markdown(void);
const TSLanguage *tree_sitter_pascal(void);
const TSLanguage *tree_sitter_php(void);
const TSLanguage *tree_sitter_r(void);
const TSLanguage *tree_sitter_fortran(void);
const TSLanguage *tree_sitter_asm(void);
const TSLanguage *tree_sitter_ada(void);
}

//----------------------------------------------

namespace
{
const TsLanguageRow kRows[] = {
    { "cpp",        tree_sitter_cpp },
    { "c",          tree_sitter_c },
    { "python",     tree_sitter_python },
    { "javascript", tree_sitter_javascript },
    { "typescript", tree_sitter_typescript },
    { "csharp",     tree_sitter_c_sharp },
    { "java",       tree_sitter_java },
    { "go",         tree_sitter_go },
    { "rust",       tree_sitter_rust },
    { "bash",       tree_sitter_bash },
    { "json",       tree_sitter_json },
    { "xml",        tree_sitter_xml },
    { "markdown",   tree_sitter_markdown },
    { "pascal",     tree_sitter_pascal },
    { "php",        tree_sitter_php },
    { "r",          tree_sitter_r },
    { "fortran",    tree_sitter_fortran },
    { "assembly",   tree_sitter_asm },
    { "ada",        tree_sitter_ada },
};

const int kCount = int(sizeof(kRows) / sizeof(kRows[0]));
}

//----------------------------------------------

int tsLanguageCount()
{
    return kCount;
}

const TsLanguageRow *tsLanguageRow(int index)
{
    if (index < 0 || index >= kCount)
        return 0;
    return &kRows[index];
}

const TSLanguage *tsLanguageById(const char *id)
{
    if (!id)
        return 0;
    for (int i = 0; i < kCount; ++i)
    {
        if (strcmp(kRows[i].id, id) == 0)
            return kRows[i].language();
    }
    return 0;
}

const char *tsLanguageIdList()
{
    static std::string list;
    if (list.empty())
    {
        for (int i = 0; i < kCount; ++i)
        {
            if (i > 0)
                list += ", ";
            list += kRows[i].id;
        }
    }
    return list.c_str();
}

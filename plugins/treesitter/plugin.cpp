//----------------------------------------------
// Unique tool plugin: file_schema
//
// Outlines a source file with tree-sitter: the classes, their methods and
// fields, functions, namespaces, macros - each with its line range.
// The plugin links the tree-sitter runtime and all grammars, and does not link
// Unique: the host passes project_root and the numeric limits in the arguments.
//----------------------------------------------
#include "languages.h"
#include "toolplugin.h"
#include <tree_sitter/api.h>
//----------------------------------------------
// Localization belongs to the plugin: the English strings are the source and
// the translation comes from <plugin directory>/strings/<language>/treesitter.txt
// (plugins/common/plugintranslate.h, the same format as the other plugins).
#include "plugintranslate.h"
//----------------------------------------------
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <ctype.h>
//----------------------------------------------
#include <string>
#include <vector>
//----------------------------------------------
#if defined(_WIN32)
#include <windows.h>
#else
#include <dlfcn.h>
#include <pthread.h>
#endif

//----------------------------------------------

#if defined(_WIN32)
#define TS_EXPORT extern "C" __declspec(dllexport)
#else
#define TS_EXPORT extern "C" __attribute__((visibility("default")))
#endif

//----------------------------------------------

namespace
{

const int    kCacheSize     = 8;                // parsed trees kept in memory
const int    kDefaultPaths  = 10;

//----------------------------------------------
// Lock for the tree cache (the host may call from a worker thread).

#if defined(_WIN32)
CRITICAL_SECTION g_cacheSection;
bool g_cacheSectionReady = false;
void cacheLock()
{
    if (!g_cacheSectionReady)
    {
        InitializeCriticalSection(&g_cacheSection);
        g_cacheSectionReady = true;
    }
    EnterCriticalSection(&g_cacheSection);
}
void cacheUnlock()
{
    LeaveCriticalSection(&g_cacheSection);
}
#else
pthread_mutex_t g_cacheMutex = PTHREAD_MUTEX_INITIALIZER;
void cacheLock()   { pthread_mutex_lock(&g_cacheMutex); }
void cacheUnlock() { pthread_mutex_unlock(&g_cacheMutex); }
#endif

//----------------------------------------------
// Small helpers.

std::string num(int value)
{
    char buffer[32];
    sprintf(buffer, "%d", value);
    return std::string(buffer);
}

bool isSpaceChar(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

std::string trimmed(const std::string &text)
{
    size_t from = 0;
    size_t to = text.size();
    while (from < to && isSpaceChar(text[from]))
        ++from;
    while (to > from && isSpaceChar(text[to - 1]))
        --to;
    return text.substr(from, to - from);
}

std::string lowered(const std::string &text)
{
    std::string out = text;
    for (size_t i = 0; i < out.size(); ++i)
        out[i] = char(tolower((unsigned char)out[i]));
    return out;
}

/** FNV-1a: short stable digest of the file text, shown in the wrapper. */
std::string digestOf(const std::string &text)
{
    unsigned int hash = 2166136261u;
    for (size_t i = 0; i < text.size(); ++i)
    {
        hash ^= (unsigned char)text[i];
        hash *= 16777619u;
    }
    char buffer[16];
    sprintf(buffer, "%08x", hash);
    return std::string(buffer);
}

/** Forward slashes, no "." or "..", no doubled slashes. */
std::string normalizedPath(const std::string &input)
{
    std::string text = input;
    for (size_t i = 0; i < text.size(); ++i)
    {
        if (text[i] == '\\')
            text[i] = '/';
    }
    std::string prefix;
    size_t start = 0;
    if (text.size() >= 2 && text[1] == ':')
    {
        prefix = text.substr(0, 2);
        start = 2;
    }
    else if (!text.empty() && text[0] == '/')
    {
        prefix = "/";
        start = 1;
    }
    std::vector<std::string> parts;
    size_t at = start;
    while (at < text.size())
    {
        size_t stop = text.find('/', at);
        if (stop == std::string::npos)
            stop = text.size();
        const std::string part = text.substr(at, stop - at);
        if (part == "..")
        {
            if (!parts.empty())
                parts.pop_back();
        }
        else if (!part.empty() && part != ".")
        {
            parts.push_back(part);
        }
        at = stop + 1;
    }
    std::string out = prefix;
    for (size_t i = 0; i < parts.size(); ++i)
        out += (out.empty() || out == "/" ? "" : "/") + parts[i];
    if (out.empty())
        out = "/";
    return out;
}

bool pathInside(const std::string &root, const std::string &path)
{
#if defined(_WIN32)
    const std::string base = lowered(normalizedPath(root));
    const std::string full = lowered(normalizedPath(path));
#else
    const std::string base = normalizedPath(root);
    const std::string full = normalizedPath(path);
#endif
    if (full == base)
        return true;
    if (full.size() <= base.size() + 1)
        return false;
    return full.compare(0, base.size(), base) == 0 && full[base.size()] == '/';
}

//----------------------------------------------
// Minimal JSON reader: strings, numbers and arrays of strings are enough for
// the arguments of this tool; everything else is skipped.

struct JsonReader
{
    const char *at;
    const char *end;

    JsonReader(const std::string &text)
        : at(text.c_str()), end(text.c_str() + text.size()) {}

    void spaces()
    {
        while (at < end && isSpaceChar(*at))
            ++at;
    }

    bool peek(char c)
    {
        spaces();
        return at < end && *at == c;
    }

    bool take(char c)
    {
        spaces();
        if (at < end && *at == c)
        {
            ++at;
            return true;
        }
        return false;
    }

    static void appendUtf8(std::string *out, unsigned int code)
    {
        if (code < 0x80)
        {
            out->push_back(char(code));
        }
        else if (code < 0x800)
        {
            out->push_back(char(0xC0 | (code >> 6)));
            out->push_back(char(0x80 | (code & 0x3F)));
        }
        else
        {
            out->push_back(char(0xE0 | (code >> 12)));
            out->push_back(char(0x80 | ((code >> 6) & 0x3F)));
            out->push_back(char(0x80 | (code & 0x3F)));
        }
    }

    bool string(std::string *out)
    {
        spaces();
        if (at >= end || *at != '"')
            return false;
        ++at;
        out->clear();
        while (at < end)
        {
            const char c = *at++;
            if (c == '"')
                return true;
            if (c != '\\')
            {
                out->push_back(c);
                continue;
            }
            if (at >= end)
                return false;
            const char esc = *at++;
            switch (esc)
            {
            case 'n': out->push_back('\n'); break;
            case 't': out->push_back('\t'); break;
            case 'r': out->push_back('\r'); break;
            case 'b': out->push_back('\b'); break;
            case 'f': out->push_back('\f'); break;
            case 'u':
            {
                if (end - at < 4)
                    return false;
                unsigned int code = 0;
                for (int i = 0; i < 4; ++i)
                {
                    const char h = at[i];
                    code <<= 4;
                    if (h >= '0' && h <= '9') code |= unsigned(h - '0');
                    else if (h >= 'a' && h <= 'f') code |= unsigned(h - 'a' + 10);
                    else if (h >= 'A' && h <= 'F') code |= unsigned(h - 'A' + 10);
                    else return false;
                }
                at += 4;
                appendUtf8(out, code);
                break;
            }
            default: out->push_back(esc); break;
            }
        }
        return false;
    }

    bool number(int *out)
    {
        spaces();
        const char *from = at;
        if (at < end && (*at == '-' || *at == '+'))
            ++at;
        while (at < end && isdigit((unsigned char)*at))
            ++at;
        if (from == at)
            return false;
        *out = atoi(std::string(from, at - from).c_str());
        return true;
    }

    /** Skips one value of any type (including nested objects and arrays). */
    bool skipValue(int depth)
    {
        if (depth > 64)
            return false;
        spaces();
        if (at >= end)
            return false;
        if (*at == '"')
        {
            std::string ignored;
            return string(&ignored);
        }
        if (*at == '{')
        {
            ++at;
            while (true)
            {
                spaces();
                if (at < end && *at == '}')
                {
                    ++at;
                    return true;
                }
                std::string ignored;
                if (!string(&ignored) || !take(':') || !skipValue(depth + 1))
                    return false;
                take(',');
            }
        }
        if (*at == '[')
        {
            ++at;
            while (true)
            {
                spaces();
                if (at < end && *at == ']')
                {
                    ++at;
                    return true;
                }
                if (!skipValue(depth + 1))
                    return false;
                take(',');
            }
        }
        while (at < end && *at != ',' && *at != '}' && *at != ']' && !isSpaceChar(*at))
            ++at;
        return true;
    }
};

//----------------------------------------------

struct Args
{
    std::string projectRoot;
    std::string singlePath;
    std::vector<std::string> paths;
    std::string language;
    std::string detail;
    std::string name;
    int maxPaths;

    Args()
        : maxPaths(kDefaultPaths) {}
};

void readArgs(const std::string &json, Args *args)
{
    JsonReader reader(json);
    if (!reader.take('{'))
        return;
    while (true)
    {
        reader.spaces();
        if (reader.peek('}'))
            break;
        std::string key;
        if (!reader.string(&key))
            break;
        if (!reader.take(':'))
            break;
        if (key == "project_root")      reader.string(&args->projectRoot);
        else if (key == "path")         reader.string(&args->singlePath);
        else if (key == "language")     reader.string(&args->language);
        else if (key == "detail")       reader.string(&args->detail);
        else if (key == "name")         reader.string(&args->name);
        else if (key == "max_paths")    reader.number(&args->maxPaths);
        else if (key == "paths")
        {
            if (reader.take('['))
            {
                while (true)
                {
                    if (reader.peek(']'))
                    {
                        reader.take(']');
                        break;
                    }
                    std::string one;
                    if (!reader.string(&one))
                        break;
                    if (!trimmed(one).empty())
                        args->paths.push_back(trimmed(one));
                    if (!reader.take(','))
                        continue;
                }
            }
            else
            {
                reader.skipValue(0);
            }
        }
        else
        {
            reader.skipValue(0);
        }
        if (!reader.take(','))
            break;
    }
}

//----------------------------------------------
// What a node type means in the outline.

enum Kind { KNone = 0, KNamespace, KType, KFunction, KField, KMacro };

struct KindRow
{
    const char *type;
    Kind        kind;
};

const KindRow kKindRows[] = {
    // namespaces, packages, modules, programs
    { "namespace_definition",      KNamespace },
    { "namespace_declaration",     KNamespace },
    { "module",                   KNamespace },
    { "module_declaration",        KNamespace },
    { "mod_item",                 KNamespace },
    { "package_declaration",       KNamespace },
    { "package_specification",     KNamespace },
    { "package_body",              KNamespace },
    { "program",                   KNamespace },
    { "program_declaration",       KNamespace },
    { "library_declaration",       KNamespace },
    { "declUnit",                 KNamespace },
    { "section",                   KNamespace },

    // types
    { "class_specifier",           KType },
    { "class_definition",          KType },
    { "class_declaration",         KType },
    { "class_type_declaration",    KType },
    { "abstract_class_declaration", KType },
    { "struct_specifier",          KType },
    { "struct_declaration",        KType },
    { "struct_definition",         KType },
    { "struct_item",               KType },
    { "union_specifier",           KType },
    { "union_item",                KType },
    { "enum_specifier",            KType },
    { "enum_declaration",          KType },
    { "enum_definition",           KType },
    { "enum_item",                 KType },
    { "interface_declaration",     KType },
    { "trait_declaration",         KType },
    { "trait_item",                KType },
    { "impl_item",                 KType },
    { "record_declaration",        KType },
    { "record_type_declaration",   KType },
    { "type_declaration",          KType },
    { "type_definition",           KType },
    { "type_item",                 KType },
    { "type_alias_declaration",    KType },
    { "typedef_declaration",       KType },
    { "alias_declaration",         KType },
    { "annotation_type_declaration", KType },
    { "delegate_declaration",      KType },
    { "derived_type_definition",   KType },
    { "declType",                  KType },
    { "declClass",                 KType },
    { "element",                   KType },
    { "atx_heading",               KType },
    { "setext_heading",            KType },

    // functions and methods
    { "function_definition",       KFunction },
    { "function_declaration",      KFunction },
    { "function_item",             KFunction },
    { "function_signature",        KFunction },
    { "function_signature_item",   KFunction },
    { "method_definition",         KFunction },
    { "method_declaration",        KFunction },
    { "method_signature",          KFunction },
    { "generator_function_declaration", KFunction },
    { "constructor_declaration",   KFunction },
    { "constructor_definition",    KFunction },
    { "destructor_declaration",    KFunction },
    { "destructor_definition",     KFunction },
    { "local_function_statement",  KFunction },
    { "subroutine",                KFunction },
    { "subroutine_declaration",    KFunction },
    { "procedure_declaration",     KFunction },
    { "subprogram_declaration",    KFunction },
    { "subprogram_body",           KFunction },
    { "function",                  KFunction },
    { "entry_declaration",         KFunction },
    { "declProc",                  KFunction },
    { "label",                     KFunction },

    // fields, variables, constants
    { "declaration",               KField },
    { "field_declaration",         KField },
    { "field_definition",          KField },
    { "property_declaration",      KField },
    { "property_definition",       KField },
    { "property_signature",        KField },
    { "public_field_definition",   KField },
    { "variable_declaration",      KField },
    { "variable_declarator",       KField },
    { "lexical_declaration",       KField },
    { "let_declaration",           KField },
    { "const_declaration",         KField },
    { "var_declaration",           KField },
    { "const_item",                KField },
    { "static_item",               KField },
    { "static_declaration",        KField },
    { "global_variable_definition", KField },
    { "object_declaration",        KField },
    { "pair",                      KField },
    { "declVar",                  KField },
    { "declConst",                KField },

    // macros
    { "preproc_def",               KMacro },
    { "preproc_function_def",      KMacro },
    { "macro_definition",          KMacro },
};

const int kKindCount = int(sizeof(kKindRows) / sizeof(kKindRows[0]));

Kind kindOf(const char *type)
{
    // A linear scan over 90 rows is cheaper than sorting here: the node type is
    // looked up only for nodes whose parent is a declaration list.
    if (!type)
        return KNone;
    for (int i = 0; i < kKindCount; ++i)
    {
        if (strcmp(kKindRows[i].type, type) == 0)
            return kKindRows[i].kind;
    }
    return KNone;
}

bool isContainer(Kind kind)
{
    return kind == KNamespace || kind == KType;
}

//----------------------------------------------
// Parsed trees kept between calls, keyed by path, size and mtime.

struct CacheEntry
{
    std::string      path;
    long long        mtime;
    long long        size;
    const TSLanguage *language;
    TSTree          *tree;
    unsigned long long stamp;
};

std::vector<CacheEntry> g_cache;
unsigned long long g_stamp = 0;
TSParser *g_parser = 0;

/** Returns a tree for the source. The caller must hold the cache lock. */
TSTree *acquireTree(const std::string &path, const std::string &source,
                    const TSLanguage *language, long long mtime, long long size,
                    std::string *error)
{
    ++g_stamp;
    for (size_t i = 0; i < g_cache.size(); ++i)
    {
        CacheEntry &entry = g_cache[i];
        if (entry.path == path && entry.language == language
            && entry.mtime == mtime && entry.size == size)
        {
            entry.stamp = g_stamp;
            return entry.tree;
        }
    }

    if (!g_parser)
        g_parser = ts_parser_new();
    if (!ts_parser_set_language(g_parser, language))
    {
        if (error)
            *error = "the grammar is not compatible with the tree-sitter runtime of the plugin";
        return 0;
    }
    TSTree *tree = ts_parser_parse_string(g_parser, 0, source.c_str(),
                                          (uint32_t)source.size());
    if (!tree)
    {
        if (error)
            *error = "the parser returned no tree";
        return 0;
    }

    // Replace an outdated tree of the same path.
    for (size_t i = 0; i < g_cache.size(); ++i)
    {
        if (g_cache[i].path == path && g_cache[i].language == language)
        {
            ts_tree_delete(g_cache[i].tree);
            g_cache[i].tree = tree;
            g_cache[i].mtime = mtime;
            g_cache[i].size = size;
            g_cache[i].stamp = g_stamp;
            return tree;
        }
    }

    if (int(g_cache.size()) >= kCacheSize)
    {
        size_t oldest = 0;
        for (size_t i = 1; i < g_cache.size(); ++i)
        {
            if (g_cache[i].stamp < g_cache[oldest].stamp)
                oldest = i;
        }
        ts_tree_delete(g_cache[oldest].tree);
        g_cache.erase(g_cache.begin() + long(oldest));
    }

    CacheEntry entry;
    entry.path = path;
    entry.mtime = mtime;
    entry.size = size;
    entry.language = language;
    entry.tree = tree;
    entry.stamp = g_stamp;
    g_cache.push_back(entry);
    return tree;
}

//----------------------------------------------
// Outline of one file.

struct Unit
{
    int         startLine;
    int         endLine;
    int         depth;
    bool        container;
    std::string heading;
    std::string name;
};

struct Source
{
    std::string          text;
    std::vector<size_t>  lineStart;

    void index()
    {
        lineStart.clear();
        lineStart.push_back(0);
        for (size_t i = 0; i < text.size(); ++i)
        {
            if (text[i] == '\n')
                lineStart.push_back(i + 1);
        }
    }

    int lineCount() const
    {
        return int(lineStart.size());
    }

    std::string lineText(int index) const
    {
        if (index < 0 || index >= int(lineStart.size()))
            return std::string();
        const size_t from = lineStart[index];
        size_t to = text.find('\n', from);
        if (to == std::string::npos)
            to = text.size();
        return text.substr(from, to - from);
    }
};

/** The declaration as written: the first line of the node and every following line
 *  of its signature, joined with a space and cut only at the opening brace (or at
 *  the end of a declaration). No line of the declaration is shortened. */
std::string headingOf(const Source &source, TSNode node)
{
    const int row = int(ts_node_start_point(node).row);
    const int lastRow = int(ts_node_end_point(node).row);
    // A "template <...>" line or an unfinished list may sit above the declaration.
    int startRow = row;
    for (int back = 1; back <= 2 && row - back >= 0; ++back)
    {
        const std::string prev = trimmed(source.lineText(row - back));
        if (prev.empty())
            break;
        const bool templateLine = prev.compare(0, 8, "template") == 0;
        const char last = prev[prev.size() - 1];
        const bool openEnd = (last == ',' || last == '(');
        if (!templateLine && !openEnd)
            break;
        startRow = row - back;
    }

    std::string heading;
    for (int index = startRow; index <= lastRow; ++index)
    {
        std::string line = trimmed(source.lineText(index));
        if (line.empty())
            continue;
        bool stop = false;
        size_t cut = std::string::npos;
        const size_t brace = line.find('{');
        const size_t semi = line.find(';');
        if (brace != std::string::npos)
            cut = brace;
        if (semi != std::string::npos && (cut == std::string::npos || semi < cut))
            cut = semi;
        if (cut != std::string::npos)
        {
            line = trimmed(line.substr(0, cut));
            stop = true;
        }
        else if (line.size() > 1 && line[line.size() - 1] == ':')
        {
            stop = true; // python: the header ends with a colon
        }
        // A heading never ends with its own separator.
        while (!line.empty() && (line[line.size() - 1] == ','
                                 || line[line.size() - 1] == '\\'))
        {
            line.erase(line.size() - 1);
            line = trimmed(line);
        }
        if (!line.empty())
        {
            if (!heading.empty())
                heading += " ";
            heading += line;
        }
        if (stop)
            break;
    }
    return trimmed(heading);
}

/** Text of a node, as written in the source. Never shortened. */
std::string nodeText(const Source &source, TSNode node)
{
    const uint32_t from = ts_node_start_byte(node);
    const uint32_t to = ts_node_end_byte(node);
    if (to <= from || to > source.text.size())
        return std::string();
    return source.text.substr(from, to - from);
}

/** Best-effort name of a declaration: the "name" field, otherwise the first
 *  identifier below the node. */
std::string nameOf(const Source &source, TSNode node, int level)
{
    if (level > 64)
        return std::string();
    TSNode named = ts_node_child_by_field_name(node, "name", 4);
    if (!ts_node_is_null(named))
    {
        const std::string text = nodeText(source, named);
        if (!text.empty())
            return trimmed(text);
    }
    const uint32_t count = ts_node_child_count(node);
    for (uint32_t i = 0; i < count; ++i)
    {
        const TSNode child = ts_node_child(node, i);
        if (ts_node_is_null(child))
            continue;
        const char *type = ts_node_type(child);
        if (!type)
            continue;
        if (strstr(type, "identifier") || strcmp(type, "word") == 0
            || strcmp(type, "name") == 0)
        {
            const std::string text = nodeText(source, child);
            if (!text.empty())
                return trimmed(text);
        }
        const std::string deeper = nameOf(source, child, level + 1);
        if (!deeper.empty())
            return deeper;
    }
    return std::string();
}

/** True when a node only wraps a class, struct, enum or namespace: in C and
 *  C++ a class definition is a "declaration" node with class_specifier inside. */
bool wrapsContainer(TSNode node)
{
    const uint32_t count = ts_node_named_child_count(node);
    for (uint32_t i = 0; i < count && i < 4; ++i)
    {
        const TSNode child = ts_node_named_child(node, i);
        if (ts_node_is_null(child))
            continue;
        if (isContainer(kindOf(ts_node_type(child))))
            return true;
    }
    return false;
}

void walk(const Source &source, TSNode node, int depth, bool full,
          std::vector<Unit> *units)
{
    const uint32_t count = ts_node_named_child_count(node);
    for (uint32_t i = 0; i < count; ++i)
    {
        const TSNode child = ts_node_named_child(node, i);
        if (ts_node_is_null(child))
            continue;
        const Kind kind = kindOf(ts_node_type(child));
        if (kind == KNone || (kind == KField && wrapsContainer(child)))
        {
            walk(source, child, depth, full, units);
            continue;
        }
        Unit unit;
        unit.startLine = int(ts_node_start_point(child).row) + 1;
        unit.endLine = int(ts_node_end_point(child).row) + 1;
        unit.depth = depth;
        unit.container = isContainer(kind);
        unit.heading = headingOf(source, child);
        unit.name = nameOf(source, child, 0);
        if (unit.heading.empty())
            unit.heading = unit.name;
        if (!unit.heading.empty())
            units->push_back(unit);
        if (full && unit.container)
            walk(source, child, depth + 1, full, units);
    }
}

//----------------------------------------------

std::string schemaForFile(const std::string &displayPath, const std::string &absolutePath,
                          const std::string &languageId, const TSLanguage *language,
                          bool full, const std::string &nameFilter, std::string *idText,
                          bool *anyOk)
{
    std::string out;
    out += "[[schema id=" + *idText + " path=" + displayPath + " language=" + languageId;

    FILE *file = fopen(absolutePath.c_str(), "rb");
    if (!file)
    {
        out += " lines=0-0 digest=none]]\n";
        out += "error: File not found: " + displayPath + "\n";
        out += "[[/schema]]\n";
        return out;
    }

    struct stat info;
    long long mtime = 0;
    long long size = 0;
    if (stat(absolutePath.c_str(), &info) == 0)
    {
        mtime = (long long)info.st_mtime;
        size = (long long)info.st_size;
    }

    std::string text;
    if (size > 0)
    {
        fseek(file, 0, SEEK_END);
        const long length = ftell(file);
        fseek(file, 0, SEEK_SET);
        if (length > 0)
        {
            text.resize(size_t(length));
            const size_t got = fread(&text[0], 1, size_t(length), file);
            text.resize(got);
        }
    }
    fclose(file);

    if (text.empty())
    {
        out += " lines=0-0 digest=none]]\n";
        out += std::string("error: the file is empty or unreadable") + ": " + displayPath + "\n";
        out += "[[/schema]]\n";
        return out;
    }

    Source source;
    source.text = text;
    source.index();

    cacheLock();
    std::string parseError;
    TSTree *tree = acquireTree(absolutePath, source.text, language, mtime, size, &parseError);
    std::vector<Unit> units;
    bool hasErrors = false;
    if (tree)
    {
        const TSNode root = ts_tree_root_node(tree);
        hasErrors = ts_node_has_error(root);
        walk(source, root, 0, full, &units);
    }
    cacheUnlock();

    if (!tree)
    {
        out += " lines=0-0 digest=none]]\n";
        out += "error: " + parseError + "\n";
        out += "[[/schema]]\n";
        return out;
    }

    out += " lines=1-" + num(source.lineCount())
           + " digest=" + digestOf(source.text) + "]]\n";

    // Only a real failure speaks: a file that gave no unit at all while the tree has
    // errors. (Qt macros make almost every C++ file carry errors without losing a unit.)
    if (units.empty() && hasErrors)
        out += "warning: tree-sitter reported syntax errors and found no unit in this file\n";

    // The name filter: only units whose name or heading contains it.
    std::vector<const Unit *> shown;
    for (size_t i = 0; i < units.size(); ++i)
    {
        const Unit &unit = units[i];
        if (!nameFilter.empty()
            && unit.name.find(nameFilter) == std::string::npos
            && unit.heading.find(nameFilter) == std::string::npos)
            continue;
        shown.push_back(&unit);
    }

    if (shown.empty())
    {
        const std::string note = units.empty()
            ? std::string("(no schema units found at detail=") + (full ? "full" : "top") + ")"
            : std::string("(nothing matches the name filter)");
        out += note + "\n";
        out += "[[/schema]]\n";
        *anyOk = true;
        return out;
    }

    // Range column width, so the headings line up.
    size_t rangeWidth = 0;
    for (size_t i = 0; i < shown.size(); ++i)
    {
        const std::string range = num(shown[i]->startLine) + "-" + num(shown[i]->endLine);
        if (range.size() > rangeWidth)
            rangeWidth = range.size();
    }

    for (size_t i = 0; i < shown.size(); ++i)
    {
        const Unit &unit = *shown[i];
        std::string range = num(unit.startLine) + "-" + num(unit.endLine);
        while (range.size() < rangeWidth)
            range = " " + range;
        std::string line;
        for (int d = 0; d < unit.depth; ++d)
            line += "  ";
        line += range + "  " + unit.heading;
        out += line + "\n";
    }

    out += "[[/schema]]\n";
    *anyOk = true;
    return out;
}

//----------------------------------------------

// Localization: the English text is the source string and the translation comes
// from <plugin directory>/strings/<language>/treesitter.txt (plugintranslate.h,
// the same format as the other plugins in plugins/).
static uniqueplugin::Catalogue gCatalogue;
static std::string gLibraryTitle;
static std::string gToolTitle;
static std::string gDescription;
static std::string gSchemaJson;
static bool        gStringsBuilt = false;

const char *kFileSchemaDescription =
    "Outlines a source file with tree-sitter: namespaces, classes, structs and their "
    "methods and fields, functions, macros, each with its line range. "
    "Pass language (a parser id, required) and path, or paths for several files "
    "(max {{file_schema.filesMax}} per call). The language is never guessed from the "
    "extension: id as cpp, c, python, javascript, typescript, csharp, java, go, rust, "
    "bash, json, xml, markdown, pascal, php, r, fortran, assembly, ada. "
    "A wrong or missing language lists the supported ones. "
    "detail=full (default) shows classes with their methods and fields; detail=top "
    "shows top-level units only. name is an optional substring filter. "
    "The reply is a list of lines like \"2892-3005  class TerminalAgentTool : public AgentTool\", "
    "nested with two spaces per level, inside [[schema id=scN ...]] ... [[/schema]]. "
    "The outline is always complete: every unit of the file is listed with its full "
    "declaration as written in the source, multi-line signatures joined with a space, "
    "never shortened and never cut by a size limit; a file of any size is parsed whole. "
    "When a file yields no unit at all and the parse reports syntax errors, one warning "
    "line inside the block says so. "
    "Relative paths resolve against the project root; files outside the project are not read. ";

const char *kFileSchemaSchema =
    "{\"type\":\"object\",\"properties\":{"
    "\"path\":{\"type\":\"string\",\"description\":\"One project-relative file to outline. Use paths for several files.\"},"
    "\"paths\":{\"type\":\"array\",\"items\":{\"type\":\"string\"},\"description\":\"Project-relative files to outline in one call (max {{file_schema.filesMax}}). Prefer this over many separate calls.\"},"
    "\"language\":{\"type\":\"string\",\"description\":\"Parser id, required: cpp, c, python, javascript, typescript, csharp, java, go, rust, bash, json, xml, markdown, pascal, php, r, fortran, assembly, ada.\"},"
    "\"detail\":{\"type\":\"string\",\"enum\":[\"top\",\"full\"],\"description\":\"full (default): classes with their methods and fields. top: top-level units only.\"},"
    "\"name\":{\"type\":\"string\",\"description\":\"Optional substring filter by unit name.\"}"
    "},\"required\":[\"language\"]}";

/** Title, description and schema for the language the catalogue holds. */
static void rebuildStrings()
{
    gLibraryTitle = gCatalogue.translate("Code schema (tree-sitter)");
    gToolTitle = gCatalogue.translate("Code schema");
    gDescription = gCatalogue.translate(kFileSchemaDescription);
    gSchemaJson = uniqueplugin::translateSchema(gCatalogue, kFileSchemaSchema);
    gStringsBuilt = true;
}

//----------------------------------------------

int invokeFileSchema(const char *argumentsJson, char *output, int outputCapacity, int *ok)
{
    if (ok)
        *ok = 0;
    const std::string json = argumentsJson ? argumentsJson : "";

    auto deliver = [&](const std::string &text) -> int
    {
        if (outputCapacity <= int(text.size()))
            return int(text.size()) + 1;
        memcpy(output, text.c_str(), text.size() + 1);
        return 0;
    };

    Args args;
    readArgs(json, &args);

    const std::string languageId = trimmed(args.language);
    const TSLanguage *language = languageId.empty() ? 0 : tsLanguageById(languageId.c_str());
    if (!language)
    {
        const std::string text =
            (languageId.empty() ? std::string("language is required") : "unknown language: " + languageId)
            + "; supported: " + tsLanguageIdList() + ".";
        deliver(text);
        return 0;
    }

    std::vector<std::string> requested;
    const std::string one = trimmed(args.singlePath);
    if (!one.empty())
        requested.push_back(one);
    for (size_t i = 0; i < args.paths.size(); ++i)
    {
        if (args.paths[i] != one || one.empty())
            requested.push_back(args.paths[i]);
    }
    if (requested.empty())
    {
        deliver("path or paths is required: give one or more project-relative files.");
        return 0;
    }
    int maxPaths = args.maxPaths > 0 ? args.maxPaths : kDefaultPaths;
    if (int(requested.size()) > maxPaths)
    {
        deliver("Too many paths (" + num(int(requested.size())) + "); max " + num(maxPaths)
                + " per file_schema call.");
        return 0;
    }

    const std::string root = normalizedPath(args.projectRoot);
    const bool full = trimmed(args.detail) != "top";

    std::string out;
    bool anyOk = false;
    for (size_t i = 0; i < requested.size(); ++i)
    {
        const std::string given = requested[i];
        std::string absolute = given;
        bool absoluteGiven = (given.size() > 1 && given[1] == ':')
                             || (!given.empty() && (given[0] == '/' || given[0] == '\\'));
        if (!absoluteGiven)
            absolute = root + "/" + given;
        absolute = normalizedPath(absolute);

        std::string idText = "sc" + num(int(i) + 1);
        if (root.empty())
        {
            out += "[[schema id=" + idText + " path=" + normalizedPath(given)
                   + " language=" + languageId + " lines=0-0 digest=none]]\n";
            out += "error: project_root is missing in the arguments\n[[/schema]]\n";
            continue;
        }
        if (!pathInside(root, absolute))
        {
            out += "[[schema id=" + idText + " path=" + normalizedPath(given)
                   + " language=" + languageId + " lines=0-0 digest=none]]\n";
            out += "error: the file is outside the project: " + normalizedPath(given)
                   + "\n[[/schema]]\n";
            continue;
        }
        std::string display = normalizedPath(given);
        if (absolute.size() > root.size() + 1)
            display = absolute.substr(root.size() + 1);

        out += schemaForFile(display, absolute, languageId, language, full, args.name,
                             &idText, &anyOk);
    }

    deliver(out);
    if (ok)
        *ok = anyOk ? 1 : 0;
    return 0;
}

} // namespace

//----------------------------------------------
// The ABI of a tool plugin (src/toolplugin.h).

TS_EXPORT int unique_plugin_abi(void)
{
    return UNIQUE_TOOL_PLUGIN_ABI;
}

TS_EXPORT const char *unique_plugin_id(void)
{
    return "treesitter";
}

TS_EXPORT const char *unique_plugin_title(void)
{
    if (!gStringsBuilt)
        rebuildStrings();
    return gLibraryTitle.c_str();
}

TS_EXPORT int unique_plugin_tool_count(void)
{
    return 1;
}

TS_EXPORT int unique_plugin_tool(int index, UniqueToolSpec *spec)
{
    if (!spec || index != 0)
        return 0;
    if (!gStringsBuilt)
        rebuildStrings();
    spec->id = "file_schema";
    spec->title = gToolTitle.c_str();
    spec->description = gDescription.c_str();
    spec->schemaJson = gSchemaJson.c_str();
    spec->invoke = invokeFileSchema;
    return 1;
}

/**
 * Localizes the plugin strings. The catalogue is
 * <plugin directory>/strings/<language>/treesitter.txt (src/toolplugin.h);
 * a language without that file keeps the English source strings.
 */
TS_EXPORT void unique_plugin_set_language(const char *language)
{
    gCatalogue.load(uniqueplugin::moduleDirectory((const void *)&unique_plugin_abi),
                    language ? language : "", "treesitter");
    rebuildStrings();
}

TS_EXPORT int unique_plugin_invoke(const char *argumentsJson, char *output,
                                   int outputCapacity, int *ok)
{
    return invokeFileSchema(argumentsJson, output, outputCapacity, ok);
}

//----------------------------------------------

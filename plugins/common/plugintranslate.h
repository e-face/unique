#ifndef PLUGINTRANSLATE_H
#define PLUGINTRANSLATE_H

//----------------------------------------------
// Translation catalogue of a tool plugin, shared by every library in plugins/.
//
// The format is plain UTF-8 text: <plugin directory>/strings/<language>/<id>.txt
// (for example bin/plugins/strings/ru/cad.txt). One line per string:
//
//     English source<TAB>translation
//
// Empty lines and lines that start with '#' are ignored, spaces around both
// columns are trimmed. A string that is missing from the file stays English.
//
// The header is header-only and uses the C++ standard library only: the
// manifold plugin is built with GCC 13 and cannot link Qt.
//----------------------------------------------

#include <map>
#include <string>
#include <vector>
#include <stdio.h>

#if defined(_WIN32)
#  include <windows.h>
#else
#  include <dlfcn.h>
#endif

namespace uniqueplugin {

//----------------------------------------------

/** Trims spaces and tabs around a string. */
inline std::string trimmed(const std::string &text)
{
    size_t from = 0;
    size_t to = text.size();
    while (from < to && (text[from] == ' ' || text[from] == '\t'
                         || text[from] == '\r' || text[from] == '\n'))
        ++from;
    while (to > from && (text[to - 1] == ' ' || text[to - 1] == '\t'
                         || text[to - 1] == '\r' || text[to - 1] == '\n'))
        --to;
    return text.substr(from, to - from);
}

/** Lowercases an ASCII language code. */
inline std::string normalizeLanguage(const std::string &code)
{
    std::string out = trimmed(code);
    for (size_t i = 0; i < out.size(); ++i)
        if (out[i] >= 'A' && out[i] <= 'Z')
            out[i] = char(out[i] - 'A' + 'a');
    return out;
}

/**
 * @brief Directory of the loaded library.
 *
 * Pass the address of any function of the plugin, for example
 * (const void *)&unique_plugin_id; the catalogue is then looked up next to the
 * shared library, in <directory>/strings/<language>/<id>.txt.
 */
inline std::string moduleDirectory(const void *anchor)
{
#if defined(_WIN32)
    HMODULE module = 0;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
                            | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            (LPCWSTR)anchor, &module))
        return std::string();
    wchar_t buffer[4096];
    const DWORD length = GetModuleFileNameW(module, buffer, 4096);
    if (length == 0 || length >= 4096)
        return std::string();
    std::string out;
    for (DWORD i = 0; i < length; ++i)
    {
        const wchar_t c = buffer[i];
        if (c == L'\\')
            out += '/';
        else if (c < 128)
            out += char(c);
        else
            out += '?';
    }
    const size_t cut = out.find_last_of('/');
    return cut == std::string::npos ? std::string() : out.substr(0, cut);
#elif defined(__unix__) || defined(__APPLE__)
    Dl_info info;
    if (dladdr(anchor, &info) == 0 || !info.dli_fname)
        return std::string();
    const std::string file(info.dli_fname);
    const size_t cut = file.find_last_of('/');
    return cut == std::string::npos ? std::string() : file.substr(0, cut);
#else
    (void)anchor;
    return std::string();
#endif
}

//----------------------------------------------

/**
 * @brief Translations of one plugin library for one language.
 *
 * load() once per language change; translate() returns the English source when
 * the catalogue has no line for it.
 */
class Catalogue
{
public:
    /**
     * @brief Reads <directory>/strings/<language>/<id>.txt.
     * @return false when there is no such file (the catalogue stays empty and
     *         every string is English).
     */
    bool load(const std::string &directory, const std::string &language,
              const std::string &id)
    {
        clear();
        const std::string code = normalizeLanguage(language);
        if (code.empty() || code == "en" || directory.empty() || id.empty())
            return false;
        const std::string file = directory + "/strings/" + code + "/" + id + ".txt";
        FILE *handle = fopen(file.c_str(), "rb");
        if (!handle)
            return false;
        std::string text;
        char buffer[8192];
        size_t got;
        while ((got = fread(buffer, 1, sizeof(buffer), handle)) > 0)
            text.append(buffer, got);
        fclose(handle);

        size_t pos = 0;
        while (pos <= text.size())
        {
            size_t end = text.find('\n', pos);
            if (end == std::string::npos)
                end = text.size();
            const std::string line = trimmed(text.substr(pos, end - pos));
            pos = end + 1;
            if (line.empty() || line[0] == '#')
                continue;
            const size_t tab = line.find('\t');
            if (tab == std::string::npos)
                continue;
            const std::string source = trimmed(line.substr(0, tab));
            const std::string target = trimmed(line.substr(tab + 1));
            if (source.empty() || target.empty())
                continue;
            _texts[source] = target;
        }
        return !_texts.empty();
    }

    void clear()
    {
        _texts.clear();
    }

    bool loaded() const
    {
        return !_texts.empty();
    }

    size_t size() const
    {
        return _texts.size();
    }

    /** Translation of an English source string; the source when missing. */
    std::string translate(const std::string &english) const
    {
        if (_texts.empty())
            return english;
        std::map<std::string, std::string>::const_iterator found =
            _texts.find(trimmed(english));
        return found == _texts.end() ? english : found->second;
    }

    std::string translate(const char *english) const
    {
        return translate(std::string(english ? english : ""));
    }

private:
    std::map<std::string, std::string> _texts;
};

//----------------------------------------------

/** Escapes a string for a JSON value. */
inline std::string jsonEscaped(const std::string &text)
{
    std::string out;
    out.reserve(text.size() + 8);
    for (size_t i = 0; i < text.size(); ++i)
    {
        const unsigned char c = (unsigned char)text[i];
        if (c == '"' || c == '\\')
        {
            out += '\\';
            out += char(c);
        }
        else if (c == '\n')
        {
            out += "\\n";
        }
        else if (c == '\r')
        {
            out += "\\r";
        }
        else if (c == '\t')
        {
            out += "\\t";
        }
        else if (c < 0x20)
        {
            continue;
        }
        else
        {
            out += char(c);
        }
    }
    return out;
}

/**
 * @brief Translates every "description" value of a JSON schema.
 *
 * The plugin keeps its schema in English and the parameter descriptions are
 * lines of the same catalogue, so a language change needs no second schema.
 */
inline std::string translateSchema(const Catalogue &catalogue, const char *schemaJson)
{
    const std::string source(schemaJson ? schemaJson : "");
    if (!catalogue.loaded())
        return source;
    const std::string key("\"description\":\"");
    std::string out;
    out.reserve(source.size() + 64);
    size_t pos = 0;
    while (pos < source.size())
    {
        const size_t hit = source.find(key, pos);
        if (hit == std::string::npos)
        {
            out += source.substr(pos);
            break;
        }
        const size_t valueStart = hit + key.size();
        size_t valueEnd = valueStart;
        while (valueEnd < source.size() && source[valueEnd] != '"')
        {
            if (source[valueEnd] == '\\' && valueEnd + 1 < source.size())
                valueEnd += 2;
            else
                valueEnd += 1;
        }
        out += source.substr(pos, valueStart - pos);
        out += jsonEscaped(catalogue.translate(source.substr(valueStart, valueEnd - valueStart)));
        out += '"';
        pos = valueEnd < source.size() ? valueEnd + 1 : valueEnd;
    }
    return out;
}

//----------------------------------------------

} // namespace uniqueplugin

#endif // PLUGINTRANSLATE_H

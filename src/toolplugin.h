#ifndef TOOLPLUGIN_H
#define TOOLPLUGIN_H

/**
 * @brief C ABI for a tool library loaded from plugins/ next to the program.
 *
 * The file is a shared library (.dll, .so, or .dylib). It does not link Unique.
 * Export the functions below with extern "C" and the platform default calling
 * convention. Strings are UTF-8 and must stay valid while the library is loaded.
 * unique_plugin_invoke may run on a worker thread and must not touch UI.
 *
 * Place the library in <program>/plugins. Libraries without unique_plugin_abi
 * are ignored.
 */

#define UNIQUE_TOOL_PLUGIN_ABI 1

typedef int (*UniqueToolInvokeFn)(const char *argumentsJson,
                                  char *output,
                                  int outputCapacity,
                                  int *ok);

typedef void (*UniqueToolSetLanguageFn)(const char *language);

struct UniqueToolSpec
{
    const char         *id;
    const char         *title;
    const char         *description;
    const char         *schemaJson;
    UniqueToolInvokeFn  invoke;
};

/*
 * int unique_plugin_abi(void);                         // UNIQUE_TOOL_PLUGIN_ABI
 * const char *unique_plugin_id(void);                  // stable library id
 * const char *unique_plugin_title(void);               // title shown in the UI
 * int unique_plugin_tool_count(void);
 * int unique_plugin_tool(int index, UniqueToolSpec *spec); // 1 on success
 *
 * unique_plugin_invoke writes a NUL-terminated UTF-8 string into output.
 * Return 0 and set *ok to 1 or 0. Return a positive value when outputCapacity
 * is too small. Return a negative value on failure.
 *
 * When the arguments are a JSON object, the host sets "project_root" to the
 * open project directory and overwrites a value sent by the model. Relative
 * file paths should resolve against that directory.
 *
 * The host also adds the numeric limits of a plugin tool, because a plugin
 * does not link Unique and cannot read config/tool_limits.ini itself:
 *   "max_paths" - how many files one call may carry  ([file_schema] filesMax)
 * The host overwrites it as well. A plugin must treat a missing value as its
 * own default. A tool reply is never shortened by the host: the plugin
 * returns the whole result.
 *
 * A description and a schema are plain UTF-8 text taken once when the library
 * is loaded. To keep a number in that text equal to the limit, a plugin writes
 * the marker {{section.key}} (for example {{file_schema.filesMax}}) and the
 * host replaces it with the current value (src/toolcatalog.cpp,
 * applyLimitMarkers).
 *
 * Localization belongs to the plugin. Unique does not translate a plugin
 * string: the library title, the tool titles, the descriptions and the schema
 * JSON are shown in the tool list and sent to the model exactly as the plugin
 * returns them (only the {{section.key}} markers are filled in).
 *
 * void unique_plugin_set_language(const char *language);   // optional
 *
 * The plugin localizes its own strings and loads its own catalogue from
 * <plugin directory>/strings/<language>/<library id>.txt, that is
 * <program>/plugins/strings/ru/treesitter.txt. The catalogue is ordinary UTF-8
 * text, one "English source<TAB>translation" per line, the same for every
 * plugin (plugins/common/plugintranslate.h). When there is no file for the
 * requested language (or the code is empty, or the library has no such file)
 * the plugin keeps its English source strings. The code is UTF-8: "ru", "zh",
 * "en".
 *
 * Unique calls the function once right after the library is loaded and again
 * every time the interface language changes, for every loaded library. After
 * the call Unique reads unique_plugin_title, unique_plugin_tool_count and
 * unique_plugin_tool again, so the pointers must show the new strings at once
 * and stay valid until the next call. A library that does not export this
 * function keeps its English strings and works as before: the ABI version
 * stays 1 and the function is optional.
 */

#endif // TOOLPLUGIN_H

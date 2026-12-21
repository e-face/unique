# Unique tool plugin: file_schema (tree-sitter)
#
# A shared library that carries the tree-sitter runtime and every grammar.
# It does NOT link Unique and is built on its own:
#
#   tools\build-treesitter-plugin.cmd   Windows, MinGW 5.3 (Qt 5.9.9)
#   tools/build-treesitter-plugin.sh    Linux, gcc/g++
#
# The sources of the tree-sitter runtime and of the grammars are NOT tracked by
# git (3rdparty/tree-sitter/ is ignored). How to fetch them is written in
# plugins/treesitter/README.md - a clean clone of the repository cannot build
# the plugin until that folder is filled.
#
# The result is bin/plugins/treesitter.dll (Windows) or libtreesitter.so (Linux).
# A new language = clone its grammar, add a wrapper in grammars/ and a row in
# languages.cpp, then rebuild only this plugin.

TEMPLATE = lib
CONFIG  += plugin
CONFIG  -= qt app_bundle

TARGET  = treesitter
DESTDIR = $$PWD/../../bin/plugins
# The Linux distribution of Unique is assembled from bin-ubuntu (pack-deb.sh
# copies bin-ubuntu/plugins), so the shared object lands there.
unix: DESTDIR = $$PWD/../../bin-ubuntu/plugins
OBJECTS_DIR = $$OUT_PWD/obj

TS_ROOT = $$PWD/../..
TS_LIB  = $$TS_ROOT/3rdparty/tree-sitter/runtime/lib

INCLUDEPATH += $$PWD $$PWD/../common $$TS_LIB/include $$TS_LIB/src $$TS_ROOT/src
# The php scanner includes "tree_sitter/array.h", which ships with the grammar
# rather than with the runtime.
INCLUDEPATH += $$TS_ROOT/3rdparty/tree-sitter/grammars/php/php/src

# The grammars are huge generated C files (the C++ and Fortran ones are 25-35
# MB of tables): -O1 keeps the compile time of one file within a minute.
unix|win32-g++ {
    QMAKE_CFLAGS_RELEASE   = -O1 -std=gnu11
    QMAKE_CXXFLAGS_RELEASE = -O1 -std=gnu++11
    QMAKE_CFLAGS_DEBUG     = -O0 -std=gnu11
    QMAKE_CXXFLAGS_DEBUG   = -O0 -std=gnu++11
}
win32:contains(QMAKE_CC, cl) {
    # The 64-bit MSI builds its own copy of the plugin with MSVC
    # (tools\build-win64.ps1). The custom mkspec tools\mkspec-win64 does not
    # match the win32-msvc* scope, so the compiler variable is checked instead.
    # The generated tree-sitter parsers need C11 designated initializers and
    # _Static_assert; the shared CRT (/MD) matches Unique.exe.
    QMAKE_CFLAGS_RELEASE   = /O1 /MD /std:c11 /D_CRT_SECURE_NO_WARNINGS
    QMAKE_CXXFLAGS_RELEASE = /O1 /MD /std:c++14 /utf-8
}
unix: QMAKE_CXXFLAGS += -fvisibility=hidden

HEADERS += languages.h \
           $$TS_ROOT/src/toolplugin.h

SOURCES += plugin.cpp \
           languages.cpp

# The tree-sitter runtime. lib.c is a unity source: it includes the other .c
# files (alloc, parser, subtree, query, ...), so it is compiled alone.
SOURCES += $$TS_LIB/src/lib.c

# One wrapper per grammar source; the wrappers are tracked, the grammar
# sources themselves live in 3rdparty/tree-sitter/grammars.
SOURCES += $$files($$PWD/grammars/*.c)
SOURCES += $$files($$PWD/grammars/*.cpp)

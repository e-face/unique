#!/bin/bash
# Builds the file_schema plugin (tree-sitter) into bin-ubuntu/plugins/libtreesitter.so.
# Toolchain: Qt 5.15 qmake + gcc/g++ (the same as build-linux-dist.sh).
# The tree-sitter runtime and the grammars are not tracked by git:
# 3rdparty/tree-sitter must be filled as written in plugins/treesitter/README.md.
set -e

ROOT="$(cd "$(dirname "$0")/.." && pwd)"

if [ ! -f "$ROOT/3rdparty/tree-sitter/runtime/lib/src/parser.c" ]; then
    echo "tree-sitter runtime is missing: see plugins/treesitter/README.md" >&2
    exit 1
fi
if [ ! -f "$ROOT/3rdparty/tree-sitter/grammars/cpp/src/parser.c" ]; then
    echo "tree-sitter grammars are missing: see plugins/treesitter/README.md" >&2
    exit 1
fi

# A separate build directory: build/plugins-treesitter holds the MinGW objects
# of the Windows plugin, and reusing them on Linux would make make skip every
# compile and fail at link time.
mkdir -p "$ROOT/build/plugins-treesitter-linux" "$ROOT/bin-ubuntu/plugins"
cd "$ROOT/build/plugins-treesitter-linux"
qmake "$ROOT/plugins/treesitter/treesitter.pro" -o Makefile
make -j4

# Translations: plain UTF-8 text, the plugin loads it itself
# (plugins/common/plugintranslate.h). No lrelease, no .qm.
for LANG in ru zh; do
    mkdir -p "$ROOT/bin-ubuntu/plugins/strings/$LANG"
    cp "$ROOT/plugins/strings/$LANG/treesitter.txt" "$ROOT/bin-ubuntu/plugins/strings/$LANG/treesitter.txt"
done

echo "BUILD OK"
ls -l "$ROOT/bin-ubuntu/plugins"

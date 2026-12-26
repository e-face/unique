#!/bin/sh
# Builds the Linux packages of Unique from the Linux build.
# Usage: tools/build-linux-dist.sh [--rebuild] [path-to-Unique-binary]
#   --rebuild  rebuild the file_schema plugin from scratch (make -B);
#              the default run only rebuilds it when sources are newer.
# Produces, in dist/:
#   unique_<version>_ubuntu_amd64.deb
#   unique_<version>_debian_amd64.deb
#   unique-<version>-1.x86_64.rpm
#
# The binary is the one the Linux build writes to bin-ubuntu/Unique; the same
# file serves all three distributions (Qt is taken from the distribution).
# The packing itself lives in installer/pack-deb.sh and installer/pack-rpm.sh,
# so the deb and the rpm share one stage and one set of rules.
set -e

REPO=/mnt/d/PROJECTS/github/unique
REBUILD=0
if [ "${1:-}" = "--rebuild" ]; then
    REBUILD=1
    shift
fi
BINARY=${1:-$REPO/bin-ubuntu/Unique}

if [ ! -x "$BINARY" ]; then
    echo "Binary not found: $BINARY" >&2
    exit 1
fi
if [ -z "$(sed -n 's/.*UNIQUE_APP_VERSION "\(.*\)".*/\1/p' "$REPO/src/appversion.h" | head -1)" ]; then
    echo "Cannot read the version from src/appversion.h" >&2
    exit 1
fi

# The file_schema tool lives in the tree-sitter plugin (plugins/treesitter).
# pack-deb.sh copies bin-ubuntu/plugins and refuses a stage without the plugin,
# so build the Linux shared object when it is missing or older than its sources.
TS_PLUGIN="$REPO/bin-ubuntu/plugins/libtreesitter.so"
if [ "$REBUILD" = "1" ]; then
    echo "Rebuilding the file_schema plugin for Linux"
    bash "$REPO/tools/build-treesitter-plugin.sh" --rebuild
elif [ ! -f "$TS_PLUGIN" ] || [ -n "$(find "$REPO/plugins/treesitter" -type f -newer "$TS_PLUGIN" | head -1)" ]; then
    echo "Building the file_schema plugin for Linux"
    bash "$REPO/tools/build-treesitter-plugin.sh"
fi

bash "$REPO/installer/pack-deb.sh" all "$BINARY"
bash "$REPO/installer/pack-rpm.sh" "$BINARY"

#!/bin/bash
# Packages Unique for Ubuntu and/or Debian from the Linux build.
# Usage: installer/pack-deb.sh [ubuntu|debian|all] [path-to-Unique-binary]
#
# The stage is left in /home/user/pkg: installer/pack-rpm.sh takes the rpm from
# the same files, so the deb is packed first.
# Settings, MCP servers and model profiles belong to the user: they are written
# on first launch and never go into a package.
set -e

ROOT=/mnt/d/PROJECTS/github/unique
DIST="$ROOT/dist"
STAGE=/home/user/pkg
FLAVOUR=${1:-all}
BINARY=${2:-$ROOT/bin-ubuntu/Unique}

VERSION=$(sed -n 's/.*UNIQUE_APP_VERSION "\(.*\)".*/\1/p' "$ROOT/src/appversion.h" | head -1)

if [ ! -x "$BINARY" ]; then
    echo "Binary not found: $BINARY" >&2
    exit 1
fi
if [ -z "$VERSION" ]; then
    echo "Cannot read the version from src/appversion.h" >&2
    exit 1
fi

rm -rf "$STAGE"
mkdir -p "$STAGE/opt/unique" "$STAGE/usr/bin" "$STAGE/usr/share/applications" "$STAGE/DEBIAN"

install -m 0755 "$BINARY" "$STAGE/opt/unique/Unique"

# Texts and themes: the same files the Windows distribution carries.
cp -a "$ROOT/assets/defaults" "$STAGE/opt/unique/config"
rm -f "$STAGE/opt/unique/config/settings.ini" "$STAGE/opt/unique/config/mcp.ini"
rm -rf "$STAGE/opt/unique/config/ai"

# Speech recognition: the model is data, the library is the Linux shared object.
if [ -d "$ROOT/bin/models/vosk" ]; then
    mkdir -p "$STAGE/opt/unique/models"
    cp -a "$ROOT/bin/models/vosk" "$STAGE/opt/unique/models/"
else
    echo "warning: no speech model in bin/models/vosk" >&2
fi
if [ -d "$ROOT/bin-ubuntu/vosk" ]; then
    cp -a "$ROOT/bin-ubuntu/vosk" "$STAGE/opt/unique/"
else
    echo "warning: no libvosk.so in bin-ubuntu/vosk" >&2
fi

# The tool plugins are architecture specific shared objects built into
# bin-ubuntu/plugins (CAD, tree-sitter). The text catalogues are plain UTF-8
# files of the source tree and go into every package: otherwise a plugin falls
# back to English.
if [ -d "$ROOT/bin-ubuntu/plugins" ]; then
    cp -a "$ROOT/bin-ubuntu/plugins" "$STAGE/opt/unique/"
else
    mkdir -p "$STAGE/opt/unique/plugins"
fi
if [ -d "$ROOT/plugins/strings" ]; then
    mkdir -p "$STAGE/opt/unique/plugins/strings"
    cp -a "$ROOT/plugins/strings/." "$STAGE/opt/unique/plugins/strings/"
fi
# file_schema is the tool of the tree-sitter plugin. Without the shared object
# the tool silently disappears from the model tool list, so a package without
# the plugin is not built.
if [ ! -f "$STAGE/opt/unique/plugins/libtreesitter.so" ]; then
    echo "Ошибка: в поставке нет плагина file_schema: $STAGE/opt/unique/plugins/libtreesitter.so. Запустите tools/build-treesitter-plugin.sh перед упаковкой." >&2
    exit 1
fi
for LANG in ru zh; do
    if [ ! -f "$STAGE/opt/unique/plugins/strings/$LANG/treesitter.txt" ]; then
        echo "Ошибка: в поставке нет переводов плагина file_schema: $STAGE/opt/unique/plugins/strings/$LANG/treesitter.txt" >&2
        exit 1
    fi
done
if [ -f "$ROOT/bin/cad/cad_runner.py" ]; then
    mkdir -p "$STAGE/opt/unique/cad"
    cp -a "$ROOT/bin/cad/." "$STAGE/opt/unique/cad/"
fi

# The llama.cpp server runs the local models. It is not kept in git:
# tools/fetch-llama.sh puts it into 3rdparty/llama/ubuntu-x64. A package without
# the server would silently lose every local model, so stop right here.
LLAMA_DIR="$ROOT/3rdparty/llama/ubuntu-x64"
if [ ! -x "$LLAMA_DIR/llama-server" ]; then
    echo "Ошибка: нет сервера llama.cpp: $LLAMA_DIR/llama-server. Запустите tools/fetch-llama.sh перед упаковкой." >&2
    exit 1
fi
mkdir -p "$STAGE/opt/unique/llm"
cp -a "$LLAMA_DIR/." "$STAGE/opt/unique/llm/"
rm -f "$STAGE/opt/unique/llm/.gitkeep"

# The agent-desktop MCP server (desktop automation over MCP) is not kept in git:
# tools/fetch-agent-desktop.sh puts it into 3rdparty/agent-desktop/ubuntu-x64. The
# CLI looks for its helper in its own folder, so the whole folder is copied; the
# package loses the server and its licence if the folder is split up.
DESKTOP_DIR="$ROOT/3rdparty/agent-desktop/ubuntu-x64"
if [ ! -f "$DESKTOP_DIR/agent-desktop" ]; then
    echo "Ошибка: нет сервера agent-desktop: $DESKTOP_DIR/agent-desktop. Запустите tools/fetch-agent-desktop.sh перед упаковкой." >&2
    exit 1
fi
mkdir -p "$STAGE/opt/unique/agent-desktop"
cp -a "$DESKTOP_DIR/." "$STAGE/opt/unique/agent-desktop/"
rm -f "$STAGE/opt/unique/agent-desktop/.gitkeep"

rm -f "$STAGE/opt/unique/config/settings.ini" "$STAGE/opt/unique/config/mcp.ini"
rm -rf "$STAGE/opt/unique/config/ai"
find "$STAGE" -name "*.prev" -delete

if [ -f "$ROOT/icon/unique.png" ]; then
    mkdir -p "$STAGE/usr/share/icons/hicolor/256x256/apps"
    cp "$ROOT/icon/unique.png" "$STAGE/usr/share/icons/hicolor/256x256/apps/unique.png"
fi

mkdir -p "$STAGE/usr/share/doc/unique"
if [ -f "$ROOT/LICENSE" ]; then
    cp "$ROOT/LICENSE" "$STAGE/usr/share/doc/unique/copyright"
fi

printf '#!/bin/sh\nexec /opt/unique/Unique "$@"\n' > "$STAGE/usr/bin/unique"
chmod 0755 "$STAGE/usr/bin/unique"

cat > "$STAGE/usr/share/applications/unique.desktop" <<'DESKTOP'
[Desktop Entry]
Type=Application
Name=Unique
GenericName=AI workspaces
Comment=Workspace for AI agents
Exec=unique
Icon=unique
Terminal=false
Categories=Development;
DESKTOP
chmod 0644 "$STAGE/usr/share/applications/unique.desktop"

cat > "$STAGE/DEBIAN/postinst" <<'POSTINST'
#!/bin/sh
set -e
# Settings, MCP servers and model profiles are written next to the program.
# Give that directory to the user who installed the package.
TARGET_USER="${SUDO_USER:-}"
if [ -z "$TARGET_USER" ] || [ "$TARGET_USER" = root ]; then
    if [ -n "${PKEXEC_UID:-}" ]; then
        TARGET_USER=$(getent passwd "$PKEXEC_UID" | cut -d: -f1)
    fi
fi
if [ -z "$TARGET_USER" ] || [ "$TARGET_USER" = root ]; then
    TARGET_USER=$(logname 2>/dev/null || true)
fi
if [ -n "$TARGET_USER" ] && [ "$TARGET_USER" != root ] && id "$TARGET_USER" >/dev/null 2>&1; then
    chown -R "$TARGET_USER:$TARGET_USER" /opt/unique/config
fi
exit 0
POSTINST
chmod 0755 "$STAGE/DEBIAN/postinst"
chmod -R u+rwX "$STAGE"

SIZE=$(du -sk "$STAGE" | cut -f1)

write_control() {
    flavour="$1"
    if [ "$flavour" = ubuntu ]; then
        core="libqt5core5t64 (>= 5.15.1)"
        gui="libqt5gui5t64 (>= 5.14.1) | libqt5gui5-gles (>= 5.14.1)"
        net="libqt5network5t64 (>= 5.14.1)"
        widgets="libqt5widgets5t64 (>= 5.14.1)"
        ws="libqt5websockets5 (>= 5.15.1)"
        note="Qt libraries come from Ubuntu."
    else
        core="libqt5core5a (>= 5.15.1)"
        gui="libqt5gui5 (>= 5.14.1) | libqt5gui5-gles (>= 5.14.1)"
        net="libqt5network5 (>= 5.14.1)"
        widgets="libqt5widgets5 (>= 5.14.1)"
        ws="libqt5websockets5 (>= 5.15.1)"
        note="Qt libraries come from Debian."
    fi
    cat > "$STAGE/DEBIAN/control" <<CONTROL
Package: unique
Version: $VERSION
Section: devel
Priority: optional
Architecture: amd64
Maintainer: e-face
Homepage: https://github.com/e-face/unique
Installed-Size: $SIZE
Depends: libc6 (>= 2.34), libgcc-s1 (>= 3.0), $core, $gui, $net, $widgets, $ws, libstdc++6 (>= 4.1.1)
Description: Workspace for AI agents
 Unique runs a team of AI workers on a project directory.
 $note Settings are created on first launch
 and are not part of this package.
CONTROL
}

if [ "$FLAVOUR" = all ]; then
    FLAVOURS="ubuntu debian"
else
    FLAVOURS="$FLAVOUR"
fi

for flavour in $FLAVOURS; do
    if [ ! -f "$ROOT/installer/update/$flavour.ini" ]; then
        echo "warning: installer/update/$flavour.ini not found" >&2
    else
        cp "$ROOT/installer/update/$flavour.ini" "$STAGE/opt/unique/config/update.ini"
    fi
    write_control "$flavour"
    OUT="$DIST/unique_${VERSION}_${flavour}_amd64.deb"
    rm -f "$OUT"
    dpkg-deb --build --root-owner-group "$STAGE" "$OUT" >/dev/null
    echo "built $OUT"
    ls -l "$OUT"
    LAST="$OUT"
done

echo "=== control ==="
dpkg-deb -I "$LAST" | head -n 20

#!/bin/bash
set -e
ROOT=/mnt/d/PROJECTS/github/unique
DIST="$ROOT/dist"
VERSION=$(sed -n 's/.*UNIQUE_APP_VERSION "\(.*\)".*/\1/p' "$ROOT/src/appversion.h" | head -1)
if [ -z "$VERSION" ]; then
    echo "Cannot read the version from src/appversion.h" >&2
    exit 1
fi
BINARY=${1:-$ROOT/bin-ubuntu/Unique}
TOP=/home/user/rpmbuild
PKG=/home/user/pkg

if [ ! -d "$PKG/opt/unique" ]; then
    echo "Stage $PKG is missing: run installer/pack-deb.sh first" >&2
    exit 1
fi

rm -rf "$TOP"
mkdir -p "$TOP/BUILD" "$TOP/RPMS" "$TOP/SOURCES" "$TOP/SPECS" "$TOP/SRPMS"

ICON_LINE=""
if [ -f "$PKG/usr/share/icons/hicolor/256x256/apps/unique.png" ]; then
    ICON_LINE="/usr/share/icons/hicolor/256x256/apps/unique.png"
fi

cat > "$TOP/SPECS/unique.spec" <<SPEC
Name: unique
Version: $VERSION
Release: 1
Summary: Workspace for AI agents
License: MIT
BuildArch: x86_64
AutoReqProv: no
Requires: libGL.so.1()(64bit), libQt5Core.so.5()(64bit), libQt5Gui.so.5()(64bit), libQt5Network.so.5()(64bit), libQt5WebSockets.so.5()(64bit), libQt5Widgets.so.5()(64bit), libc.so.6()(64bit), libgcc_s.so.1()(64bit), libm.so.6()(64bit), libstdc++.so.6()(64bit)
%description
Unique runs a team of AI workers on a project directory.
Qt libraries come from the distribution. Settings are created on first launch
and are not part of this package.
%install
mkdir -p %{buildroot}
cp -a $PKG/opt %{buildroot}/
cp -a $PKG/usr %{buildroot}/
%files
/opt/unique
/usr/bin/unique
/usr/share/applications/unique.desktop
$ICON_LINE
%dir /usr/share/doc/unique
/usr/share/doc/unique/*
%post
TARGET_USER="\${SUDO_USER:-}"
if [ -z "\$TARGET_USER" ] || [ "\$TARGET_USER" = root ]; then
    TARGET_USER=\$(logname 2>/dev/null || true)
fi
if [ -n "\$TARGET_USER" ] && [ "\$TARGET_USER" != root ] && id "\$TARGET_USER" >/dev/null 2>&1; then
    chown -R "\$TARGET_USER:\$TARGET_USER" /opt/unique/config || true
fi
exit 0
SPEC

rm -f "$PKG/opt/unique/config/settings.ini"
rm -f "$PKG/opt/unique/config/mcp.ini"
rm -rf "$PKG/opt/unique/config/ai"
# Без сервера llama.cpp локальные модели в пакете не работают.
if [ ! -x "$PKG/opt/unique/llm/llama-server" ]; then
    echo "Ошибка: в поставке нет сервера llama.cpp: $PKG/opt/unique/llm/llama-server. Пересоберите stage через installer/pack-deb.sh после tools/fetch-llama.sh." >&2
    exit 1
fi
# Без сервера agent-desktop (MCP-автоматизация рабочего стола) пакет не собираем.
if [ ! -f "$PKG/opt/unique/agent-desktop/agent-desktop" ]; then
    echo "Ошибка: в поставке нет сервера agent-desktop: $PKG/opt/unique/agent-desktop/agent-desktop. Пересоберите stage через installer/pack-deb.sh после tools/fetch-agent-desktop.sh." >&2
    exit 1
fi
# Плагин file_schema (tree-sitter) собирается в bin-ubuntu/plugins, откуда его
# берёт stage: без него инструмент молча исчезает из списка модели.
if [ ! -f "$PKG/opt/unique/plugins/libtreesitter.so" ]; then
    echo "Ошибка: в stage нет плагина file_schema: $PKG/opt/unique/plugins/libtreesitter.so. Пересоберите stage через installer/pack-deb.sh после tools/build-treesitter-plugin.sh." >&2
    exit 1
fi
for LANG in ru zh; do
    if [ ! -f "$PKG/opt/unique/plugins/strings/$LANG/treesitter.txt" ]; then
        echo "Ошибка: в stage нет переводов плагина file_schema: $PKG/opt/unique/plugins/strings/$LANG/treesitter.txt" >&2
        exit 1
    fi
done
find "$PKG" -name "*.prev" -delete
chmod -R u+rwX "$PKG"
cp "$ROOT/installer/update/redhat.ini" "$PKG/opt/unique/config/update.ini"

rpmbuild --define "_topdir $TOP" --define "_build_id_links none" -bb "$TOP/SPECS/unique.spec"

OUT="$DIST/unique-$VERSION-1.x86_64.rpm"
rm -f "$OUT"
cp "$TOP/RPMS/x86_64/unique-$VERSION-1.x86_64.rpm" "$OUT"
ls -l "$OUT"
echo "=== info ==="
rpm -qip "$OUT" | head -n 20
echo "=== requires ==="
rpm -qpR "$OUT" | grep -E 'Qt5|libc|GL' | head -n 12

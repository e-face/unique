#!/bin/sh
# Builds the Linux packages of Unique from an already compiled binary.
# Usage: tools/build-linux-dist.sh [path-to-Unique-binary]
# Produces, in dist/:
#   unique_<version>_debian_amd64.deb
#   unique_<version>_ubuntu_amd64.deb
#   unique-<version>-1.x86_64.rpm
#
# The package layout repeats the Windows distribution: /opt/unique holds the
# binary, config, the speech model (models/vosk), the Vosk library (vosk),
# the CAD plugin (plugins) and its runner (cad). Qt is taken from the distro.
set -e

REPO=/mnt/d/PROJECTS/github/unique
BINARY=${1:-/tmp/unique-linux/bin/Unique}
VERSION=$(sed -n 's/.*UNIQUE_APP_VERSION "\(.*\)".*/\1/p' "$REPO/src/appversion.h" | head -1)
ARCH=amd64
ROOT=/tmp/unique-pkg
TOP=/tmp/rpmbuild
APP=$ROOT/opt/unique

if [ ! -x "$BINARY" ]; then
    echo "Binary not found: $BINARY" >&2
    exit 1
fi
if [ -z "$VERSION" ]; then
    echo "Cannot read the version from src/appversion.h" >&2
    exit 1
fi

rm -rf "$ROOT"
mkdir -p "$APP" "$ROOT/usr/bin" "$ROOT/usr/share/applications" "$ROOT/DEBIAN"

install -m 755 "$BINARY" "$APP/Unique"

# Texts and themes: the same files that tools/sync-config.sh copies for a dev build.
cp -a "$REPO/assets/defaults" "$APP/config"

# Speech recognition: the Vosk model is data, the library comes from the Linux build.
if [ -d "$REPO/bin/models/vosk" ]; then
    mkdir -p "$APP/models"
    cp -a "$REPO/bin/models/vosk" "$APP/models/"
else
    echo "warning: no speech model in bin/models/vosk" >&2
fi
if [ -d "$REPO/bin-ubuntu/vosk" ]; then
    cp -a "$REPO/bin-ubuntu/vosk" "$APP/"
else
    echo "warning: no libvosk.so in bin-ubuntu/vosk" >&2
fi

# The CAD plugin is architecture specific: take the Linux shared object.
if [ -d "$REPO/bin-ubuntu/plugins" ]; then
    cp -a "$REPO/bin-ubuntu/plugins" "$APP/"
fi
if [ -f "$REPO/bin/cad/cad_runner.py" ]; then
    mkdir -p "$APP/cad"
    cp -a "$REPO/bin/cad/." "$APP/cad/"
fi

cat > "$ROOT/usr/bin/unique" <<'EOF'
#!/bin/sh
exec /opt/unique/Unique "$@"
EOF
chmod 755 "$ROOT/usr/bin/unique"

cat > "$ROOT/usr/share/applications/unique.desktop" <<'EOF'
[Desktop Entry]
Type=Application
Name=Unique
Comment=AI agent desktop
Exec=unique
Terminal=false
Categories=Development;
EOF

cat > "$ROOT/DEBIAN/control" <<EOF
Package: unique
Version: $VERSION
Section: devel
Priority: optional
Architecture: $ARCH
Depends: libc6, libstdc++6, libqt5core5a | libqt5core5t64, libqt5gui5 | libqt5gui5t64, libqt5network5 | libqt5network5t64, libqt5widgets5 | libqt5widgets5t64, libqt5svg5
Maintainer: Unique <unique@localhost>
Description: Unique - AI agent desktop
 An IDE-like chat for a language model with worker tree, tools, journal,
 project files, terminal, speech recognition and localization.
EOF

# Each package carries the update address of its own system; the program appends
# the installed version to that url and asks the server for a newer release.
use_update_ini()
{
    if [ -f "$REPO/installer/update/$1.ini" ]; then
        cp "$REPO/installer/update/$1.ini" "$APP/config/update.ini"
    else
        echo "warning: installer/update/$1.ini not found" >&2
    fi
}

use_update_ini ubuntu
dpkg-deb --build --root-owner-group "$ROOT" "$REPO/dist/unique_${VERSION}_ubuntu_${ARCH}.deb" >/dev/null
use_update_ini debian
dpkg-deb --build --root-owner-group "$ROOT" "$REPO/dist/unique_${VERSION}_debian_${ARCH}.deb" >/dev/null
echo "deb: $REPO/dist/unique_${VERSION}_ubuntu_${ARCH}.deb"
echo "deb: $REPO/dist/unique_${VERSION}_debian_${ARCH}.deb"

#--------------------------------------------------------------
# The rpm is packed from the same files through a generated spec.
rm -rf "$TOP"
mkdir -p "$TOP/SPECS" "$TOP/BUILD" "$TOP/RPMS" "$TOP/SOURCES" "$TOP/BUILDROOT" "$TOP/stage"
use_update_ini redhat
cp -a "$ROOT/opt" "$ROOT/usr" "$TOP/stage/"

cat > "$TOP/SPECS/unique.spec" <<EOF
Name: unique
Version: $VERSION
Release: 1
Summary: Unique - AI agent desktop
License: MIT
BuildArch: x86_64
Requires: qt5-qtbase, qt5-qtsvg
AutoReqProv: no

%description
An IDE-like chat for a language model with worker tree, tools, journal,
project files, terminal, speech recognition and localization.

%install
mkdir -p %{buildroot}
cp -a $TOP/stage/. %{buildroot}/

%files
/opt/unique
/usr/bin/unique
/usr/share/applications/unique.desktop
EOF

rpmbuild -bb --define "_topdir $TOP" --define "_build_id_links none" "$TOP/SPECS/unique.spec" >/dev/null
RPM=$(find "$TOP/RPMS" -name '*.rpm' | head -1)
cp "$RPM" "$REPO/dist/unique-${VERSION}-1.x86_64.rpm"
echo "rpm: $REPO/dist/unique-${VERSION}-1.x86_64.rpm"

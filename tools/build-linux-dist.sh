#!/bin/sh
# Builds the Linux packages of Unique from an already compiled binary.
# Usage: tools/build-linux-dist.sh [path-to-Unique-binary]
# Produces, in dist/:
#   unique_<version>_debian_amd64.deb
#   unique_<version>_ubuntu_amd64.deb
#   unique-<version>-1.x86_64.rpm
set -e

REPO=/mnt/d/PROJECTS/github/unique
BINARY=${1:-/tmp/unique-linux/bin/Unique}
VERSION=$(sed -n 's/.*UNIQUE_APP_VERSION "\(.*\)".*/\1/p' "$REPO/src/appversion.h" | head -1)
ARCH=amd64
ROOT=/tmp/unique-pkg
TOP=/tmp/rpmbuild

if [ ! -x "$BINARY" ]; then
    echo "Binary not found: $BINARY" >&2
    exit 1
fi
if [ -z "$VERSION" ]; then
    echo "Cannot read the version from src/appversion.h" >&2
    exit 1
fi

#--------------------------------------------------------------
# A single staging tree is shared by the deb and the rpm builds.
rm -rf "$ROOT"
mkdir -p "$ROOT/usr/bin" "$ROOT/usr/share/unique" "$ROOT/usr/share/applications" "$ROOT/DEBIAN"
install -m 755 "$BINARY" "$ROOT/usr/bin/unique"
cp -a "$REPO/assets/defaults" "$ROOT/usr/share/unique/config"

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
Depends: libqt5core5a, libqt5gui5, libqt5widgets5, libqt5network5, libqt5svg5
Maintainer: Unique <unique@localhost>
Description: Unique - AI agent desktop
 An IDE-like chat for a language model with worker tree, tools, journal,
 project files, terminal and localization.
EOF

dpkg-deb --build --root-owner-group "$ROOT" "$REPO/dist/unique_${VERSION}_ubuntu_${ARCH}.deb" >/dev/null
cp "$REPO/dist/unique_${VERSION}_ubuntu_${ARCH}.deb" "$REPO/dist/unique_${VERSION}_debian_${ARCH}.deb"
echo "deb: $REPO/dist/unique_${VERSION}_ubuntu_${ARCH}.deb"
echo "deb: $REPO/dist/unique_${VERSION}_debian_${ARCH}.deb"

#--------------------------------------------------------------
# The rpm is packed from the same files through a generated spec.
rm -rf "$TOP"
mkdir -p "$TOP/SPECS" "$TOP/BUILD" "$TOP/RPMS" "$TOP/SOURCES" "$TOP/BUILDROOT"
STAGE="$TOP/stage"
mkdir -p "$STAGE"
cp -a "$ROOT/usr" "$STAGE/"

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
project files, terminal and localization.

%install
mkdir -p %{buildroot}
cp -a $STAGE/usr %{buildroot}/

%files
/usr/bin/unique
/usr/share/unique
/usr/share/applications/unique.desktop
EOF

rpmbuild -bb --define "_topdir $TOP" --define "_build_id_links none" "$TOP/SPECS/unique.spec" >/dev/null
RPM=$(find "$TOP/RPMS" -name '*.rpm' | head -1)
cp "$RPM" "$REPO/dist/unique-${VERSION}-1.x86_64.rpm"
echo "rpm: $REPO/dist/unique-${VERSION}-1.x86_64.rpm"

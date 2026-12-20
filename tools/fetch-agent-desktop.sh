#!/bin/sh
# Downloads the Linux x64 agent-desktop MCP server pinned by tag and sha256:
#   3rdparty/agent-desktop/ubuntu-x64 - agent-desktop + agent-desktop-linux-clipboard-owner + LICENSE
# and copies them next to the Linux binary:
#   bin-ubuntu/agent-desktop           - the same files
# The CLI looks for its helper in its own folder, so both files always travel
# together. Unique adds the MCP server agent-desktop (command:
# <dir>/agent-desktop/agent-desktop, arguments: mcp) to mcp.ini by itself when
# the file lies next to the Unique binary; the model opens the server with the
# mcp_control tool. The binaries are not kept in git: run this script before
# packaging.
set -e

ROOT=$(cd "$(dirname "$0")/.." && pwd)
TAG=v1.4.1
NAME=agent-desktop-$TAG-x86_64-unknown-linux-gnu.tar.gz
SHA=c23fe4e4bcc59dc3775482a623c73c7984c62b2f8dd0ffdec0a92e6bebff6605
LICENSE_SHA=cfc7749b96f63bd31c3c42b5c471bf756814053e847c10f3eb003417bc523d30
URLBASE=https://github.com/vercel-labs/agent-desktop/releases/download/$TAG
LICENSE_URL=https://raw.githubusercontent.com/vercel-labs/agent-desktop/$TAG/LICENSE
CACHE=$ROOT/___project___/tmp/agent-desktop
DEST=$ROOT/3rdparty/agent-desktop/ubuntu-x64
RUN=$ROOT/bin-ubuntu/agent-desktop

mkdir -p "$CACHE" "$DEST" "$RUN"
archive=$CACHE/$NAME
if [ ! -f "$archive" ]; then
    echo "Downloading $URLBASE/$NAME"
    curl -fL --retry 3 -o "$archive" "$URLBASE/$NAME"
fi
got=$(sha256sum "$archive" | cut -d' ' -f1)
if [ "$got" != "$SHA" ]; then
    echo "fetch-agent-desktop failed: sha256 mismatch for $NAME: got $got, expected $SHA" >&2
    exit 1
fi
echo "sha256 ok: $got ($NAME)"

rm -rf "$DEST"
mkdir -p "$DEST"
tar -xzf "$archive" -C "$DEST"
if [ ! -f "$DEST/agent-desktop" ]; then
    echo "fetch-agent-desktop failed: agent-desktop is missing after unpacking $archive" >&2
    exit 1
fi
chmod +x "$DEST/agent-desktop" "$DEST/agent-desktop-linux-clipboard-owner" 2>/dev/null || true
if [ ! -x "$DEST/agent-desktop" ]; then
    echo "fetch-agent-desktop failed: agent-desktop is not executable in $DEST" >&2
    exit 1
fi
if [ ! -x "$DEST/agent-desktop-linux-clipboard-owner" ]; then
    echo "fetch-agent-desktop failed: agent-desktop-linux-clipboard-owner is missing in $DEST" >&2
    exit 1
fi

# The Apache-2.0 license travels with the binary in every distribution.
lic=$CACHE/LICENSE-$TAG
if [ ! -f "$lic" ]; then
    echo "Downloading $LICENSE_URL"
    curl -fL --retry 3 -o "$lic" "$LICENSE_URL"
fi
lgot=$(sha256sum "$lic" | cut -d' ' -f1)
if [ "$lgot" != "$LICENSE_SHA" ]; then
    echo "fetch-agent-desktop failed: sha256 mismatch for LICENSE: got $lgot, expected $LICENSE_SHA" >&2
    exit 1
fi
echo "sha256 ok: $lgot (LICENSE)"
cp -a "$lic" "$DEST/LICENSE"

# Next to the Linux binary.
cp -a "$DEST/." "$RUN/"
chmod +x "$RUN/agent-desktop" "$RUN/agent-desktop-linux-clipboard-owner"
if [ ! -x "$RUN/agent-desktop" ] || [ ! -f "$RUN/LICENSE" ]; then
    echo "fetch-agent-desktop failed: agent-desktop is not ready in $RUN" >&2
    exit 1
fi

echo "agent-desktop $TAG (Linux x64) is ready: $DEST and $RUN"

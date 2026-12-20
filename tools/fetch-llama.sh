#!/bin/sh
# Downloads the Linux x64 llama.cpp server builds pinned by tag and sha256:
#   3rdparty/llama/linux-x64/cpu    - processor build (llama-server + *.so)
#   3rdparty/llama/linux-x64/vulkan - GPU build (llama-server + libggml-vulkan.so)
# and copies them next to the Linux binary:
#   bin-ubuntu/llm        - processor build, the fallback
#   bin-ubuntu/llm/vulkan - GPU build; its libraries have the same names as the
#                           processor ones, so the two builds never share a folder
# 3rdparty/llama/ubuntu-x64 keeps the processor build for installer/pack-deb.sh.
# The binaries are not kept in git: run this script before packaging.
set -e

ROOT=$(cd "$(dirname "$0")/.." && pwd)
TAG=b13418
CPU_NAME=llama-$TAG-bin-ubuntu-x64.tar.gz
CPU_SHA=acc02513631850b59f377104d043a054681a10d73a111e5933c52745c90a0f39
GPU_NAME=llama-$TAG-bin-ubuntu-vulkan-x64.tar.gz
GPU_SHA=07d460140ef88c75309d2052c8bf76c85bad5260976e8b1610e94fd4e31cc7f5
URLBASE=https://github.com/ggml-org/llama.cpp/releases/download/$TAG
CACHE=$ROOT/___project___/tmp/llama
BASE=$ROOT/3rdparty/llama/linux-x64
DESTCPU=$BASE/cpu
DESTGPU=$BASE/vulkan

fetch() {
    name=$1
    sha=$2
    dest=$3
    mkdir -p "$CACHE" "$dest"
    archive=$CACHE/$name
    if [ ! -f "$archive" ]; then
        echo "Downloading $URLBASE/$name"
        curl -fL --retry 3 -o "$archive" "$URLBASE/$name"
    fi
    got=$(sha256sum "$archive" | cut -d' ' -f1)
    if [ "$got" != "$sha" ]; then
        echo "fetch-llama failed: sha256 mismatch for $name: got $got, expected $sha" >&2
        exit 1
    fi
    echo "sha256 ok: $got ($name)"
    # The archive holds one top folder llama-b13418/: unpack its contents directly.
    rm -rf "$dest"
    mkdir -p "$dest"
    tar -xzf "$archive" -C "$dest" --strip-components=1
    chmod +x "$dest/llama-server" 2>/dev/null || true
    if [ ! -x "$dest/llama-server" ]; then
        echo "fetch-llama failed: llama-server is missing after unpacking $archive" >&2
        exit 1
    fi
}

fetch "$CPU_NAME" "$CPU_SHA" "$DESTCPU"
fetch "$GPU_NAME" "$GPU_SHA" "$DESTGPU"

if [ ! -f "$DESTGPU/libggml-vulkan.so" ]; then
    echo "fetch-llama failed: libggml-vulkan.so is missing in $DESTGPU" >&2
    exit 1
fi

# Next to the Linux binary: the processor build in bin-ubuntu/llm (the fallback)
# and the GPU build in bin-ubuntu/llm/vulkan.
LLM=$ROOT/bin-ubuntu/llm
mkdir -p "$LLM/vulkan"
cp -a "$DESTCPU/." "$LLM/"
cp -a "$DESTGPU/." "$LLM/vulkan/"
chmod +x "$LLM/llama-server" "$LLM/vulkan/llama-server"
if [ ! -x "$LLM/llama-server" ] || [ ! -x "$LLM/vulkan/llama-server" ]; then
    echo "fetch-llama failed: llama-server is not executable in $LLM" >&2
    exit 1
fi
if [ ! -f "$LLM/vulkan/libggml-vulkan.so" ]; then
    echo "fetch-llama failed: libggml-vulkan.so is missing in $LLM/vulkan" >&2
    exit 1
fi

# installer/pack-deb.sh still takes the processor build from 3rdparty/llama/ubuntu-x64.
COMPAT=$ROOT/3rdparty/llama/ubuntu-x64
mkdir -p "$COMPAT"
cp -a "$DESTCPU/." "$COMPAT/"
chmod +x "$COMPAT/llama-server"

echo "llama.cpp $TAG (Linux x64) is ready: CPU in $DESTCPU, GPU (Vulkan) in $DESTGPU"
echo "Runtime folders: bin-ubuntu/llm (CPU) and bin-ubuntu/llm/vulkan (GPU)"

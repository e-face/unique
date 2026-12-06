#!/bin/sh
# Copies the tracked default configuration (assets/defaults) into bin/config,
# which is what the program reads at run time. The copy is additive: files the
# program creates there (settings.ini, config/ai, config/themes) are kept.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$ROOT/bin/config"
cp -R "$ROOT/assets/defaults/." "$ROOT/bin/config"

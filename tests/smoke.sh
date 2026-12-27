#!/bin/sh
set -eu
BIN=${1:-./build/luvarek-terminal}
BIN=$(realpath "$BIN")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
export XDG_CONFIG_HOME="$work/config" XDG_CACHE_HOME="$work/cache" XDG_RUNTIME_DIR="$work/runtime"
mkdir -m 700 "$XDG_RUNTIME_DIR"
"$BIN" --version
QT_QPA_PLATFORM=${QT_QPA_PLATFORM:-offscreen} timeout 15 "$BIN" --self-test

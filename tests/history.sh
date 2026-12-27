#!/bin/sh
# Test the real PTY, migrated profiles, context menu, and full clipboard output.
set -eu
BIN=$(realpath "${1:-./build/luvarek-terminal}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
export XDG_CONFIG_HOME="$work/config" XDG_CACHE_HOME="$work/cache" XDG_RUNTIME_DIR="$work/runtime"
mkdir -m 700 "$XDG_RUNTIME_DIR"
mkdir -p "$XDG_CONFIG_HOME/luvarek-terminal"
printf '[profiles]\nDefault\\history=10\n' > "$XDG_CONFIG_HOME/luvarek-terminal/settings.conf"
export LUVAREK_HISTORY_TEST_LINES=${LUVAREK_HISTORY_TEST_LINES:-5000}
QT_QPA_PLATFORM=${QT_QPA_PLATFORM:-offscreen} timeout "${LUVAREK_TEST_TIMEOUT:-180}" "$BIN" --self-test

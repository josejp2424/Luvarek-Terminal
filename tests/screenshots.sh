#!/bin/sh
# Reproducible real application / dialog captures, using an isolated demo home.
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
BIN=$(realpath "${1:-$root/build/luvarek-terminal}")
dest=${2:-"$root/docs/screenshots"}
mkdir -p "$dest"
dest=$(realpath "$dest")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
export HOME="$work/home" XDG_CONFIG_HOME="$work/config" XDG_CACHE_HOME="$work/cache" XDG_RUNTIME_DIR="$work/runtime"
export LC_ALL=C.UTF-8 SHELL=/bin/sh
mkdir -p "$HOME/luvarek-terminal" "$XDG_RUNTIME_DIR"
chmod 700 "$XDG_RUNTIME_DIR"
# Actual project files/dirs eliminate personal paths in the capture.
for f in README.md CHANGELOG.md LICENSE CMakeLists.txt build.sh package-deb.sh; do cp "$root/$f" "$HOME/luvarek-terminal/"; done
for dir in assets cmake data licenses src tests third_party translations; do mkdir "$HOME/luvarek-terminal/$dir"; done
export LUVAREK_CAPTURE_WORKDIR="$HOME/luvarek-terminal" LUVAREK_TEST_CAPTURE="$dest"
QT_QPA_PLATFORM=offscreen timeout 20 "$BIN" --self-test
test -s "$dest/terminal.png"
test -s "$dest/terminal-about.png"
test -s "$dest/welcome-preferences.png"

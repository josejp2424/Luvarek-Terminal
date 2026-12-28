#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Essora Project
# Build as an ordinary user. No sudo, lintian, systemd or global installation.
set -eu
cd "$(dirname "$0")"
ROOT=$(pwd)
MODE=auto
PACKAGE=yes
DEB_ONLY=no
STRICT_DEPS=no
QT_PREFIX=${LUVAREK_QT_PREFIX:-}
usage() {
    cat <<'HELP'
Usage: ./build.sh [--system-qt | --qt-prefix PATH] [--no-deb | --deb-only] [--strict-deps]
Default: compile the bundled QTermWidget against the selected Qt6.
If /opt/essora/qt6 exists, use its SDK automatically, without requiring system Qt6.
--deb-only packages an existing compiled build without recompiling.
--strict-deps requires ownership of all runtime libraries when creating a DEB.
HELP
}
while [ "$#" -gt 0 ]; do
    case "$1" in
        --system-qt) MODE=system; QT_PREFIX=; shift;;
        --qt-prefix) [ "$#" -ge 2 ] || { usage; exit 2; }; MODE=custom; QT_PREFIX=$2; shift 2;;
        --system-engine|--qtermwidget-prefix) echo "The bundled engine is required for unlimited complete history. Select a Qt SDK with --qt-prefix or --system-qt." >&2; exit 2;;
        --no-deb) PACKAGE=no; shift;;
        --deb-only) DEB_ONLY=yes; shift;;
        --strict-deps) STRICT_DEPS=yes; shift;;
        --help|-h) usage; exit 0;;
        *) usage; exit 2;;
    esac
done
if [ "$DEB_ONLY" = yes ]; then
    [ "$PACKAGE" = yes ] || { echo "--deb-only and --no-deb cannot be combined." >&2; exit 2; }
    if [ "$STRICT_DEPS" = yes ]; then
        exec "$ROOT/package-deb.sh" --strict-deps
    fi
    exec "$ROOT/package-deb.sh"
fi
command -v cmake >/dev/null || { echo "Missing cmake" >&2; exit 1; }
if [ "$MODE" = auto ] && [ -z "$QT_PREFIX" ] && [ -d /opt/essora/qt6 ]; then
    QT_PREFIX=/opt/essora/qt6
fi
[ "$MODE" != system ] || QT_PREFIX=
LIB_SEARCH=
PREFIX_SEARCH=
set --
if [ -n "$QT_PREFIX" ]; then
    [ -d "$QT_PREFIX" ] || { echo "Invalid Qt prefix: $QT_PREFIX" >&2; exit 1; }
    QT_PREFIX=$(cd "$QT_PREFIX" && pwd)
    QT_CONFIG=$(find "$QT_PREFIX" -name Qt6Config.cmake -print -quit)
    if [ -z "$QT_CONFIG" ]; then
        echo "Qt6 was found at $QT_PREFIX but Qt6Config.cmake is missing." >&2
        echo "Install the development files for THAT Qt6 SDK, not a different Qt, or use --system-qt." >&2
        exit 1
    fi
    QT_LIB=$(find "$QT_PREFIX" -name 'libQt6Core.so.6' -print -quit)
    [ -n "$QT_LIB" ] || { echo "Qt6Core shared runtime library missing under $QT_PREFIX" >&2; exit 1; }
    QT_LIBDIR=$(dirname "$QT_LIB")
    LIB_SEARCH=$QT_LIBDIR
    PREFIX_SEARCH=$QT_PREFIX
    set -- "$@" "-DQt6_DIR=$(dirname "$QT_CONFIG")"
    echo "Using custom Qt6 SDK: $QT_PREFIX"
else
    echo "Using system Qt6 SDK."
fi
set -- "$@" -DLUVAREK_USE_SYSTEM_QTERMWIDGET=OFF
echo "Building bundled QTermWidget 2.1.0 (Luvarek history and graphics improvements) with the selected Qt6."
if [ -n "$PREFIX_SEARCH" ]; then set -- "$@" "-DCMAKE_PREFIX_PATH=$PREFIX_SEARCH"; fi
if [ -n "$LIB_SEARCH" ]; then
    RPATH=$(printf '%s' "$LIB_SEARCH" | tr : ';')
    set -- "$@" "-DCMAKE_INSTALL_RPATH=$RPATH"
fi
BUILD="$ROOT/build"
rm -rf "$BUILD"
cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr "$@"
cmake --build "$BUILD" --parallel "${JOBS:-2}"
if [ "$PACKAGE" = no ]; then
    echo "Built: $BUILD/luvarek-terminal"
    exit 0
fi
echo "Compilation completed successfully. Creating the DEB..."
if [ "$STRICT_DEPS" = yes ]; then
    exec "$ROOT/package-deb.sh" --strict-deps
fi
exec "$ROOT/package-deb.sh"

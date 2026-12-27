#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Essora Project
# Package an existing Luvarek Terminal CMake build; no root or recompilation.
set -eu
export LC_ALL=C
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
BUILD=
STRICT=no
usage() {
    cat <<'EOF'
Usage: ./package-deb.sh [--source PATH] [--build-dir PATH] [--strict-deps]
Packages a previously compiled Luvarek Terminal into dist/.
Default: resolve registered packages and allow locally installed runtime
libraries without Debian package ownership, recording them in the DEB.
--strict-deps: require ownership of every direct runtime library.
LUVAREK_DEB_DEPENDS: explicitly supply Debian runtime dependencies if needed.
EOF
}
die() { printf '%s\n' "DEB packaging error: $*" >&2; exit 1; }
while [ "$#" -gt 0 ]; do
    case "$1" in
        --source) [ "$#" -ge 2 ] || die "Missing --source directory"; ROOT=$2; shift 2;;
        --build-dir) [ "$#" -ge 2 ] || die "Missing --build-dir directory"; BUILD=$2; shift 2;;
        --strict-deps) STRICT=yes; shift;;
        --help|-h) usage; exit 0;;
        *) usage >&2; die "Unknown option $1";;
    esac
done
ROOT=$(CDPATH= cd -- "$ROOT" && pwd) || die "Source directory does not exist."
if [ -z "$BUILD" ]; then BUILD="$ROOT/build"; fi
case "$BUILD" in /*) ;; *) BUILD="$ROOT/$BUILD";; esac
[ -f "$BUILD/CMakeCache.txt" ] || die "No CMake build under $BUILD. Run ./build.sh first."
[ -x "$BUILD/luvarek-terminal" ] || die "No compiled luvarek-terminal under $BUILD. Run ./build.sh first."
for tool in cmake dpkg dpkg-deb readelf ldd awk sed; do
    command -v "$tool" >/dev/null 2>&1 || die "Missing $tool."
done
VERSION=$(sed -n 's/^CMAKE_PROJECT_VERSION:STATIC=//p' "$BUILD/CMakeCache.txt" | head -n 1)
case "$VERSION" in ''|*[!0-9A-Za-z.+:~_-]*) die "Cannot read version from CMakeCache.txt.";; esac
ARCH=$(dpkg --print-architecture) || die "Cannot determine Debian architecture."
[ -n "$ARCH" ] || die "Empty Debian architecture."
mkdir -p "$ROOT/dist" || die "Cannot create $ROOT/dist."
DEST="$ROOT/dist/luvarek-terminal_${VERSION}_${ARCH}.deb"
STAGE=$(mktemp -d "$BUILD/.deb-stage.XXXXXX") || die "Cannot create temporary packaging directory."
TEMP_DEB=$(mktemp "$ROOT/dist/.luvarek-terminal.XXXXXX") || { rm -rf "$STAGE"; die "Cannot create temporary DEB."; }
cleanup() { rm -rf "$STAGE"; rm -f "$TEMP_DEB"; }
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' HUP TERM

echo "[DEB 1/4] Installing compiled files into a temporary package directory..."
DESTDIR="$STAGE" cmake --install "$BUILD" --prefix /usr || die "CMake installation/staging failed."
BIN="$STAGE/usr/bin/luvarek-terminal"
[ -x "$BIN" ] || die "The staged executable was not installed under /usr/bin."
DOC="$STAGE/usr/share/doc/luvarek-terminal"
mkdir -p "$DOC" "$STAGE/DEBIAN"
UNOWNED="$STAGE/.unowned-runtime"
DEPFILE="$STAGE/.runtime-dependencies"
: > "$UNOWNED"
: > "$DEPFILE"

# Check both merged-/usr aliases and symlink targets. A Debian package name
# must come from dpkg metadata, never from a guessed SONAME mapping.
version_of() {
    command -v dpkg-query >/dev/null 2>&1 || return 1
    info=$(dpkg-query -W -f='${db:Status-Status} ${Version}\n' "$1" 2>/dev/null) || return 1
    case "$info" in
        'installed '*) printf '%s\n' "${info#installed }";;
        *) return 1;;
    esac
}
owner_of() {
    command -v dpkg-query >/dev/null 2>&1 || return 1
    for file in "$1" "$(readlink -f "$1" 2>/dev/null || :)"; do
        [ -n "$file" ] || continue
        case "$file" in
            /usr/lib/*|/usr/lib64/*) alt=${file#/usr};;
            /lib/*|/lib64/*) alt=/usr$file;;
            *) alt=$file;;
        esac
        for candidate in "$file" "$alt"; do
            owner=$(dpkg-query -S "$candidate" 2>/dev/null | awk -v target="$candidate" '
                { i=index($0,": /"); if(i && substr($0,i+2)==target) { print substr($0,1,i-1); exit } }')
            # Multiple owners (diversions) are ambiguous. Try the real path.
            case "$owner" in ""|*" "*|*,*) continue;; esac
            if version_of "$owner" >/dev/null; then printf '%s\n' "$owner"; return 0; fi
        done
    done
    return 1
}
# Some Essora Qt packages install files from a package-maintainer script.
# If those files are not in dpkg -S, use the installed Essora Qt package
# only when its version matches the actual Qt library's real filename.
essora_owner() {
    case "$1" in /opt/essora/qt6/*) ;; *) return 1;; esac
    case "$2" in libQt6*.so.6) ;; *) return 1;; esac
    installed_version=$(version_of essora-qt6) || return 1
    target=$(readlink -f "$1" 2>/dev/null) || return 1
    filename=${target##*/}
    runtime_version=$(printf '%s\n' "$filename" | sed -n 's/^libQt6[^.]*\.so\.\(6\.[0-9][0-9]*\.[0-9][0-9]*\)$/\1/p')
    [ -n "$runtime_version" ] || return 1
    upstream=${installed_version#*:}; upstream=${upstream%%-*}
    case "$upstream" in "$runtime_version"|"$runtime_version"+*|"$runtime_version"~*) printf '%s\n' essora-qt6;; *) return 1;; esac
}
echo "[DEB 2/4] Resolving runtime libraries..."
# A custom Qt build has an install RUNPATH configured by build.sh. Do not
# let an unrelated LD_LIBRARY_PATH override the runtime shipped in the DEB.
# The system dynamic loader still honors system configuration and defaults.
RUNTIME=$(env -u LD_LIBRARY_PATH ldd "$BIN" 2>&1) || { printf '%s\n' "$RUNTIME" >&2; die "Could not inspect the installed binary."; }
if printf '%s\n' "$RUNTIME" | grep -Eq '=>[[:space:]]+not found|version .* not found'; then
    printf '%s\n' "$RUNTIME" >&2
    die "A runtime library is missing. Check the selected Qt6 installation/RUNPATH."
fi
NEEDED=$(readelf -d "$BIN" | sed -n 's/.*Shared library: \[\([^]]*\)\].*/\1/p')
[ -n "$NEEDED" ] || die "Could not inspect ELF dependencies."
STOCK_QT=no
for soname in $NEEDED; do
    path=$(printf '%s\n' "$RUNTIME" | awk -v name="$soname" '
        $1==name && $2=="=>" {
            line=$0; sub(/^.*=>[[:space:]]+/,"",line)
            sub(/[[:space:]]+\(0x[0-9a-fA-F]+\)[[:space:]]*$/,"",line)
            if(line ~ /^\//){print line; exit}
        }
        $1 ~ /^\// {
            line=$0; sub(/^[[:space:]]+/,"",line)
            sub(/[[:space:]]+\(0x[0-9a-fA-F]+\)[[:space:]]*$/,"",line)
            n=split(line,p,"/"); if(p[n]==name){print line; exit}
        }')
    [ -n "$path" ] || die "Cannot resolve $soname."
    case "$soname:$path" in libQt6Core.so.6:/usr/lib/*|libQt6Core.so.6:/lib/*) STOCK_QT=yes;; esac
    if [ -n "${LUVAREK_DEB_DEPENDS:-}" ]; then
        continue
    fi
    if owner=$(owner_of "$path") || owner=$(essora_owner "$path" "$soname"); then
        version=$(version_of "$owner") || die "Could not read package version for $owner."
        printf '%s (>= %s)\n' "${owner%%:*}" "$version" >> "$DEPFILE"
    else
        printf '%s => %s\n' "$soname" "$path" >> "$UNOWNED"
        printf 'WARNING: %s is installed locally but not owned by a Debian package.\n' "$path" >&2
    fi
done
# Stock Qt packages on Debian/Devuan split platform plugins into this
# package. Add it only if it is actually installed. Private Qt brings its
# own (XCB/Wayland) platform plugins and must not mix with system Qt.
if [ "$STOCK_QT" = yes ] && [ -z "${LUVAREK_DEB_DEPENDS:-}" ]; then
    if version=$(version_of qt6-qpa-plugins); then
        printf 'qt6-qpa-plugins (>= %s)\n' "$version" >> "$DEPFILE"
    fi
fi
if [ -s "$UNOWNED" ] && [ "$STRICT" = yes ]; then
    cat "$UNOWNED" >&2
    die "Unregistered runtime dependencies. Use local packaging (default), register the libraries in a DEB, or set LUVAREK_DEB_DEPENDS."
fi
DEPENDS=${LUVAREK_DEB_DEPENDS:-}
if [ -z "$DEPENDS" ]; then
    DEPENDS=$(sort -u "$DEPFILE" | paste -sd '|' - | sed 's/|/, /g')
fi
# Prevent malformed control fields injected by a shell environment override.
case "$DEPENDS" in *'
'*) die "LUVAREK_DEB_DEPENDS must be a single line.";; esac
if [ -s "$UNOWNED" ]; then
    {
        printf '%s\n' 'Local runtime requirements' '==========================' \
            'These libraries were usable at packaging time but have no Debian package owner.' \
            'Install this package on this machine, or a machine with the same compatible runtime.' \
            'APT cannot manage the following manually installed libraries:' ''
        cat "$UNOWNED"
    } > "$DOC/local-runtime.txt"
    echo "WARNING: Creating a local DEB; unregistered runtime requirements are documented in /usr/share/doc/luvarek-terminal/local-runtime.txt." >&2
fi
rm -f "$UNOWNED" "$DEPFILE"

echo "[DEB 3/4] Writing package metadata..."
MAINTAINER="Essora Project"
if [ -n "${LUVAREK_MAINTAINER_EMAIL:-}" ]; then
    case "$LUVAREK_MAINTAINER_EMAIL" in
        *[!A-Za-z0-9@._+-]*|*@*@*|@*|*@) die "Invalid project maintainer email.";;
        *@*.*) MAINTAINER="$MAINTAINER <$LUVAREK_MAINTAINER_EMAIL>";;
        *) die "Invalid project maintainer email.";;
    esac
fi
cat > "$STAGE/DEBIAN/control" <<EOF
Package: luvarek-terminal
Version: $VERSION
Architecture: $ARCH
Maintainer: $MAINTAINER
Section: utils
Priority: optional
EOF
[ -z "$DEPENDS" ] || printf 'Depends: %s\n' "$DEPENDS" >> "$STAGE/DEBIAN/control"
if [ "$STOCK_QT" = yes ]; then
    if version_of qt6-wayland >/dev/null; then
        printf 'Recommends: qt6-wayland\n' >> "$STAGE/DEBIAN/control"
    fi
fi
cat >> "$STAGE/DEBIAN/control" <<'EOF'
Description: Native Qt6 terminal emulator for LUVAREK Desktop Environment
 Luvarek Terminal by Essora Project, with tabs, split panes, profiles,
 unlimited session history and native Qt6 styling for X11 and Wayland.
EOF
if [ -f "$DOC/local-runtime.txt" ]; then
    printf ' Requires the local runtime documented in local-runtime.txt.\n' >> "$STAGE/DEBIAN/control"
fi
# Build to a temporary path and publish only a valid, complete archive.
echo "[DEB 4/4] Creating package..."
dpkg-deb --root-owner-group --build "$STAGE" "$TEMP_DEB" || die "dpkg-deb failed."
dpkg-deb --info "$TEMP_DEB" || die "The package failed validation."
chmod 0644 "$TEMP_DEB"
mv -f "$TEMP_DEB" "$DEST" || die "Could not move the package to dist/."
[ -s "$DEST" ] || die "The DEB is missing or empty."
printf '\nDEB ready: %s\n' "$DEST"

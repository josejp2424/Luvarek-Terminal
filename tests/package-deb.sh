#!/bin/sh
# Regression test using the actual compiled binary and real dpkg-deb.
# The mock is only dpkg-query, to simulate both owned/unregistered runtimes.
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
build=${1:-"$root/build"}
build=$(CDPATH= cd -- "$build" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
mkdir -p "$work/mock" "$work/source"
cat > "$work/mock/dpkg-query" <<'MOCK'
#!/bin/sh
case "$1" in
    -S)
        [ "${MOCK_UNOWNED:-no}" = no ] || exit 1
        case "$2" in
            *libQt6*) printf 'essora-qt6: %s\n' "$2";;
            *libstdc++*) printf 'libstdc++6:amd64: %s\n' "$2";;
            *libgcc_s*) printf 'libgcc-s1:amd64: %s\n' "$2";;
            *) printf 'libc6:amd64: %s\n' "$2";;
        esac;;
    -W)
        [ "${MOCK_UNOWNED:-no}" = no ] || exit 1
        case "$3" in
            essora-qt6) printf 'installed 6.11.2-1\n';;
            libstdc++6:amd64) printf 'installed 14.2.0-1\n';;
            libgcc-s1:amd64) printf 'installed 14.2.0-1\n';;
            libc6:amd64) printf 'installed 2.41-12\n';;
            *) exit 1;;
        esac;;
    *) exit 1;;
esac
MOCK
chmod +x "$work/mock/dpkg-query"
p="$root/package-deb.sh"
export PATH="$work/mock:$PATH"
"$p" --source "$work/source" --build-dir "$build" --strict-deps > "$work/registered.log"
deb=$(find "$work/source/dist" -name '*.deb' -type f)
dpkg-deb -f "$deb" Depends | grep -F 'essora-qt6 (>= 6.11.2-1)'
dpkg-deb -f "$deb" Depends | grep -F 'libc6 (>= 2.41-12)'
dpkg-deb -c "$deb" | grep -F './usr/bin/luvarek-terminal'
rm -f "$deb"
export MOCK_UNOWNED=yes
if "$p" --source "$work/source" --build-dir "$build" --strict-deps > "$work/strict.log" 2>&1; then
    echo "Strict mode accepted unregistered runtimes" >&2; exit 1
fi
[ -z "$(find "$work/source/dist" -name '*.deb' -type f)" ]
"$p" --source "$work/source" --build-dir "$build" > "$work/local.log" 2>&1
deb=$(find "$work/source/dist" -name '*.deb' -type f)
dpkg-deb -c "$deb" | grep -F './usr/share/doc/luvarek-terminal/local-runtime.txt'
echo "Registered dependency, strict mode, and local packaging tests passed."

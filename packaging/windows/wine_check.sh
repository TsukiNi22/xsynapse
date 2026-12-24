#!/bin/bash
#**************************************************************#
#Edition:
#**  24/12/2026 by Tsukini
#
#File Name:
#**  wine_check.sh
#
#File Description:
#**  wine_check.sh <build folder> <bundle-windows.sh of libx>: the cross built program and its tests through Wine, as on a
#**  machine without MinGW: unzipped in an empty folder, in a new prefix, deleted after. The build folder holds
#**  unit_tests.exe (BUILD_TESTS=ON); xsynapse.exe is at the root of the repository
#**************************************************************#
set -euo pipefail

die() { echo "wine_check: $*" >&2; exit 1; }

build="$(realpath "${1:?build folder}")"
bundle="$(realpath "${2:?bundle-windows.sh of libx}")"
repository="$(cd "$(dirname "$0")/../.." && pwd)"
program="$repository/xsynapse.exe"
tests="$build/unit_tests.exe"
[[ -f "$program" ]] || die "no $program: cross build first"
[[ -f "$tests" ]] || die "no $tests: build with -DBUILD_TESTS=ON"

cache="${XDG_CACHE_HOME:-$HOME/.cache}"
mkdir -p "$cache"
work="$(mktemp -d "$cache/xsynapse-wine.XXXXXX")"
export WINEPREFIX="$work/prefix" WINEDEBUG=-all
unset WINEPATH WINEDLLPATH
# Only the server of this prefix is stopped
trap 'wineserver -k 2> /dev/null || true; rm -rf "$work"' EXIT

bash "$bundle" "$program" "$work/xsynapse-windows-x64.zip" "$repository/LICENSE" "$repository/THIRD_PARTY_NOTICES.md"
bash "$bundle" "$tests" "$work/tests.zip"
empty="$work/empty folder é"
mkdir -p "$empty"
unzip -q "$work/xsynapse-windows-x64.zip" -d "$empty"
unzip -q "$work/tests.zip" -d "$empty"
exe="$empty/xsynapse-windows-x64/xsynapse.exe"

# =========================
# Command line & core
# =========================
wine "$exe" --version
wine "$exe" --help > /dev/null
vault="$(winepath -w "$work/vault é")"
wine "$exe" vault add smoke "$vault"
wine "$exe" write $'# Smoke test\n== fact\nanswer: forty two'
found="$(wine "$exe" find forty)"
[[ "$found" == *"Smoke test"* ]] || die "the note is not found: $found"
hello='{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-06-18","capabilities":{},"clientInfo":{"name":"smoke","version":"1"}}}'
answer="$(echo "$hello" | wine "$exe" mcp)"
[[ "$answer" == *serverInfo* ]] || die "the MCP server did not answer: $answer"

# =========================
# Window
# =========================
if [[ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]]; then
    wine "$exe" gui &
    window=$!
    sleep 10
    kill -0 "$window" 2> /dev/null || die "the window closed by itself"
    wineserver -k
    wait "$window" || true
else
    echo "wine_check: window not proven: no display"
fi

# =========================
# Unit tests
# =========================
wine "$empty/tests/unit_tests.exe"
echo "wine_check: ok"

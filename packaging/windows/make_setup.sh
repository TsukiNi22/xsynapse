#!/bin/bash
#**************************************************************#
#Edition:
#**  24/12/2026 by Tsukini
#
#File Name:
#**  make_setup.sh
#
#File Description:
#**  make_setup.sh <portable.zip> <setup.exe>: adds to the zip the licences of the DLLs it ships, then builds the setup
#**  from it. Needs the MinGW sysroot of Fedora (rpm), zip, unzip and makensis (mingw32-nsis)
#**************************************************************#
set -euo pipefail

die() { echo "make_setup: $*" >&2; exit 1; }

zip_file="$(realpath "${1:?portable zip}")"
setup="$(realpath -m "${2:?setup.exe}")"
sysroot="${MINGW_SYSROOT:-/usr/x86_64-w64-mingw32/sys-root/mingw}"
here="$(cd "$(dirname "$0")" && pwd)"
version="$(sed -nE 's/^project\(.*VERSION ([0-9]+\.[0-9]+\.[0-9]+).*/\1/p' "$here/../../CMakeLists.txt" | head -1)"
[[ -n "$version" ]] || die "no version in CMakeLists.txt"
for tool in makensis zip unzip rpm; do
    command -v "$tool" > /dev/null || die "$tool missing"
done

work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
unzip -q "$zip_file" -d "$work"
name="$(basename "$zip_file" .zip)"
folder="$work/$name"
[[ -f "$folder/xsynapse.exe" ]] || die "no $name/xsynapse.exe in $zip_file"

# =========================
# Licences of the DLLs
# =========================
# The texts of the package each DLL comes from, else of the native package of the same project
mkdir -p "$folder/licenses"
: > "$folder/licenses/packages.txt"
while read -r dll; do
    file="$(find "$sysroot/bin" "$sysroot/lib/qt6/plugins" -name "$(basename "$dll")" -print -quit)"
    [[ -n "$file" ]] || die "$dll is not from the sysroot: its licence is unknown"
    package="$(rpm -qf --qf '%{NAME}' "$file")"
    rpm -q --qf "$dll: %{NAME} %{VERSION}, %{LICENSE}, %{URL}\n" "$package" >> "$folder/licenses/packages.txt"
    [[ -d "$folder/licenses/$package" ]] && continue
    native="${package#mingw64-}"
    for source in "$package" "$native-libs" "$native"; do
        rpm -q "$source" > /dev/null 2>&1 || continue
        texts="$(rpm -qL "$source")"
        [[ "$texts" == /* ]] || continue
        mkdir -p "$folder/licenses/$package"
        while read -r text; do
            cp -r "$text" "$folder/licenses/$package/"
        done <<< "$texts"
        break
    done
    [[ -d "$folder/licenses/$package" ]] || echo "make_setup: warning: no licence text for $package" >&2
done < <(find "$folder" -name '*.dll' -printf '%P\n' | sort)

rm -f "$zip_file"
(cd "$work" && zip -qr "$zip_file" "$name")

# =========================
# Setup
# =========================
# What the uninstaller removes: the files, then the folders left empty, deepest first
(
    cd "$folder"
    find . -type f -printf '%P\n' | sed 's|/|\\|g; s|.*|Delete "$INSTDIR\\&"|'
    find . -depth -mindepth 1 -type d -printf '%P\n' | sed 's|/|\\|g; s|.*|RMDir "$INSTDIR\\&"|'
) > "$work/uninstall-files.nsh"
makensis -V2 -DVERSION="$version" -DSOURCE="$folder" -DFILES="$work/uninstall-files.nsh" -DOUTFILE="$setup" \
    "$here/xsynapse.nsi"
echo "make_setup: $setup ($(du -h "$setup" | cut -f1))"

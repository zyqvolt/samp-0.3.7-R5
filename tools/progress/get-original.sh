#!/usr/bin/env bash
# Get the original SA-MP 0.3.7-R5 samp.dll to compare against. The installer is only unpacked
# with 7-Zip, never run. Both the installer and samp.dll are checked by SHA-256.
# Usage: get-original.sh <dir>   -> <dir>/samp.dll
set -euo pipefail
D=$(realpath -m "$1"); mkdir -p "$D"
DLL_SHA=b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2
if [ -f "$D/samp.dll" ] && echo "$DLL_SHA  $D/samp.dll" | sha256sum -c --quiet 2>/dev/null; then exit 0; fi
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
curl -fsSL -A "Mozilla/5.0" -o "$T/installer.exe" "https://gta-multiplayer.cz/downloads/sa-mp-0.3.7-R5-2-MP-install.exe"
echo "24dfda73544203fa88e1c07960f630deee736edadf63338ec5fa0a5ad08bb079  $T/installer.exe" | sha256sum -c --quiet
7z e -y -bso0 -bsp0 -o"$T/x" "$T/installer.exe" samp.dll
echo "$DLL_SHA  $T/x/samp.dll" | sha256sum -c --quiet
cp "$T/x/samp.dll" "$D/samp.dll"
echo "original samp.dll ready: $D/samp.dll"

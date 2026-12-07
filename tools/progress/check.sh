#!/usr/bin/env bash
# Edit-build-diff loop for one function (about 10 s per changed .cpp).
# Usage: tools/progress/check.sh '<function name or substring>'
# Env: R5_TOOLS (toolchain dir), R5_ORIG (original samp.dll), R5_TSV (functions.tsv from the last full compare)
set -euo pipefail
cd "$(dirname "$0")/../.."
: "${R5_TOOLS:=/dev/shm/r5-tools}" "${R5_ORIG:=/dev/shm/r5-original/x/samp.dll}" "${R5_TSV:=/dev/shm/r5-tools/functions.tsv}"
python3 tools/progress/build.py . "$R5_TOOLS" | grep -v "compiling 0 of" || true
python3 tools/progress/diff.py "$R5_TSV" "$R5_ORIG" build/binaries/Release/samp.dll "$1" --map build/binaries/Release/samp.map

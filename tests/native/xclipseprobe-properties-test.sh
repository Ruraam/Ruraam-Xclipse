#!/bin/sh
set -eu
ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
CC=${CC:-clang}; OUTDIR=${OUTDIR:-"$ROOT/work/native-tests"}
mkdir -p "$OUTDIR"
VULKAN_FLAGS=
if [ -n "${VULKAN_INCLUDE:-}" ]; then VULKAN_FLAGS="-I$VULKAN_INCLUDE"; fi
# shellcheck disable=SC2086
"$CC" -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address -fno-omit-frame-pointer $VULKAN_FLAGS \
  -I"$ROOT/integration/omalauncher/files/app/src/main/cpp" \
  "$ROOT/tests/native/xclipseprobe-properties-test.c" -o "$OUTDIR/xclipseprobe-properties-test"
ASAN_OPTIONS=detect_leaks=1 "$OUTDIR/xclipseprobe-properties-test"

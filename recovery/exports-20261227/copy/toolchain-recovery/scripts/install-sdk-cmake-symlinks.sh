#!/usr/bin/env bash
# Reconstructed SDK cmake symlinks for an aarch64 PRoot.
#
# Evidence in the original PRoot (2026-12-10 18:58):
#   /opt/android-sdk/cmake/3.22.1/bin/cmake -> /usr/bin/cmake
#   /opt/android-sdk/cmake/3.22.1/bin/ninja -> /usr/bin/ninja
# while cpack/ctest in the same directory are still the x86_64 ELF
# binaries from the cmake;3.22.1 SDK package (unused by the AGP build).
# AGP therefore ran system CMake 4.5.1 and Ninja 1.13.2 through the
# "3.22.1" path (CMakeCache shows /usr/share/cmake modules, 4.5.1).
#
# Without --apply it only prints what it would do.
set -euo pipefail

SDK="${ANDROID_HOME:-/opt/android-sdk}"
DIR="$SDK/cmake/3.22.1/bin"
APPLY=0
[ "${1:-}" = "--apply" ] && APPLY=1
LABEL=""
[ "$APPLY" = 1 ] && LABEL="apply: "

[ -d "$DIR" ] || { echo "no SDK cmake dir at $DIR; install cmake;3.22.1 first" >&2; exit 1; }

for pair in "cmake /usr/bin/cmake" "ninja /usr/bin/ninja"; do
  set -- $pair
  echo "${LABEL}$DIR/$1 -> $2"
  [ "$APPLY" = 1 ] || continue
  ln -sfn "$2" "$DIR/$1"
done

[ "$APPLY" = 1 ] || echo "(dry run; re-run with --apply in the target PRoot)"

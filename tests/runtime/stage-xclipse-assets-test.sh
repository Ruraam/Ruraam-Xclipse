#!/bin/sh
set -eu
ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$ROOT/work"; TMP=$(mktemp -d "$ROOT/work/stage-test.XXXXXX")
trap 'rm -rf "$TMP"' EXIT HUP INT TERM
STAGE="$ROOT/scripts/stage-xclipse-assets.sh"
make_src() { d=$1; marker=$2; mkdir -p "$d"; printf 'patch-%s\n' "$marker" > "$d/0001-wsi-drm-no-implicit-sync-for-cpu-shm.patch"; printf 'metadata-%s\n' "$marker" > "$d/METADATA.txt"; printf 'license-%s\n' "$marker" > "$d/MESA-LICENSE.rst"; printf 'notices-%s\n' "$marker" > "$d/MESA-THIRD-PARTY-NOTICES.md"; (cd "$d" && sha256sum 0001-wsi-drm-no-implicit-sync-for-cpu-shm.patch METADATA.txt MESA-LICENSE.rst MESA-THIRD-PARTY-NOTICES.md > SHA256SUMS); }
make_src "$TMP/one" one; sh "$STAGE" "$TMP/one" "$TMP/current"; test -L "$TMP/current"; first=$(readlink "$TMP/current"); grep -q metadata-one "$TMP/current/METADATA.txt"
make_src "$TMP/two" two; sh "$STAGE" "$TMP/two" "$TMP/current"; second=$(readlink "$TMP/current"); test "$first" != "$second"; grep -q metadata-two "$TMP/current/METADATA.txt"
printf 'tampered\n' >> "$TMP/two/METADATA.txt"
if sh "$STAGE" "$TMP/two" "$TMP/current" >"$TMP/fail.log" 2>&1; then echo "FAIL: corrupt manifest accepted" >&2; exit 1; fi
test "$(readlink "$TMP/current")" = "$second"; grep -q metadata-two "$TMP/current/METADATA.txt"
echo "stage-xclipse-assets-test: PASS (atomic pointer preserved on hash failure)"

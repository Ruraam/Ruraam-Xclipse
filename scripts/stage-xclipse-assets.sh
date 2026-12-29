#!/bin/sh
# Immutable hash-verified bundle; atomically replace a symlink destination.
set -eu
ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
SOURCE=${1:-"$ROOT/integration/omalauncher/files/app/src/main/assets/xclipse"}
DEST=${2:?usage: stage-xclipse-assets.sh [source-dir] <destination-symlink>}
if [ ! -d "$SOURCE" ] || [ ! -f "$SOURCE/SHA256SUMS" ]; then
  echo "error: source or manifest missing" >&2
  exit 1
fi
(cd "$SOURCE" && sha256sum -c SHA256SUMS)
PARENT=$(dirname -- "$DEST"); BASE=$(basename -- "$DEST"); mkdir -p "$PARENT"
if [ -e "$DEST" ] && [ ! -L "$DEST" ]; then echo "error: destination is not a symlink; refusing non-atomic replacement" >&2; exit 1; fi
MANIFEST_SHA=$(sha256sum "$SOURCE/SHA256SUMS" | awk '{print $1}')
BUNDLE="$PARENT/.$BASE.bundle.$MANIFEST_SHA"
STAGE=$(mktemp -d "$PARENT/.$BASE.stage.XXXXXX"); LINK_TMP="$PARENT/.$BASE.link.$$"
cleanup() {
  [ -z "$STAGE" ] || rm -rf -- "$STAGE"
  [ -z "$LINK_TMP" ] || rm -f -- "$LINK_TMP"
}
trap cleanup EXIT HUP INT TERM
cp "$SOURCE/SHA256SUMS" "$STAGE/"
for name in 0001-wsi-drm-no-implicit-sync-for-cpu-shm.patch METADATA.txt MESA-LICENSE.rst MESA-THIRD-PARTY-NOTICES.md; do cp "$SOURCE/$name" "$STAGE/$name"; done
(cd "$STAGE" && sha256sum -c SHA256SUMS)
if [ -e "$BUNDLE" ]; then (cd "$BUNDLE" && sha256sum -c SHA256SUMS); rm -rf -- "$STAGE"; else mv -- "$STAGE" "$BUNDLE"; STAGE=; fi
ln -s "$(basename -- "$BUNDLE")" "$LINK_TMP"
mv -Tf -- "$LINK_TMP" "$DEST"; LINK_TMP=
echo "stage-xclipse-assets: atomic switch -> $DEST -> $(basename -- "$BUNDLE")"

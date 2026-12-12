#!/bin/sh
# Staging alias test: stage the validated Zink bundle into a temporary
# rootfs and verify the unversioned aliases are relative links that stay
# inside the bundle, then verify --remove deletes them with the bundle.
#
# Usage: tests/runtime/staging-alias-test.sh <zink-prefix>
#   <zink-prefix>  install prefix from build-mesa-zink.sh (lib/*.so.1.0.0
#                  layout), or a directory with that lib/ layout.
set -eu
ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
[ -n "${1:-}" ] && [ -d "$1/lib" ] || { echo "usage: $0 <zink-prefix>" >&2; exit 2; }
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
ROOTFS="$TMP/rootfs"
mkdir -p "$ROOTFS/usr/lib" "$ROOTFS/lib"
for dep in libSPIRV-Tools.so libdrm.so.2 libwayland-client.so.0; do
    [ -e "/usr/lib/$dep" ] && ln -s "/usr/lib/$dep" "$ROOTFS/usr/lib/$dep"
done
[ -e /lib/libc.so.6 ] && ln -s /lib/libc.so.6 "$ROOTFS/lib/libc.so.6"
sh "$ROOT/scripts/install/stage-runtime.sh" "$1" "" "$ROOTFS"
DEST="$ROOTFS/usr/local/share/omalauncher/ruraam-zink/lib"
[ "$(readlink "$DEST/libEGL.so")" = "libEGL.so.1" ] || { echo "FAIL: libEGL.so target"; exit 1; }
[ "$(readlink "$DEST/libGLESv2.so")" = "libGLESv2.so.2" ] || { echo "FAIL: libGLESv2.so target"; exit 1; }
[ -f "$DEST/libEGL.so" ] && [ -f "$DEST/libGLESv2.so" ] || { echo "FAIL: dangling alias"; exit 1; }
case "$(readlink "$DEST/libEGL.so")" in *[!A-Za-z0-9._-]*) echo "FAIL: alias target not a bare filename"; exit 1;; esac
echo "staging-alias-test: aliases OK inside $DEST"
sh "$ROOT/scripts/install/stage-runtime.sh" --remove "$ROOTFS"
[ ! -e "$DEST/libEGL.so" ] || { echo "FAIL: alias survived --remove"; exit 1; }
echo "staging-alias-test: --remove OK"

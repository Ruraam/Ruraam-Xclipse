#!/bin/sh
# Fixture test for scripts/install/stage-runtime.sh (direct + GLVND modes).
# Uses dummy libraries and generated manifests in a temp rootfs; nothing
# outside the temp directory is touched. Run in the CI static job.
set -eu

ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
STAGE="$ROOT/scripts/install/stage-runtime.sh"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT INT TERM

mkprefix() { # dir manifest-content-mode files...
    d=$1; mode=$2
    mkdir -p "$d/lib/gbm"
    if [ "$mode" = direct ]; then
        for f in libEGL.so.1.0.0 libGLESv2.so.2.0.0 libgallium-27.0.0-devel.so libgbm.so.1.0.0; do
            printf 'dummy %s %s\n' "$mode" "$f" > "$d/lib/$f"
        done
    else
        for f in libEGL_mesa.so.0 libgallium-27.0.0-devel.so libgbm.so.1.0.0; do
            printf 'dummy %s %s\n' "$mode" "$f" > "$d/lib/$f"
        done
    fi
    printf 'dummy %s dri_gbm\n' "$mode" > "$d/lib/gbm/dri_gbm.so"
    (cd "$d/lib" && sha256sum lib*.so* gbm/dri_gbm.so) > "$d/SHA256SUMS"
}

ROOTFS=$TMP/rootfs
mkdir -p "$ROOTFS/usr/lib"
for dep in libSPIRV-Tools.so libdrm.so.2 libwayland-client.so.0; do
    : > "$ROOTFS/usr/lib/$dep"
done

mkprefix "$TMP/direct-prefix" direct
ZINK_MANIFEST="$TMP/direct-prefix/SHA256SUMS" sh "$STAGE" "$TMP/direct-prefix" "" "$ROOTFS" > "$TMP/direct.out" 2>&1
DLIB="$ROOTFS/usr/local/share/omalauncher/ruraam-zink/lib"
if ! [ -f "$DLIB/libEGL.so.1" ] || ! [ -f "$DLIB/libgallium-27.0.0-devel.so" ]; then echo "FAIL direct layout"; cat "$TMP/direct.out"; exit 1; fi
[ "$(readlink "$DLIB/libEGL.so")" = "libEGL.so.1" ] || { echo "FAIL direct libEGL alias"; exit 1; }
[ "$(readlink "$DLIB/libGLESv2.so")" = "libGLESv2.so.2" ] || { echo "FAIL direct libGLESv2 alias"; exit 1; }
echo "ok direct staging"

mkprefix "$TMP/glvnd-prefix" glvnd
RURAAM_STAGE_MODE=glvnd ZINK_MANIFEST="$TMP/glvnd-prefix/SHA256SUMS" sh "$STAGE" "$TMP/glvnd-prefix" "" "$ROOTFS" > "$TMP/glvnd.out" 2>&1
GLIB="$ROOTFS/usr/local/share/omalauncher/ruraam-glvnd/lib"
if ! [ -f "$GLIB/libEGL_mesa.so.0" ] || ! [ -f "$GLIB/libgbm.so.1" ]; then echo "FAIL glvnd layout"; cat "$TMP/glvnd.out"; exit 1; fi
[ "$(readlink "$GLIB/libEGL_mesa.so")" = "libEGL_mesa.so.0" ] || { echo "FAIL glvnd vendor alias"; exit 1; }
grep -q 'ruraam-glvnd/lib/libEGL_mesa.so.0' "$ROOTFS/usr/local/share/omalauncher/ruraam-glvnd/share/glvnd/egl_vendor.d/50_ruraam.json" || { echo "FAIL glvnd vendor json"; exit 1; }
echo "ok glvnd staging"

sh "$STAGE" --remove "$ROOTFS" > "$TMP/remove.out" 2>&1
[ ! -e "$ROOTFS/usr/local/share/omalauncher/ruraam-zink" ] || { echo "FAIL remove direct"; exit 1; }
[ ! -e "$ROOTFS/usr/local/share/omalauncher/ruraam-glvnd" ] || { echo "FAIL remove glvnd"; exit 1; }
echo "ok remove both modes"

echo "stage-runtime-test: PASS"

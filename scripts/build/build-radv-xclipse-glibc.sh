#!/bin/sh
# Build RADV-for-Xclipse (glibc variant) at the pinned upstream commit
# with the Ruraam-Xclipse WSI wl_shm patch applied.
#
# Upstream driver: JimVulkan/radv-xclipse (MIT) — see patches/radv/README.md.
# This wrapper only clones/checks out the pin, applies patches/wsi/, then
# runs upstream's own build-glibc.sh. Nothing is installed system-wide.
#
# Overrides:
#   RADV_SRC   existing checkout (must be at the pin; patch must not be applied yet)
#   WORKDIR    clone/build area (default: <repo>/work/radv-xclipse)
#   BUILD_DIR  upstream build directory (default: build-glibc)
#   MANIFEST_OUT  output manifest (default: <BUILD_DIR>/SHA256SUMS)
#   MESON_ARGS extra args forwarded to upstream build via its MESON_ARGS env
# Extra args after -- are forwarded to upstream build-glibc.sh
# (e.g. a Meson cross file for cross builds).
set -eu

PIN=cc87fdf71267dd0acc3b470920a6566a1a46f0be
REPO_URL=https://github.com/JimVulkan/radv-xclipse.git
ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
WORKDIR=${WORKDIR:-"$ROOT/work/radv-xclipse"}
SRC=${RADV_SRC:-"$WORKDIR/src"}

if [ "${1:-}" = "--" ]; then shift; fi

if [ ! -d "$SRC/.git" ]; then
    mkdir -p "$WORKDIR"
    git clone --filter=blob:none --no-checkout "$REPO_URL" "$SRC"
fi
git -C "$SRC" checkout -q "$PIN"
[ "$(git -C "$SRC" rev-parse HEAD)" = "$PIN" ] || {
    echo "error: RADV checkout is not at pin $PIN" >&2; exit 1; }

git -C "$SRC" apply --check "$ROOT/patches/wsi/0001-wsi-drm-no-implicit-sync-for-cpu-shm.recount-fixed.patch"
git -C "$SRC" apply "$ROOT/patches/wsi/0001-wsi-drm-no-implicit-sync-for-cpu-shm.recount-fixed.patch"
echo "build-radv-xclipse-glibc: WSI patch applied on $PIN"

cd "$SRC"
BUILD_DIR=${BUILD_DIR:-build-glibc}
export BUILD_DIR
./build-glibc.sh "$@"
"$ROOT/scripts/build/write-integrity-manifest.sh" \
    "$SRC/$BUILD_DIR/libvulkan_radeon.so" \
    "${MANIFEST_OUT:-$SRC/$BUILD_DIR/SHA256SUMS}" \
    libvulkan_radeon.so

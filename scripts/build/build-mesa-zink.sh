#!/bin/sh
# Build the isolated Mesa Zink/EGL/GLES runtime (no GLVND, Wayland only,
# no Vulkan drivers rebuilt) at the pinned upstream commit with the
# Ruraam-Xclipse functional wl_shm patch applied.
#
# Based on the validated v0.2 configure (toolchain/zink-build/
# build-zink-configfix.sh in the frozen baseline), cleaned of private
# workspace paths and toolchain shims. Installs only under PREFIX.
#
# Overrides:
#   MESA_SRC  existing checkout (must be at the pin; patch not yet applied)
#   WORKDIR   clone/build area (default: <repo>/work/mesa-zink)
#   PREFIX    install prefix (default: $WORKDIR/install)
#   JOBS      parallel ninja jobs (default: 4)
# Writes <PREFIX>/SHA256SUMS after install; pass it to stage-runtime.sh as
# ZINK_MANIFEST when installing a rebuild.
# Phases: configure|build|install|all (default: all)
set -eu

PIN=f390577db1be8de4f694254f558a8ec6a48ab38e
REPO_URL=https://gitlab.freedesktop.org/mesa/mesa.git
ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
WORKDIR=${WORKDIR:-"$ROOT/work/mesa-zink"}
SRC=${MESA_SRC:-"$WORKDIR/src"}
BUILD=${BUILD:-"$WORKDIR/build"}
PREFIX=${PREFIX:-"$WORKDIR/install"}
JOBS=${JOBS:-4}
PHASE=${1:-all}

if [ ! -d "$SRC/.git" ]; then
    mkdir -p "$WORKDIR"
    git clone --filter=blob:none --no-checkout "$REPO_URL" "$SRC"
fi
git -C "$SRC" checkout -q "$PIN"
[ "$(git -C "$SRC" rev-parse HEAD)" = "$PIN" ] || {
    echo "error: Mesa checkout is not at pin $PIN" >&2; exit 1; }

# Apply the cumulative functional patch (0002 contains 0001; do not apply both).
if git -C "$SRC" apply --check "$ROOT/patches/zink/0002-wlshmfix-plus-config-fix-functional.patch" 2>/dev/null; then
    git -C "$SRC" apply "$ROOT/patches/zink/0002-wlshmfix-plus-config-fix-functional.patch"
    echo "build-mesa-zink: functional wl_shm patch applied on $PIN"
elif git -C "$SRC" apply -R --check "$ROOT/patches/zink/0002-wlshmfix-plus-config-fix-functional.patch" 2>/dev/null; then
    echo "build-mesa-zink: functional wl_shm patch already applied"
else
    echo "error: functional patch neither applies nor is already applied" >&2; exit 1
fi

configure() {
    meson setup "$BUILD" "$SRC" \
        -Dbuildtype=release -Db_ndebug=true \
        -Dprefix="$PREFIX" \
        -Dplatforms=wayland \
        -Dgallium-drivers=zink \
        -Dvulkan-drivers= \
        -Degl=enabled -Dgbm=enabled -Dglx=disabled \
        -Dopengl=true -Dgles1=disabled -Dgles2=enabled \
        -Dglvnd=disabled \
        -Dllvm=disabled -Dzstd=disabled -Dlmsensors=disabled \
        -Dperfetto=false -Dvalgrind=disabled -Dlibunwind=disabled \
        -Dtools= -Dvulkan-layers= \
        -Dxmlconfig=enabled \
        --force-fallback-for=libdrm,expat,zlib,wayland-protocols \
        -Dlibdrm:default_library=static -Dexpat:default_library=static \
        -Dzlib:default_library=static -Dwayland-protocols:tests=false \
        -Dc_args=-march=armv8.2-a -Dcpp_args=-march=armv8.2-a
}

write_manifest() {
    [ -f "$PREFIX/lib/libgallium-27.0.0-devel.so" ] || {
        echo "error: install incomplete under $PREFIX/lib" >&2; exit 1; }
    (
        cd "$PREFIX/lib"
        sha256sum libEGL.so.1.0.0 libGLESv2.so.2.0.0 \
            libgallium-27.0.0-devel.so libgbm.so.1.0.0
        [ ! -f gbm/dri_gbm.so ] || sha256sum gbm/dri_gbm.so
    ) > "$PREFIX/SHA256SUMS"
    echo "wrote $PREFIX/SHA256SUMS"
}

case "$PHASE" in
    configure) configure ;;
    build)     ninja -C "$BUILD" -j"$JOBS" ;;
    install)   ninja -C "$BUILD" install; write_manifest ;;
    all)       configure; ninja -C "$BUILD" -j"$JOBS"; ninja -C "$BUILD" install; write_manifest ;;
    *) echo "usage: $0 [configure|build|install|all]" >&2; exit 2 ;;
esac

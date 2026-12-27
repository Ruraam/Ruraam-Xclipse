#!/bin/sh
# Build the Mesa Zink EGL/GLES runtime used by the Xclipse staging (no GLVND).
# Validated configuration (see BUILD.md): Mesa f390577db1be8de4f694254f558a8ec6a48ab38e
# with patches/0001-egl-wayland-wl-shm-render-node-fallback.patch and
# patches/0005-wlshmfix-plus-config-fix-functional.patch applied.
# Required environment: MESA_SRC (patched Mesa tree), CC/CXX (aarch64-capable),
# meson + ninja. Optional: BUILD, PREFIX, EXTRA_MESON_ARGS (e.g. -Dc_args=-march=armv8.2-a).
set -eu
MESA_SRC=${MESA_SRC:?set MESA_SRC to the patched Mesa tree}
BUILD=${BUILD:-mesa-zink-build}
PREFIX=${PREFIX:-mesa-zink-install}
meson setup "$BUILD" "$MESA_SRC" \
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
    ${EXTRA_MESON_ARGS:-}
ninja -C "$BUILD"
ninja -C "$BUILD" install
echo "install prefix: $PREFIX"

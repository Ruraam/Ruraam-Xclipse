#!/bin/sh
# Reconstruction isolee Zink/EGL/GLES sans GLVND (v0.2-Zink, GO proprietaire).
# Nouveau prefixe .work/zink/install-wayland-config-fix (aucune contamination du build glvnd precedent).
# Aucun pilote Vulkan reconstruit, aucune execution GPU, rien dans /usr.
set -eu
WS=/root/Ruraam-Xclipse-dev
SRC=$WS/.work/zink/mesa-src
BUILD=$WS/.work/zink/build-zink-configfix
PREFIX=$WS/.work/zink/install-wayland-config-fix

. "$WS/.tools/env.sh"
export PATH="$WS/.work/zink/tools-root/usr/bin:$WS/.work/kit-tools-test/root/usr/bin:$PATH"
export LD_LIBRARY_PATH="$WS/.work/kit-tools-test/root/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export M4="$WS/.work/zink/tools-root/usr/bin/m4"
export CC="$WS/.tools/arch/usr/bin/gcc" CXX="$WS/.tools/arch/usr/bin/g++"
export LD_PRELOAD="$WS/.work/zink/tools-root/libbison-datadir-shim.so${LD_PRELOAD:+:$LD_PRELOAD}"
export PYTHONPATH="$WS/.venv-dev/lib/python3.14/site-packages${PYTHONPATH:+:$PYTHONPATH}"

phase=${1:-configure}
case "$phase" in
configure)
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
    ;;
build)
    ninja -C "$BUILD" -j4
    ;;
install)
    ninja -C "$BUILD" install
    ;;
*)
    echo "usage: $0 configure|build|install" >&2; exit 2 ;;
esac

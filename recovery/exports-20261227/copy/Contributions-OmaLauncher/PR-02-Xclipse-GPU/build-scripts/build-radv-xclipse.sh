#!/bin/sh
# Build the RADV Vulkan driver for Samsung Xclipse 940 (validated configuration).
# Source: the radv-xclipse tree (Mesa 27.0.0-devel subset, branch radv-glibc,
# commit cc87fdf71267dd0acc3b470920a6566a1a46f0be) with
# mesa-patches/0001-wsi-drm-no-implicit-sync-for-cpu-shm.recount-fixed.patch applied.
# This script only drives the standard Mesa build; adjust MESA_SRC and the
# toolchain variables to your host. The validated binary was stripped and
# hashes to a38bd5478344b37d352d6bf1fc40f00700f9342805ff42f5f1e1e2e9246ed9df;
# a rebuild with a different toolchain will differ and requires updating the
# pins in GpuDrivers.kt and assets/xclipse/SHA256SUMS (see BUILD.md).
set -eu
RADV_SRC=${RADV_SRC:?set RADV_SRC to the patched radv-xclipse tree}
BUILD=${BUILD:-radv-xclipse-build}
meson setup "$BUILD" "$RADV_SRC" \
    -Dbuildtype=release -Db_ndebug=true \
    -Dplatforms=wayland \
    -Dvulkan-drivers=amd \
    -Dgallium-drivers= \
    ${EXTRA_MESON_ARGS:-}
ninja -C "$BUILD"
# The driver is the single libvulkan_radeon.so produced under
# src/vulkan/drivers/amd/radv/ in the build tree; strip it before packaging:
find "$BUILD" -name 'libvulkan_radeon.so' -exec cp {} ./libvulkan_radeon.so \;
${STRIP:-llvm-strip} ./libvulkan_radeon.so
sha256sum ./libvulkan_radeon.so

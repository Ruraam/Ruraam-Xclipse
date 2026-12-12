#!/bin/sh
# Compile the validation probes (tests/) into OUTDIR (default <repo>/work/probes).
# Compile-only: running any probe needs a physical Xclipse GPU and is a
# manual gate — see docs/VALIDATION.md. This script never runs them.
#
# Overrides: CC, OUTDIR, CFLAGS_EXTRA,
#   VULKAN_INCLUDE  dir with vulkan/vulkan.h   (default: pkg-config vulkan / /usr/include)
#   DRM_INCLUDE     dir with amdgpu_drm.h      (default: pkg-config libdrm / /usr/include)
set -eu

ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
OUTDIR=${OUTDIR:-"$ROOT/work/probes"}
CC=${CC:-cc}
mkdir -p "$OUTDIR"

VULKAN_INCLUDE=${VULKAN_INCLUDE:-$(pkg-config --variable=includedir vulkan 2>/dev/null || echo /usr/include)}
# amdgpu_drm.h lives in the libdrm include dir, which is not the bare
# pkg-config "includedir" on Ubuntu (/usr/include/libdrm there, while
# Arch may differ): take the -I flag from `pkg-config --cflags libdrm`
# first, then fall back to the standard candidate dirs. The result is
# verified below, so a wrong guess fails here instead of mid-compile.
if [ -z "${DRM_INCLUDE:-}" ]; then
    if command -v pkg-config >/dev/null 2>&1; then
        DRM_CFLAGS=$(pkg-config --cflags libdrm 2>/dev/null || true)
        # shellcheck disable=SC2086  # intentional word splitting of cflags
        for flag in $DRM_CFLAGS; do
            case $flag in
                -I*) DRM_INCLUDE=${flag#-I}; break ;;
            esac
        done
    fi
fi
if [ -z "${DRM_INCLUDE:-}" ] || [ ! -f "$DRM_INCLUDE/amdgpu_drm.h" ]; then
    for cand in /usr/include/libdrm /usr/include; do
        if [ -f "$cand/amdgpu_drm.h" ]; then DRM_INCLUDE=$cand; break; fi
    done
fi
if [ -z "${DRM_INCLUDE:-}" ] || [ ! -f "$DRM_INCLUDE/amdgpu_drm.h" ]; then
    echo "error: amdgpu_drm.h not found (looked in pkg-config libdrm cflags, /usr/include/libdrm, /usr/include); install libdrm headers or set DRM_INCLUDE" >&2
    exit 1
fi
# gnu17 (not c17): a few verbatim probe sources use POSIX/GNU APIs
# (e.g. O_CLOEXEC) without feature-test macros.
BASE="-std=gnu17 -O2 -Wall -Wextra -Werror ${CFLAGS_EXTRA:-}"
COMMON="$ROOT/tests/common"
WOBJ="$OUTDIR/window.o"
XOBJ="$OUTDIR/xdg-shell-protocol.o"

build() { # output input... -- extra-flags...
    out=$1; shift
    echo "CC $out"
    # shellcheck disable=SC2086
    $CC $BASE "$@" -o "$OUTDIR/$out"
}

# Shared Wayland helpers (window + generated xdg-shell protocol).
# shellcheck disable=SC2086
$CC $BASE -I"$COMMON" -c "$COMMON/window.c" -o "$WOBJ"
# shellcheck disable=SC2086
$CC $BASE -I"$COMMON" -c "$COMMON/xdg-shell-protocol.c" -o "$XOBJ"

VK="-I$VULKAN_INCLUDE -I$DRM_INCLUDE"
# Vulkan probes (contact/device do not render; offscreen/triangle/texture
# need shaders.inc next to the source, kept in-tree).
for spec in \
    "vulkan-contact:$ROOT/tests/vulkan/contact/vulkan-contact.c" \
    "vulkan-enumerate:$ROOT/tests/vulkan/contact/vulkan-enumerate.c" \
    "vulkan-device:$ROOT/tests/vulkan/device/vulkan-device.c" \
    "vulkan-offscreen:$ROOT/tests/vulkan/offscreen/vulkan-offscreen.c" \
    "vulkan-triangle:$ROOT/tests/vulkan/triangle/vulkan-triangle.c" \
    "vulkan-texture:$ROOT/tests/vulkan/texture/vulkan-texture.c" \
; do
    name=${spec%%:*}; src=${spec#*:}
    # shellcheck disable=SC2086
    build "$name" $VK -I"$(dirname -- "$src")" "$src" -lvulkan -ldl
done
# shellcheck disable=SC2086
build drm-b-sysfs $VK "$ROOT/tests/vulkan/device/drm-b-sysfs.c" -ldrm
# shellcheck disable=SC2086
build drm-observer.so $VK -shared -fPIC "$ROOT/tests/vulkan/device/drm-observer.c" -ldl
# shellcheck disable=SC2086
build submit-guard.so $VK -shared -fPIC "$ROOT/tests/vulkan/offscreen/submit-guard.c" -ldl

for name in vulkan-wayland vulkan-wayland-multiframe vulkan-wayland-lifecycle; do
    # shellcheck disable=SC2086
    build "$name" $VK -I"$ROOT/tests/vulkan/wayland" -I"$COMMON" \
        "$ROOT/tests/vulkan/wayland/$name.c" "$WOBJ" "$XOBJ" \
        -lwayland-client -lvulkan -ldl
done
# shellcheck disable=SC2086
build present-shm $VK -I"$COMMON" "$ROOT/tests/vulkan/wayland/present-shm.c" "$WOBJ" "$XOBJ" -lwayland-client

# OpenGL ES probes (Zink): link EGL/GLESv2 directly (system loader here;
# the per-process runtime selection happens at run time via LD_LIBRARY_PATH).
for name in zink-egl-clear zink-egl-triangle zink-egl-texture \
            egl-wayland-config-check libdrm-id-check; do
    # shellcheck disable=SC2086
    build "$name" -I"$DRM_INCLUDE" "$ROOT/tests/gles/$name.c" -lEGL -lGLESv2 -lwayland-client -ldl -lm -ldrm
done
for name in zink-egl-wayland zink-egl-multiframe zink-egl-lifecycle; do
    # shellcheck disable=SC2086
    build "$name" -I"$COMMON" "$ROOT/tests/gles/$name.c" "$WOBJ" "$XOBJ" \
        -lEGL -lGLESv2 -lwayland-client -lwayland-egl -ldl -lm
done

# OpenGL Desktop probes: entry points via eglGetProcAddress (no -lGL).
for name in zink-desktop-final zink-desktop-wayland; do
    # shellcheck disable=SC2086
    build "$name" -I"$COMMON" "$ROOT/tests/opengl/$name.c" "$WOBJ" "$XOBJ" \
        -lEGL -lwayland-client -lwayland-egl -ldl -lm
done

echo "build-probes: done -> $OUTDIR"

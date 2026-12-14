#!/bin/sh
# Stage the Ruraam-Xclipse runtime into explicit, opt-in prefixes.
# Never writes outside the given rootfs prefix, never touches /usr/lib Mesa.
#
# Usage:
#   stage-runtime.sh <zink-prefix> [radv-so] [rootfs-prefix]
#   stage-runtime.sh --remove <rootfs-prefix>
#
# <zink-prefix>  install prefix produced by build-mesa-zink.sh
#                (contains lib/libEGL.so.1.0.0, libgallium-*.so, ...)
# [radv-so]      optional stripped RADV driver
# [rootfs-prefix] guest rootfs to stage into (default: /)
#
# Manifest / hash policy:
#   ZINK_MANIFEST  path to a build manifest (`sha256sum` format). Defaults to
#                  <zink-prefix>/SHA256SUMS when present, otherwise the
#                  historical v0.2 reference runtime/validated-artifacts.sha256.
#   RADV_MANIFEST  path to a build manifest for the RADV .so. If unset, the
#                  historical v0.2 hash is accepted; any other build must pass
#                  its own manifest.
# The manifest is a build input, not a signature. Obtain it from the same
# trusted build that produced the libraries, then verify it against
# runtime/validated-artifacts.sha256 only when reproducing the v0.2 baseline.
#
# RURAAM_STAGE_MODE=glvnd stages the GLVND-vendor bundle instead of the
# direct bundle (same <zink-prefix> argument then points at a GLVND Mesa
# build: libEGL_mesa.so.0, libgbm.so.1.0.0, libgallium, gbm/dri_gbm.so).
# Default (direct) is unchanged from v0.2.x.
#
# Layout created under <rootfs-prefix> (same paths as the launcher toggle):
#   usr/local/share/omalauncher/ruraam-zink/lib/<soname-named zink libs>
#   usr/local/share/omalauncher/ruraam-zink/lib/libEGL.so -> libEGL.so.1
#   usr/local/share/omalauncher/ruraam-zink/lib/libGLESv2.so -> libGLESv2.so.2
#   usr/local/lib64/libvulkan_radeon_xclipse.so          (if radv-so given)
#   usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json
# --remove deletes exactly those staged paths (and the obsolete
# usr/local/ruraam-zink prefix from earlier versions).
set -eu

ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
HISTORICAL="$ROOT/runtime/validated-artifacts.sha256"
RADV_SHA256=a38bd5478344b37d352d6bf1fc40f00700f9342805ff42f5f1e1e2e9246ed9df
ZINK_LIBS="libEGL.so.1.0.0 libGLESv2.so.2.0.0 libgallium-27.0.0-devel.so libgbm.so.1.0.0"
# soname-named copies staged in the launcher layout
ZINK_STAGED="libEGL.so.1 libGLESv2.so.2 libgallium-27.0.0-devel.so libgbm.so.1 gbm/dri_gbm.so"
ZINK_DEPS="libSPIRV-Tools.so libdrm.so.2 libwayland-client.so.0"
# Direct ELF dependencies of the RADV driver; all are pulled by Arch's mesa
# package, but a minimal rootfs must be checked before staging.
RADV_DEPS="libelf.so.1 libxcb-dri3.so.0 libwayland-client.so.0 libxcb.so.1 \
libX11-xcb.so.1 libxcb-present.so.0 libxcb-xfixes.so.0 libxcb-sync.so.1 \
libxcb-randr.so.0 libxcb-shm.so.0 libxshmfence.so.1 libdisplay-info.so.3 \
libudev.so.1 libSPIRV-Tools.so libstdc++.so.6 libgcc_s.so.1"

staged_paths() { # rootfs-prefix
    printf '%s\n' \
        "$1/usr/local/share/omalauncher/ruraam-zink" \
        "$1/usr/local/share/omalauncher/ruraam-glvnd" \
        "$1/usr/local/ruraam-zink" \
        "$1/usr/local/lib64/libvulkan_radeon_xclipse.so" \
        "$1/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json"
}

# sha256 of the file named $2 in manifest $1, or empty.
manifest_hash() { # manifest name
    [ -f "$1" ] || return 0
    awk -v name="$2" '
        $0 ~ /^#/ || NF < 2 { next }
        { n = $2; sub(/^\*/, "", n) }
        n == name { print $1; found = 1; exit }
        END { if (!found) exit 0 }
    ' "$1"
}

check_hash() { # file expected manifest label
    file=$1 expected=$2 manifest=$3 label=$4
    [ -f "$file" ] || { echo "error: missing $label: $file" >&2; exit 1; }
    got=$(sha256sum "$file" | awk '{print $1}')
    [ -n "$expected" ] || {
        echo "error: $label is not listed in $manifest" >&2
        echo "       rebuild it with scripts/build or pass the matching manifest." >&2
        exit 1
    }
    [ "$got" = "$expected" ] || {
        echo "error: $label SHA-256 $got != manifest $expected ($manifest)" >&2
        exit 1
    }
}

elf_glibc_max() { # file
    if command -v objdump >/dev/null 2>&1; then
        objdump -T "$1" 2>/dev/null | grep -o 'GLIBC_[0-9][0-9.]*' | sort -Vu | tail -n 1
    elif command -v readelf >/dev/null 2>&1; then
        readelf --dyn-syms --wide "$1" 2>/dev/null | grep -o 'GLIBC_[0-9][0-9.]*' | sort -Vu | tail -n 1
    else
        echo "error: neither objdump nor readelf found; install binutils to check GLIBC" >&2
        exit 1
    fi
}

if [ "${1:-}" = "--remove" ]; then
    [ -n "${2:-}" ] || { echo "usage: $0 --remove <rootfs-prefix>" >&2; exit 2; }
    staged_paths "$2" | while IFS= read -r p; do rm -rf -- "$p"; echo "removed $p"; done
    exit 0
fi

[ -n "${1:-}" ] || { echo "usage: $0 <zink-prefix> [radv-so] [rootfs-prefix]" >&2; exit 2; }
ZINK_PREFIX=$1
RADV_SO=${2:-}
ROOTFS=${3:-/}

[ -d "$ZINK_PREFIX/lib" ] || { echo "error: $ZINK_PREFIX/lib not found (build Mesa Zink first)" >&2; exit 1; }

ZINK_MANIFEST=${ZINK_MANIFEST:-}
if [ -z "$ZINK_MANIFEST" ] && [ -f "$ZINK_PREFIX/SHA256SUMS" ]; then
    ZINK_MANIFEST=$ZINK_PREFIX/SHA256SUMS
fi
[ -n "$ZINK_MANIFEST" ] || ZINK_MANIFEST=$HISTORICAL
[ -f "$ZINK_MANIFEST" ] || { echo "error: manifest not found: $ZINK_MANIFEST" >&2; exit 1; }

# Refuse to stage onto a rootfs whose glibc is too old for libgallium.
GALLIUM=$(echo "$ZINK_PREFIX"/lib/libgallium-*.so)
if [ -f "$GALLIUM" ]; then
    if elf_glibc_max "$GALLIUM" | grep -q 'GLIBC_2.43'; then
        libc="$ROOTFS/lib/libc.so.6"
        [ -f "$libc" ] || libc="$ROOTFS/usr/lib/libc.so.6"
        if [ -f "$libc" ] && ! strings "$libc" | grep -q 'GLIBC_2.43'; then
            echo "error: $libc lacks GLIBC_2.43 (required by libgallium)" >&2; exit 1
        fi
    fi
fi

# libgallium and libEGL link these from the rootfs; the staged bundle does not
# carry them.
require_deps() { # label deps...
    label=$1
    shift
    for dep in "$@"; do
        found=
        for dir in usr/lib usr/lib64 lib lib64; do
            if [ -e "$ROOTFS/$dir/$dep" ]; then found=1; break; fi
        done
        [ -n "$found" ] || {
            echo "error: rootfs $ROOTFS lacks $dep (required by $label)" >&2
            echo "       install it (Arch: pacman -S spirv-tools libdrm wayland) before staging." >&2
            exit 1
        }
    done
}
# shellcheck disable=SC2086  # intentional word splitting of the dependency list
require_deps "libgallium/libEGL" $ZINK_DEPS

if [ "${RURAAM_STAGE_MODE:-direct}" != "glvnd" ]; then
DEST_LIB="$ROOTFS/usr/local/share/omalauncher/ruraam-zink/lib"
mkdir -p "$DEST_LIB/gbm"
# shellcheck disable=SC2086  # intentional word splitting of the library list
for lib in $ZINK_LIBS; do
    [ -f "$ZINK_PREFIX/lib/$lib" ] || { echo "error: missing $ZINK_PREFIX/lib/$lib" >&2; exit 1; }
    check_hash "$ZINK_PREFIX/lib/$lib" "$(manifest_hash "$ZINK_MANIFEST" "$lib")" "$ZINK_MANIFEST" "$lib"
done
install -m755 "$ZINK_PREFIX/lib/libEGL.so.1.0.0" "$DEST_LIB/libEGL.so.1"
install -m755 "$ZINK_PREFIX/lib/libGLESv2.so.2.0.0" "$DEST_LIB/libGLESv2.so.2"
install -m755 "$ZINK_PREFIX"/lib/libgallium-*.so "$DEST_LIB/"
install -m755 "$ZINK_PREFIX/lib/libgbm.so.1.0.0" "$DEST_LIB/libgbm.so.1"
if [ -f "$ZINK_PREFIX/lib/gbm/dri_gbm.so" ]; then
    check_hash "$ZINK_PREFIX/lib/gbm/dri_gbm.so" "$(manifest_hash "$ZINK_MANIFEST" "gbm/dri_gbm.so")" "$ZINK_MANIFEST" "gbm/dri_gbm.so"
    install -m755 "$ZINK_PREFIX/lib/gbm/dri_gbm.so" "$DEST_LIB/gbm/dri_gbm.so"
fi
rm -f "$DEST_LIB/libEGL.so" "$DEST_LIB/libGLESv2.so"
ln -s libEGL.so.1 "$DEST_LIB/libEGL.so"
ln -s libGLESv2.so.2 "$DEST_LIB/libGLESv2.so"
if [ "$(readlink "$DEST_LIB/libEGL.so")" != "libEGL.so.1" ] || [ ! -f "$DEST_LIB/libEGL.so" ]; then
    echo "error: libEGL.so alias verification failed" >&2; exit 1
fi
if [ "$(readlink "$DEST_LIB/libGLESv2.so")" != "libGLESv2.so.2" ] || [ ! -f "$DEST_LIB/libGLESv2.so" ]; then
    echo "error: libGLESv2.so alias verification failed" >&2; exit 1
fi
echo "staged Zink runtime: $DEST_LIB ($ZINK_STAGED) + libEGL.so/libGLESv2.so aliases"
fi

if [ "${RURAAM_STAGE_MODE:-direct}" = "glvnd" ]; then
    GLVND_DEST="$ROOTFS/usr/local/share/omalauncher/ruraam-glvnd/lib"
    GLVND_LIBS="libEGL_mesa.so.0 libgbm.so.1.0.0"
    mkdir -p "$GLVND_DEST/gbm"
    for lib in $GLVND_LIBS; do
        [ -f "$ZINK_PREFIX/lib/$lib" ] || { echo "error: missing $ZINK_PREFIX/lib/$lib" >&2; exit 1; }
        check_hash "$ZINK_PREFIX/lib/$lib" "$(manifest_hash "$ZINK_MANIFEST" "$lib")" "$ZINK_MANIFEST" "$lib"
    done
    install -m755 "$ZINK_PREFIX/lib/libEGL_mesa.so.0" "$GLVND_DEST/libEGL_mesa.so.0"
    check_hash "$GALLIUM" "$(manifest_hash "$ZINK_MANIFEST" "$(basename -- "$GALLIUM")")" "$ZINK_MANIFEST" "$(basename -- "$GALLIUM")"
    install -m755 "$ZINK_PREFIX"/lib/libgallium-*.so "$GLVND_DEST/"
    install -m755 "$ZINK_PREFIX/lib/libgbm.so.1.0.0" "$GLVND_DEST/libgbm.so.1"
    if [ -f "$ZINK_PREFIX/lib/gbm/dri_gbm.so" ]; then
        check_hash "$ZINK_PREFIX/lib/gbm/dri_gbm.so" "$(manifest_hash "$ZINK_MANIFEST" "gbm/dri_gbm.so")" "$ZINK_MANIFEST" "gbm/dri_gbm.so"
        install -m755 "$ZINK_PREFIX/lib/gbm/dri_gbm.so" "$GLVND_DEST/gbm/dri_gbm.so"
    fi
    rm -f "$GLVND_DEST/libEGL_mesa.so" "$GLVND_DEST/libgbm.so"
    ln -s libEGL_mesa.so.0 "$GLVND_DEST/libEGL_mesa.so"
    ln -s libgbm.so.1 "$GLVND_DEST/libgbm.so"
    if [ "$(readlink "$GLVND_DEST/libEGL_mesa.so")" != "libEGL_mesa.so.0" ] || [ ! -f "$GLVND_DEST/libEGL_mesa.so" ]; then
        echo "error: libEGL_mesa.so alias verification failed" >&2; exit 1
    fi
    mkdir -p "$ROOTFS/usr/local/share/omalauncher/ruraam-glvnd/share/glvnd/egl_vendor.d"
    printf '%s\n' '{"file_format_version":"1.0.0","ICD":{"library_path":"/usr/local/share/omalauncher/ruraam-glvnd/lib/libEGL_mesa.so.0"}}' \
        > "$ROOTFS/usr/local/share/omalauncher/ruraam-glvnd/share/glvnd/egl_vendor.d/50_ruraam.json"
    echo "staged GLVND runtime: $GLVND_DEST + vendor manifest (activate with RURAAM_XCLIPSE_MODE=glvnd)"
elif [ "${RURAAM_STAGE_MODE:-direct}" != "direct" ]; then
    echo "error: unknown RURAAM_STAGE_MODE '${RURAAM_STAGE_MODE}' (direct|glvnd)" >&2; exit 1
fi

if [ -n "$RADV_SO" ]; then
    [ -f "$RADV_SO" ] || { echo "error: RADV .so not found: $RADV_SO" >&2; exit 1; }
    got=$(sha256sum "$RADV_SO" | awk '{print $1}')
    expected=
    if [ -n "${RADV_MANIFEST:-}" ]; then
        expected=$(manifest_hash "$RADV_MANIFEST" "$(basename "$RADV_SO")")
        [ -n "$expected" ] || expected=$(manifest_hash "$RADV_MANIFEST" libvulkan_radeon.so)
    elif [ "$got" = "$RADV_SHA256" ]; then
        expected=$got
    fi
    [ -n "$expected" ] || {
        echo "error: RADV .so SHA-256 $got is not the historical v0.2 value and no" >&2
        echo "       RADV_MANIFEST entry was supplied. Rebuild with" >&2
        echo "       scripts/build/build-radv-xclipse-glibc.sh (it writes SHA256SUMS)." >&2
        exit 1
    }
    [ "$got" = "$expected" ] || {
        echo "error: RADV .so SHA-256 $got != manifest $expected" >&2
        exit 1
    }
    # shellcheck disable=SC2086  # intentional word splitting of the dependency list
    require_deps "RADV driver" $RADV_DEPS
    mkdir -p "$ROOTFS/usr/local/lib64"
    install -m755 "$RADV_SO" "$ROOTFS/usr/local/lib64/libvulkan_radeon_xclipse.so"
    mkdir -p "$ROOTFS/usr/local/share/vulkan/icd.d"
    install -m644 "$ROOT/runtime/icd/radeon_xclipse_icd.aarch64.json" \
        "$ROOTFS/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json"
    echo "staged RADV driver + ICD under $ROOTFS/usr/local/…"
fi

echo "stage-runtime: done. Activate per-process with: . $ROOT/runtime/env.sh"

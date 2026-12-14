#!/bin/sh
# Verify that every published functional patch applies (and reverses)
# against the pristine pinned upstream files.
#
# Method: blobless-clone each upstream at its pin, extract only the files
# the patches touch into a sandbox, then git apply --check / apply /
# apply -R --check. Needs network on first run (blob fetches).
#
# Overrides: MESA_GIT_DIR / MESA26_GIT_DIR / RADV_GIT_DIR local clones
# already at the pins (offline use), KEEP_TMP=1 to keep the sandbox.
set -eu

ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
MESA_PIN=f390577db1be8de4f694254f558a8ec6a48ab38e
MESA26_PIN=96cb43121031992b85767f9c1be8f3f48e22b1d2
RADV_PIN=cc87fdf71267dd0acc3b470920a6566a1a46f0be
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT INT TERM
[ -n "${KEEP_TMP:-}" ] && trap - EXIT

clone_at_pin() { # url pin dest [local-src]
    if [ -n "${4:-}" ]; then
        git -C "$4" rev-parse HEAD >/dev/null
        [ "$(git -C "$4" rev-parse HEAD)" = "$2" ] || {
            echo "error: local clone $4 is not at pin $2" >&2; exit 1; }
        printf '%s\n' "$4"; return
    fi
    git clone -q --filter=blob:none --no-checkout "$1" "$3"
    git -C "$3" checkout -q "$2"
    printf '%s\n' "$3"
}

extract_to_sandbox() { # git-dir dest file...
    srcdir=$1; dest=$2; shift 2
    mkdir -p "$dest"
    for f in "$@"; do
        mkdir -p "$dest/$(dirname -- "$f")"
        git -C "$srcdir" show "HEAD:$f" > "$dest/$f"
    done
    git -C "$dest" init -q
}

check_patch() { # sandbox patch label
    echo "check: $3"
    git -C "$1" apply --check "$2"
    git -C "$1" apply "$2"
    git -C "$1" apply -R --check "$2"
    git -C "$1" apply -R "$2"
}

echo "cloning/resolving Mesa $MESA_PIN …"
MESA_DIR=$(clone_at_pin https://gitlab.freedesktop.org/mesa/mesa.git "$MESA_PIN" "$TMP/mesa" "${MESA_GIT_DIR:-}")
echo "cloning/resolving radv-xclipse $RADV_PIN …"
RADV_DIR=$(clone_at_pin https://github.com/JimVulkan/radv-xclipse.git "$RADV_PIN" "$TMP/radv" "${RADV_GIT_DIR:-}")

extract_to_sandbox "$MESA_DIR" "$TMP/sb-mesa" \
    src/egl/drivers/dri2/platform_wayland.c \
    src/gallium/drivers/zink/zink_screen.c \
    src/egl/drivers/dri2/egl_dri2.c \
    src/egl/main/egldevice.c
extract_to_sandbox "$RADV_DIR" "$TMP/sb-radv" \
    src/vulkan/wsi/wsi_common_drm.c

check_patch "$TMP/sb-radv" "$ROOT/patches/wsi/0001-wsi-drm-no-implicit-sync-for-cpu-shm.recount-fixed.patch" "wsi vs radv-xclipse pin"
echo "cloning/resolving Mesa $MESA26_PIN (mesa-system, 26.2.4) …"
MESA26_DIR=$(clone_at_pin https://gitlab.freedesktop.org/mesa/mesa.git "$MESA26_PIN" "$TMP/mesa26" "${MESA26_GIT_DIR:-}")

extract_to_sandbox "$MESA26_DIR" "$TMP/sb-mesa26" \
    src/egl/drivers/dri2/platform_wayland.c \
    src/gallium/drivers/zink/zink_context.c

check_patch "$TMP/sb-mesa26" "$ROOT/patches/mesa-system/0001-egl-wayland-keep-zink-on-shm.patch" "mesa-system 0001 vs mesa 26.2.4 pin"
check_patch "$TMP/sb-mesa26" "$ROOT/patches/mesa-system/0002-zink-acquire-swapchain-resolve-before-use.patch" "mesa-system 0002 vs mesa 26.2.4 pin"
check_patch "$TMP/sb-mesa" "$ROOT/patches/zink/0002-wlshmfix-plus-config-fix-functional.patch" "zink functional (cumulative) vs mesa pin"
check_patch "$TMP/sb-mesa" "$ROOT/patches/zink/0001-egl-wayland-wl-shm-render-node-fallback.patch" "zink 0001 (intermediate) vs mesa pin"
for p in "$ROOT"/patches/zink/history/*.patch; do
    check_patch "$TMP/sb-mesa" "$p" "zink history $(basename -- "$p")"
done

echo "verify-patches: PASS"

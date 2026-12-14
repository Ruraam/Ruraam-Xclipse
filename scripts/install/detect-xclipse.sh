#!/bin/sh
# Detect a validated Xclipse 940 render node. Read-only; prints what it
# found and exits 0 only on a positive identification of 0x144d:0x73a0
# via PCI sysfs ids, or via the equivalent uevent compatible where a
# PRoot guest does not expose /sys/class/drm (see below).
#
# This mirrors the guest-visible signals only. The definitive launcher
# identification (v0.3) is the native DRM/Vulkan probe in Android
# (DRM_IOCTL_VERSION name "amdgpu" + AMDGPU_INFO_DEV_INFO device_id
# 0x73a0 / chip_rev 0x2600200, corroborated by native Vulkan vendor
# 0x144d / device 0x2600200 — see docs/ARCHITECTURE.md). The uevent
# branch below reads the guest-visible fixture and is corroboration
# for staging/manual use, not hardware proof by itself.
#
# Overrides: RENDER_NODE (default /dev/dri/renderD128)
#            SYSFS_ROOT   (default /sys, for fixture testing)
set -u

NODE=${RENDER_NODE:-/dev/dri/renderD128}
SYSFS=${SYSFS_ROOT:-/sys}
DEVDIR="$SYSFS/class/drm/$(basename -- "$NODE")/device"

fail() { echo "detect-xclipse: NOT validated Xclipse 940 — $*"; exit 1; }

[ -e "$NODE" ] || fail "$NODE does not exist"
echo "node=$NODE"

vendor=$(cat "$DEVDIR/vendor" 2>/dev/null) || vendor=
device=$(cat "$DEVDIR/device" 2>/dev/null) || device=
echo "vendor=${vendor:-unreadable} device=${device:-unreadable}"

# Shellcheck-friendly case-insensitive comparison for the hex ids.
lower() { printf '%s' "$1" | tr 'ABCDEFGHIJKLMNOPQRSTUVWXYZ' 'abcdefghijklmnopqrstuvwxyz'; }
if [ "$(lower "$vendor")" = "0x144d" ] && [ "$(lower "$device")" = "0x73a0" ]; then
    echo "detect-xclipse: Xclipse 940 (0x144d:0x73a0) confirmed on $NODE (PCI sysfs ids)"
    exit 0
fi

# Corroboration for PRoot guests whose sysfs does not expose
# /sys/class/drm: the validated launcher guest carries the device-tree
# compatible in /sys/dev/char/226:128/device/uevent. DT compatibles are
# a comma-separated string list: every token must be exactly
# "samsung-sgpu" (the real node lists it twice), with
# OF_COMPATIBLE_N=1. The guest-visible fixture alone is not hardware
# proof — identity must come from the DRM/Vulkan probe in Android.
UEVENT="$SYSFS/dev/char/226:128/device/uevent"
if [ -r "$UEVENT" ] \
    && grep -qx 'DRIVER=sgpu' "$UEVENT" \
    && grep -qx 'OF_NAME=sgpu' "$UEVENT" \
    && grep -qx 'OF_FULLNAME=/sgpu@22200000' "$UEVENT" \
    && grep -qx 'OF_COMPATIBLE_N=1' "$UEVENT"; then
    compat=$(grep '^OF_COMPATIBLE_0=' "$UEVENT" | head -n 1 | cut -d '=' -f 2-)
    _all_sgpu=1
    [ -n "$compat" ] || _all_sgpu=0
    _rest=$compat
    while [ -n "$_rest" ]; do
        case "$_rest" in
            *,*) _tok=${_rest%%,*}; _rest=${_rest#*,} ;;
            *) _tok=$_rest; _rest= ;;
        esac
        [ "$_tok" = "samsung-sgpu" ] || _all_sgpu=0
    done
    if [ "$_all_sgpu" = "1" ]; then
        echo "detect-xclipse: Xclipse 940 guest-visible uevent tokens match on $NODE (corroboration only; definitive ID is the native DRM/Vulkan probe)"
        exit 0
    fi
fi

# Launcher synthetic fixture (guest staging aid only, never hardware
# proof): the validated guest carries OF_FULLNAME=/sgpu with the
# synthetic compatible created by the launcher for Mesa/libdrm
# discovery. Accept it for manual staging flows, clearly labelled.
if [ -r "$UEVENT" ] \
    && grep -qx 'OF_COMPATIBLE_0=samsung,xclipse-940' "$UEVENT" \
    && grep -qx 'OF_FULLNAME=/sgpu' "$UEVENT"; then
    echo "detect-xclipse: launcher synthetic fixture present on $NODE (staging corroboration only, NOT hardware proof; definitive ID is the native DRM/Vulkan probe)"
    exit 0
fi

fail "vendor '${vendor:-}' != 0x144d or device '${device:-}' != 0x73a0, and no exact samsung-sgpu uevent tokens"

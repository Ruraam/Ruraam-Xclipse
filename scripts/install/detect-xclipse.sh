#!/bin/sh
# Detect a validated Xclipse 940 render node. Read-only; prints what it
# found and exits 0 only on a positive identification of 0x144d:0x73a0
# via PCI sysfs ids, or via the equivalent uevent compatible where a
# PRoot guest does not expose /sys/class/drm (see below).
#
# This mirrors the launcher's xclipseIdentity() checks that are reachable
# from Linux (sysfs vendor/device). The Board/SOC fallbacks used inside
# Android (Build.HARDWARE etc.) are not available here by design.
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

# Fallback for PRoot guests whose sysfs does not expose /sys/class/drm:
# in the validated launcher guest the DRM device appears through the
# synthesized /sys/dev/char/226:128/device/uevent, carrying the
# device-tree compatible. This is the same signal the in-guest probes
# verify before touching the GPU.
UEVENT="$SYSFS/dev/char/226:128/device/uevent"
if [ -r "$UEVENT" ] \
    && grep -qx 'OF_COMPATIBLE_0=samsung,xclipse-940' "$UEVENT" \
    && grep -qx 'OF_FULLNAME=/sgpu' "$UEVENT"; then
    echo "detect-xclipse: Xclipse 940 confirmed on $NODE (uevent compatible; PCI ids not exposed in this sysfs)"
    exit 0
fi

fail "vendor '${vendor:-}' != 0x144d or device '${device:-}' != 0x73a0, and no xclipse-940 uevent compatible"

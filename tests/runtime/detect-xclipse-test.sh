#!/bin/sh
# Fixture tests for scripts/install/detect-xclipse.sh (run in CI static job).
# Covers: PCI ids (host path), real Device Tree tokens, the labelled
# guest synthetic fixture, and token contradiction rejection.
set -eu

ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
DETECT="$ROOT/scripts/install/detect-xclipse.sh"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT INT TERM

mkfixture() { # dir uevent-lines...
    d=$1; shift
    mkdir -p "$d/class/drm/renderD128/device" "$d/dev/char/226:128/device" "$d/dev/char/226:0/device"
    : > "$d/renderD128"
    printf '%s\n' "$@" > "$d/dev/char/226:128/device/uevent"
}

run_detect() { # sysfs-dir; echoes exit code
    RENDER_NODE="$1/renderD128" SYSFS_ROOT="$1" sh "$DETECT" > "$1/out.txt" 2>&1
}

expect() { # label want-exit dir needle
    set +e; run_detect "$3"; got=$?; set -e
    if [ "$got" != "$2" ]; then
        echo "FAIL $1: exit $got != $2"; cat "$3/out.txt"; exit 1
    fi
    grep -q "$4" "$3/out.txt" || { echo "FAIL $1: missing '$4'"; cat "$3/out.txt"; exit 1; }
    echo "ok $1"
}

# PCI ids present (host/Android sysfs shape)
d=$TMP/pci; mkfixture "$d" "DRIVER=sgpu"
printf '0x144d\n' > "$d/class/drm/renderD128/device/vendor"
printf '0x73a0\n' > "$d/class/drm/renderD128/device/device"
expect pci-match 0 "$d" "PCI sysfs ids"

# Real Device Tree tokens (duplicated compatible, as on hardware)
d=$TMP/real; mkfixture "$d" \
    "DRIVER=sgpu" "OF_NAME=sgpu" "OF_FULLNAME=/sgpu@22200000" \
    "OF_COMPATIBLE_0=samsung-sgpu,samsung-sgpu" "OF_COMPATIBLE_N=1"
expect real-tokens 0 "$d" "uevent tokens match"

# Launcher synthetic fixture: accepted for staging, clearly NOT proof
d=$TMP/fixture; mkfixture "$d" \
    "OF_FULLNAME=/sgpu" "OF_COMPATIBLE_N=1" "OF_COMPATIBLE_0=samsung,xclipse-940"
expect synthetic-fixture 0 "$d" "NOT hardware proof"

# Contradictory token must be rejected
d=$TMP/bad; mkfixture "$d" \
    "DRIVER=sgpu" "OF_NAME=sgpu" "OF_FULLNAME=/sgpu@22200000" \
    "OF_COMPATIBLE_0=samsung-sgpu,samsung-sgpu-foo" "OF_COMPATIBLE_N=1"
expect bad-token 1 "$d" "NOT validated"

# Missing uevent compatible count must be rejected
d=$TMP/non; mkfixture "$d" \
    "DRIVER=sgpu" "OF_NAME=sgpu" "OF_FULLNAME=/sgpu@22200000" \
    "OF_COMPATIBLE_0=samsung-sgpu,samsung-sgpu" "OF_COMPATIBLE_N=2"
expect bad-count 1 "$d" "NOT validated"

echo "detect-xclipse-test: PASS"

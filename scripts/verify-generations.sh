#!/bin/sh
set -eu
ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
PATCH="$ROOT/integration/omalauncher/omalauncher-xclipse-graphics.patch"
EXPECTED=c61377a7f0ae43895b9dfde8f3fe4373c58282a9
ACTUAL=$(git -C "$ROOT" hash-object "$PATCH")
[ "$ACTUAL" = "$EXPECTED" ] || { echo "error: v0.2.4 PR #525 patch changed: $ACTUAL" >&2; exit 1; }
grep -Fqx 'generation=experimental-v0.3' "$ROOT/integration/omalauncher/files/GENERATION.txt"
grep -Fq 'vc66:780ba030;vc67-vc68:95b094f5' "$ROOT/integration/omalauncher/files/GENERATION.txt"
test -f "$ROOT/integration/omalauncher/files/app/src/test/kotlin/dev/omalauncher/linux/GpuTest.kt"
test -f "$ROOT/integration/omalauncher/files/app/src/main/cpp/xclipseprobe.c"
grep -Fq 'external fun probeStageInfo()' "$ROOT/integration/omalauncher/files/app/src/main/kotlin/dev/omalauncher/linux/XclipseVulkanProbe.kt"
echo "verify-generations: PASS (v0.2.4 immutable; vc66/v0.3 tests/source aligned)"

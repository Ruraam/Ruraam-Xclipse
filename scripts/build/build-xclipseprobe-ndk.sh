#!/bin/sh
set -eu
ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
NDK_ROOT=${NDK_ROOT:?set NDK_ROOT to Android NDK 27.2.12479018}
OUTDIR=${OUTDIR:-"$ROOT/work/xclipseprobe-ndk"}; REVISION=27.2.12479018
grep -Fqx "Pkg.Revision = $REVISION" "$NDK_ROOT/source.properties" || { echo "error: expected Android NDK $REVISION" >&2; exit 1; }
TOOLCHAIN="$NDK_ROOT/toolchains/llvm/prebuilt/linux-x86_64"; CC="$TOOLCHAIN/bin/aarch64-linux-android29-clang"
[ -x "$CC" ] || { echo "error: missing NDK compiler: $CC" >&2; exit 1; }
CPP="$ROOT/integration/omalauncher/files/app/src/main/cpp"; (cd "$CPP/include/drm" && sha256sum -c SHA256SUMS); mkdir -p "$OUTDIR"
"$CC" -std=c11 -O2 -Wall -Wextra -Werror -fPIC -shared -I"$CPP/include" -o "$OUTDIR/libxclipseprobe.so" "$CPP/xclipseprobe.c" -llog -ldl
"$TOOLCHAIN/bin/llvm-readelf" -h "$OUTDIR/libxclipseprobe.so" | grep -q 'Machine:.*AArch64'
for symbol in probe probeDrm probeStageInfo drmStageInfo; do "$TOOLCHAIN/bin/llvm-nm" -D --defined-only "$OUTDIR/libxclipseprobe.so" | grep -q "Java_dev_omalauncher_linux_XclipseVulkanProbe_$symbol$"; done
sha256sum "$OUTDIR/libxclipseprobe.so" > "$OUTDIR/SHA256SUMS"
echo "build-xclipseprobe-ndk: PASS (NDK $REVISION, arm64-v8a API 29)"

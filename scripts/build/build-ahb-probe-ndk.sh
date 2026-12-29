#!/bin/sh
set -eu
: "$NDK_ROOT"
: "$OUTDIR"
REVISION=27.2.12479018
grep -Fqx "Pkg.Revision = $REVISION" "$NDK_ROOT/source.properties"
TC="$NDK_ROOT/toolchains/llvm/prebuilt/linux-x86_64"
CC="$TC/bin/aarch64-linux-android29-clang"
test -x "$CC"
mkdir -p "$OUTDIR"
"$CC" -std=c11 -O2 -Wall -Wextra -Werror -o "$OUTDIR/ahb-probe-arm64" tests/android/ahb-probe.c -landroid -lvulkan
"$TC/bin/llvm-readelf" -h "$OUTDIR/ahb-probe-arm64" | grep -q 'Machine:.*AArch64'
"$TC/bin/llvm-readelf" -d "$OUTDIR/ahb-probe-arm64" > "$OUTDIR/ELF-DYNAMIC.txt"
sha256sum "$OUTDIR/ahb-probe-arm64" > "$OUTDIR/SHA256SUMS"
printf 'NDK_REVISION=%s\nANDROID_API=29\nABI=arm64-v8a\n' "$REVISION" > "$OUTDIR/BUILD-METADATA.txt"
cat "$OUTDIR/SHA256SUMS"
echo "ahb-probe: PASS (NDK $REVISION, arm64-v8a API 29)"

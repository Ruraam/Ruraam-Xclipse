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
"$CC" -std=c11 -O2 -Wall -Wextra -Werror -fPIE -pie -o "$OUTDIR/dmabuf-m0-receiver-arm64" tests/android/dmabuf-m0-receiver.c
for binary in ahb-probe-arm64 dmabuf-m0-receiver-arm64; do
  "$TC/bin/llvm-readelf" -h "$OUTDIR/$binary" | grep -q 'Machine:.*AArch64'
done
"$TC/bin/llvm-readelf" -d "$OUTDIR/ahb-probe-arm64" > "$OUTDIR/ELF-DYNAMIC.txt"
"$TC/bin/llvm-readelf" -d "$OUTDIR/dmabuf-m0-receiver-arm64" > "$OUTDIR/M0-RECEIVER-ELF-DYNAMIC.txt"
(cd "$OUTDIR" && sha256sum ahb-probe-arm64 dmabuf-m0-receiver-arm64 > SHA256SUMS && sha256sum -c SHA256SUMS)
printf 'NDK_REVISION=%s\nANDROID_API=29\nABI=arm64-v8a\n' "$REVISION" > "$OUTDIR/BUILD-METADATA.txt"
cat "$OUTDIR/SHA256SUMS"
echo "AHB probe + DMA-BUF M0 receiver: PASS (NDK $REVISION, arm64-v8a API 29)"

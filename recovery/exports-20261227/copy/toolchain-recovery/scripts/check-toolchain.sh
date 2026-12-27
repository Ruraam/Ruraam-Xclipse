#!/usr/bin/env bash
# Read-only toolchain inventory for the target PRoot.
# Prints versions, paths, ELF types and (with HASHES=1) SHA-256 of key
# tools. Compiles nothing, writes nothing, uses no network.
# Usage:
#   ANDROID_HOME=/opt/android-sdk ./check-toolchain.sh
#   ROOT=/path/to/omalauncher-checkout ./check-toolchain.sh
set -u

ROOT="${ROOT:-/root/omalauncher-src}"
SDK="${ANDROID_HOME:-/opt/android-sdk}"
NDK_BIN="$SDK/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/bin"

show() { echo "== $*"; }
have() { command -v "$1" >/dev/null 2>&1; }
ver() { local cmd="$1"; shift; if have "$cmd"; then echo "-- $cmd: $(command -v "$cmd")"; "$cmd" "$@" 2>&1 | head -n 2; else echo "-- $cmd: MISSING"; fi; }
ft() { if [ -e "$1" ] || [ -L "$1" ]; then ls -l "$1"; file -b "$1" | cut -c1-160; [ "${HASHES:-0}" = 1 ] && sha256sum "$1"; else echo "MISSING: $1"; fi; }

show "host"
uname -a
ver java -version
ver javac -version
for j in /usr/lib/jvm/java-17-openjdk/bin/java "$HOME"/.gradle/jdks/*/bin/java; do
  [ -e "$j" ] && { echo "-- $j"; "$j" -version 2>&1 | head -n 3; }
done
ver clang --version
ver ld.lld --version
ver cmake --version
ver ninja --version
ver gcc --version
ver python3 --version
ver bsdtar --version
ver git --version
ver curl --version
ver unzip -v
ver qemu-x86_64 --version
echo "-- zig: $(command -v zig || echo MISSING; ls "$ROOT/build/zig"/*/zig 2>/dev/null | head -n1)"
echo "-- shasum: $(command -v shasum || echo MISSING) (scripts use it; sha256sum: $(command -v sha256sum || echo MISSING))"

show "SDK $SDK"
for d in platforms/android-37.1 platforms/android-36 platforms/android-35 \
         build-tools/36.0.0 build-tools/35.0.0 ndk/30.0.16248370 \
         cmake/3.22.1 cmdline-tools/latest platform-tools; do
  [ -d "$SDK/$d" ] && echo "present: $d" || echo "MISSING: $d"
  [ -f "$SDK/$d/source.properties" ] && head -n 4 "$SDK/$d/source.properties"
done
ft "$SDK/build-tools/36.0.0/aapt2"
ft "$SDK/build-tools/36.0.0/zipalign"
ft "$SDK/build-tools/35.0.0/aapt2"
ft "$SDK/cmake/3.22.1/bin/cmake"
ft "$SDK/cmake/3.22.1/bin/ninja"
ft "$SDK/cmake/3.22.1/bin/cpack"

show "NDK host tools $NDK_BIN"
for t in clang clang++ clang-21 ld.lld llvm-ar llvm-ranlib llvm-strip llvm-objcopy llvm-objdump llvm-readelf; do
  ft "$NDK_BIN/$t"
done
[ -d "$NDK_BIN/../lib/clang/21" ] && echo "present: NDK lib/clang/21 (resource dir for wrappers)" || echo "MISSING: NDK lib/clang/21"

show "checkout $ROOT (read-only)"
[ -d "$ROOT" ] || { echo "MISSING checkout"; exit 0; }
git -C "$ROOT" log --oneline -3 2>/dev/null || true
grep -E "^distributionUrl" "$ROOT/gradle/wrapper/gradle-wrapper.properties" 2>/dev/null || true
grep -E "^(agp|kotlin) " "$ROOT/gradle/libs.versions.toml" 2>/dev/null || true
grep -E "^sdk\.dir=" "$ROOT/local.properties" 2>/dev/null || echo "no sdk.dir in local.properties"
for f in scripts/fetch-proot.sh scripts/fetch-ghostty-vt.sh scripts/fetch-sherpa.sh; do
  [ -f "$ROOT/$f" ] && sha256sum "$ROOT/$f"
done
grep -E "^(GHOSTTY_TAG|GHOSTTY_COMMIT|ZIG_VERSION|SHERPA_TAG|SHERPA_COMMIT|ORT_VERSION|CMAKE_VERSION|PROOT=|NDK_VERSION=)" \
  "$ROOT/scripts/fetch-ghostty-vt.sh" "$ROOT/scripts/fetch-sherpa.sh" "$ROOT/scripts/fetch-proot.sh" 2>/dev/null || true
ft "$ROOT/app/src/main/cpp/ghostty-vt/arm64-v8a/libghostty-vt.a"
[ -f "$ROOT/app/src/main/cpp/ghostty-vt/.source" ] && echo "ghostty .source: $(cat "$ROOT/app/src/main/cpp/ghostty-vt/.source")"
ft "$ROOT/app/libs/sherpa-onnx.aar"
[ -f "$ROOT/app/libs/sherpa-onnx.aar.source" ] && echo "sherpa .source: $(cat "$ROOT/app/libs/sherpa-onnx.aar.source")"
echo "-- fetch-sherpa.sh sha256: $(sha256sum "$ROOT/scripts/fetch-sherpa.sh" 2>/dev/null | cut -d' ' -f1)"
ls -l "$ROOT/app/src/main/jniLibs/arm64-v8a/" 2>/dev/null || echo "MISSING jniLibs/arm64-v8a"
[ -f "$ROOT/app/src/main/jniLibs/arm64-v8a/.source" ] && echo "proot jniLibs .source: $(cat "$ROOT/app/src/main/jniLibs/arm64-v8a/.source")"

show "Gradle caches (aapt2 arm64 artifact actually used by AGP)"
find "$HOME/.gradle/caches/modules-2" -name "aapt2-*-linux_arm64.jar" 2>/dev/null | while read -r j; do
  echo "$j"; [ "${HASHES:-0}" = 1 ] && sha256sum "$j"
done
find "$HOME/.gradle/caches" -path "*transformed/aapt2-*-linux_arm64/aapt2" 2>/dev/null | while read -r a; do
  ft "$a"
done

show "signing (public fingerprint only; never copies a keystore)"
ls -l "$HOME/.android/debug.keystore" 2>/dev/null || echo "no ~/.android/debug.keystore"
[ -f "$ROOT/keystore.properties" ] && echo "keystore.properties PRESENT in checkout (not read here)" || echo "no keystore.properties in checkout"

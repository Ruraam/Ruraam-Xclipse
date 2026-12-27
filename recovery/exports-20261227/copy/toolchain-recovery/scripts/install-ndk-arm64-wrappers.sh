#!/usr/bin/env bash
# Reconstructed NDK host-tool wrappers for an aarch64 PRoot.
#
# Evidence in the original PRoot (2026-12-10/11):
# - the NDK at /opt/android-sdk/ndk/30.0.16248370 ships x86_64 host tools
#   (ELF, interpreter /lib64/ld-linux-x86-64.so.2, absent on aarch64);
# - the first CMake configure failed with "cannot execute: required file
#   not found" on .../linux-x86_64/bin/clang;
# - the next configure identified the compiler at that same NDK path as
#   "Clang 23.1.5" (the system aarch64 clang) with implicit include/link
#   directories under the NDK's lib/clang/21, and linker /usr/bin/ld.lld
#   23.1.5 (app/.cxx/Debug/5h6i482d/arm64-v8a/CMakeFiles/4.5.1/
#   CMakeCCompiler.cmake);
# - one wrapper survives verbatim in the original SDK:
#   .../linux-x86_64/bin/llvm-strip, copied to ../wrappers/llvm-strip
#   in this kit, with the same marker comment used below.
#
# This script recreates that pattern for the tools the OmaLauncher build
# and its fetch-*.sh scripts actually invoke. It is RECONSTRUCTED from
# the evidence above, not a byte-for-byte copy of the temporary Dec-10
# wrappers (only llvm-strip survives in the original PRoot).
#
# Without --apply it only prints what it would do. With --apply it
# backs up each original tool to <name>.x86_64.bak in the same directory
# (once) and writes a small shell wrapper exec'ing the system aarch64
# tool in /usr/bin. Restore by moving the .bak files back.
set -euo pipefail

SDK="${ANDROID_HOME:-/opt/android-sdk}"
NDK_VERSION="${NDK_VERSION:-30.0.16248370}"
NDK_BIN="$SDK/ndk/$NDK_VERSION/toolchains/llvm/prebuilt/linux-x86_64/bin"
APPLY=0
[ "${1:-}" = "--apply" ] && APPLY=1
LABEL=""
[ "$APPLY" = 1 ] && LABEL="apply: "

[ -d "$NDK_BIN" ] || { echo "no NDK bin dir at $NDK_BIN" >&2; exit 1; }

write_wrapper() {
  local name="$1" body="$2" target="$NDK_BIN/$1"
  if [ -f "$target" ] && grep -q "use the native tool" "$target" 2>/dev/null; then
    echo "already wrapped: $target"
    return 0
  fi
  echo "${LABEL}${name} -> ${body%% *}"
  [ "$APPLY" = 1 ] || return 0
  [ -e "$target.x86_64.bak" ] || cp -aP "$target" "$target.x86_64.bak"
  printf '%s\n' '#!/usr/bin/env bash' \
    '# This NDK ships x86-64 host tools, but this machine is aarch64; use the native tool.' \
    "$body" > "$target"
  chmod 755 "$target"
}

# clang/clang++ need the NDK 21 resource dir: the system clang 23 would
# otherwise look in /usr/lib/clang/23 and miss libclang_rt.builtins.a and
# libunwind.a for aarch64-android (the Dec-10 19:02 configure failure).
CLANG_BODY='bin_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd); exec /usr/bin/clang --resource-dir="$bin_dir/../lib/clang/21" "$@"'
CLANGXX_BODY='bin_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd); exec /usr/bin/clang++ --resource-dir="$bin_dir/../lib/clang/21" "$@"'

write_wrapper clang "$CLANG_BODY"
write_wrapper clang++ "$CLANGXX_BODY"
for tool in ld.lld llvm-ar llvm-ranlib llvm-strip llvm-objcopy llvm-objdump llvm-readelf; do
  write_wrapper "$tool" "exec /usr/bin/$tool \"\$@\""
done

[ "$APPLY" = 1 ] || echo "(dry run; re-run with --apply in the target PRoot)"

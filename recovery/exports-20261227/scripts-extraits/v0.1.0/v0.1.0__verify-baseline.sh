#!/bin/sh
# Verify the frozen v0.1.0-vulkan baseline without installing or running any GPU test.
set -eu
umask 077

base=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$base"
fail=0
say() { printf '%s\n' "$*"; }
check() {
    if "$@"; then say "ok: $*"; else say "FAIL: $*"; fail=1; fi
}

say "baseline: $base"
say "date: $(date -u +%FT%TZ)"

say ""
say "== SHA-256 manifest =="
if [ -f SHA256SUMS ]; then
    sha256sum -c SHA256SUMS || fail=1
else
    say "FAIL: SHA256SUMS missing"; fail=1
fi
if [ -f SHA256SUMS.sha256 ]; then
    sha256sum -c SHA256SUMS.sha256 || fail=1
else
    say "FAIL: SHA256SUMS.sha256 missing"; fail=1
fi

say ""
say "== key artifact hashes =="
check sh -c "echo '240c16583ef2a263f91a4eb2b02436c7466af85559a1ab9c64ba67a52964abe8  artifacts/apk/omalauncher-xclipse-exp-1.19.0-55.apk' | sha256sum -c -"
check sh -c "echo '55b582fcd07f60deb8406f02f388cb276f270a0de91fa506685ea3d9e9c71bf5  artifacts/radv/original-v1.9.0/libvulkan_radeon.so' | sha256sum -c -"
check sh -c "echo 'a649d366fbf5bc80ab335673d6883202825b1de5effe628c106e3280592e81f7  artifacts/radv/wsi-shm-fix/libvulkan_radeon.unstripped.so' | sha256sum -c -"
check sh -c "echo 'a38bd5478344b37d352d6bf1fc40f00700f9342805ff42f5f1e1e2e9246ed9df  artifacts/radv/wsi-shm-fix/libvulkan_radeon.stripped.so' | sha256sum -c -"
check sh -c "echo '561da398e7c4039c8a72385eef4dd78a0bc86c09800773cd17381f5d4196b7d0  patches/0001-wsi-drm-no-implicit-sync-for-cpu-shm.recount-fixed.patch' | sha256sum -c -"

say ""
say "== build/strip/APK provenance =="
tmp=$(mktemp -d "${TMPDIR:-/tmp}/ruraam-verify.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
strip -o "$tmp/stripped.so" artifacts/radv/wsi-shm-fix/libvulkan_radeon.unstripped.so
check cmp -s "$tmp/stripped.so" artifacts/radv/wsi-shm-fix/libvulkan_radeon.stripped.so
if command -v unzip >/dev/null 2>&1; then
    unzip -p artifacts/apk/omalauncher-xclipse-exp-1.19.0-55.apk assets/xclipse/libvulkan_radeon.so > "$tmp/apk-asset.so"
    check cmp -s "$tmp/apk-asset.so" artifacts/radv/wsi-shm-fix/libvulkan_radeon.stripped.so
else
    say "skip: unzip not found"
fi

say ""
say "== APK public signature =="
apksigner=$(command -v apksigner || true)
if [ -z "$apksigner" ]; then
    for candidate in /opt/android-sdk/build-tools/*/apksigner; do
        [ -x "$candidate" ] && apksigner=$candidate && break
    done
fi
if [ -n "$apksigner" ] && [ -x "$apksigner" ]; then
    "$apksigner" verify --verbose --print-certs artifacts/apk/omalauncher-xclipse-exp-1.19.0-55.apk > "$tmp/apk-certs.txt" 2>&1 || fail=1
    if grep -q 'bf8453e038ac524d45829065ceeb92b0b1c3afe428f8d9b28ee738cd657a02f2' "$tmp/apk-certs.txt" \
       && grep -q 'Verified using v2 scheme (APK Signature Scheme v2): true' "$tmp/apk-certs.txt"; then
        say "ok: APK v2 signature and public certificate"
    else
        say "FAIL: APK v2 signature or certificate"; fail=1
        sed 's/^/    /' "$tmp/apk-certs.txt"
    fi
else
    say "skip: apksigner not found"
fi

say ""
say "== Git bundles and tags =="
for entry in \
    "src/git/radv-xclipse.reconstructed.bundle radv ad21588d652d3c6a7962bc7b7097f7f5d6eda9fe 1" \
    "src/git/omalauncher-xclipse-exp.reconstructed.bundle oma 5fbd250902a5a4b1b486caafdd6928d7ee77a0e5 3"; do
    set -- $entry
    bundle=$1 name=$2 want_tree=$3 want_count=$4
    if git clone -q --bare "$bundle" "$tmp/$name.git"; then
        say "ok: clone $bundle"
    else
        say "FAIL: clone $bundle"; fail=1; continue
    fi
    check git --git-dir="$tmp/$name.git" fsck --full --no-progress
    got_tree=$(git --git-dir="$tmp/$name.git" rev-parse 'ruraam-xclipse-v0.1.0-vulkan^{tree}')
    if [ "$got_tree" = "$want_tree" ]; then
        say "ok: $name tag tree $got_tree"
    else
        say "FAIL: $name tag tree $got_tree (expected $want_tree)"; fail=1
    fi
    got_count=$(git --git-dir="$tmp/$name.git" rev-list --count 'ruraam-xclipse-v0.1.0-vulkan')
    if [ "$got_count" = "$want_count" ]; then
        say "ok: $name reconstructed history has $got_count commit(s)"
    else
        say "FAIL: $name history has $got_count commits (expected $want_count)"; fail=1
    fi
    say "    $name reconstructed commit: $(git --git-dir="$tmp/$name.git" rev-parse 'ruraam-xclipse-v0.1.0-vulkan^{}')"
done

say ""
say "== absence of private keys =="
bad=$(find . -type f \( -iname '*.jks' -o -iname '*.keystore' -o -iname '*.p12' -o -iname 'id_rsa*' -o -iname '*.pem' \) -print)
if [ -n "$bad" ]; then
    say "FAIL: private key material found:"; printf '%s\n' "$bad"; fail=1
else
    say "ok: no keystore/private key files"
fi
if grep -rIl --exclude-dir=.git -E 'BEGIN (RSA |EC |OPENSSH )?PRIVATE KEY' . >/dev/null 2>&1; then
    say "FAIL: a private key block was found"; fail=1
else
    say "ok: no private key block"
fi

say ""
say "== no GPU test performed by this script =="
if [ "$fail" = 0 ]; then
    say "RESULT: PASS"
else
    say "RESULT: FAIL"
fi
exit "$fail"

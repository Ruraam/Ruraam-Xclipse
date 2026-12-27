#!/bin/sh
# Verification de la baseline ruraam-xclipse-v0.1.1-vulkan (sans GPU).
# Controle : manifeste SHA-256, pins, clones de bundles (arbres/tags),
# scan anti-secrets. Sortie temporaire uniquement sous mktemp.
set -eu
cd "$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
fail=0
note() { printf '%s\n' "$*"; }
bad() { printf 'FAIL: %s\n' "$*"; fail=1; }

# 1) Manifeste complet
if [ -f SHA256SUMS.sha256 ]; then
    sha256sum -c SHA256SUMS.sha256 >/dev/null || bad "SHA256SUMS.sha256 mismatch"
fi
n_ok=$(sha256sum -c SHA256SUMS 2>/dev/null | grep -c ': OK' || true)
n_tot=$(grep -c '' SHA256SUMS || true)
note "manifest: $n_ok/$n_tot OK"
[ "$n_ok" = "$n_tot" ] || bad "manifest incomplete"

# 2) Pins critiques
pin() { # file expected
    got=$(sha256sum "$1" | awk '{print $1}')
    [ "$got" = "$2" ] || bad "pin $1"
}
pin artifacts/apk/Ruraam-Xclipse-v0.1.1-vulkan-signed.apk   8497e279e0ff67a78e8546d4b7fbdf5ff0f1b9fa40d4d37056f8c3b14dc5125b
pin artifacts/apk/Ruraam-Xclipse-v0.1.1-vulkan-unsigned.apk 290cbb292a5b71fee76d30b85c17c82756e02fe36bd20103445e0dc01e90a557
pin artifacts/radv/wsi-shm-fix/libvulkan_radeon.stripped.so a38bd5478344b37d352d6bf1fc40f00700f9342805ff42f5f1e1e2e9246ed9df
pin artifacts/radv/wsi-shm-fix/libvulkan_radeon.unstripped.so a649d366fbf5bc80ab335673d6883202825b1de5effe628c106e3280592e81f7
pin artifacts/radv/original-v1.9.0/libvulkan_radeon.so      55b582fcd07f60deb8406f02f388cb276f270a0de91fa506685ea3d9e9c71bf5
pin patches/0001-wsi-drm-no-implicit-sync-for-cpu-shm.recount-fixed.patch 561da398e7c4039c8a72385eef4dd78a0bc86c09800773cd17381f5d4196b7d0
note "pins: checked"

# 3) Bundles : clonage temporaire + arbres/tags de reference
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT INT TERM
clone_check() { # bundle dir rev-expr expected label
    if ! git clone -q "$1" "$tmp/$2" 2>/dev/null; then bad "clone $2"; return; fi
    got=$(git -C "$tmp/$2" rev-parse "$3" 2>/dev/null || echo MISSING)
    [ "$got" = "$4" ] || bad "clone $2 $3 = $got != $4"
    git -C "$tmp/$2" fsck --no-dangling >/dev/null 2>&1 || bad "fsck $2"
}
clone_check src/git/omalauncher-xclipse-exp-v0.1.1.bundle oma011 'ruraam-xclipse-v0.1.1-vulkan^{commit}' f0156cc91ae409e2b96f0588aafce86e6a92874b
clone_check src/git/radv-xclipse-v0.1.1.bundle radv011 'ruraam-xclipse-v0.1.1-vulkan^{tree}' ad21588d652d3c6a7962bc7b7097f7f5d6eda9fe
clone_check src/git/radv-xclipse.reconstructed.bundle radvrec 'v1.9.0^{tree}' ad21588d652d3c6a7962bc7b7097f7f5d6eda9fe
note "bundles: checked"

# 4) Scan anti-secrets (noms de fichiers + blocs de cles privees)
hits=$(find . \( -name '*.keystore' -o -name '*.jks' -o -name '*.p12' -o -name 'keystore.properties' -o -name 'id_rsa*' -o -name 'id_ed25519*' -o -name 'auth.json' \) -print)
[ -z "$hits" ] || bad "secret-named files: $hits"
if grep -rIl 'BEGIN .*PRIVATE KEY' --exclude='verify-baseline.sh' . >/dev/null 2>&1; then
    bad "PRIVATE KEY block found"
fi
note "secrets scan: clean"

if [ "$fail" = 0 ]; then
    echo "RESULT: PASS"
else
    echo "RESULT: FAIL"
    exit 1
fi

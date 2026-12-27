#!/bin/sh
# Verification de la baseline ruraam-xclipse-v0.2-zink (sans GPU).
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
pin artifacts/apk/Ruraam-Xclipse-v0.2.0-zink-signed.apk          1d9314b66bc6a61cb68f12b2825abab5bf349c2b0e81dab08d2052e0e30472df
pin artifacts/apk/Ruraam-Xclipse-v0.2.0-zink-unsigned.apk        f27f49ec2ddc62d91a6e2566b6595fc933fa8f65285f6f2283726b3d2f0aaf4f
pin artifacts/radv/wsi-shm-fix/libvulkan_radeon.stripped.so      a38bd5478344b37d352d6bf1fc40f00700f9342805ff42f5f1e1e2e9246ed9df
pin artifacts/radv/wsi-shm-fix/libvulkan_radeon.unstripped.so    a649d366fbf5bc80ab335673d6883202825b1de5effe628c106e3280592e81f7
pin artifacts/radv/original-v1.9.0/libvulkan_radeon.so           55b582fcd07f60deb8406f02f388cb276f270a0de91fa506685ea3d9e9c71bf5
pin artifacts/zink/lib/libEGL.so.1.0.0                           d0915f95e294c45a9e19a956ca34c1bcd417f32caf64453390c527344e70ee23
pin artifacts/zink/lib/libGLESv2.so.2.0.0                        c75075cae8ed8b90e28707c1ca3440d75aeac51b5e5e44ea8c2f91878295196b
pin artifacts/zink/lib/libgallium-27.0.0-devel.so                0904513eff49c217b15fa1c0506995fa1deb62bd4ea1bcb788b7686b64f61f34
pin artifacts/zink/lib/libgbm.so.1.0.0                           83fe1f08073eb13dece884dac97c93758dbdbd0fe7173e09bde055ffec1d7060
pin patches/0001-wsi-drm-no-implicit-sync-for-cpu-shm.recount-fixed.patch 561da398e7c4039c8a72385eef4dd78a0bc86c09800773cd17381f5d4196b7d0
pin patches/0005-wlshmfix-plus-config-fix-functional.patch       7d4b9e1b4267783c13b82f29139b694ce3db70584a25c51da71820c74e68431f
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
clone_check src/git/omalauncher-xclipse-exp-v0.2.bundle oma02 'ruraam-xclipse-v0.2-zink^{commit}' 9cfd4eabfd408be22f5a726a6367872425feaea2
clone_check src/git/radv-xclipse-v0.1.1.bundle radv011 'ruraam-xclipse-v0.1.1-vulkan^{tree}' ad21588d652d3c6a7962bc7b7097f7f5d6eda9fe
clone_check src/git/radv-xclipse.reconstructed.bundle radvrec 'v1.9.0^{tree}' ad21588d652d3c6a7962bc7b7097f7f5d6eda9fe
clone_check src/git/omalauncher-xclipse-exp.v010.reconstructed.bundle omarec 'ruraam-xclipse-v0.1.0-vulkan^{commit}' 02a9d945fe6a2df3b01cf85fac346c518629f11d
note "bundles: checked"

# 4) Scan anti-secrets (noms de fichiers + blocs de cles privees)
hits=$(find . \( -name '*.keystore' -o -name '*.jks' -o -name '*.p12' -o -name 'keystore.properties' -o -name 'id_rsa*' -o -name 'id_ed25519*' -o -name 'auth.json' -o -name 'local.properties' \) -print)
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

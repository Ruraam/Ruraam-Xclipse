#!/bin/sh
# Sauvegarde pre-v0.1.1-vulkan (P5) - OmaLauncher-Xclipse EXP (versionCode 55)
# Lecture seule sur les sources : aucune modification de composant actif,
# aucune suppression, aucun secret/keystore/token n'est copie.
set -eu
DEST=/root/backup-v011-pre-2026-12-11
SHARED=/sdcard/Download/Ruraam-Xclipse/v0.1.1-vulkan/backup-pre-v011-2026-12-11
WS=/root/Ruraam-Xclipse-dev
export PATH=/root/.local/share/mise/installs/python/3.14.11/bin:$PATH
mkdir -p "$DEST/04-linux-env" "$DEST/git-bundles" "$SHARED"

echo "== date =="; date -Is
omalauncher version || true

# --- 0. Copie locale PRoot de la config (procedure SIGNING-AND-ROLLBACK.md S4) ---
# Reste dans le PRoot, jamais transferee vers /sdcard, hors SHA256SUMS partage.
rm -rf "$DEST/config-omalauncher-raw"
cp -a /root/.config/omalauncher "$DEST/config-omalauncher-raw"

EXC="--exclude=*.keystore --exclude=*.jks --exclude=*.p12 --exclude=local.properties --exclude=.env --exclude=auth.json --exclude=keystore.properties"

# --- 1. Sources, rapports, preuves (workspace essentiel) ---
echo "== archive 01 =="
# shellcheck disable=SC2086
tar --use-compress-program='zstd -T0 -3 -q' -cf "$DEST/01-workspace-sources-rapports.tar.zst" \
  $EXC --exclude=build --exclude=.gradle \
  -C /root \
  Ruraam-Xclipse-dev/.gitignore \
  Ruraam-Xclipse-dev/mise.toml \
  Ruraam-Xclipse-dev/AGENTS.md \
  Ruraam-Xclipse-dev/AUDIT-TERMINAL.md \
  Ruraam-Xclipse-dev/AUDIT-UI-REGRESSIONS.md \
  Ruraam-Xclipse-dev/NON-REGRESSION-MATRIX.md \
  Ruraam-Xclipse-dev/PLAN-V0.1.1-VULKAN.md \
  Ruraam-Xclipse-dev/RESTORATION-STATUS.md \
  Ruraam-Xclipse-dev/SIGNING-PROCEDURE.md \
  Ruraam-Xclipse-dev/TOOLCHAIN-ARM64-RECOVERY.md \
  Ruraam-Xclipse-dev/TOOLCHAIN-STATUS.md \
  Ruraam-Xclipse-dev/V1-Z1-KICKOFF.md \
  Ruraam-Xclipse-dev/docs-dev \
  Ruraam-Xclipse-dev/toolchain-recovery \
  Ruraam-Xclipse-dev/kit-transport \
  Ruraam-Xclipse-dev/releases \
  Ruraam-Xclipse-dev/v0.1.0-vulkan \
  Ruraam-Xclipse-dev/.work/v0.1.1/omalauncher-xclipse-exp \
  Ruraam-Xclipse-dev/.work/radv-xclipse-upstream \
  Ruraam-Xclipse-dev/.work/mesa-upstream \
  Ruraam-Xclipse-dev/.work/omalauncher-upstream

# --- 2. Toolchain ARM64 isolee (hors caches regenerables) ---
echo "== archive 02 =="
tar --use-compress-program='zstd -T0 -3 -q' -cf "$DEST/02-toolchain-arm64.tar.zst" \
  $EXC \
  --exclude=Ruraam-Xclipse-dev/.tools/gradle-home \
  --exclude=Ruraam-Xclipse-dev/.tools/pacman-cache \
  --exclude=Ruraam-Xclipse-dev/.tools/home-isolated \
  -C /root Ruraam-Xclipse-dev/.tools

# --- 3. Config launcher / themes / widgets (version partagee, sans fichier 'agent') ---
echo "== archive 03 =="
tar --use-compress-program='zstd -T0 -3 -q' -cf "$DEST/03-config-omalauncher.tar.zst" \
  $EXC --exclude=omalauncher/agent \
  -C /root/.config omalauncher

# --- 4. Bundle Git du depot v0.1.1 (complet, local) ---
echo "== git bundle v0.1.1 =="
git -C "$WS/.work/v0.1.1/omalauncher-xclipse-exp" bundle create \
  "$DEST/git-bundles/omalauncher-xclipse-exp-v0.1.1.bundle" --all
git -C "$WS/.work/v0.1.1/omalauncher-xclipse-exp" bundle verify \
  "$DEST/git-bundles/omalauncher-xclipse-exp-v0.1.1.bundle" > "$DEST/git-bundles/bundle-verify.txt" 2>&1 || true
git -C "$WS/.work/v0.1.1/omalauncher-xclipse-exp" bundle list-heads \
  "$DEST/git-bundles/omalauncher-xclipse-exp-v0.1.1.bundle" >> "$DEST/git-bundles/bundle-verify.txt" 2>&1 || true

# --- 5. Inventaire environnement Linux (noms/redacted, aucun secret) ---
echo "== inventaire linux =="
{
  echo "# systeme"; uname -a; cat /etc/os-release
  echo "# omalauncher version (ce PRoot EXP)"; omalauncher version || true
  echo "# date inventaire"; date -Is
  echo "# home (noms uniquement)"; ls -la /root
} > "$DEST/04-linux-env/system.txt" 2>&1

{ echo "# pacman -Q"; pacman -Q 2>&1; } > "$DEST/04-linux-env/pacman-Q.txt" 2>&1 || true
{ echo "# mise list"; mise list 2>&1; echo "# mise where"; mise where java 2>&1 || true; mise where python 2>&1 || true; mise where node 2>&1 || true; } > "$DEST/04-linux-env/mise.txt" 2>&1 || true
{
  echo "# versions outils"; git --version; zstd --version; tar --version | head -1; sha256sum --version | head -1
  echo "# venv pip freeze (pins toolchain)"; "$WS/.venv-dev/bin/python" -m pip freeze 2>&1 || "$WS/.venv-dev/bin/python3" -m pip freeze 2>&1 || echo "pip freeze indisponible"
  echo "# gcc/clang wrappers isoles"; LD_LIBRARY_PATH="$WS/.tools/arch/usr/lib" "$WS/.tools/bin/gcc" --version 2>&1 | head -3 || true
  LD_LIBRARY_PATH="$WS/.tools/arch/usr/lib" "$WS/.tools/bin/clang" --version 2>&1 | head -3 || true
  echo "# binaires publics toolchain (empreintes)"; sha256sum "$WS/.tools/aapt2-9.5.3-linux_arm64/aapt2" "$WS/.tools/env.sh" 2>&1 || true
} > "$DEST/04-linux-env/tools-versions.txt" 2>&1

# Noms de variables d'environnement uniquement (valeurs jamais copiees)
env | cut -d= -f1 | sort > "$DEST/04-linux-env/env-var-names.txt" || true

{
  echo "# du workspace (inventaire, avant sauvegarde)"; du -sh "$WS" "$WS/.tools" "$WS/.work" "$WS/v0.1.0-vulkan" "$WS/releases" "$WS/.venv-dev" 2>&1
  echo "# df"; df -h /root /sdcard 2>&1
  echo "# repertoire releases v0.1.1"; ls -l "$WS/releases/v0.1.1-vulkan"; cat "$WS/releases/v0.1.1-vulkan/SHA256SUMS"
  echo "# APK kit partage (controle)"; sha256sum "/sdcard/Download/Ruraam-Xclipse/v0.1.1-vulkan/Ruraam-Xclipse-v0.1.1-vulkan-unsigned.apk" "$WS/releases/v0.1.1-vulkan/Ruraam-Xclipse-v0.1.1-vulkan-unsigned.apk" 2>&1
} > "$DEST/04-linux-env/disk-and-apk.txt" 2>&1

# Inventaire Git (urls publiques/locales ; userinfo eventuel masque)
{
  for r in "$WS" "$WS/.work/v0.1.1/omalauncher-xclipse-exp" "$WS/.work/radv-xclipse-upstream" "$WS/.work/mesa-upstream" "$WS/.work/omalauncher-upstream"; do
    echo "===== $r ====="
    git -C "$r" status --porcelain=v1 -b 2>&1 | sed -E 's|://[^/@]+@|://***@|g' | head -n 30
    echo "-- branches --"; git -C "$r" branch -a -v 2>&1 | head -n 30
    echo "-- remotes --"; git -C "$r" remote -v 2>&1 | sed -E 's|://[^/@]+@|://***@|g' | head -n 6
    echo "-- tetes --"; git -C "$r" rev-parse HEAD 2>&1 || true
  done
  echo "===== bundles v0.1.0 deja dans l'archive 01 ====="
  ls -l "$WS/v0.1.0-vulkan/src/git/" 2>&1 || true
  cat "$WS/v0.1.0-vulkan/src/git/GIT-STATE.md" 2>&1 || true
} > "$DEST/04-linux-env/git-inventory.txt" 2>&1

# Fichiers de config home non secrets (verifies par scan pre-export : aucun credential)
cp -a /root/.bashrc "$DEST/04-linux-env/bashrc" 2>/dev/null || true
cp -a /root/.config/mise/config.toml "$DEST/04-linux-env/mise-config.toml" 2>/dev/null || true
cp -a /root/AGENTS.md "$DEST/04-linux-env/AGENTS.md.home" 2>/dev/null || true

# --- 6. Comptages / controles archives ---
echo "== controles =="
for a in "$DEST/01-workspace-sources-rapports.tar.zst" "$DEST/02-toolchain-arm64.tar.zst" "$DEST/03-config-omalauncher.tar.zst"; do
  echo "--- $a"; ls -lh "$a"; zstd -t "$a" && echo "zstd -t OK" || echo "zstd -t ECHEC"
done
{
  echo "entrees archive 01:"; zstd -dc "$DEST/01-workspace-sources-rapports.tar.zst" | tar -tf - | wc -l
  echo "entrees archive 02:"; zstd -dc "$DEST/02-toolchain-arm64.tar.zst" | tar -tf - | wc -l
  echo "entrees archive 03:"; zstd -dc "$DEST/03-config-omalauncher.tar.zst" | tar -tf - | wc -l
  echo "controle absence local.properties/keystore dans listages (vide attendu):"
  zstd -dc "$DEST/01-workspace-sources-rapports.tar.zst" | tar -tf - | grep -E 'local\.properties|\.keystore$|\.jks$' || echo "(aucun)"
  zstd -dc "$DEST/03-config-omalauncher.tar.zst" | tar -tf - | grep -E '(^|/)agent$' || echo "(agent absent de archive 03, comme prevu)"
} > "$DEST/04-linux-env/archive-tars.txt" 2>&1 || true
# sous-comptage v0.1.0 (manifeste kit : 4028 fichiers)
{ echo "entrees v0.1.0-vulkan dans archive 01:"; zstd -dc "$DEST/01-workspace-sources-rapports.tar.zst" | tar -tf - | grep -c '^Ruraam-Xclipse-dev/v0.1.0-vulkan/' || true; } >> "$DEST/04-linux-env/archive-tars.txt" 2>&1 || true

echo "== termine archives/inventaires =="
ls -lhR "$DEST" | head -n 120

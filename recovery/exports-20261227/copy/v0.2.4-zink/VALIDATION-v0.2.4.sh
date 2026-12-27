#!/usr/bin/env bash
# Validation post-installation Ruraam-Xclipse v0.2.4-zink — A EXECUTER DANS LE PROOT XCLIPSE
# (tuile terminale fraiche, env herite du launcher, AUCUNE variable supplementaire ajoutee).
# Usage :  bash VALIDATION-v0.2.4.sh <on|off|post>
#   on   : Zink ACTIVE (reglages Linux -> zink runtime ON), etat installe par defaut
#   off  : apres bascule UI Zink OFF (bundle doit etre absent), avant de reactiver
#   post : meme phase que "on", relance apres redemarrage de la session Linux,
#          compare au marqueur de la phase on (persistance).
# Aucun pacman -Syu. Aucune ecriture dans /usr/lib. Aucun rebuild. Lectures + benchmarks uniquement.
# Sortie : /sdcard/Download/Ruraam-Xclipse/v0.2.4-zink/validation-v024-<phase>-<horodatage>/
set -u
PHASE="${1:-on}"
case "$PHASE" in on|off|post) ;; *) echo "usage: $0 <on|off|post>"; exit 2;; esac
STAMP=$(date +%Y%m%d-%H%M%S)
OUT="/sdcard/Download/Ruraam-Xclipse/v0.2.4-zink/validation-v024-${PHASE}-${STAMP}"
mkdir -p "$OUT/logs" || { echo "STOP: $OUT inaccessible"; exit 1; }
SUM="$OUT/SUMMARY.txt"; LOG="$OUT/logs"
say() { printf '%s\n' "$*" | tee -a "$SUM"; }
run() { # run <nom> <cmd...> : journalise sortie + code retour, ne s'arrete jamais
  local name="$1"; shift
  say "--- CMD: $*"
  timeout 600 "$@" >"$LOG/$name.out" 2>&1; local rc=$?
  say "    exit=$rc  (log: logs/$name.out)"
  if [ -s "$LOG/$name.out" ]; then echo "    | $(grep -E -i 'error|failed|DEVICE_LOST|fallback' "$LOG/$name.out" | head -n 5 | tr '\n' '; ')" >>"$SUM"; fi
  return $rc
}
say "== Ruraam-Xclipse v0.2.4-zink — validation post-installation (phase=$PHASE) =="
say "date: $(date -Is)  hostname: $(hostname)"
say "OUT: $OUT"

# --- 1. Identite installée ---
say ""
say "## 1. Version installee / certificat / APK"
run version omalauncher version
grep -E 'versionCode|1\.20\.0-ruraam-0\.2\.4-zink' "$LOG/version.out" >/dev/null 2>&1 \
  && say "PASS attendu: version 1.20.0-ruraam-0.2.4-zink vc61 (verifier la ligne ci-dessus)" \
  || say "FAIL? sortie omalauncher version sans 0.2.4/vc61 — STOP avant le reste (logs/version.out)"
say "Environnement herite (aucune variable ajoutee par ce script):"
say "LD_LIBRARY_PATH=$LD_LIBRARY_PATH"
say "GBM_BACKENDS_PATH=${GBM_BACKENDS_PATH:-<vide>}  MESA_LOADER_DRIVER_OVERRIDE=${MESA_LOADER_DRIVER_OVERRIDE:-<vide>}"
say "RURAAM_EGL_RENDER_NODE=${RURAAM_EGL_RENDER_NODE:-<vide>}  VK_DRIVER_FILES=${VK_DRIVER_FILES:-<vide>}"
# SHA-256 de l'APK signe exporte (doit etre 0747fa5f8fd3b29d... si fige par le PRoot officiel)
run apk_sha sha256sum "/sdcard/Download/Ruraam-Xclipse/v0.2.4-zink/Ruraam-Xclipse-v0.2.4-zink-signed.apk"
run apk_certs /opt/android-sdk/build-tools/36.0.0/apksigner verify --print-certs "/sdcard/Download/Ruraam-Xclipse/v0.2.4-zink/Ruraam-Xclipse-v0.2.4-zink-signed.apk" 2>&1 || true
grep -h "0747fa5f8fd3b29da77b0ea8ee64eb44f9ccaa627ba008b7c4efeaa1993ab0f5" "$LOG/apk_sha.out" >/dev/null \
  && say "PASS: SHA-256 APK signe = 0747fa5f…ab0f5 (attendu)" || say "FAIL?: SHA-256 APK different de 0747fa5f…ab0f5 — verifier logs/apk_sha.out + certificat bf8453e0… dans logs/apk_certs.out"

# --- 2. Preservation widgets / theme / layout / donnees ---
say ""
say "## 2. Preservation utilisateur (widgets, theme, layout)"
CFG="$HOME/.config/omalauncher"
run widgets ls -1 "$CFG/widgets"
NW=$(ls "$CFG"/widgets/*.owl 2>/dev/null | wc -l)
say "widgets .owl (racine, attendu 22): $NW"
run theme grep -E '^(theme|pack)\s*=' "$CFG/style/style.toml"
run layout_head head -n 30 "$CFG/home/layout.toml"
run config_hashes sha256sum "$CFG/style/style.toml" "$CFG/home/layout.toml"
ls "$CFG/widgets"/*.owl 2>/dev/null | while read -r f; do sha256sum "$f"; done >"$OUT/widgets.sha256"
say "liste + hashes widgets: $OUT/widgets.sha256 ; config: logs/config_hashes.out"
say "Manuellement: theme Android Time affiche, 4 pages TimeMachine, tuiles/drawer inchanges (capture a joindre)."

# --- 3. Staging Zink, alias, integrite des 5 assets ---
say ""
say "## 3. Bundle Zink stage et alias libEGL.so / libGLESv2.so"
BUNDLE="/usr/local/share/omalauncher/ruraam-zink"
if [ -d "$BUNDLE" ] || [ -L "$BUNDLE" ]; then
  run bundle_ls ls -laR "$BUNDLE"
else
  say "bundle absent: $BUNDLE $([ "$PHASE" = off ] && echo '(phase OFF: attendu)' || echo '(phase ON: FAIL attendu present)')"
fi
for a in libEGL.so libGLESv2.so; do
  if [ -L "$BUNDLE/lib/$a" ]; then
    tgt=$(readlink "$BUNDLE/lib/$a")
    rel=$(python3 -c "import os,sys; t=os.readlink(sys.argv[1]); print('RELATIVE' if not os.path.isabs(t) else 'ABSOLUTE:', t)" "$BUNDLE/lib/$a" 2>/dev/null)
    say "alias $a -> $tgt  [$rel]"
    case "$tgt" in libEGL.so.1|libGLESv2.so.2) say "  PASS cible relative attendue sous le bundle";; *) say "  FAIL cible inattendue";; esac
  else say "alias $a: absent/non-symlink ($( [ "$PHASE" = off ] && echo 'attendu en OFF' || echo 'FAIL en ON'))"; fi
done
run bundle_hashes sha256sum "$BUNDLE/lib/libEGL.so.1" "$BUNDLE/lib/libGLESv2.so.2" "$BUNDLE/lib/libgallium-27.0.0-devel.so" "$BUNDLE/lib/libgbm.so.1" "$BUNDLE/lib/gbm/dri_gbm.so"
say "Hashes attendus (assets APK v0.2.4 = v0.2.3 bit-identiques):"
say " libEGL.so.1          d0915f95e294c45a9e19a956ca34c1bcd417f32caf64453390c527344e70ee23"
say " libGLESv2.so.2       c75075cae8ed8b90e28707c1ca3440d75aeac51b5e5e44ea8c2f91878295196b"
say " libgallium-27...so  0904513eff49c217b15fa1c0506995fa1deb62bd4ea1bcb788b7686b64f61f34"
say " libgbm.so.1         83fe1f08073eb13dece884dac97c93758dbdbd0fe7173e09bde055ffec1d7060"
say " gbm/dri_gbm.so      41c81b48f9afdfe5b1e7554700b66205212e0029a48e728c93d9b581906cd3ba"
say "Residus de staging (.staging/.backup):"
find /usr/local/share/omalauncher -maxdepth 2 -name '*staging*' -o -maxdepth 2 -name '*backup*' 2>/dev/null | tee -a "$SUM"
say "(vide = PASS)"
run radv_hash sha256sum /usr/local/share/omalauncher/ruraam-vulkan/lib/libvulkan_radeon.so 2>/dev/null || say "RADV: chemin a confirmer (chercher libvulkan_radeon.so)"
say "RADV attendu: a38bd5478344b37d352d6bf1fc40f00700f9342805ff42f5f1e1e2e9246ed9df"

# --- 4. EGL / Mesa 27 / Zink RADV (LD_DEBUG) ---
say ""
say "## 4. EGLinfo + LD_DEBUG (env herite uniquement)"
run ldd_eglinfo ldd /usr/bin/eglinfo
run eglinfo_surfaceless eglinfo -p surfaceless -a gles -B
run eglinfo_wayland eglinfo -p wayland -a gles -B
run eglinfo_gbm eglinfo -p gbm -a gles -B
LD_DEBUG=libs ldd /usr/bin/eglinfo >"$LOG/ldd_debug.out" 2>&1
grep -E "ruraam-zink|libgallium|libSPIRV" "$LOG/ldd_debug.out" | head -n 20 >>"$SUM" || true
say "Attendu ON: renderer 'zink Vulkan 1.4 (RADV MAGELLAN CARL)', Mesa 27.0.0-devel (git-f390577db1), libEGL/libSPIRV du bundle+systeme; attendu OFF: Mesa systeme, llvmpipe/sous-systeme, aucun ruraam-zink."
run vulkan_summary vulkaninfo --summary

# --- 5. Benchmarks materiel / logiciel (memes conditions: env herite, rien d'ajoute) ---
say ""
say "## 5. Benchmarks (conditions heritees uniquement)"
for b in glmark2-es2-wayland glmark2-es2 glmark2; do command -v "$b" >/dev/null && say "trouve: $b -> $(command -v "$b")"; done
if command -v glmark2-es2-wayland >/dev/null; then
  run glmark2_es2_wayland glmark2-es2-wayland --offscreen
  run glmark2_desktop_wayland glmark2-es2-wayland
elif command -v glmark2-es2 >/dev/null; then
  run glmark2_es2_offscreen glmark2-es2 --offscreen
  run glmark2_es2_desktop glmark2-es2
else
  say "NOT RUN: aucun glmark2 dans PATH — noter le chemin reel puis relancer cette section."
fi
grep -h -E "Glmark2|Score:|fps" "$LOG"/glmark2*.out 2>/dev/null | head -n 20 >>"$SUM" || true
say "Presentation visuelle des scenes: capture/GIF a joindre manuellement (Desktop Wayland). Enregistrer les scores du SUMMARY pour comparaison baseline v0.2.3 (meme appareil, meme session)."

# --- 6. Sondes Vulkan P7 et Zink Z2-Z5 : decouverte + hashes (invocation: voir README des sondes de la baseline) ---
say ""
say "## 6. Sondes P7 / Z2-Z5 (decouverte, aucun rebuild)"
run probe_find find "$HOME" /usr/local /opt -type f \( -iname '*probe*' -o -iname 'p7*' -o -iname 'z2*' -o -iname 'z3*' -o -iname 'z4*' -o -iname 'z5*' \) 2>/dev/null
say "Hashes de reference sonde (baseline): P7/Z2 offscreen 458a58b5…, P7 Wayland 1-frame b2745a98…, Z3A fe9c0b09…"
say "Rejouer chaque sonde avec SON invocation baseline (logs de v0.2.3): attendre hashes bit-identiques,"
say "120 frames Z4 + lifecycle success=1, zero DEVICE_LOST, zero fallback; P7 multiframe: reserve connue (assertion interne 2/4, 120 frames bit-identiques)."
say "NOT RUN automatique par ce script: les sondes sont des binaires de la baseline Xclipse, a lancer dans ce PROOT avec leur harness d'origine; joindre leurs logs dans $OUT/logs/."

# --- 7. Pacman (aucun -Syu) ---
say ""
say "## 7. Pacman (lecture seule)"
run pacman_count bash -c 'pacman -Qq | wc -l; pacman -Qqe | wc -l'
say "Attendu: 299 paquets, 39 explicites."
run pacman_dk pacman -Dk
run pacman_tmp ls -la /tmp/omalauncher-updates/ 2>/dev/null
if [ -d /tmp/omalauncher-updates/local ]; then
  run pacman_tmp_links bash -c 'find /tmp/omalauncher-updates/local -type l | tee /dev/stderr | wc -l; ls /tmp/omalauncher-updates/local | wc -l'
  say "Attendu apres le controle MAJ UI: repertoire independant (pas un symlink), 0 symlink, copie = base. Aucun lien ne doit pointer vers /var/lib/pacman (base reelle)."
else
  say "copie /tmp/omalauncher-updates/local absente: declencher le 'Controle des mises a jour' (Reglages Linux) puis relancer la phase."
fi
say "Base reelle intacte: les comptes ci-dessus doivent rester 299/39 apres le controle."

# --- 8. Persistance (phase post) ---
say ""
say "## 8. Persistance apres redemarrage de session"
if [ "$PHASE" = post ]; then
  prev=$(ls -dt /sdcard/Download/Ruraam-Xclipse/v0.2.4-zink/validation-v024-on-* 2>/dev/null | head -n1)
  say "phase on precedente: $prev"
  [ -n "$prev" ] && diff "$prev/widgets.sha256" "$OUT/widgets.sha256" && say "PASS: widgets inchanges apres redemarrage" || say "FAIL?: widgets differents (voir diff ci-dessus)"
  [ -n "$prev" ] && diff "$prev/logs/config_hashes.out" "$LOG/config_hashes.out" >/dev/null && say "PASS: style/layout inchanges" || say "FAIL?: config differente apres redemarrage"
else
  say "Apres redemarrage de la session Linux (fermer/rouvrir Xclipse), relancer: bash VALIDATION-v0.2.4.sh post — compare widgets.sha256 + config_hashes."
fi

say ""
say "== FIN phase=$PHASE -> $OUT =="
say "Rapporter ce dossier (picker) au PRoot officiel pour le bilan PASS/FAIL/NOT RUN. NE PAS figer la baseline avant GO."

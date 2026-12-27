#!/usr/bin/env bash
# Validation post-installation Ruraam-Xclipse v0.3.0-glvnd (vc62) — A EXECUTER DANS LE PROOT XCLIPSE
# Usage : bash VALIDATION-v0.3.0.sh <off|direct|glvnd|post>
#   off/direct/glvnd : mode selectionne au prealable dans Reglages Linux -> runtime Zink
#   post             : apres arret/redemarrage complet de la session Linux (persistance)
# Lectures + benchmarks uniquement. Aucun pacman -Syu. Aucune ecriture dans /usr/lib.
set -u
PHASE="${1:-direct}"
case "$PHASE" in off|direct|glvnd|post) ;; *) echo "usage: $0 <off|direct|glvnd|post>"; exit 2;; esac
STAMP=$(date +%Y%m%d-%H%M%S)
OUT="/sdcard/Download/Ruraam-Xclipse/v0.3.0-glvnd/validation-v030-${PHASE}-${STAMP}"
mkdir -p "$OUT/logs" || { echo "STOP: $OUT inaccessible"; exit 1; }
SUM="$OUT/SUMMARY.txt"; LOG="$OUT/logs"
say() { printf '%s\n' "$*" | tee -a "$SUM"; }
run() { local name="$1"; shift; say "--- CMD: $*"
  timeout 600 "$@" >"$LOG/$name.out" 2>&1; local rc=$?
  say "    exit=$rc  (log: logs/$name.out)"; return $rc; }
say "== Ruraam-Xclipse v0.3.0-glvnd vc62 — validation phase=$PHASE =="
say "date: $(date -Is)  hostname: $(hostname)  OUT: $OUT"

say ""; say "## 1. Identite installee + environnement herite (rien d'ajoute)"
run version omalauncher version
say "Attendu: version 1.20.0-ruraam-0.3.0-glvnd, versionCode 62."
say "LD_LIBRARY_PATH=$LD_LIBRARY_PATH"
say "__EGL_VENDOR_LIBRARY_FILENAMES=${__EGL_VENDOR_LIBRARY_FILENAMES:-<vide>}"
say "GBM_BACKENDS_PATH=${GBM_BACKENDS_PATH:-<vide>}  MESA_LOADER_DRIVER_OVERRIDE=${MESA_LOADER_DRIVER_OVERRIDE:-<vide>}"
say "RURAAM_EGL_RENDER_NODE=${RURAAM_EGL_RENDER_NODE:-<vide>}  VK_DRIVER_FILES=${VK_DRIVER_FILES:-<vide>}"
if [ "$PHASE" = glvnd ]; then
say "Attendu GLVND: LD_LIBRARY_PATH commence par /usr/local/share/omalauncher/ruraam-glvnd/lib:/usr/lib, __EGL_VENDOR_LIBRARY_FILENAMES=.../ruraam-glvnd/share/glvnd/egl_vendor.d/50_ruraam.json"
elif [ "$PHASE" = direct ]; then
say "Attendu DIRECT: LD_LIBRARY_PATH commence par /usr/local/share/omalauncher/ruraam-zink/lib, pas de 50_ruraam."
elif [ "$PHASE" = off ]; then
say "Attendu OFF: aucun prefixe ruraam dans LD_LIBRARY_PATH, pas de __EGL_VENDOR_LIBRARY_FILENAMES ruraam."
fi

say ""; say "## 2. Compteur Pacman AVANT (aucun -Syu)"
run pacman_before bash -c 'pacman -Qq | wc -l; pacman -Qqe | wc -l'
say "Attendu Xclipse: 423 paquets (noter le reel ci-dessus)."
run pacman_dk pacman -Dk

say ""; say "## 3. Bundles stages + manifeste vendor + hashes"
for B in /usr/local/share/omalauncher/ruraam-zink /usr/local/share/omalauncher/ruraam-glvnd; do
  if [ -d "$B" ]; then run "ls_$(basename $B)" ls -laR "$B"; else say "absent: $B"; fi
done
J=/usr/local/share/omalauncher/ruraam-glvnd/share/glvnd/egl_vendor.d/50_ruraam.json
[ -f "$J" ] && run vendor_json cat "$J" || say "50_ruraam.json absent (attendu seulement en GLVND stage)"
say "Attendu GLVND stage: library_path=/usr/local/share/omalauncher/ruraam-glvnd/lib/libEGL_mesa.so.0 ; aucun libEGL.so.1/libGLESv2.so.2/libGL dans le bundle glvnd."
run bundle_hashes sha256sum /usr/local/share/omalauncher/ruraam-zink/lib/libEGL.so.1 /usr/local/share/omalauncher/ruraam-zink/lib/libGLESv2.so.2 /usr/local/share/omalauncher/ruraam-glvnd/lib/libEGL_mesa.so.0 /usr/local/share/omalauncher/ruraam-glvnd/lib/libgallium-27.0.0-devel.so 2>/dev/null
say "Residus de staging (vide = PASS):"; find /usr/local/share/omalauncher -maxdepth 1 \( -name '*.staging*' -o -name '*.backup*' \) 2>/dev/null | tee -a "$SUM"

say ""; say "## 4. EGL / dispatch libGL / Vulkan (env herite uniquement)"
run ldd_eglinfo ldd /usr/bin/eglinfo
LD_DEBUG=libs ldd /usr/bin/eglinfo >"$LOG/ld_debug.out" 2>&1
grep -E "libGL\.|libEGL|libGLES|libgallium|50_ruraam|ruraam-" "$LOG/ld_debug.out" | head -n 40 >>"$SUM" || true
run eglinfo_surfaceless eglinfo -p surfaceless -a gles -B
run eglinfo_wayland eglinfo -p wayland -a gles -B
run eglinfo_gbm eglinfo -p gbm -a gles -B
run vulkan_summary vulkaninfo --summary
say "Attendu DIRECT/GLVND: renderer zink Vulkan 1.4 (RADV MAGELLAN CARL), Mesa 27.0.0-devel (git-f390577db1), zero DEVICE_LOST. OFF: Mesa systeme/software, aucun ruraam."

say ""; say "## 5. Glmark2 / RetroArch / Qt6 (presence + runs bornes, aucun patch)"
for b in glmark2-es2-wayland glmark2-es2 glmark2 retroarch qmake6 qmake; do command -v "$b" >/dev/null && say "trouve: $b -> $(command -v $b)"; done
run pacman_qt bash -c 'pacman -Q qt6-base retroarch 2>&1 | head -n 5'
if command -v glmark2-es2-wayland >/dev/null; then run glmark2_offscreen timeout 300 glmark2-es2-wayland --offscreen; fi
if command -v retroarch >/dev/null; then run retroarch_version retroarch --version; say "RetroArch glcore non patche + Beetle PSX HW: lancer manuellement avec invocation baseline, joindre les logs (NOT RUN auto: pas de lancement GUI headless fiable)."; fi
grep -h -E "Glmark2|Score:" "$LOG"/glmark2_offscreen.out 2>/dev/null | head -n 5 >>"$SUM" || true

say ""; say "## 6. Sondes P7 / Z2-Z5 (decouverte, aucun rebuild)"
run probe_find find "$HOME" /usr/local /opt -type f \( -iname '*probe*' -o -iname 'p7*' -o -iname 'z2*' -o -iname 'z3*' -o -iname 'z4*' -o -iname 'z5*' \) 2>/dev/null
say "Rejouer chaque sonde avec SON invocation baseline: hashes de reference P7/Z2 offscreen 458a58b5..., P7 Wayland 1-frame b2745a98..., Z3A fe9c0b09... ; Z4 120 frames + lifecycle success=1 ; reserve P7 multiframe connue. NOT RUN automatique ici."

say ""; say "## 7. Preservation + compteur Pacman APRES (doit etre identique au §2)"
CFG="$HOME/.config/omalauncher"
NW=$(ls "$CFG"/widgets/*.owl 2>/dev/null | wc -l); say "widgets .owl (racine): $NW"
run theme grep -E '^(theme|pack)\s*=' "$CFG/style/style.toml"
run config_hashes sha256sum "$CFG/style/style.toml" "$CFG/home/layout.toml"
ls "$CFG"/widgets/*.owl 2>/dev/null | while read -r f; do sha256sum "$f"; done >"$OUT/widgets.sha256"
run pacman_after bash -c 'pacman -Qq | wc -l; pacman -Qqe | wc -l'
diff "$LOG/pacman_before.out" "$LOG/pacman_after.out" >/dev/null && say "PASS: compteur Pacman inchange pendant la phase" || say "FAIL?: compteur Pacman different avant/apres (voir diff des logs)"

say ""; say "## 8. Persistance (phase post)"
if [ "$PHASE" = post ]; then
  for prev in $(ls -dt /sdcard/Download/Ruraam-Xclipse/v0.3.0-glvnd/validation-v030-* 2>/dev/null | grep -v "$OUT" | head -n 3); do
    diff "$prev/widgets.sha256" "$OUT/widgets.sha256" >/dev/null 2>&1 && say "PASS: widgets inchanges vs $prev" || say "FAIL?: widgets differents vs $prev"
    diff "$prev/logs/config_hashes.out" "$LOG/config_hashes.out" >/dev/null 2>&1 && say "PASS: style/layout inchanges vs $prev" || say "FAIL?: config differente vs $prev"
  done
else
  say "Apres arret/redemarrage complet de la session Linux: relancer dans le meme mode avec: bash VALIDATION-v0.3.0.sh post"
fi
say ""; say "== FIN phase=$PHASE -> $OUT =="
say "dropUnfinished: ne PAS tester sur la base reelle. Le verdict repose sur le decodage smali + replica /tmp (voir BILAN). NE PAS figer la baseline avant GO."

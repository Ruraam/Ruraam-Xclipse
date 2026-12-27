# Matrice de validation post-installation v0.2.3-zink (à exécuter APRÈS signature + installation autorisées)

Base : OmaLauncher officiel v1.20.0 + contributions PR1 (Pacman) et PR2+graphique P0/P1.
Référence de régression : baseline v0.2.2-zink gelée (mêmes bibliothèques graphiques bit-identiques).
**Ne pas exécuter avant GO signature/installation distinct.**

## 1. Installation et identité
- [ ] `omalauncher version` = `1.20.0-ruraam-0.2.3-zink`, versionCode **60**.
- [ ] Installation par-dessus vc59 (jamais de désinstallation) : rootfs, thème Android Time, 23 widgets, 4 pages/TimeMachine, données conservés.
- [ ] Empreintes système 15/15 identiques à la baseline (RADV `a38bd547…`, Mesa système, ICD, glibc/ld.so, `libfastpath`).

## 2. Critère principal — lancement normal (rejeu §5 validation v0.2.2)
Depuis une tuile terminale fraîche, **sans LD_LIBRARY_PATH manuel, sans sonde** :
- [ ] `echo $LD_LIBRARY_PATH` = `/usr/local/share/omalauncher/ruraam-zink/lib` (+ `GBM_BACKENDS_PATH`, `RURAAM_EGL_RENDER_NODE` hérités).
- [ ] `ldd /usr/bin/eglinfo` → bundle Ruraam + `libSPIRV-Tools.so` système.
- [ ] `eglinfo -p surfaceless|wayland|gbm -a gles -B` → renderer `zink Vulkan 1.4 (RADV MAGELLAN CARL)`, **Mesa 27.0.0-devel (git-f390577db1)**.
- [ ] Backend GBM stagé chargé (`/usr/local/share/omalauncher/ruraam-zink/lib/gbm/dri_gbm.so`, LD_DEBUG diagnostic).
- [ ] App graphique Linux lancée depuis le drawer : rendu visuel OK.

## 3. Nouveautés 1.20.0 (non-régression visuelle)
- [ ] PageCurl : `home.page-turn=flat` (défaut) puis `curl` — animations home, thème Android Time.
- [ ] Animation de lancement du terminal (splash) + warp si activé.
- [ ] Widgets GIF animés (créer/vérifier un widget GIF de test), sélection de photos (`pickImage`).
- [ ] Coins arrondis / `screens.wrap` on/off.
- [ ] Fluidité générale, drawer, panneaux.

## 4. Rejeux graphiques (runtime installé, sondes déployées)
- [ ] P7 Vulkan : offscreen `458a58b5…`, Wayland 1-frame `b2745a98…`, multiframe (réserve sonde connue), lifecycle `success=1`.
- [ ] Z2 `458a58b5…`, Z3A `fe9c0b09…`, Z3B, Z4 (présentation + 120 + lifecycle), Z5 (A/B/C) : bit-identiques à la baseline v0.2.2, callbacks/releases, zéro DEVICE_LOST, zéro fallback.
- [ ] Toggle Zink off→on UI : bundle supprimé puis restagé (5 assets épinglés), env des nouvelles tuiles, Vulkan RADV toujours OK sans Zink.
- [ ] Staging atomique : aucun `.staging`/`.backup` résiduel après cycle.

## 5. Pacman
- [ ] Contrôle MAJ depuis l'interface : `/tmp/omalauncher-updates/local` = répertoire indépendant, 0 symlink, 293 entrées.
- [ ] Base réelle 293/36 intacte après le contrôle ; aucun `pacman -Syu` sans demande explicite.
- [ ] Redémarrage Linux puis `pacman -Qq | wc -l` = 293.

## 6. Composants natifs
- [ ] PRoot 5.1.107.105 : boot du rootfs existant, apps Wayland, fixture sysfs Xclipse (RADV énuméré) OK.
- [ ] Ghostty : terminal intégré fonctionnel (splash + saisie), `libterminal.so` complet.
- [ ] Sherpa/voix : moteur vocal chargeable (réglages voix).

## 7. Divers
- [ ] zsh/Oh My Zsh, OpenCode/Codex, sessions en cours préservées.
- [ ] owl 31 : les 23 widgets compilent et s'affichent (owl-check si besoin), TimeMachine présent.
- [ ] Étape Bootstrap `opencode-npm-options-1` sans effet indésirable sur la config mise existante.

## Rollback
Réinstaller le signé v0.2.2-zink (vc59) par-dessus ; baselines `/root/Ruraam-Xclipse-dev/v0.2.2-zink/` et archive inchangées.

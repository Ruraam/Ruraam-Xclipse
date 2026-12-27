# Bilan des corrections v0.2.2-zink — P0/P1 intégration runtime graphique (2026-12-12)

Base : OmaLauncher **1.19.0** (aucun rebase 1.20.0). Arbre de travail sécurisé :
`.work/v0.2/omalauncher-xclipse-exp` (non commité, 10 fichiers modifiés au total
dont les 7 de la v0.2.1). **APK non signé uniquement, aucune signature,
aucune installation** (l’installé reste vc58), aucun push/PR.

**Livrable :** `/root/Ruraam-Xclipse-dev/releases/v0.2.2-zink/Ruraam-Xclipse-v0.2.2-zink-unsigned.apk`
SHA-256 `39b8190abe739db4365bcd457c8259789488485ae75c55162e98a66fba71aa36` (70 407 698 o).
Badging aapt2 ARM64 : `dev.omalauncher.xclipseexp`, versionCode **59**,
versionName `1.19.0-ruraam-0.2.2-zink`. `apksigner verify` → `DOES NOT VERIFY`
(attendu, non signé) ; aucun keystore créé (`~/.android/debug.keystore` absent,
HOME isolé utilisé). Build `:app:packageFossDebug` **BUILD SUCCESSFUL** avec
`checkFossDebugCompletePackaging` verte (journal `logs/gradle-build-v022.log`).

## Corrections

### P0 — chemin Zink centralisé (`GpuDrivers.kt`)
- Suppression de `ZINK_PREFIX = "/usr/local/ruraam-zink"` (inexistant) : source
  unique `ZINK_BUNDLE_DIR = "/usr/local/share/omalauncher/ruraam-zink"`,
  `ZINK_LIB = "$ZINK_BUNDLE_DIR/lib"` (chemin réel de staging),
  `ZINK_GBM_BACKENDS = "$ZINK_LIB/gbm"`. Zéro référence restante à l’ancien préfixe.
- `METADATA.txt` réécrit sur le même chemin canonique.
- Tests : `zinkStagingAndLaunchPathsAreTheSameDirectory` (staging ≡ lancement,
  pour chaque asset), `zinkEnvIsOptInAndXclipseOnly` mis à jour.

### P1 — staging atomique, complet et réversible (`Gpu.kt`)
- Copie dans un répertoire frère `.staging`, vérification SHA-256 **des 5 assets**
  (empreintes épinglées dans `ZINK_ASSET_SHA256`, bit-identiques aux assets validés),
  puis swap : ancien bundle → `.backup`, staging → bundle, suppression no-follow
  du backup. Échec en cours de copie/hash → staging supprimé, bundle en place intact.
- `zinkStaged()` vérifie désormais présence + taille + **hash des 5 fichiers**
  (plus seulement `libEGL.so.1`) ; désactivation (`setZink(false)`) supprime bundle,
  `.staging` et `.backup` via `LauncherData.deleteTree` (no-follow).
- Dépendances système explicites vérifiées avant staging (`ZINK_SYSTEM_DEPS`) :
  `/usr/lib/libSPIRV-Tools.so`, `libdrm.so.2`, `libwayland-client.so.0` — ce sont
  exactement les NEEDED non fournis du bundle (relevés ELF : libgallium exige
  `libSPIRV-Tools.so`, fourni par le paquet système `spirv-tools`).

### P1 — `LD_LIBRARY_PATH` utilisateur préservé
`zinkEnv(enabled, existingLdLibraryPath)` : le runtime validé reste **premier**,
le chemin utilisateur existant (fourni par `driver.env` dans `activate()`) est
conservé derrière, dédoublonné. Test `zinkEnvPreservesTheExistingLibraryPathBehindTheValidatedRuntime`.

### P1 — GBM : backend effectivement chargé
Découverte : sans variable, le `libgbm.so.1` custom charge `dri_gbm.so` depuis le
préfixe de développement Mesa figé au build
(`/root/Ruraam-Xclipse-dev/.work/zink/install-wayland-config-fix/lib/gbm`, contenu
identique au staging mais chemin non portable). Correctif sans rebuild
(bibliothèques bit-identiques exigées) : `GBM_BACKENDS_PATH=$ZINK_LIB/gbm` dans
`zinkEnv`. Validé par `LD_DEBUG=libs` : le backend chargé est bien
`/usr/local/share/omalauncher/ruraam-zink/lib/gbm/dri_gbm.so`, renderer Mesa 27.0.

### GLVND/libGL — examiné, non déclaré fonctionnel
`ldd glxinfo` (libGL/glvnd) reste sur `/usr/lib/libGL.so.1` système même avec le
bundle en tête de `LD_LIBRARY_PATH` : les consommateurs `libGL.so.1` passeront par
le vendor JSON système (`libEGL_mesa.so.0`, Mesa 26.3), pas par le bundle custom.
Les consommateurs EGL directs (cas Wayland visé) chargent le bundle. Aucun
mécanisme GLVND custom n’est ajouté ni revendiqué ; GLX non testé (pas de X dans
le guest Wayland). Comportement amont Mali/Adreno inchangé (leurs env/scripts
intacts, couverts par les 18 tests `GpuTest`).

### Version
`build.gradle.kts` : 58 → **59**, `1.19.0-ruraam-0.2.1-zink` → `1.19.0-ruraam-0.2.2-zink`
(applicationId inchangé `dev.omalauncher.xclipseexp`).

## Tests réellement exécutés

| Test | Résultat |
|---|---|
| `GpuTest` (dont 2 nouveaux tests P0/P1) | 18/18 PASS |
| `ShellTest` | 1/1 PASS |
| `SystemUpdatesTest` (version v0.2.1 renforcée, fausse base, jamais l’ancienne) | 1/1 PASS |
| `PacmanDbTest` | 4/4 PASS |
| `CommentPolicyTest` | 5/5 PASS |
| Build + `checkFossDebugCompletePackaging` | PASS |
| **Lancement normal simulé** (recette d’env exacte du nouveau `zinkEnv`, binaires système sans RUNPATH : `ldd eglinfo` → bundle + `libSPIRV-Tools.so` système ; `eglinfo` surfaceless **et** wayland → Mesa **27.0.0-devel (git-f390577db1)**, renderer zink/RADV MAGELLAN) | PASS |
| GBM plateforme + `LD_DEBUG` (backend stagé chargé) | PASS |
| Négatif Zink désactivé (env driver seul) | PASS (`llvmpipe`, Mesa système, `libEGL` système — aucun résidu custom) |
| Complémentaire Z2 déployée (env v0.2.2) | PASS, hash `458a58b5…` inchangé |
| Non-régression rootfs : empreintes 15/15 avant/après build, Pacman 293/36 après tests et build | PASS |

Journaux : `logs/gradle-test-cible-v022.log`, `logs/gradle-build-v022.log`,
`logs/normal-launch-simulation.txt`, `logs/pre-gbm-glvnd-spirv.txt`,
`logs/fingerprints-*.txt`. La suite unitaire complète n’a pas été relancée
(ciblés seulement ; échec réseau préexistant documenté des builds précédents).

## Différences APK v0.2.1 → v0.2.2 (455 entrées des deux côtés, 7 changées)
`AndroidManifest.xml` (version), `assets/xclipse-zink/METADATA.txt`,
`classes5/7/11/13/15.dex` (classes recompilées Gpu/GpuDrivers/BuildConfig).
**Bit-identiques** : `libterminal.so` Ghostty, RADV `a38bd547…`, les 5 assets Zink,
`libproot.so`, `libfastpath.so`, asset widget `95-updates.owl` (correctif Pacman
v0.2.1 conservé tel quel), toutes ressources. Aucune bibliothèque graphique
modifiée.

## Deux contributions indépendantes (§6)
- `contributions/PR1-pacman-secure-copy.patch` (208 l.) : CHECK_SCRIPT copie
  indépendante + widget + test renforcé + `deleteTree` ModelFiles/Keymap.
  **`git apply --check` propre sur l’officiel v1.19.0 (5/5)**, sans dépendance Xclipse.
- `contributions/PR2-graphique-zink-xclipse.patch` (861 l.) : intégration RADV/Zink
  complète (base exp `7154055`), incluant le nettoyage sécurisé du staging GPU
  (`deleteTree` + swap atomique). Assets binaires à ajouter tels quels (répertoires
  absents de l’upstream) ; `build.gradle.kts` personnel exclu du patch PR2.
Aucune des deux n’est poussée ni proposée en PR.

## Limitations restantes (honnêtes)
1. **Lancement normal dans le launcher réel** : la preuve pré-installation est la
   simulation exacte de la recette d’env du nouveau code sur binaires système
   (aucune sonde, aucun RUNPATH). La confirmation définitive (tuile terminale et
   app graphique lancées depuis l’UI avec l’APK v0.2.2 installé) exige
   signature + installation — procédure dans `VALIDATION-POST-INSTALL-v0.2.2.md`.
2. **GLVND/libGL et GLX** : non fonctionnels sur le bundle custom (voir ci-dessus),
   non revendiqués. EGL direct (Wayland/surfaceless/GBM-EGL) validé.
3. **GBM** : plateforme GBM d’`eglinfo` validée avec backend stagé ; les apps
   KMS/GBM complètes ne sont pas exercées.
4. **drirc** : les libs custom contiennent les chemins drirc du préfixe de
   développement (figés au build Mesa) ; sans rebuild (bibliothèques inchangées
   exigées), repli sur les défauts compilés/système — les sondes passent ainsi.
5. **Staging atomique** : exercé par les tests unitaires de cohérence et l’audit
   de code ; le premier staging réel avec le nouveau code aura lieu à
   l’activation/recheck après installation (le bundle déjà stagé a des hashes
   conformes à la carte épinglée, donc pas de recopie attendue).
6. `LD_LIBRARY_PATH` exporté par un profil shell invité peut toujours surcharger
   l’env de lancement (comportement shell standard, hors de portée du launcher).

Non-régression préservée : 293 paquets, GLIBC/Mesa système, RADV/Vulkan/EGL/Zink/WSI,
Ghostty, thème Android Time, 23 widgets, zsh/Oh My Zsh (inchangés, non touchés),
agents IA et sessions (toujours vc58 installé), projets et baselines précédentes
(aucune écriture ; empreintes de leurs `SHA256SUMS.sha256` inchangées).

**En attente de votre autorisation avant signature, installation et rebase 1.20.0.**

# Ruraam-Xclipse v0.2.1-zink — APK correctif Pacman non signé (2026-12-12)

APK personnel correctif, **non signé**, produit sans installation.
Signature ultérieure uniquement dans OmaLauncher original (voir
`VALIDATION-POST-INSTALL.md`). Aucun push, aucune PR, aucune modification
du dépôt public ni des baselines figées.

## Livrable

- Fichier : `Ruraam-Xclipse-v0.2.1-zink-unsigned.apk`
- SHA-256 : `b9d57b7a2530c75d5fec230805d2c258396b3fa47d7dfcbb21896fbdb8bcd688`
- Taille : 68 Mio (71 041 519 octets en v0.2.0, même ordre)
- Badging (aapt2 ARM64 validé) :
  `dev.omalauncher.xclipseexp`, versionCode **58**,
  versionName **1.19.0-ruraam-0.2.1-zink**, minSdk 29, targetSdk 37
- Signature : aucune (`apksigner verify` → `DOES NOT VERIFY`,
  `Missing META-INF/MANIFEST.MF`, attendu) ; aucun keystore créé
  (`/root/.android` sans `debug.keystore`, home isolé sans clé)

## Source et toolchain

- Arbre : `.work/v0.2/omalauncher-xclipse-exp` (copie de travail, HEAD
  `9cfd4ea`), `git status` avant build = exactement les 6 fichiers du
  correctif Pacman validé + le bump de version ci-dessous.
- Procédure validée P3/P4 réutilisée à l'identique :
  `source .tools/env.sh`, `ANDROID_HOME=.tools/android-sdk`,
  `HOME` + `user.home` isolés sous `.tools/home-isolated`,
  `JAVA_HOME` = Temurin 25.0.3+9 (Gradle), toolchain Java 17 déclarée dans
  `.tools/gradle-home/gradle.properties`, aapt2 linux_arm64 9.5.3 en
  override, init script `disable-debug-signing.init.gradle`.
- Commande :
  `./gradlew --no-daemon -I …/disable-debug-signing.init.gradle :app:packageFossDebug`
  → **BUILD SUCCESSFUL en 2 min 42**, tâche bloquante
  `checkFossDebugCompletePackaging` verte (proot épinglé + digest
  `.source`, sherpa, `libterminal.so` Ghostty ≥100 Ko contenant « ghostty »,
  hash RADV `a38bd547…`). Seuls avertissements : warnings Kotlin
  préexistants (retours `runCatching` inutilisés), antérieurs au correctif.
- Contrôles préalables STOP-verts : `libghostty-vt.a` présent et `.source`
  == SHA-256 du script de fetch, `libproot.so` présent, `sherpa-onnx.aar`
  présent.

## Différences avec la v0.2.0 (justification complète)

Comparaison entrée par entrée (contenu, SHA-256) des deux APK non signés :
455 entrées des deux côtés, même ensemble, **447 identiques**, **8 changées** :

| Entrée | Raison |
|---|---|
| `AndroidManifest.xml` | versionCode 57→58, versionName 0.2.0→0.2.1-zink |
| `assets/widgets/examples/95-updates.owl` | correctif Pacman (copie au lieu de symlink) |
| `classes5.dex`, `classes7.dex`, `classes10.dex`, `classes11.dex`, `classes13.dex`, `classes15.dex` | classes recompilées du correctif : `SystemUpdates` (CHECK_SCRIPT copie), `Gpu` (unstaging no-follow), `ModelFiles`/`Keymap` (no-follow), `BuildConfig` (version) |

**Inchangés bit à bit** (vérifiés individuellement) :
`lib/arm64-v8a/libterminal.so` (Ghostty), `assets/xclipse/libvulkan_radeon.so`
(RADV, `a38bd547…`) et son `SHA256SUMS`, bundle Zink complet
(`libEGL.so.1`, `libGLESv2.so.2`, `libgallium-27.0.0-devel.so`, `libgbm.so.1`),
`libproot.so`, `libfastpath.so`, toutes les ressources et les autres assets.
Aucun développement graphique nouveau, aucune bibliothèque mise à jour.

## Non-régression (avant/après compilation)

- `pacman -Qq` = **293** / `-Qqe` = 36 avant et après build (aucun `-Syu`,
  aucune écriture Pacman pendant la compilation).
- Empreintes système **15/15 identiques** avant/après
  (`fingerprints-pre-build.txt` / `fingerprints-post-build.txt`) : RADV
  custom, Mesa système, ICD, glibc/`ld.so`, pacman/bash/zsh/foot, bundle
  Zink stagé, `libfastpath`. Aucun remplacement GLIBC/Mesa/RADV/Vulkan/Zink/EGL.
- Ghostty et WSI : inchangés par construction (entrées APK identiques,
  ci-dessus) et par le packaging check du build.
- Environnement préservé : thème (`style.toml` présent), 23 widgets,
  zsh 5.9.2 (`~/.zshrc` SHA-256 `36bd131d…` inchangé avant/après),
  Oh My Zsh, agents IA sous mise (codex/node/opencode/python/java),
  projets `/root/Ruraam-Xclipse*` non touchés (dépôt public non modifié ;
  ses éventuelles modifications sont celles préexistantes du 11 au soir).
- Tests exécutés pour ce livrable : uniquement la sélection déjà validée
  sur cet arbre corrigé (`SystemUpdatesTest`, `PacmanDbTest`, `GpuTest`,
  `CommentPolicyTest` — BUILD SUCCESSFUL, Phase 2). Aucun ancien test
  destructeur exécuté depuis une baseline.

## État d'installation

**Non installé.** L'APK actif reste la v0.2.0 (code 57,
`omalauncher version` inchangé). Voir `VALIDATION-POST-INSTALL.md` pour la
signature (OmaLauncher original), l'installation et les contrôles du
nouveau `CHECK_SCRIPT` et de la persistance de la base.

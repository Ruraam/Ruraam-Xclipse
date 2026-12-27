# Rapport de portage OmaLauncher 1.20.0 → v0.2.3-zink (2026-12-12)

**Livrable :** `/root/Ruraam-Xclipse-dev/releases/v0.2.3-zink/Ruraam-Xclipse-v0.2.3-zink-unsigned.apk`
SHA-256 `78465d9e5ca41b9aa5b71838f22c5dc2c4a408ef78a76fd9e516179a90ff7d66`
(70 652 372 o), badging aapt2 ARM64 : `dev.omalauncher.xclipseexp`,
versionCode **60**, versionName `1.20.0-ruraam-0.2.3-zink`.
`apksigner verify` → `DOES NOT VERIFY` (attendu, non signé) ;
aucun keystore créé (`/root/.android/debug.keystore` absent,
HOME isolé). **Aucune signature, aucune installation, aucun push/PR.**
L'APK installé reste le vc59 v0.2.2-zink.

## Base et méthode

- Source officielle **exclusivement** le tag `v1.20.0`
  (`1d026c7d…`), arbre neuf indépendant
  `.work/v0.2.3-ruraam120/omalauncher-xclipse-exp` (clone local,
  checkout du tag). Baselines v0.1.0/v0.1.1/v0.2/v0.2.2 revérifiées
  avant intervention (`24c1a25e/5b222581/45452510/cc176576`,
  archive `228f2c27…`) et **inchangées après coup**.
- Contributions portées dans l'ordre : **PR2 graphique** →
  **P0/P1 v0.2.2** → **PR1 Pacman**, avec assets binaires copiés
  depuis la baseline figée (hashes revérifiés).
- Artefacts natifs : proot **5.1.107.105** rebuildé avec
  `scripts/fetch-proot.sh` 1.20 dans la toolchain isolée (wrappers
  NDK ARM64) — libs **bit-identiques** à l'arbre exp (l'exp portait
  déjà l'épingle 105 : scripts et patches bit-identiques, vérifié).
  Sherpa-ONNX et Ghostty-vt : réutilisation des artefacts validés
  après vérification d'identité stricte (scripts bit-identiques
  dans les 3 arbres, mêmes commits `38016c6e…`/`573c4a21…`, mêmes
  ORT 1.28.2 / Zig 0.17.1 / NDK 30.0.16248370, ABI arm64-v8a,
  pont cpp et Kotlin terminal/voice bit-identiques, symboles
  ghostty présents) — les recompilations lancées ont été arrêtées
  une fois l'identité prouvée ; aucun contrôle de packaging
  contourné (les checks Gradle ont tourné et sont verts).

## Conflits résolus

| # | Conflit | Résolution |
|---|---|---|
| 1 | Patch worktree v0.2.2 sélectif inapplicable sur `GpuDrivers.kt`/`GpuTest.kt` (contexte PR2 différent) | Fichiers inchangés 1.19→1.20 côté amont : versions finales figées vc59 copiées, delta revu en entier |
| 2 | `LinuxScreen.kt` : hunk PR2 décalé d'1 ligne + amélioration scroll 1.20 (`LocalPanelScrollEnd`) | Toggle Zink porté, amélioration 1.20 **préservée** (seul écart vs arbre figé, voulu) |
| 3 | `build.gradle.kts` : upstream vc56/`1.20.0`/`dev.omalauncher` | Réécrit : applicationId exp, vc60, `1.20.0-ruraam-0.2.3-zink`, contrôles bloquants Ghostty/packaging conservés (`personal-build.gradle-v120.patch` séparé) |
| 4 | Clone de test d'applicabilité impossible (repo amont partiel `blob:none`) | Test refait via `git archive v1.20.0` : PR1 ✅ clean seul, PR2 ✅ clean seul, PR2+PR1 ✅ appliqués (`deleteRecursively` résiduel : voir Limites) |
| 5 | Picks/false timeouts fetch sherpa/ghostty (compilations > 20 min interrompues) | Réutilisation justifiée ci-dessus après preuves d'identité ; proot rebuildé lui-même |

Audit d'exhaustivité : diff complet arbre figé vs officiel v1.19.0
(23 fichiers Kotlin, assets, strings) — tout converge vers 1.20
déjà présent dans le nouvel arbre, sauf 5 fichiers où l'écart est
une **nouveauté 1.20 pure préservée** : `Style.kt`/`StyleScreen.kt`
(PageCurl `home.page-turn`, coins `screens.wrap`), `AsciiArt.kt`
(animation terminal `warp`), `LicensesScreen.kt` (scroll), et les
assets widgets/docs owl31 (`20-fetch` ko, `photo-panels.owl`).
Delta total vs tag v1.20.0 : **15 fichiers modifiés + assets
xclipse/xclipse-zink (9) + ShellTest**, rien d'autre.

## Build et tests

- `:app:packageFossDebug` **BUILD SUCCESSFUL** (10m36), tâche
  `checkFossDebugCompletePackaging` verte (proot×5, sherpa×2,
  `libterminal.so` Ghostty ≥100 Ko + chaîne ghostty, RADV
  `a38bd547…` épinglé dans l'APK, manifeste/ressources/dex).
- Tests ciblés **40/40 PASS** (audit préalable `logs/70-tests-audit.txt` ;
  réseau/rootfs exclus) : GpuTest 18, ShellTest 1, SystemUpdatesTest 1
  (version renforcée, fausse base), PacmanDbTest 4, CommentPolicyTest 5,
  ExamplesTest 11 (compilation des widgets d'exemple owl31).
- APK : 456 entrées (vs 455 v0.2.2 : +`photo-panels.owl`), assets
  graphiques **0 différence** vs v0.2.2 (RADV + 5 Zink bit-identiques),
  `libfastpath` `4d0668d1…` inchangé, proot `262fc0eb…` (rebuild
  identique), `libterminal.so` 2 103 840 o (même taille, hash différent
  par métadonnées de rebuild — sources cpp et artefact ghostty-vt
  inchangés, chaîne `ghostty` présente). 33 entrées differing :
  dex/resources/docs 1.20 + 6 libs cpp reconstruites à taille identique.
- Contributions régénérées depuis le nouvel arbre :
  `contributions/PR1-pacman-v120.patch` (208 l., `6694ca79…`),
  `contributions/PR2-graphique-v120.patch` (binaire inclus,
  `3d5b7d84…`), `contributions/personal-build.gradle-v120.patch`
  (`e9e3bdaa…`). Indépendantes, **non poussées**.

## Nouveautés 1.20.0 préservées (vérifiées dans l'arbre)

PageCurl (`ui/home/PageCurl.kt`, défaut `flat`), animation terminal
`warp`/splash, widgets GIF + `pickImage(s)`, coins arrondis
(`screens.wrap`, `radius: screen`), moteur OWL **31** additif,
traductions ko/pl, étape Bootstrap `opencode-npm-options-1`,
`ComputerLink` MAX_BYTES. Comportement amont Mali/Adreno inchangé
(chemins natifs amont intacts, précédence respectée).

## Compatibilité personnelle (statique, avant installation)

Rien dans le portage ne touche au rootfs actif, aux 293 paquets,
à `~/.config/omalauncher` (thème Android Time, 23 widgets, 4 pages,
TimeMachine : fichiers utilisateur conservés par l'installation
par-dessus), à zsh/OMZ, ni aux sessions OpenCode/Codex. Les widgets
livrés dans l'APK sont ceux de la 1.20.0 (owl31 additif, aucun
retrait) ; les 23 widgets personnels restent des fichiers
utilisateur. Validation matérielle complète : voir
`MATRICE-VALIDATION-POSTINSTALL-v0.2.3.md` (non exécutée).

## Limites conservées

Celles de la baseline v0.2.2, inchangées : GLVND/libGL custom non
fonctionnel (EGL direct seulement) ; GLX non testé ; DMA-BUF non
exercé (wl_shm) ; redimensionnement effectif non confirmé ;
aucune conformité CTS exhaustive ; drirc figé au préfixe de build ;
anomalie callback B1 isolée ; **réserve sonde P7 multiframe**
(assertion interne 2/4 acceptée, 120 frames bit-identiques) ;
GLIBC 2.43 sans marge ; Mali/Adreno statique seulement.
Résidu amont relevé (hors contributions validées, non modifié) :
`WidgetEngine.forget()` en 1.20 utilise `deleteRecursively()` sur
le nouveau `pickedDir` (sélection de photos) — même classe de
risque que PR1, candidat à une PR séparée après test dédié.
Journaux : `logs/` de ce dossier (fetch proot, audit tests,
build, tests, vérifs APK/diffs).

**En attente de votre autorisation avant signature et installation.**
Aucun `pacman -Syu`, aucun remplacement GLIBC/Mesa, aucune
modification du rootfs actif ni des baselines, aucun changement de
l'APK installé (vc59 toujours en place), aucun push/PR.

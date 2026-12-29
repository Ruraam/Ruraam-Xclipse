# Rapport Iceman — récupération des exports Ruraam-Xclipse — 2026-12-27

Transcription du rapport relayé par Rom le 2026-12-27 au soir,
suite au mandat `mandat-iceman-recuperation-exports-xclipse-2026-12-27.md`
(commit `7da955d`). Garde-fous respectés selon Iceman : lecture
seule sur les originaux, aucune suppression/déplacement/renommage
dans `répertoire Android des exports Xclipse`, aucune installation d'APK,
aucun build, aucune extraction de grosse archive (listings TOC
uniquement), aucun push GitHub, rootfs APKarchy et sessions non
touchés. Accès via le dossier exposé par le launcher
(`omalauncher folders` → `Ruraam-Xclipse`), copies par
`omalauncher get`. Répertoire de travail neuf :
`/root/work/xclipse-recovery-20261227/` (`inventory.json`,
`archive-listings/`, `copy/`, `hash-results*.json`,
`sha256-verifications.json`, `copy-failures.json`).

## Inventaire

206 fichiers, 89 répertoires, 9 468 224 686 octets (~9,47 Go).
Par dossier : Contributions-OmaLauncher 69 fichiers / 1,52 Go
(PR-01 et PR-02 avec zip+bundle) ; baselines 10 / 1,90 Go ;
toolchain-recovery 25 / 96 Ko ; v0.1.0-vulkan 7 / 419 Mo ;
v0.1.1-vulkan 29 / 3,67 Go (dont backup-pre-v011 ~3,48 Go) ;
v0.2-zink à v0.2.4-zink ~140-142 Mo chacun ; v0.3.0-glvnd,
diag63/64/65, fix66, wayland-trace67, opt68, opt69 ~156,7-156,8 Mo
chacun ; racine 2 fichiers (`toolchain-recovery.tar.zst` et son
`.sha256`).

Archives listées sans extraction : toolchain-recovery.tar.zst
(30 entrées) ; PR-01/PR-02 zip (19/56 entrées) et bundles Git
(`pr1-pacman-copy-fix` HEAD `5556a0b4`, `pr2-xclipse-gpu` HEAD
`86790354`) ; reconstructions baselines v0.1.1 (3 732 entrées) et
v0.2-zink (18 955 entrées) ; reconstruction v0.1.0 (4 915) ;
backup-pre-v011 : workspace sources/rapports (9 051 entrées,
`arbre de travail Xclipse expérimental/`), toolchain ARM64 (55 239), config
OmaLauncher (101), bundle Git v0.1.1 (refs
`consolidation/v0.1.1-vulkan` `f0156cc9`,
`exp/xclipse-native-shm` `02a9d945`, tag
`ruraam-xclipse-v0.1.0-vulkan`).

## Hashes et vérifications

156 entrées `.sha256`/`SHA256SUMS` vérifiées : 153 OK, 0 mismatch,
3 non vérifiables localement (cibles absentes en fichier lâche,
dont `libvulkan_radeon.so` attendu `a38bd547…` dans le kit PR-02).
APK signées hashées pour tous les builds, de v0.1.0
(`240c1658…`) à wayland-opt69 (`838204f2…`), sidecars OK quand
présents. Archives baselines, zips et bundles PR, archives backup
v0.1.1 et reconstruction v0.1.0 : hashes calculés et OK contre les
manifestes fournis.

## Copié dans le PRoot

162 fichiers, ~1,27 Mo, structure préservée sous
`/root/work/xclipse-recovery-20261227/copy/`, 0 échec :
`toolchain-recovery/` entier, documents, manifestes, logs,
scripts, patches et sources Kotlin/XML légères des kits PR et des
baselines/builds, BILAN/VALIDATION v0.3.0. Non copiés, selon le
mandat : APK, zip, tar.zst, tar.xz, bundles (44 fichiers,
~9,47 Go), chemins et hashes relevés.

## Recherche nommée

- `verify-baseline.sh` : **trouvé dans les archives** de
  reconstruction v0.1.0, v0.1.1 et v0.2-zink.
- `build-zink-configfix.sh` : **trouvé dans l'archive** baseline
  v0.2-zink (`v0.2-zink/toolchain/zink-build/`), avec
  `build-zink-noglvnd.sh` et les logs de build Zink.
- Script/commande de build du bundle GLVND v0.3 : **absent des
  exports**. Présents : build Zink no-glvnd v0.2 et
  `build-mesa-zink.sh` PR-02 explicitement `-Dglvnd=disabled`.
  Les artefacts v0.3 sont APK + BILAN/VALIDATION seulement.
- `TEST-REPORT` : **trouvés et copiés** pour PR-01 et PR-02.
- Freeze inventory v0.3 : **absent** (freezes v0.1.0/v0.1.1/v0.2
  présents dans les reconstructions).
- Manifeste baseline 1 712/1 722 entrées : **absent** ; seuls de
  petits SHA256SUMS existent.
- Sources Kotlin : **trouvées** dans les kits PR (copiées) et
  arbres source complets dans les reconstructions
  v0.1.0/v0.1.1/v0.2-zink ; `.git` v0.1.1 dans l'archive
  workspace.
- Bundles Git v0.1.1 et PR-01/PR-02 localisés ; **aucun bundle ni
  gitdir vc66/fix66/glvnd-exp/diag65-69**.

## APK fix66 et opt69

fix66 : `dev.omalauncher.xclipseexp`, versionCode 66,
versionName `1.20.0-ruraam-0.3.0-glvnd-fix66`, APK signée
78 384 793 octets, SHA-256 `8adb2d0b…47f42`, sidecar OK.
opt69 : versionCode 69, versionName
`1.20.0-ruraam-0.3.0-wayland-opt69`, 78 409 369 octets,
`838204f2…172b9`, sidecar OK. Assets GPU des deux APK : mêmes 10
fichiers, mêmes hashes, **correspondance exacte** avec le
manifeste public `runtime/validated-artifacts.sha256` (RADV
`a38bd547…`, DIRECT `d0915f95…`/`c75075ca…`/`0904513e…`/
`83fe1f08…`/`41c81b48…`, GLVND `2ebf3122…`/`ad4a4290…`/
`9d030e9c…`/`932a99ad…`).

## Conclusion Iceman

Récupéré dans le PRoot (~10,5 Mo avec inventaires et listings) :
inventaire complet, copies des 162 fichiers documentaires,
listings des 12 archives, hashes de tous les gros artefacts,
métadonnées fix66/opt69. Reste uniquement sur sdcard, inventorié
et hashé : APK et grosses archives (~9,46 Go). Définitivement
absent des exports : arbre Git vc66 et ses 4 commits, sources des
builds 67 à 69, script de build GLVND v0.3, freeze inventory
v0.3, manifeste baseline 1 712/1 722. Originaux non modifiés,
aucune archive extraite ; vérification des copies par taille et
intégrité des manifestes source.

# Inventaire à retrouver en local — Ruraam-Xclipse — 2026-12-27

Suite à l'audit Muse du 2026-12-27
(`docs/muse/audit-ruraam-xclipse-2026-12-27.md`, main `f8d3f4a`) :
le dépôt public est une extraction. Cet inventaire liste, par
priorité, ce qui doit exister dans l'environnement local de Rom
(téléphone / PRoot / machine de build) et n'est pas sur GitHub,
avec la preuve interne qui le désigne et où le sauvegarder.

Règles avant toute recherche : **lecture seule d'abord**. Ne rien
déplacer, nettoyer, rebuilder ni committer dans l'arbre local avant
d'avoir relevé branches, statut et hashes. Ne jamais pousser de
keystore, `local.properties`, token ou historique personnel.

## P0 — L'arbre vc66 complet (le plus important)

Preuve : `docs/PROVENANCE.md` — branche locale
`integration/v0.3-glvnd-exp`, **not pushed** ; commits `f450e379`
(GLVND), `89decf01` et `1fbae767` (diagnostics), `780ba030`
(identité native, vc66). Le fork public `Ruraam/omalauncher` n'a
que `main` à `f63c5322` (vérifié le 2026-12-27).

À retrouver et relever :

- [ ] Le répertoire de travail OmaLauncher expérimental complet
      (arbre + `.git`), son chemin exact et son remote.
- [ ] `git branch -a -vv` : présence de
      `integration/v0.3-glvnd-exp`, son head exact, et toute autre
      branche locale (`integration/v0.2-zink` @ `9cfd4ea`,
      `pr2-xclipse-gpu`, branches de diagnostic).
- [ ] Existence des 4 commits cités (`f450e379`, `89decf01`,
      `1fbae767`, `780ba030`) et leur graphe (`git log --all
      --oneline --decorate`).
- [ ] État non commité : `git status --porcelain=v1 -b`,
      `git stash list`, fichiers non suivis (builds, assets,
      rapports). Un travail non commité est le plus facile à perdre.
- [ ] Version de l'APK vc66 installée (versionCode/versionName,
      signature) et correspondance avec `780ba030`.
- [ ] Les 37 copies `integration/omalauncher/files/…` comparées à
      l'arbre local : identiques, ou l'arbre a avancé depuis la
      synchronisation ? En particulier `GpuTest.kt`/`ShellTest.kt`
      (publiés en version v0.2.4) : existe-t-il une version vc66 ?

Sauvegarde visée : pousser la branche vc66 telle quelle sur un
dépôt (branche dédiée, sans fusion), ou à défaut un `git bundle`
complet hors ligne + hash. Décision de Rom avant tout push.

## P0 — Scripts de build absents du dépôt public

Preuves : références dans le code et la doc sans fichier publié.

- [ ] `scripts/mesa/build-aarch64.sh` et
      `scripts/mesa/0001-egl-wayland-keep-zink-on-shm.patch`,
      `0002-zink-acquire-swapchain-resolve-before-use.patch`
      (cités dans `GpuDrivers.kt` et
      `LICENSES/OmaLauncher-THIRD_PARTY.md`) : le script qui
      produit `mesa-zink.tar.xz` (Mesa 26.2.4).
- [ ] La commande/script de build du bundle GLVND
      (`-Dglvnd=enabled`, double build bit-identique du
      2026-12-13, `validation-phase2-glvnd-20261213`) : seules les
      options survivent dans `runtime/glvnd-METADATA.txt`.
- [ ] `toolchain/zink-build/build-zink-configfix.sh` (cité dans
      `docs/BUILD.md` comme source des options Meson validées).
- [ ] `app/src/main/cpp/CMakeLists.txt` complet (seul le snippet
      du target `xclipseprobe` est publié, « not mirrored »).
- [ ] `scripts/add-string.py` (cité dans
      `docs/INTEGRATION-OMALAUNCHER.md`).
- [ ] `fetch-proot.sh`, `fetch-ghostty-vt.sh`, `fetch-sherpa.sh`
      et la configuration Gradle complète de l'arbre vc66
      (versions JDK/Temurin, NDK 30, `build.gradle*`,
      `settings.gradle*`, catalogue de versions).
- [ ] Tout script de packaging des assets (copie des `.so` vers
      `assets/`, génération des `SHA256SUMS`, création du
      `mesa-zink.tar.xz`).

Sauvegarde visée : GitHub, dans le dépôt Ruraam-Xclipse (scripts
nettoyés des chemins personnels) — c'est ce qui rend la v0.3
reconstructible.

## P1 — Baselines gelées et leur vérificateur

Preuves : `docs/PROVENANCE.md`, `docs/VALIDATION.md`,
`AUDIT-PREPUBLICATION.md` (m3).

- [ ] Baseline `ruraam-xclipse-v0.2.4-zink` (2026-12-12) et
      baseline v0.2.3 préservée : chemins, tailles, manifestes
      `SHA256SUMS` (1 712 entrées selon PROVENANCE, 1 722 selon
      VALIDATION — trancher) et `SHA256SUMS.sha256`.
- [ ] `scripts/verify-baseline.sh` (externe au dépôt).
- [ ] Archive de reconstruction de la baseline (restauration
      testée à l'extraction) et les bundles Git (~223 Mio).
- [ ] « v0.3 freeze inventory » cité dans `docs/BUILD.md`.
- [ ] `TEST-REPORT` du kit PR #525 (tests Gradle 39/39 sur
      `f63c5322`) et rapports de validation phase 2 GLVND.
- [ ] Preuves matérielles brutes (~534 Mio de `.rgba` et logs) :
      décider conservation hors ligne ou abandon assumé ; les
      hashes attendus publiés suffisent pour revalider, pas pour
      ré-analyser.

Sauvegarde visée : hors ligne chiffrée ou stockage durable, avec
hashes publiés dans le dépôt. Pas les 534 Mio dans Git.

## P1 — Binaires et assets validés (hashes de référence)

Exclusion volontaire du dépôt, mais à conserver avec leurs
hashes (`runtime/validated-artifacts.sha256`) :

- [ ] `assets/xclipse/libvulkan_radeon.so` —
      `a38bd5478344…` (RADV `cc87fdf` + WSI, strippé).
- [ ] `assets/xclipse-zink/` : `libEGL.so.1.0.0` `d0915f95…`,
      `libGLESv2.so.2.0.0` `c75075ca…`,
      `libgallium-27.0.0-devel.so` `0904513e…`,
      `libgbm.so.1.0.0` `83fe1f08…`, `gbm/dri_gbm.so` `41c81b48…`.
- [ ] `assets/xclipse-glvnd/` : `libEGL_mesa.so.0` `2ebf3122…`,
      `libgallium-27.0.0-devel.so` `ad4a4290…`,
      `libgbm.so.1.0.0` `9d030e9c…`, `gbm/dri_gbm.so` `932a99ad…`.
- [ ] `assets/mesa-zink/mesa-zink.tar.xz` (Mesa 26.2.4 patchée)
      et son hash (pins dans `GpuDrivers.kt`).
- [ ] APK vc66 signée installée + APK v0.2.4 de la baseline.
- [ ] Bundles stagés dans le rootfs actif
      (`/usr/local/share/omalauncher/ruraam-zink`,
      `ruraam-glvnd`, ICD `7698ff32…`) : relevé de hashes
      seulement, le rootfs vivant n'est pas une archive.

Sauvegarde visée : archive hors ligne ou release GitHub avec
SHA-256, jamais dans l'historique Git. Keystore : hors ligne
uniquement, jamais poussé, jamais dans cet inventaire.

## P2 — Divers cités mais non publiés

- [ ] Variantes de sondes diagnostiques pré-freeze v0.2 (DIAG*,
      pré-`RESOLVE`) si elles ont encore une valeur d'audit.
- [ ] Clones Mesa/RADV de build avec leurs répertoires Meson
      (options exactes dans `meson-info/intro-buildoptions.json`)
      pour prouver la configuration GLVND réelle.
- [ ] Journal de la session de validation vc66 sur le S24+
      (diagnostic d'identité, modes, toggle) si conservé.
- [ ] Thème/personnalisation exclus volontairement : hors
      périmètre, ne pas rapatrier.

## Commandes de recherche (lecture seule, une par bloc)

Dans l'environnement où vivait le build (PRoot probable) :

```sh
find /root -maxdepth 5 -name .git -type d 2>/dev/null
```

```sh
find /root -maxdepth 4 -iname '*xclipse*' -o -maxdepth 4 -iname '*omalauncher*' 2>/dev/null
```

Puis, dans chaque arbre candidat (remplacer le chemin) :

```sh
git -C /chemin/arbre branch -a -vv
```

```sh
git -C /chemin/arbre status --porcelain=v1 -b
```

```sh
git -C /chemin/arbre stash list
```

```sh
git -C /chemin/arbre log --all --oneline --decorate -n 40
```

```sh
git -C /chemin/arbre cat-file -t 780ba030
```

```sh
git -C /chemin/arbre remote -v
```

```sh
find /chemin/arbre -maxdepth 3 -name 'verify-baseline.sh' -o -maxdepth 3 -name 'build-aarch64.sh' -o -maxdepth 3 -name 'mesa-zink.tar.xz' 2>/dev/null
```

```sh
sha256sum /chemin/arbre/app/src/main/assets/xclipse/libvulkan_radeon.so
```

Ne rien pousser, déplacer ou nettoyer avant d'avoir rapporté ces
sorties. La sauvegarde de chaque élément trouvé se décide ensuite,
lot par lot, avec validation de Rom.

## Critère de clôture

L'inventaire est clos quand chaque case est soit retrouvée avec
chemin + hash et sauvegardée à l'endroit décidé, soit déclarée
perdue/abandonnée explicitement par Rom. « Probablement quelque
part » ne clôt rien.

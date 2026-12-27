# TOOLCHAIN-INVENTORY — Ruraam-Xclipse Lot P2

Inventaire **lecture seule** réalisé le 2026-12-11 dans le PRoot d'origine
(Arch Linux ARM aarch64, noyau `6.1.157-android14-11`, glibc 2.43), sur le
checkout `/root/omalauncher-src` au commit
`cc483051d2767e9aec04327ac782119b9082cfc7`
(« exp: freeze Ruraam-Xclipse v0.1.0 Vulkan APK 1.19.0-55 »).
Aucun environnement actif n'a été modifié, aucun APK n'a été compilé,
aucun test GPU n'a été lancé, rien n'a été publié pour produire ce kit.
Les empreintes complètes sont dans `TOOLS-FINGERPRINTS.txt` ;
`scripts/check-toolchain.sh` rejoue cet inventaire en lecture seule
dans le workspace cible.

## 1. JDK, Gradle, AGP, Kotlin

| Élément | Version / emplacement exacts | Provenance / remarque |
|---|---|---|
| JDK système | OpenJDK **17.0.21.1+2** (2026-11-17), aarch64, `/usr/lib/jvm/java-17-openjdk` (`/usr/bin/java` → `default-runtime`) | `java -version` ; **utilisé par `fetch-sherpa.sh`** (exige JDK 17 ou 21) |
| JDK du daemon Gradle | **Temurin 25.0.3+9-LTS** (2026-04-21), aarch64, `/root/.gradle/jdks/eclipse_adoptium-25-aarch64-linux.2` | **C'est lui qui a exécuté `assembleFossDebug`** : `javaHome=...eclipse_adoptium-25... javaVersion=25` dans `daemon-26383.out.log` (2026-12-10 18:53) et `daemon-31264.out.log` (2026-12-11 07:05), voir `evidence/gradle-daemon-java.txt`. Provisionné par Gradle (tarball `OpenJDK25U-...-25.0.3_9.tar.gz`, SHA-256 dans `TOOLS-FINGERPRINTS.txt`). La CI amont fait pareil (Temurin 25 + `JAVA_HOME_17_X64` pour Sherpa). |
| Gradle | **9.9.3** (`gradle-wrapper.properties` → `services.gradle.org/distributions/gradle-9.9.3-bin.zip`) | cache `~/.gradle/wrapper/dists/gradle-9.9.3-bin/...` |
| AGP | **9.5.3** (`gradle/libs.versions.toml`) | `com.android.tools.build:gradle:9.5.3` dans le cache ; `apksig:9.5.3` |
| Kotlin | **2.5.0**, compose-multiplatform 1.13.0 | idem |
| `gradle.properties` | `org.gradle.jvmargs=-Xmx4096M`, parallel/caching/configuration-cache activés, `android.r8.threadPoolSize=1` | copie dans `config/` |

**Écart constaté.** `baselines/v0.1.0-vulkan/docs/BUILD-REPRODUCIBLE.md`
§1 ne liste que « Java OpenJDK 17.0.21.1 ». C'est le JDK *système*, pas
celui du daemon : pour l'APK, Gradle a tourné sous JDK 25 provisionné.
Le JDK 17 reste requis, mais uniquement pour l'étape Sherpa
(`fetch-sherpa.sh` refuse tout autre majeur). Copie des fichiers Gradle
de référence dans `config/` (`libs.versions.toml`,
`gradle-wrapper.properties`, `gradle.properties`, `settings.gradle.kts`,
`build.gradle.kts`, `app.build.gradle.kts.reference`).

Réglages APK qui comptent pour la toolchain (`app/build.gradle.kts`,
copie de référence) : `compileSdk release(37) minorApiLevel 1`,
`targetSdk 37`, `minSdk 29`, `abiFilters+=arm64-v8a`,
flavors `foss`/`play`, `useLegacyPackaging=true` pour les `jniLibs`
(proot doit être extrait dans `nativeLibraryDir`), NDK lu dans
`scripts/fetch-proot.sh` (`NDK_VERSION`), contrôles au build qui
refusent de continuer si `jniLibs`, `ghostty-vt` ou `sherpa-onnx.aar`
ne correspondent plus au hash de leur script `fetch-*` (fichiers
`.source`).

## 2. SDK Android (`/opt/android-sdk`, `sdk.dir=/opt/android-sdk`)

| Composant | Version | Installation |
|---|---|---|
| cmdline-tools | **12.0** | manuel via `sdkmanager` (journal `/tmp/sdk-install.log`) |
| platforms | `android-35`, `android-36`, **`android-37.1`** (rév. 1, API 37.1) | 35/36 manuels le 2026-12-10 18:44 ; **37.1 installé par AGP** pendant le 1er build (daemon log) |
| build-tools | 35.0.0 **et** 36.0.0 | manuels le 2026-12-10 18:44 (35.0.0, 36.0.0, platforms 35/36, platform-tools r37.0.3) |
| platform-tools | 37.0.3 | manuel ; `adb` ELF x86-64, non utilisé par le build |
| cmake (package SDK) | `cmake;3.22.1` — **mais `bin/cmake`/`bin/ninja` remplacés par des symlinks système le 2026-12-10 18:58** | `bin/cmake -> /usr/bin/cmake` (4.5.1), `bin/ninja -> /usr/bin/ninja` (1.13.2) ; `cpack`/`ctest` restent ELF x86-64 inutilisés. Recréation : `scripts/install-sdk-cmake-symlinks.sh` |
| NDK | **30.0.16248370** (r30) | **installé par AGP** pendant le 1er build (daemon log : « Installing NDK (Side by side) 30.0.16248370 ») ; épinglé par `fetch-proot.sh` |

## 3. aapt2 et zipalign — provenance réelle

Les binaires des build-tools sont des **ELF 64-bit x86-64**
(interpréteur `/lib64/ld-linux-x86-64.so.2`, absent sur aarch64 ;
35.0.0 non strippé, 36.0.0 strippé ; SHA-256 dans
`TOOLS-FINGERPRINTS.txt`). Ils ne peuvent pas être ceux qui ont
compilé l'APK fonctionnel. Ce qui a réellement servi :

- **`aapt2`** : artefact Maven d'AGP,
  `com.android.tools.build:aapt2:9.5.3-16666295` classifieur
  **`linux_arm64`**, téléchargé dans le cache Gradle puis transformé
  le 2026-12-10 19:02. Le binaire extrait est un **ELF 64-bit AArch64**
  (6 216 168 octets, BuildID
  `8b2cbd6bf7cfbb9664976362b87855ea`), accompagné de
  `lib64/libc++.so` et `lib64/libc_musl.so`. Aucun wrapper nécessaire :
  AGP choisit la variante arm64 parce que l'hôte est aarch64.
- **`zipalign`** : aucun exécutable externe constaté ni dans les
  caches Gradle/Maven ni dans les journaux du build réussi. AGP 9.5.3
  aligne les APK en Java via `apkzlib`
  (`com/android/tools/build/apkzlib/zip/AlignmentRules.class`) avant
  signature `apksig`. Les `zipalign` 35.0.0/36.0.0 du SDK (x86-64)
  n'ont donc pas été utilisés ; **ne pas les copier ni les invoquer
  dans le nouvel environnement** — un `zipalign -c` de contrôle y
  échouerait pour une raison d'architecture, pas de packaging.

## 4. Clang / LLVM — système aarch64 vs NDK x86-64

Deux chaînes LLVM coexistent, et c'est la première qui a compilé :

| Chaîne | Détail |
|---|---|
| **Système aarch64** (`/usr/bin`) | clang/clang++ **23.1.5**, `ld.lld` **23.1.5**, `llvm-ar`/`llvm-strip`/`llvm-objcopy`/`llvm-objdump`/`llvm-readelf` 23.1.5 — ELF aarch64 natifs |
| **NDK** (`.../ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/bin`) | `clang-21`, `lld`, `llvm-ar`, `llvm-objcopy`… : **ELF x86-64** (interpréteur absent) — inutilisables tels quels sur aarch64 |

Mécanisme d'adaptation prouvé par les artefacts du build réussi :

1. 18:5x — échec au premier `configureCMakeDebug` :
   `.../linux-x86_64/bin/clang: cannot execute: required file not found`
   (journal `daemon-26383.out.log`).
2. 19:02 — échec suivant : le compilateur répond désormais
   « Clang 23.1.5 », mais avec le resource-dir par défaut du clang
   système (`/usr/lib/clang/23/...`) : `libclang_rt.builtins.a` et
   `-latomic`/`libunwind.a` introuvables pour `aarch64-android`.
3. 19:03 — build qui passe la configuration : `CMakeFiles/4.5.1/CMakeCCompiler.cmake`
   enregistre, pour le chemin NDK `.../bin/clang`, la version
   **23.1.5**, des includes implicites sous
   `.../lib/clang/21/include` et des répertoires de liens sous
   `.../lib/clang/21/lib/linux/aarch64`, et un linker
   `/usr/bin/ld.lld` 23.1.5 (extraits dans
   `evidence/cmake-compiler.txt`). Le toolchain CMake du NDK
   (`build/cmake/android.toolchain.cmake`) impose le préfixe
   `.../bin/clang` ; il y avait donc des **wrappers shell** à ces
   chemins, redirigeant vers `/usr/bin/clang` avec
   `--resource-dir=<NDK>/.../lib/clang/21`.

Le seul wrapper d'origine encore présent au moment de l'inventaire est
`llvm-strip` (créé le 2026-12-11 07:15 après un échec
« A problem occurred starting process '.../llvm-strip' » dans
`daemon-31264.out.log`) :

```sh
#!/usr/bin/env bash
# This NDK ships x86-64 host tools, but this machine is aarch64; use the native tool.
exec /usr/bin/llvm-strip "$@"
```

Copie conforme dans `wrappers/llvm-strip`. Les wrappers `clang`,
`clang++`, `ld.lld`, `llvm-ar`, `llvm-ranlib`, `llvm-objcopy`,
`llvm-objdump`, `llvm-readelf` du 2026-12-10 n'ont pas été retrouvés
(les fichiers NDK ont retrouvé leur forme ELF x86-64 d'origine) ;
`scripts/install-ndk-arm64-wrappers.sh` les **reconstruit** selon le
même motif (sec par défaut, `--apply` explicite, sauvegardes
`.x86_64.bak`). `wrappers/README.md` distingue verbatim et reconstruit.

**Émulation x86-64 :** `qemu-x86_64` 11.1.4 (ELF aarch64) est installé,
mais aucun journal du build réussi ne le mentionne, `binfmt_misc` est
vide et `/lib64/ld-linux-x86-64.so.2` n'existe pas. Il n'y a aucune
preuve qu'il ait servi aux compilations APK réussies ; les explications
prouvées sont Maven-arm64 (`aapt2`), Java (`apkzlib`/`apksig`) et les
wrappers système (`clang`, `cmake`, `ninja`). Ne pas compter sur qemu
dans la procédure cible.

## 5. Autres outils système utilisés

cmake **4.5.1** et ninja **1.13.2** (via les symlinks SDK ci-dessus,
malgré l'étiquette « 3.22.1 »), gcc **16.1.1 (20260430)** + `ld.bfd`
2.46.0 + meson 1.12.1 pour le pilote RADV (voir §7), python3 **3.14.10**,
bsdtar **3.8.11** (requis par `fetch-proot.sh`), GNU patch 2.8.1,
perl 5.44 (renommage `libtalloc.so.2` dans `fetch-proot.sh`),
git 2.56.1, curl 8.24.0, UnZip 6.00. **`shasum` est absent du PATH
actuel** alors que les trois scripts `fetch-*.sh` l'appellent :
à fournir dans le nouvel environnement (paquet perl ou shim vers
`sha256sum`), sinon les étapes de préparation échoueront avant tout
téléchargement.

## 6. Scripts de préparation des bibliothèques natives

Copies conformes dans `scripts/` (SHA-256 dans
`TOOLS-FINGERPRINTS.txt`) ; mécanismes de garde dans
`app/build.gradle.kts` (chaque `.source` doit égaler le hash du
script courant, sinon le build s'arrête) :

| Script | Produit | État dans le PRoot d'origine |
|---|---|---|
| `fetch-proot.sh` (proot 5.1.107.105 + patches `patches/proot`, talloc 2.5.0, libandroid-shmem 0.7, fastpath) | `app/src/main/jniLibs/arm64-v8a/{libproot,libproot-loader,libtalloc,libandroid-shmem,libfastpath}.so` + `.source` | **fait** (`.source` = `9ca8d785…a63c0d4`) |
| `fetch-sherpa.sh` (sherpa-onnx v2.0.3 @ `38016c6e…`, onnxruntime 1.28.2, `$SDK/cmake/3.22.1/bin` au PATH, JDK 17/21) | `app/libs/sherpa-onnx.aar` (SHA-256 `4c766e2e…`) + `.source` | **fait** (`.aarsource` == hash du script) |
| `fetch-ghostty-vt.sh` | `app/src/main/cpp/ghostty-vt/{include,arm64-v8a/libghostty-vt.a,host/libghostty-vt.a}` + `.source` | **jamais exécuté ici** (voir `GHOSTTY-BUILD.md`) |

## 7. Rapports de builds « Iceman/DeepSeek » et configurations Gradle

Aucun fichier ou rapport portant les noms `Iceman` ou `DeepSeek` n'a
été trouvé dans le checkout OmaLauncher, dans
`/root/Ruraam-Xclipse` ni dans `/sdcard/Download` (recherche par nom
et par contenu sur ces arbres). Les rapports de build qui existent
réellement, et que ce kit cite comme preuves, sont :

- **APK** : journaux du daemon Gradle
  `~/.gradle/daemon/9.9.3/daemon-26383.out.log` (2026-12-10, échecs
  clang puis `BUILD SUCCESSFUL` 19:05) et `daemon-31264.out.log`
  (2026-12-11, tests + packaging) dans `/root/omalauncher-src` ;
  `app/build/outputs/apk/foss/debug/output-metadata.json`
  (`dev.omalauncher.xclipseexp`, `fossDebug`, versionCode 55) ;
  rapports de tests `app/build/reports/tests/...` ;
  `build/reports/problems/problems-report.html`.
  Extraits utiles dans `evidence/`.
- **RADV/Mesa** : `baselines/v0.1.0-vulkan/docs/build-logs/build-original.log`
  et `build-wsi-shm-fix.log` (Meson 1.12.1, gcc 16.1.1 aarch64,
  glslangValidator depuis `/root/Ruraam-Xclipse/devroot/bin`,
  ninja 1.13.2) ; résumé d'environnement dans
  `docs/BUILD-REPRODUCIBLE.md` §1 et `docs/manifests/dependencies.txt`.
  Ces journaux concernent le pilote glibc, pas l'APK ; ils sont
  mentionnés pour ne pas les confondre avec la toolchain APK.
- **Baseline gelée** : `baselines/v0.1.0-vulkan/BASELINE.json`,
  `PROVENANCE.md`, `verification/apk-signature.txt` — la signature et
  la provenance y sont déjà consignées ; `SIGNING-STATUS.md` de ce kit
  les revérifie indépendamment.

Si des rapports Iceman/DeepSeek existent ailleurs (autre workspace,
autre appareil), ils n'étaient pas lisibles depuis ce PRoot au moment
de l'inventaire ; rien dans ce kit ne prétend les résumer.

## 8. Packaging constaté dans l'APK fonctionnel (`240c1658…`)

Détail dans `evidence/apk-native-libs.txt` (451 entrées) :

- **Pas d'`assets/dexopt`, ni de `.prof`/`.profm`** dans l'APK
  fonctionnel, et aucun dossier `dexopt` dans
  `app/src/main/assets/`. Si le nouvel APK contient un
  `assets/dexopt`, c'est une différence de packaging à tracer vers sa
  propre source (profil de démarrage généré ailleurs), pas un
  élément manquant de la chaîne d'origine.
- **Sherpa** : l'AAR d'origine contient quatre ABI
  (`arm64-v8a`, `armeabi-v7a`, `x86`, `x86_64`) ; l'APK n'en garde que
  `arm64-v8a` (`abiFilters`). Dans l'APK, `libonnxruntime.so` fait
  22 249 552 octets contre 22 249 560 dans l'AAR (re-strippé par AGP) ;
  les trois `libsherpa-onnx-*.so` sont à l'identique en taille.
- **`libterminal.so` = 3 800 octets** dans l'APK fonctionnel aussi :
  c'est le stub `noterminal.c`. Ghostty était absent des builds
  d'origine de ce PRoot (détail dans `GHOSTTY-BUILD.md`).
- `assets/xclipse/libvulkan_radeon.so` présent (SHA-256
  `a38bd547…`, cf. baseline) ; ce n'est pas un produit de la toolchain
  APK mais l'artefact RADV strippé, déjà versionné comme asset.

## 9. Ce que ce kit ne contient pas

Aucune clé privée, aucun keystore, aucun `keystore.properties`, aucun
token ni donnée personnelle (voir `SIGNING-STATUS.md`). Aucun binaire
propriétaire du SDK/NDK : les empreintes ci-dessus suffisent à
re-télécharger les mêmes versions officielles (`sdkmanager`, Maven,
services.gradle.org, ziglang.org, github.com) dans le nouvel
environnement. Les scripts `fetch-*` copiés sont les fichiers publics
du dépôt, inchangés.

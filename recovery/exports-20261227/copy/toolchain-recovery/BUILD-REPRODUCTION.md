# BUILD-REPRODUCTION — procédure complète dans le nouvel environnement

But : reconstruire l'APK expérimental OmaLauncher Xclipse
(`dev.omalauncher.xclipseexp`, `1.19.0-xclipse-exp`, versionCode 55)
depuis le checkout au commit
`cc483051d2767e9aec04327ac782119b9082cfc7`, **sans composant manquant**
(Ghostty inclus), dans le workspace Muse sous OmaLauncher-Xclipse.
Cette procédure n'a **pas** été exécutée pour produire ce kit :
aucun APK n'a été compilé, aucun test GPU lancé, rien installé ni
publié ici. Elle doit être suivie dans l'environnement cible,
étape par étape, avec les contrôles indiqués.

## 0. Ce qui change par rapport à la baseline v0.1.0

| Point | Baseline / build d'origine ici | Procédure complète (ce document) |
|---|---|---|
| JDK Gradle | Temurin **25.0.3** provisionné (`~/.gradle/jdks`, daemon log) — et non le seul JDK 17 listé dans `BUILD-REPRODUCIBLE.md` | JDK 25 pour Gradle (ou provision automatique du wrapper), **JDK 17 uniquement pour Sherpa** |
| `aapt2` | artefact Maven AGP `linux_arm64` (ARM64) | idem, automatique au premier build ; ne jamais pointer sur `build-tools/*/aapt2` (x86-64) |
| `zipalign` | interne à AGP (`apkzlib`), aucun binaire externe | idem ; ne pas invoquer le `zipalign` x86-64 du SDK |
| `clang`/`lld` NDK | wrappers vers LLVM système **23.1.5** + resource-dir NDK 21 | `scripts/install-ndk-arm64-wrappers.sh --apply` |
| `cmake`/`ninja` SDK | symlinks vers système 4.5.1 / 1.13.2 malgré le nom `3.22.1` | `scripts/install-sdk-cmake-symlinks.sh --apply` |
| Ghostty | **absent** (`libterminal.so` stub 3 800 o.) | `fetch-ghostty-vt.sh` exécuté → vrai `libterminal.so`. L'APK diffère donc de `240c1658…`, volontairement |
| Sherpa | AAR présent (4 ABI, APK arm64 seul) | `fetch-sherpa.sh` avec JDK 17 |
| `assets/dexopt` | absent de l'APK fonctionnel | rien à préparer ; s'il apparaît, c'est un écart à documenter, pas un prérequis |

## 1. Prérequis système (hôte aarch64 type PRoot d'origine)

- Arch Linux ARM aarch64 (ou équivalent glibc), `uname -m` → `aarch64`.
- Outils aarch64 natifs : `clang`/`lld`/`llvm-*` **23.1.5**,
  `cmake` **4.5.1**, `ninja` **1.13.2**, `gcc` 16.1.1, `python3` 3.14,
  `bsdtar` (libarchive), `perl`, `git`, `curl`, `tar`, `unzip`, `patch`.
- **`shasum`** disponible dans le PATH (absent dans le PRoot
  d'origine au moment de l'inventaire ; les `fetch-*.sh` en ont
  besoin). Fournir le paquet perl correspondant ou un shim
  `shasum -a 256` → `sha256sum`.
- JDK **17** aarch64 pour Sherpa (ex. `/usr/lib/jvm/java-17-openjdk`),
  JDK **25** aarch64 pour Gradle (ou laisser Gradle le provisionner
  dans `~/.gradle/jdks` comme le 2026-12-10 ; accès réseau requis
  au premier build dans les deux cas).
- Réseau vers : `services.gradle.org`, `dl.google.com` /
  repositories Maven Central et Google, `github.com`,
  `ziglang.org`, `www.samba.org` (talloc). Un environnement hors
  ligne doit pré-remplir les caches Gradle/SDK avant le build.
- Espace : SDK+NDK ≈ plusieurs Go ; le NDK seul dépasse 1 Go
  une fois dépacké (`clang-21` fait 153 783 400 octets).

Contrôle lecture seule avant de continuer (après import du kit via
le picker, rendre les scripts exécutables : le stockage partagé ne
conserve pas le bit `+x`) :

```sh
chmod +x <ce-kit>/scripts/*.sh
cd <ce-kit>/scripts
ANDROID_HOME=/opt/android-sdk ROOT=<checkout> ./check-toolchain.sh
# avec HASHES=1 pour refaire les SHA-256 des binaires clés
```

## 2. SDK officiel

```sh
export ANDROID_HOME=/opt/android-sdk
"$ANDROID_HOME/cmdline-tools/latest/bin/sdkmanager" \
  "platforms;android-37.1" "build-tools;36.0.0" \
  "ndk;30.0.16248370" "cmake;3.22.1" "platform-tools"
# build-tools;35.0.0 et platforms 35/36 étaient aussi présents
# dans le PRoot d'origine ; ils ne sont pas requis par le build
# (compileSdk 37.1, AGP choisit aapt2 Maven et build-tools 36).
```

Ne pas s'attendre à ce que `bin/cpack`, `bin/ctest`, `adb`,
`build-tools/*/aapt2` ou `build-tools/*/zipalign` fonctionnent :
ce sont des ELF x86-64 du package Linux officiel. Le build réussi
n'en utilisait aucun directement (voir `TOOLCHAIN-INVENTORY.md` §3).

## 3. Adaptations aarch64 (à faire avant toute configuration CMake)

```sh
# Depuis ce kit (copié dans le workspace cible), sec puis appliqué :
scripts/install-ndk-arm64-wrappers.sh            # affiche le plan
scripts/install-ndk-arm64-wrappers.sh --apply    # clang, clang++, ld.lld,
                                                 # llvm-ar/ranlib/strip/objcopy/
                                                 # objdump/readelf -> /usr/bin
scripts/install-sdk-cmake-symlinks.sh --apply    # cmake/3.22.1/bin/{cmake,ninja}
                                                 # -> /usr/bin/{cmake,ninja}
```

Points de vigilance :

- Le wrapper `clang` ajoute
  `--resource-dir="$NDK_BIN/../lib/clang/21"` : sans lui, clang 23
  cherche ses runtimes Android dans `/usr/lib/clang/23` et la
  configuration échoue (cas du 2026-12-10 19:02).
- Si une configuration CMake a déjà échoué avec le mauvais
  compilateur, supprimer le cache natif avant de retenter :
  `rm -rf app/.cxx` (et invalider le configuration-cache Gradle si
  nécessaire). Un `CMakeCCompiler.cmake` sain doit indiquer
  version **23.1.5** au chemin NDK et des includes/liens implicites
  sous `lib/clang/21` (modèle : `evidence/cmake-compiler.txt`).
- Les originaux x86-64 sont sauvegardés en `<outil>.x86_64.bak`
  dans le répertoire `bin` du NDK par le script d'installation ;
  restauration en remettant ces fichiers en place.
- `qemu-x86_64` n'est **pas** utilisé par cette procédure.

## 4. Checkout et configuration

```sh
# Checkout au commit cc483051d2767e9aec04327ac782119b9082cfc7
# (arbre src/omalauncher-xclipse-exp/ de la baseline inclut déjà
# assets/xclipse/libvulkan_radeon.so et les deux correctifs WSI ;
# les fichiers jniLibs/libs/*.aar gitignorés doivent être régénérés
# à l'étape 5 plutôt que copiés depuis le PRoot d'origine.)
cp config/local.properties.example local.properties   # adapter sdk.dir
```

Fichiers de référence fournis dans `config/` : `libs.versions.toml`
(AGP 9.5.3, Kotlin 2.5.0), `gradle-wrapper.properties` (Gradle 9.9.3),
`gradle.properties`, `settings.gradle.kts`, `build.gradle.kts`,
`app.build.gradle.kts.reference` (`applicationId`,
`versionCode 55`, `abiFilters arm64-v8a`, signature release
conditionnelle à `keystore.properties`, contrôles `.source`).

## 5. Bibliothèques natives — les trois scripts, dans l'ordre

```sh
# 5a. proot (requis : bsdtar, python3, NDK ; produit jniLibs + .source)
scripts/fetch-proot.sh

# 5b. sherpa-onnx (requis : JDK 17/21, cmake SDK au PATH via le script,
#     NDK, wrappers de l'étape 3)
JAVA_HOME=/usr/lib/jvm/java-17-openjdk scripts/fetch-sherpa.sh
#     -> app/libs/sherpa-onnx.aar (v2.0.3, onnxruntime 1.28.2)
#     -> app/libs/sherpa-onnx.aar.source == sha256(fetch-sherpa.sh)

# 5c. Ghostty VT (requis : NDK épinglé, git, curl, shasum ;
#     télécharge Zig 0.17.1 aarch64-linux dans build/zig/)
scripts/fetch-ghostty-vt.sh
#     -> app/src/main/cpp/ghostty-vt/arm64-v8a/libghostty-vt.a
#     -> app/src/main/cpp/ghostty-vt/host/libghostty-vt.a
#     -> app/src/main/cpp/ghostty-vt/include/, LICENSE, .source
#     Détail complet : GHOSTTY-BUILD.md
```

Sans 5c, le build produit le stub `libterminal.so` (3 800 o.) et
l'APK ne diffère de la baseline que par la signature/les métadonnées,
mais le terminal intégré reste inopérant : ce n'est pas un build
complet. Sans 5b, Gradle refuse de compiler (« sherpa-onnx.aar is
missing »). Sans 5a, idem pour proot (`preFossDebugBuild`).

## 6. Build

```sh
export ANDROID_HOME=/opt/android-sdk
export JAVA_HOME=<JDK 25 aarch64>   # ou provision automatique Gradle
./gradlew :app:assembleFossDebug
# sortie : app/build/outputs/apk/foss/debug/app-foss-debug.apk
```

Au premier build, AGP télécharge au minimum : Gradle 9.9.3,
AGP/Kotlin et leurs dépendances Maven (dont `aapt2:…:linux_arm64`),
et — s'ils manquent — le NDK 30.0.16248370 et la plateforme
android-37.1 épinglés. C'est ce qui s'est passé le 2026-12-10
(daemon log). Aucune installation sur l'appareil (`adb` /
`installFossDebug`) ne fait partie de cette procédure.

## 7. Contrôles après build (lecture seule)

```sh
# Signature (apksigner est un JAR Java : fonctionne en aarch64)
"$ANDROID_HOME/build-tools/36.0.0/apksigner" verify --verbose --print-certs \
  app/build/outputs/apk/foss/debug/app-foss-debug.apk
# attendu : v2 true, 1 signer (debug keystore local ; empreinte
# différente de bf8453e0… sauf réutilisation du même keystore par
# le propriétaire — voir SIGNING-STATUS.md)

# Tailles natives (unzip est suffisant pour l'inventaire)
python3 - <<'EOF'
import zipfile
z = zipfile.ZipFile("app/build/outputs/apk/foss/debug/app-foss-debug.apk")
for n in sorted(z.namelist()):
    if n.startswith("lib/") or "dexopt" in n:
        print(z.getinfo(n).file_size, n)
EOF
# attendu : libterminal.so >> 3800 octets (Ghostty lié) ;
# libsherpa-onnx-*.so et libonnxruntime.so présents en arm64-v8a ;
# assets/xclipse/libvulkan_radeon.so SHA-256
#   a38bd5478344b37d352d6bf1fc40f00700f9342805ff42f5f1e1e2e9246ed9df
# aucune entrée assets/dexopt n'est requise (absente de la référence)

sha256sum app/build/outputs/apk/foss/debug/app-foss-debug.apk
# != 240c16583ef2a263f91a4eb2b02436c7466af85559a1ab9c64ba67a52964abe8
# dès que Ghostty (5c) est inclus : écart attendu et documenté ici.
```

Tests : la procédure de ce kit ne lance **aucun** test GPU ni
`vulkaninfo`/`vkcube`. Les tests JVM unitaires amont
(`./gradlew :owl:test :app:testFossDebugUnitTest`) restent
optionnels et hors périmètre de reproduction APK ; ils exigent la
lib hôte Ghostty de l'étape 5c pour `HostNative`.

## 8. Dépannage aligné sur les journaux d'origine

| Symptôme | Cause prouvée (2026-12-10) | Remède |
|---|---|---|
| `.../linux-x86_64/bin/clang: cannot execute: required file not found` | ELF x86-64 du NDK, interpréteur absent | wrappers §3, puis purger `app/.cxx` |
| `cannot open /usr/lib/clang/23/lib/aarch64-none-linux-android29/libclang_rt.builtins.a` | clang système sans `--resource-dir` NDK 21 | wrapper `clang` du kit (§3) |
| `sherpa-onnx.aar is missing; run scripts/fetch-sherpa.sh` | AAR gitignoré absent | §5b avec `JAVA_HOME` JDK 17 |
| `was built from an older patches/proot or fetch-proot.sh` | `.source` jniLibs périmé | régénérer §5a (ne pas recopier `.source`) |
| `was built by an older fetch-ghostty-vt.sh` | `.source` ghostty-vt périmé | régénérer §5c |
| `A problem occurred starting process '.../llvm-strip'` | strip x86-64 du NDK invoqué par AGP | wrapper `llvm-strip` (§3, ou `wrappers/llvm-strip` du kit) |
| `shasum: command not found` | absent du PATH d'origine | fournir `shasum` (§1) |
| `aapt2`/`zipalign` « Introuvable » depuis build-tools | binaires x86-64 du SDK | ne pas les appeler ; laisser AGP utiliser Maven `linux_arm64` / `apkzlib` |

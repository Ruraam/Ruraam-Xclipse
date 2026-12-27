# GHOSTTY-BUILD — absence de Ghostty et procédure complète

## 1. Constat (vérifié dans les deux APK)

`libterminal.so` fait **3 800 octets** (SHA-256
`d4c42ece3735f9c65cfc133fc93fd0887114f8c8283245bdc56a5f3ba1795311`)
dans l'APK fonctionnel de référence
(`omalauncher-xclipse-exp-1.19.0-55.apk`, SHA-256 `240c1658…`) comme
dans la sortie Gradle du checkout d'origine. C'est le stub
`app/src/main/cpp/noterminal.c` : un `JNI_OnLoad` qui retourne
`JNI_ERR`. Le terminal intégré ne peut donc pas se charger ; l'app
n'offre que `foot` à la place (commentaire de `CMakeLists.txt`).

**Point important :** l'absence de Ghostty n'est pas une régression du
nouvel APK. Elle existait déjà dans les compilations réussies de ce
PRoot, faute d'avoir jamais exécuté `scripts/fetch-ghostty-vt.sh` ici :

- pas de dossier `app/src/main/cpp/ghostty-vt/` dans le checkout ;
- pas de `build/zig/` (Zig n'a jamais été téléchargé) ;
- pas de `libghostty-vt.a` nulle part dans le checkout.

`CMakeLists.txt` choisit le stub dès que
`ghostty-vt/${ANDROID_ABI}/libghostty-vt.a` n'existe pas, et
`app/build.gradle.kts` ne refuse le build que si un `.source` présent
ne correspond plus au script — sans `.source`, le stub passe donc
silencieusement. Les tests JVM qui ont besoin de la lib hôte
(`HostNative`) sont simplement sautés dans ce cas.

## 2. `scripts/fetch-ghostty-vt.sh` (copie conforme dans `scripts/`)

SHA-256 du script d'origine :
`416243281e316c159f84aa50b8ce4fa33bb015e8dd93bfedcf652261219307c7`.
Il est épinglé et auto-vérifié ; ne pas le modifier sans mettre à jour
le `.source` qu'il produit.

- **Ghostty** : tag **`vt-1.0.2`**, commit
  **`573c4a21e02311ae87844af26b6a7a179f82858e`**
  (`git fetch --depth 1 https://github.com/ghostty-org/ghostty.git <commit>`,
  puis contrôle que `HEAD` == commit épinglé).
- **Zig** : **`0.17.1`**, téléchargé dans `build/zig/` du checkout
  (`zig-<host>-0.17.1.tar.xz` depuis `https://ziglang.org/download/0.17.1/`),
  SHA-256 vérifié dans le script. Pour ce PRoot aarch64 :
  `Linux-aarch64` → `zig-aarch64-linux-0.17.1.tar.xz`,
  SHA-256 **`a1546d5646eb184437918d6635ca6b762a0e889eac09cef720ee7a1ed3fe7795`**
  (les quatre variantes épinglées sont dans le script :
  macOS arm64/x86_64, Linux x86_64 `3581863e…`, Linux aarch64 ci-dessus).
  Zig télécharge ensuite lui-même les cinq dépendances de
  `build.zig.zon` de Ghostty, épinglées par hash de contenu upstream.
- **NDK requis** : celui de `fetch-proot.sh`
  (`30.0.16248370`, lu dans le script, jamais `ANDROID_NDK_HOME`
  de l'environnement), avec `API=29` (le `minSdk` de l'app).
  Sur aarch64 PRoot, les wrappers NDK de ce kit
  (`scripts/install-ndk-arm64-wrappers.sh`) doivent être en place
  **avant** cette étape, car Zig invoque le toolchain NDK
  (`ANDROID_NDK_HOME` passé à `zig build`).
- **Builds effectués** (`zig build -Demit-lib-vt=true -Doptimize=ReleaseFast`) :
  1. `-Dtarget=aarch64-linux-android.29` → `lib/libghostty-vt.a` Android ;
  2. sans cible → `lib/libghostty-vt.a` hôte (sauf `HOST=0`).
- **Sortie** (gitignorée, dans le checkout) :
  `app/src/main/cpp/ghostty-vt/include/…`,
  `.../arm64-v8a/libghostty-vt.a`,
  `.../host/libghostty-vt.a`, `LICENSE`, et `.source` =
  SHA-256 du script. Le build Gradle compare ce `.source` à chaque
  compilation et refuse un `libghostty-vt.a` produit par une version
  antérieure du script.
- Outils externes du script : `bash`, `git`, `curl`, `shasum`
  (absent ici, voir `TOOLCHAIN-INVENTORY.md` §5), `tar`, le NDK.
  Zig aarch64-linux est un binaire aarch64 natif : pas d'émulation.

## 3. Procédure complète de préparation des dépendances officielles

À exécuter **dans le nouvel environnement** (Muse sous
OmaLauncher-Xclipse), dans cet ordre, sans rien sauter. Aucune de ces
commandes n'a été exécutée pour produire ce kit.

```sh
# 0. Prérequis système aarch64 : clang/LLVM 23, cmake, ninja, gcc,
#    python3, bsdtar, perl, git, curl, tar, unzip, patch, shasum,
#    JDK 17 (Sherpa) et JDK 25 ou auto-provision Gradle (voir
#    BUILD-REPRODUCTION.md). Vérifier : scripts/check-toolchain.sh

# 1. SDK + NDK + cmake officiels (sdkmanager du cmdline-tools 12.0)
sdkmanager "platforms;android-37.1" "build-tools;36.0.0" \
           "ndk;30.0.16248370" "cmake;3.22.1" "platform-tools"

# 2. Adaptations aarch64 du PRoot (wrappers NDK, symlinks cmake)
scripts/install-ndk-arm64-wrappers.sh --apply
scripts/install-sdk-cmake-symlinks.sh --apply

# 3. Bibliothèques natives de l'app, dans le checkout
scripts/fetch-proot.sh        # jniLibs arm64-v8a + .source
JAVA_HOME=/usr/lib/jvm/java-17-openjdk scripts/fetch-sherpa.sh
                                # app/libs/sherpa-onnx.aar + .source
scripts/fetch-ghostty-vt.sh   # ghostty-vt/{include,arm64-v8a,host} + .source
                                # (Zig 0.17.1 téléchargé dans build/zig/)

# 4. Build (voir BUILD-REPRODUCTION.md pour le détail et les contrôles)
./gradlew :app:assembleFossDebug
```

Contrôles après l'étape 3, avant le build :

```sh
test -f app/src/main/cpp/ghostty-vt/arm64-v8a/libghostty-vt.a
test -f app/src/main/cpp/ghostty-vt/host/libghostty-vt.a
test -f app/src/main/cpp/ghostty-vt/.source   # == sha256sum scripts/fetch-ghostty-vt.sh
ls build/zig/                                # zig-aarch64-linux-0.17.1/
```

Contrôles après le build — le nouvel APK **doit différer** de
l'APK fonctionnel de référence (c'est voulu pour un build complet) :

```sh
unzip -l app/build/outputs/apk/foss/debug/app-foss-debug.apk | grep libterminal
# attendu : largement plus que 3800 octets une fois libghostty-vt lié
#           (pty.c + vt.c + libghostty-vt.a, -Wl,--gc-sections)
```

Conséquence à assumer : l'APK « complet » ne reproduira **pas** le
SHA-256 `240c1658…` de la baseline, puisque `libterminal.so` ne sera
plus le stub. Si l'objectif est au contraire une reproduction
bit-à-bit de la baseline, il faut sauter volontairement l'étape
Ghostty et documenter que le terminal intégré reste en mode stub —
mais alors ne pas prétendre à un build sans composants manquants.

## 4. État au moment de l'inventaire

`libghostty-vt.a` est **absent** du PRoot d'origine (voir §1) et Zig
n'y est **pas installé** (`zig` introuvable dans le PATH, aucun
`build/zig/`). Ce kit ne contient ni le binaire Zig ni les sources
Ghostty : le script copié les récupère aux adresses officielles
épinglées ci-dessus, avec vérification SHA-256/commit à chaque
exécution. Aucune licence tierce n'est embarquée dans ce kit au-delà
du `LICENSE` que le script copiera lui-même dans le checkout cible.

# Wrappers dans ce kit

| Fichier | Origine | Statut |
|---|---|---|
| `llvm-strip` | Copie conforme du seul wrapper survivant dans le PRoot d'origine : `/opt/android-sdk/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip` (136 octets, modifié 2026-12-11 07:15) | **Verbatim** |
| `../scripts/install-ndk-arm64-wrappers.sh` | Reconstruit d'après `CMakeFiles/4.5.1/CMakeCCompiler.cmake` du build réussi (compilateur identifié « Clang 23.1.5 » au chemin NDK, includes/liens implicites NDK `lib/clang/21`, linker `/usr/bin/ld.lld`), le motif du wrapper `llvm-strip` ci-dessus, et les deux échecs consignés dans le journal du daemon Gradle (18:5x « required file not found », 19:02 resource-dir par défaut `/usr/lib/clang/23` introuvable pour Android) | **Reconstruit** — sec par défaut, `--apply` explicite |
| `../scripts/install-sdk-cmake-symlinks.sh` | Reconstruit d'après les symlinks constatés le 2026-12-10 18:58 : `cmake/3.22.1/bin/cmake -> /usr/bin/cmake`, `ninja -> /usr/bin/ninja` | **Reconstruit** — sec par défaut |

Aucun autre wrapper d'origine n'a été retrouvé dans le PRoot (recherche
limitée à `/opt`, `/usr/local`, le checkout et ce kit ; les binaires NDK
`clang-21`, `lld`, `llvm-ar`, etc. sont redevenus les ELF x86-64 du SDK).
Les wrappers reconstruits ne doivent pas être présentés comme des
copies d'origine.

Rappel du mécanisme qui a réellement fait fonctionner le build :

- `aapt2` : pas de wrapper. AGP 9.5.3 télécharge l'artefact Maven
  `com.android.tools.build:aapt2:9.5.3-16666295` classifieur
  `linux_arm64` (ELF AArch64) dans le cache Gradle. Les `aapt2` des
  build-tools 35.0.0/36.0.0 sont des ELF x86-64 inutilisables tels quels.
- `zipalign` : aucun binaire externe constaté dans le build réussi ni
  dans les caches ; AGP 9.5.3 embarque l'alignement dans
  `apkzlib` (`AlignmentRules`). Les `zipalign` du SDK sont aussi des
  ELF x86-64.
- `cmake`/`ninja` du SDK : symlinks vers les outils système aarch64.
- `clang`/`lld`/`llvm-*` du NDK : wrappers shell vers `/usr/bin`
  (LLVM système 23.1.5), avec `--resource-dir` NDK 21 pour clang.
- `qemu-x86_64` 11.1.4 est présent dans le PRoot mais rien ne prouve
  son usage pendant les builds réussis : `binfmt_misc` est vide (pas
  d'interpréteur `/lib64/ld-linux-x86-64.so.2`), et les journaux ne
  mentionnent pas qemu. À ne pas utiliser comme explication du build.

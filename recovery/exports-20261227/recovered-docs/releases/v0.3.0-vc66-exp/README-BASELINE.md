# Baseline expérimentale v0.3.0 vc66 — gel du 2026-12-14

Gel **expérimental** (pas de release, pas de gel de baseline produit sans GO du propriétaire).

## Contenu
- `apk/Ruraam-Xclipse-v0.3.0-glvnd-fix66-unsigned.apk` — SHA-256 `b48a80f05c22bf70b2ecd151730444010f133884f83856f5b04011f45b6c0aa1`, versionCode 66, `dev.omalauncher.xclipseexp`, non signé (signature séparée dans le PRoot officiel).
- `apk/Ruraam-Xclipse-v0.3.0-glvnd-fix66-signed.apk` — **le fichier signé réellement installé** sur le téléphone pour la validation matérielle vc66 : SHA-256 `8adb2d0bac3c3745705b433441eab5ab27b80c09f9e84a89034f46bfba847f42` (conforme au `.sha256` fourni avec le fichier, inclus dans le gel), récupéré le 2026-12-14 via le sélecteur Android. Certificat vérifié par `apksigner verify --verbose --print-certs` (build-tools 36.0.0) : DN `C=US, O=Android, CN=Android Debug`, SHA-256 `bf8453e038ac524d45829065ceeb92b0b1c3afe428f8d9b28ee738cd657a02f2` (certificat debug d’origine attendu), SHA-1 `95ea60033472db53dc6fa10c89f03464f4026ff8`, RSA 2048, schéma v2 vérifié. Les 462 entrées zip du signé sont identiques octet pour octet à celles de l’unsigned ci-dessus (signature v2 hors entrées) : le signé est bien la signature du build gelé.
- `sources/omalauncher-xclipse-exp-780ba030.tar.gz` — `git archive` du commit `780ba030` (branche locale `integration/v0.3-glvnd-exp`, aucun push).
- `patches/` — proot (0002, 0003, 0004, 0007 + fastpath dans les sources), Mesa Zink (scripts/mesa 0001, 0002), RADV WSI (`radv/0001-wsi-drm-no-implicit-sync-for-cpu-shm.patch`, aussi dans `assets/xclipse/` de l’APK).
- `EMPREINTES-APK.json` — tailles/SHA-256 des assets et bibliothèques de l’APK (RADV `a38bd547…`, DIRECT, GLVND, `libxclipseprobe.so` `cf280b2f…`, `libterminal.so`, proot, Sherpa).
- `pacman-Q-freeze-423.txt` — liste des 423 paquets du PRoot expérimental au gel.
- `reports/` — rapports vc63→vc66, validation matérielle vc66 (+ complément Phase 4 pacing/audio) et validation nightly RetroArch #20301 (avec le commentaire LibretroAdmin préparé, non posté).
- `evidence/` — journaux diagnostiques vc64 (`c1aae487…`), vc65 (`15e0618f…`), vc66 (`c75ab130…`, version post-redémarrage réel), logs de validation Phase 4 (pacing Wayland, audio) et nightly (hors séquences d’images volumineuses de Z4).

## État validé (et ses limites)
- Activation automatique Xclipse par identification DRM directe corroborée Vulkan natif : `hardware-identity=true` après redémarrage réel du processus ; menu GPU with OFF/DIRECT/GLVND restauré ; modes basculables dans les paramètres ; envs héritées par de nouveaux terminaux capturées pour les trois modes.
- **Fluidité non entièrement validée** : cadence `wl_callback` irrégulière mesurée dans tous les backends y compris logiciel (8–14 % d’intervalles ≥25 ms ; Beetle 14,4 %, max 59 ms) ; surface Vulkan 2655×2016 contre 885×672 en GL ; compositeur sans `wp_presentation`/`wp_viewporter`. Détail et hypothèses dans le rapport de validation, complément Phase 4.
- Nightly RetroArch `d691b5b01f28db7d9e785392a56154e84557ce92` (contient #20301 `8f930fe` + `90cc456` + `0ab0e97`) : crash glcore DIRECT corrigé et contenu rendu (chaînes toujours `(null)`) ; échec de sélection de contexte `gl_sdl` propre au build nightly en GLVND ; OFF llvmpipe PASS.
- Réserves conservées : N64 (contexte desktop GL rejeté / segfaults / timeouts documentés Phase 4A), GLX (aucun contexte GLX exercé sur Wayland ; garde `90cc456` présente dans la nightly), DMA-BUF (compositeur wl_shm seul, pas de `zwp_linux_dmabuf`), audio programme 240p non navigable en headless (chaîne prouvée par bip).
- Observation Pacman : ce PRoot expérimental conserve 423 paquets ; l’installation officielle du même téléphone affichait 0 paquet lors des validations — observation documentée, cause initiale de la corruption non conclue définitivement.

## Inventaire de reconstruction
Composants nécessaires pour reconstruire — tout ce qui est dans le gel est coché par le manifeste ; le reste est externe et versionné ci-dessous.
- Sources : `sources/omalauncher-xclipse-exp-780ba030.tar.gz` (commit `780ba030`, branche `integration/v0.3-glvnd-exp` — aucun push).
- Correctifs : `patches/` (proot 0002/0003/0004/0007, Mesa 0001/0002, RADV WSI 0001).
- Assets binaires épinglés : voir `EMPREINTES-APK.json` (RADV, bundles DIRECT/GLVND, `libterminal.so`, `libxclipseprobe.so`, proot, Sherpa) — présents dans l’arbre source et vérifiés par les contrôles Gradle au build.
- Bibliothèques natives non versionnées (scripts de fetch dans l’arbre, à relancer sur une reconstruction) : `scripts/fetch-proot.sh`, `scripts/fetch-ghostty-vt.sh`, `scripts/fetch-sherpa.sh` (Sherpa requiert JDK 17).
- Chaîne de build externe (non incluse, versions du gel) : SDK 37.1 / build-tools 36.0.0, NDK 30.0.16248370, aapt2 linux-arm64 9.5.3 (override Maven), Temurin 25.0.3+9 pour Gradle (`JAVA25_HOME`), Gradle wrapper 9.9.3 (dans l’arbre) ; build **non signé** via l’init-script de désactivation du kit (`disable-debug-signing.init.gradle`, externe) et un `user.home` isolé — aucun keystore créé pendant les builds du gel.
- Signature : **hors gel par construction** — clé privée uniquement dans le PRoot officiel, jamais transportée ; certificat attendu `bf8453e038ac…02f2` (vérifié sur le signé ci-dessus). Toute reconstruction signée doit vérifier cette empreinte avant/après signature.
- Environnement d’exécution de référence : PRoot expérimental Arch Linux ARM, 423 paquets (`pacman-Q-freeze-423.txt`), noyau Android 6.1.157 (device épinglé dans les rapports).

## Restauration
```
tar --zstd -xf ruraam-xclipse-v0.3.0-vc66-exp.tar.zst
cd v0.3.0-vc66-exp
sha256sum -c SHA256SUMS.sha256   # doit afficher : SHA256SUMS: OK
sha256sum -c SHA256SUMS          # tous les fichiers du gel
tar -xzf sources/omalauncher-xclipse-exp-780ba030.tar.gz   # arbre source au commit gelé
```
Le test de restauration intégrale (extraction de l’archive dans un dossier vierge + vérification des deux manifestes) est consigné hors gel dans `validation-vc66-20261214/RESTORE-TEST-V03-FINAL.txt`.

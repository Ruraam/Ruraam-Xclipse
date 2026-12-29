# Audit Muse — Ruraam-Xclipse — 2026-12-27

## Verdict

**Socle graphique : réel et matériellement prouvé sur le S24+ de Rom.
Dépôt en l'état : NO-GO comme v0.3.0-glvnd reconstructible et comme
intégration OmaLauncher propre, jusqu'à un lot correctif borné.**

Ce n'est pas un projet vitrine. Le chemin Vulkan 1.4 RADV-for-Xclipse +
Zink OpenGL ES 3.2 / OpenGL 4.6, présentation Wayland `wl_shm`, modes
OFF / DIRECT / GLVND et identité native DRM/Vulkan sont documentés avec
hashes, sondes pixel-exactes et limites dites. En revanche, la
synchronisation v0.3 (vc66) a laissé trois générations d'artefacts
incohérentes dans le même dépôt — patch d'intégration v0.2.4, copies
`files/` vc66, tests Kotlin v0.2.4 — et plusieurs défauts que l'audit de
prépublication du 2026-12-12 déclarait résolus sont présents dans les
fichiers publiés. Un défaut mémoire critique touche en plus la sonde
native d'identité.

## Périmètre audité

- Dépôt `Ruraam/Ruraam-Xclipse`, branche `main`,
  commit `f8d3f4a6cfa633006e48e86446ae14f9a24b1452`
  (2026-12-14, tag `v0.3.0-glvnd`), cloné et lu en entier :
  171 fichiers suivis, patches, scripts, runtime, sondes, intégration
  Kotlin/C, documentation, benchmarks bruts, licences.
- Aucune autre branche, aucune issue ni PR ouverte dans ce dépôt au
  moment de l'audit. La PR amont OmaLauncher #525 est toujours en
  **draft** (vérifié le 2026-12-27).
- Aucun test GPU rejoué par Muse : pas d'accès au Xclipse 940 dans
  cette session. Les résultats matériels cités sont ceux du dépôt
  (S24+ SM-S926B, Exynos 2400 / Xclipse 940, Arch ARM64 sous PRoot),
  distingués des reproductions locales ci-dessous.
- Aucun rebuild complet RADV/Mesa, aucun Gradle (pas de SDK Android
  ici), aucune compilation des sondes (en-têtes Vulkan/EGL absents de
  cette machine x86_64 ; la CI ARM64 les compile).

## Reproductions locales (cette session)

- `sh -n` sur tous les scripts : OK.
- `python3 tests/gles/selftest.py` : PASS, y compris les 4 cas
  négatifs (buffers corrompus rejetés).
- `tests/runtime/detect-xclipse-test.sh` : PASS (5 cas).
- `tests/runtime/stage-runtime-test.sh` : PASS (direct, GLVND,
  `--remove`).
- `scripts/scan-secrets.sh` : clean (arbre + historique).
- `git fsck --full --strict` : propre.
- Médianes glmark2 recalculées depuis `benchmarks/raw/v024-*` :
  conformes au tableau de `docs/BENCHMARKS.md` (terrain 90 vs 10,
  refract 98 vs 17, build/texture favorables à llvmpipe).
- Défauts reproduits en fixture : mode de staging inconnu qui stage
  quand même le bundle DIRECT avant d'échouer ; `runtime/env.sh` en
  mode `off` qui ne désactive pas un mode DIRECT précédemment sourcé.
- `scripts/verify-patches.sh` : PASS complet (WSI, mesa-system
  0001/0002, Zink fonctionnel + 0001, historique 0003-0005), après
  échec initial par manque de place dans `/tmp` (voir M8) et relance
  avec `TMPDIR` sur disque.
- `scripts/verify-integration-patch.sh` : PASS apply/reverse sur
  `f63c5322` (un avertissement whitespace ligne 82 du patch).

## Ce qui est solide

- **Attribution honnête** : RADV-for-Xclipse est le travail amont de
  JimVulkan, Zink/Kopper est Mesa, le lanceur est OmaLauncher ; les
  contributions Ruraam sont les patches `wl_shm`, le staging, les
  sondes et la validation. Licences par composant dans `LICENSES/`,
  aucun blob Samsung, aucun binaire dans le dépôt.
- **Patches fonctionnels étroits et gatés** : WSI (8 lignes, ne pas
  créer le sémaphore dma-buf pour les swapchains CPU/`wl_shm`) et
  Zink/EGL (fallback render-node vérifié par ioctl `amdgpu` +
  device-id `0x73a0` + uevent, inertes sans les variables
  d'environnement explicites, fd fermé sur chaque erreur, aucun
  format inventé). Les deux patches `mesa-system` (Mesa 26.2.4) sont
  également étroits et bien expliqués.
- **Validation matérielle sérieuse pour son périmètre** : sondes
  Vulkan/GLES/Desktop avec comparaisons pixel bit-exactes contre des
  références CPU indépendantes, refus du fallback logiciel dans les
  sondes, toggle et persistance revalidés, benchmarks avec protocole
  et scènes défavorables publiées.
- **Limites dites sans fard** : `wl_shm` seul, pas de DMA-BUF exercé,
  resize effectif non validé, fluidité de présentation non validée
  (audit `docs/PRESENTATION-WAYLAND.md` chiffré), pas de CTS, GLIBC
  2.43 sans marge, vkmark mailbox+SRGB en échec documenté avec
  contournements, un seul GPU validé, Mali/Adreno non régressés sur
  matériel.
- **Staging lanceur (Kotlin) soigné** : vérification SHA-256 de
  chaque asset, alias relatifs vérifiés dans le bundle, staging par
  répertoire temporaire + backup + swap, refus GLVND si une librairie
  dispatcher traîne dans le bundle.

## Constats

### C1 — Critique : débordement de tas dans la sonde native d'identité

`integration/omalauncher/files/app/src/main/cpp/xclipseprobe.c:41-62,359`
définit `VkPhysicalDevicePropertiesX` tronquée à 292 octets (jusqu'à
`pipelineCacheUUID`) et alloue exactement cette taille, puis passe le
pointeur à `vkGetPhysicalDeviceProperties`. Le pilote écrit la
structure complète `VkPhysicalDeviceProperties`, qui continue avec
`limits` (`VkPhysicalDeviceLimits`) et `sparseProperties` bien au-delà
de 292 octets. Chaque appel déborde donc l'allocation sur le tas du
processus lanceur. Que la validation vc66 ait fonctionné ne prouve
pas l'absence de corruption : elle prouve que le tas a survécu ces
fois-là. Les canaris de `OutBuf` ne couvrent pas cette allocation.

Correctif : allouer un buffer de la taille réelle de la structure
(ou un tampon surdimensionné et aligné, p. ex. 4096 octets) et ne
lire que le préfixe connu ; idéalement inclure les en-têtes Vulkan
du NDK plutôt qu'une redéfinition manuelle. Ajouter un test ou au
minimum une assertion de taille d'allocation.

### M1 — Majeur : trois générations d'intégration incohérentes

- `integration/omalauncher/omalauncher-xclipse-graphics.patch` =
  v0.2.4 sur base publique `f63c5322` (PR #525), vérifié apply/reverse
  par script et CI.
- `integration/omalauncher/files/…` = copies vc66 v0.3 (identité
  native, GLVND, `xclipseprobe.c`), explicitement **non** générées en
  patch contre la base publique et non proposées à la PR #525.
- `files/…/GpuTest.kt` = tests v0.2.4, non mis à jour par la
  synchronisation vc66 : aucun test de l'identité native, de
  `ZinkMode`/`resolveZinkMode`, de l'env GLVND ou du staging GLVND ;
  pire, `maliAndTurnipKeepTheirDriverScripts` affirme des propriétés
  que le code vc66 ne satisfait plus (voir M2). L'ensemble
  `files/` + tests ne peut pas être présenté comme un état testé.

### M2 — Majeur : régression pacman Mali/Adreno réintroduite en vc66

`GpuDrivers.installScript` (vc66) lance
`pacmanInstall(driver.packages, upgrade = false)` pour **tous** les
GPU, donc `pacman -Sy` (mise à jour partielle Arch) aussi pour
Mali/Turnip. La documentation et l'audit de prépublication affirment
l'inverse (« `-Sy` Xclipse uniquement, Mali/Turnip conservent
`-Syu` », P0-3 « Résolu »), et le test copié affirme à la fois
`assertFalse(script.contains("pacman -Syu"))` et la présence de
`'vulkan-swrast'` dans les scripts Mali/Turnip, que le code actuel
ne produit pas. Soit le changement vc66 est un choix assumé à
documenter et tester, soit c'est la régression M1 de l'audit de
prépublication revenue. Dans les deux cas, code, tests et docs
doivent être réconciliés avant toute proposition amont.

### M3 — Majeur : défauts d'assets déclarés résolus, toujours publiés

Présents à la fois dans `files/…/assets/xclipse/` et dans le patch
d'intégration, contrairement à `docs/INTEGRATION-OMALAUNCHER.md`,
`docs/PROVENANCE.md`, `docs/VALIDATION.md` et à l'annexe de clôture
de `AUDIT-PREPUBLICATION.md` (P0-6, P0-7, P0-9) :

1. Le patch WSI d'asset est l'original **corrompu**
   (`9a677282…`, en-tête de hunk `+376,14`), pas le `recount-fixed`
   (`561da398…`, `+376,13`) publié dans `patches/wsi/`. La doc dit
   qu'il n'est « pas publié » ; il l'est, deux fois.
2. `assets/xclipse/METADATA.txt` attribue toujours la source à
   `https://github.com/Samsung/mesa-termux` au lieu de
   `JimVulkan/radv-xclipse @ cc87fdf`.
3. `assets/xclipse/MESA-LICENSE.rst` est un extrait de 1 816 octets
   sans le texte MIT, pas la « licence complète » annoncée.
4. Le hash RADV `a38bd547…` est codé en dur dans Kotlin
   (`XCLIPSE_SO_SHA256` et le payload du driver) ; rien ne lit
   `assets/xclipse/SHA256SUMS`. Un rebuild mainteneur est donc
   rejeté, contrairement au « rebuild-safe » documenté. (Les pins
   Zink/GLVND en code sont, eux, un choix documenté et assumé.)

### M4 — Majeur : le bundle GLVND v0.3 n'est pas reconstructible depuis le dépôt

- `scripts/build/build-mesa-zink.sh` ne construit que le bundle
  DIRECT (`-Dglvnd=disabled`). Aucun script ni paramètre ne produit
  le bundle GLVND ; `docs/BUILD.md` §4a ne documente que son staging,
  et les options exactes ne vivent que dans
  `runtime/glvnd-METADATA.txt` (sans la commande complète).
- `runtime/validated-artifacts.sha256` contient des noms en double
  (`libgallium-27.0.0-devel.so`, `libgbm.so.1.0.0`,
  `gbm/dri_gbm.so` en versions DIRECT et GLVND) ;
  `stage-runtime.sh:manifest_hash` prend la **première** occurrence,
  donc le staging GLVND contre le manifeste historique échoue sur
  les hashes DIRECT. Le manifeste a besoin d'espaces de noms par
  bundle, et le parseur doit rejeter les doublons (comme le test
  Kotlin l'exigeait côté lanceur).
- Même famille : le bundle système Mesa 26.2.4
  (`mesa-zink.tar.xz`, hashes épinglés dans Kotlin) n'a aucun script
  de build dans le dépôt ; seuls ses deux patches sont publiés et
  vérifiés en apply/reverse.

### M5 — Majeur : staging shell non atomique et validation après mutation

Reproduit en fixture : `RURAAM_STAGE_MODE=typo
scripts/install/stage-runtime.sh …` stage le bundle DIRECT complet,
puis sort en erreur 1 (le contrôle du mode inconnu est après le
bloc DIRECT, lignes 152-208). Plus généralement, le script shell
installe en place (pas de temporaire + swap comme le lanceur),
vérifie les dépendances RADV après avoir déjà stagé Zink, laisse un
ancien `gbm/dri_gbm.so` ou d'anciennes versions de `libgallium-*`
si le nouveau préfixe ne les contient pas, n'accepte qu'un
`GLIBC_2.43` exact (un `libgallium` exigeant 2.44 sauterait le
contrôle, et une libc absente du rootfs passe en silence), et ne
vérifie ni l'architecture ELF ni les dépendances transitives.
`--remove` supprime les chemins stagés sans garde sur le préfixe
rootfs fourni. Enfin `runtime/env.sh` en mode `off` (ou inconnu) ne
retire pas les variables d'un mode précédemment sourcé : reproduit,
`LD_LIBRARY_PATH` et `RURAAM_EGL_WAYLAND_SHM_FIX=1` survivent au
« off ».

### M6 — Majeur : `detect-xclipse.sh` rend un succès sur une fixture synthétique

Le script sort en 0 sur le fixture sysfs créé par le lanceur
lui-même (`OF_COMPATIBLE_0=samsung,xclipse-940`), certes étiqueté
« NOT hardware proof » dans le texte, mais le code de sortie — ce
qu'une automatisation lit — dit « validé ». C'est une preuve
circulaire pour tout consommateur qui ne lit que `$?`. De plus, le
nœud n'est vérifié que par son existence (un fichier régulier
passe, comme dans le test), et le chemin uevent est codé en dur
`226:128` quel que soit `RENDER_NODE`. La détection définitive
native (DRM/Vulkan) est la bonne ; le script shell devrait sortir
en code distinct (p. ex. 2 = corroboration seulement) ou exiger le
type caractère 226:128.

### M7 — Majeur : replis silencieux contraires aux métadonnées

`Gpu.activate` replie GLVND → DIRECT, puis DIRECT/GLVND → OFF, avec
un simple `Log.w`, alors que les métadonnées GLVND promettent
« no silent fallback » et que l'utilisateur a choisi un mode dans
les réglages. `turnOn` ne stage d'ailleurs pas le bundle du mode
persisté (contrairement à `recheck`), donc un bundle supprimé
aboutit au même repli muet. Le repli peut être un bon choix produit
— mais visible dans l'UI et documenté, ou pas de repli.

### M8 — CI : ce qu'elle ne prouve pas

La CI (4 jobs ARM64) prouve : syntaxe shell + ShellCheck, self-test
CPU des vérificateurs, scan secrets arbre+historique, absence de
`.so`/`.apk`, tests fixture runtime, apply/reverse des patches sur
les pins (Mesa 27, Mesa 26.2.4, RADV, historique Zink) et du patch
d'intégration, compilation des sondes. Elle ne compile ni le code
Kotlin ni `xclipseprobe.c`, ne lance aucun test Gradle, ne rebuild
ni RADV ni Mesa, et n'exécute aucune sonde GPU — limites dites dans
`docs/VALIDATION.md`, mais c'est précisément le code vc66 nouveau
(identité native, GLVND) qui n'a aucune couverture automatique.
`scripts/verify-patches.sh` clone en blobless mais fait un
`checkout` complet de Mesa dans `mktemp` : sur cette machine
(`/tmp` 512 Mio) il échoue en « Out of diskspace » malgré l'annonce
« sparse extraction » ; un vrai sparse-checkout ou un `TMPDIR`
documenté réglerait le cas.

### Limites produit déjà connues (pas des découvertes)

Présentation `wl_shm` avec copies CPU et surface Vulkan ×3,
cadence `wl_callback` irrégulière dans tous les backends, pas de
`wp_presentation`, resize non validé, vkmark mailbox+SRGB,
RetroArch stock en DIRECT, GLIBC 2.43, pas de CTS, compatibilité
applicative au-delà des sondes à explorer, autres Xclipse non
validés, Mali/Adreno non régressés sur matériel, rebuild public par
un tiers jamais exécuté. Le pin Mesa est un snapshot
27.0.0-devel et le pin RADV un fork : la dette de rebase grandira ;
aucune politique de suivi amont n'est documentée.

### Mineurs et incohérences documentaires

- `docs/ARCHITECTURE.md` décrit encore la détection sysfs/board
  comme le mécanisme du lanceur, pas l'identité native vc66.
- `docs/BUILD.md` titre toujours « v0.2.4 » ; `THIRD_PARTY_NOTICES.md`
  épingle OmaLauncher à `8a4aa4b` quand l'intégration est sur
  `f63c5322` ; compteurs baseline 1712 (`PROVENANCE.md`) vs 1722
  (`VALIDATION.md`).
- `build-radv-xclipse-glibc.sh` n'est pas idempotent (patch déjà
  appliqué = échec), contrairement au script Mesa ; aucun des deux
  ne vérifie l'architecture de la machine de build alors que
  `-march=armv8.2-a` est codé en dur.
- `AUDIT-PREPUBLICATION.md` (920 lignes) reste à la racine avec un
  verdict NO-GO en tête ; son annexe de clôture dit l'inverse, et
  plusieurs « Résolu » sont contredits par M2/M3. À archiver comme
  historique daté, avec un bandeau.
- Le diagnostic d'identité est écrit dans le rootfs à chaque
  démarrage, y compris sur Mali/Adreno ; la sonde native tourne
  avant même de savoir si l'appareil est un Xclipse.

## Rapport à APKarchy / Hyprland

Ruraam-Xclipse ne se branche pas tel quel dans l'invité UML
d'APKarchy : sous PRoot, RADV parle au GPU via le noyau Android
(`/dev/dri/renderD128`) ; l'invité UML n'a aucun périphérique DRM
Xclipse. Son rôle pour APKarchy est côté hôte, après la chaîne
graphique de base : composition/upscale des frames de l'invité par
le GPU, puis éventuellement un chemin type Venus/virtio-gpu où les
commandes Vulkan de l'invité sont exécutées par RADV côté hôte.
L'ordre reste : Hyprland en rendu logiciel qualifié d'abord,
Xclipse ensuite. Le transport `wl_shm` et ses copies CPU, mesurés
ici, sont exactement ce que la fondation debai-wl cherche à éviter.

## Lot correctif proposé (à valider par Rom, rien lancé)

1. **P0 — Sonde native** : corriger l'allocation
   `VkPhysicalDeviceProperties`, requalifier l'identité sur le
   S24+ (un boot, diagnostic relancé), ajouter la compilation de
   `xclipseprobe.c` en CI (NDK ou en-têtes épinglés).
2. **P0 — Vérité d'intégration** : choisir l'artefact canonique
   (régénérer le patch vc66 contre la base publique, ou retirer les
   copies `files/`), mettre `GpuTest` à jour (identité native,
   modes, GLVND), trancher `-Sy`/`-Syu` pour Mali/Turnip et aligner
   code/tests/docs.
3. **P0 — Assets** : patch WSI recount-fixed, provenance JimVulkan,
   licence Mesa complète, hash RADV lu depuis `SHA256SUMS` ou
   documentation corrigée pour assumer le pin en code.
4. **P1 — Reconstructibilité** : paramètre GLVND dans le script de
   build Mesa (ou script dédié), manifeste par bundle sans doublons
   + rejet des doublons, script de build du bundle Mesa système,
   staging shell validé avant mutation et atomique, `env.sh` qui
   désactive réellement, code de sortie distinct pour la
   corroboration `detect-xclipse.sh`.
5. **P1 — Replis visibles** : GLVND→DIRECT→OFF affichés dans l'UI
   ou supprimés ; `turnOn` stage le mode persisté comme `recheck`.
6. **P2 — Ensuite seulement** : présentation (`wp_presentation`,
   backpressure, copies), DMA-BUF, resize, matrice Mali/Adreno,
   rebuild tiers, politique de rebase des pins.

Aucune fusion, publication, release ni proposition amont nouvelle
sans validation explicite de Rom. La PR #525 reste en draft en
l'état ; ne pas y pousser vc66 avant les P0.

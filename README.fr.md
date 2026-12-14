# Ruraam-Xclipse

[English](README.md) | Français

Graphisme accéléré matériel pour le GPU **Xclipse 940** de Samsung, sous
Linux glibc (Arch Linux ARM64) en PRoot dans le lanceur Android OmaLauncher
— sans root Android, sans Weston, sans X11.

Ce dépôt publie **uniquement la couche graphique** de Ruraam-Xclipse
v0.3.0-glvnd (vc66 expérimentale ; proposition amont : PR #525,
en brouillon, plus le correctif Pacman indépendant PR #524) : correctifs,
scripts de compilation/installation reconstructibles, sélection du runtime
par processus, sondes matérielles et résumés de preuves de validation
nécessaires à la reconstruction. Il ne contient **aucun binaire** (ni `.so`,
ni APK) ni aucune configuration personnelle du lanceur.

> **À chacun son crédit.** Le pilote Vulkan Xclipse est le portage amont de
> **JimVulkan** (`radv-xclipse`, MIT). Zink/Kopper et la pile EGL/GLES sont
> **Mesa**. Le lanceur hôte est **OmaLauncher** (Simon Schubert). Les
> correctifs, le staging, les sondes et la validation d'origine sont de
> **Ruraam Technologies**. Voir [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Résultats confirmés (validés matériellement)

Validés sur **Samsung Galaxy S24+ (SM-S926B), Exynos 2400 / Xclipse 940
(`0x144d:0x73a0`)**, Arch Linux ARM64 sous PRoot, sur la build signée vc66 :
l’activation matérielle est identifiée nativement via DRM/Vulkan (et non
les fichiers PCI sysfs, absents sur ce device plateforme), et le menu GPU
avec les modes OFF / DIRECT / GLVND est restauré. Le développement, les compilations et la
validation matérielle ont été réalisés intégralement sur le smartphone,
sans PC :

| API | Version rapportée | Chemin |
|---|---|---|
| Vulkan | 1.4 (`apiVersion 1.4.368` du device) | RADV-for-Xclipse `cc87fdf` + correctif WSI wl_shm → `a38bd547…` |
| OpenGL ES | 3.2 (GLSL ES 3.20) | Zink par-dessus l'ICD RADV ci-dessus |
| OpenGL Desktop | 4.6 Core (GLSL 4.60) | Zink, aucune version forcée |
| EGL | 1.5 | Mesa EGL/Wayland (Kopper) + correctifs wl_shm |
| Présentation | Wayland native, transport `wl_shm` | compositeur OmaLauncher, séquences de 120 images rejouées |
| Modes runtime | OFF / DIRECT / GLVND, par processus | paramètres du lanceur ; envs de nouveaux terminaux vérifiées par mode |
| Pile vendor GLVND | EGL 1.5, vendor `libEGL_mesa` | dispatcher système + manifeste vendor du bundle (v0.3) |

Les sondes hors écran, texture, cycle de vie et présentation ont passé des
comparaisons de pixels bit-exactes contre des références CPU indépendantes.
Les bibliothèques déployées ont été validées, et le chemin d'activation
propre du lanceur a été revalidé matériellement sur la build v0.2.4 : les
nouveaux processus lancés normalement (sans environnement injecté par une
sonde) résolvent le bundle stagé au chemin unifié, désactiver le runtime
retire l'arbre stagé, le réactiver le re-stage, et l'état persiste après
redémarrage de la session Linux (voir [docs/VALIDATION.md](docs/VALIDATION.md)).

Détails et hashes : [docs/VALIDATION.md](docs/VALIDATION.md).

Depuis la v0.2.4, le bundle stagé contient aussi les liens non
versionnés `libEGL.so`/`libGLESv2.so` (relatifs, internes au bundle) :
les consommateurs qui font `dlopen` sur ces noms en premier — glmark2
en est l’exemple prouvé — chargent la Mesa 27.0.0-devel validée sans
variable supplémentaire ni contournement ; les benchmarks comparatifs
CPU/GPU sur scènes complexes sont dans
[docs/BENCHMARKS.md](docs/BENCHMARKS.md) (matériel jusqu’à ~9× llvmpipe
sur la scène terrain à 480×600 — spécifique à cette scène, pas une
affirmation générale).

## Limites (énoncées honnêtement)

- Transport Wayland en **wl_shm uniquement** — aucun zéro-copie DMA-BUF
  n'a été exercé. Le compositeur n'annonce ni `zwp_linux_dmabuf_v1` ni
  `wl_drm` dans cet environnement, d'où les correctifs EGL wl_shm.
- **Redimensionnement effectif non validé** (le compositeur a conservé sa
  surface initiale 480×997 face aux demandes 360×640 des sondes) ; le cycle
  destruction/recréation de surface, lui, a été validé.
- **La fluidité de présentation n’est pas entièrement validée** : la cadence
  mesurée des callbacks d’image est irrégulière dans tous les backends, y
  compris le rendu logiciel (8–14 % d’intervalles ≥25 ms ; Beetle jusqu’à
  59 ms), la surface Vulkan fait 3× la surface GL, et le compositeur
  n’expose pas `wp_presentation` — voir
  [docs/PRESENTATION-WAYLAND.md](docs/PRESENTATION-WAYLAND.md). Le rendu
  framebuffer est vérifié ; la régularité est un chantier séparé encore ouvert.
- RetroArch stock de l’image baseline segfaulte toujours en glcore DIRECT
  (chaînes GPU nulles sur la pile EGL non-GLVND) ; le correctif amont
  (#20301) est validé dans la nightly du 2026-12-14 — voir `docs/VALIDATION.md`.
- `libgallium` exige **GLIBC 2.43** (satisfaite, sans marge, par le rootfs
  validé).
- **Aucune conformité exhaustive revendiquée** : le pilote rapporte
  `conformanceVersion 1.4.5.3`, mais ce projet n'a pas lancé le CTS ; seules
  les sondes de `tests/` ont été exécutées.
- **vkmark par défaut échoue** sur cette pile (mailbox + `B8G8R8A8_SRGB` :
  buffer wl_shm rejeté, stride = largeur) ; `-p fifo` et/ou
  `--pixel-format B8G8R8A8_UNORM` fonctionnent — voir [docs/VKMARK-DEFECT.md](docs/VKMARK-DEFECT.md).
- La compatibilité applicative au-delà de ces sondes/benchmarks est **à approfondir**.
- La validation matérielle couvre **le seul Xclipse 940 testé** (Galaxy
  S24+ SM-S926B). Aucun autre modèle Xclipse n'est revendiqué compatible —
  les autres modèles ne sont pas testés ici ; les chemins Mali/Adreno n'ont
  pas fait l'objet d'une non-régression matérielle.

## Arborescence du dépôt

```
patches/radv/     référence amont épinglée + notes de build (JimVulkan/radv-xclipse)
patches/wsi/      correctif Vulkan WSI wl_shm (contre RADV-for-Xclipse)
patches/zink/     correctifs EGL Wayland wl_shm + Zink/Kopper (contre Mesa)
scripts/build/    compilations ARM64 reconstructibles (RADV glibc, Mesa Zink, sondes)
scripts/install/  détection matérielle + staging isolé du runtime
runtime/          manifeste ICD, snippet d'environnement par processus, hashes validés
tests/vulkan/     sondes Vulkan (contact → hors écran → présentation Wayland)
tests/gles/       sondes OpenGL ES + vérificateurs de pixels CPU indépendants
tests/opengl/     sondes OpenGL Desktop
integration/omalauncher/  différentiel amont minimal proposé (copie de revue)
docs/             architecture, build, validation, compatibilité, intégration
LICENSES/         textes de licences amont (par composant, pas de licence globale unique)
```

## Démarrage rapide

Reconstruction depuis les références amont épinglées (réseau requis au
premier `meson setup`) :

```sh
scripts/build/build-radv-xclipse-glibc.sh   # -> .so RADV patché + SHA256SUMS
scripts/build/build-mesa-zink.sh            # -> préfixe isolé Zink/EGL/GLES + SHA256SUMS
scripts/install/stage-runtime.sh <prefix>   # installe runtime/ dans un rootfs (chemins opt-in uniquement)
scripts/verify-patches.sh                   # vérifie l'application des patches sur les pins
scripts/verify-integration-patch.sh         # applique puis annule le patch OmaLauncher
scripts/scan-secrets.sh                     # scan anti-secrets de l'arbre et de l'historique
```

Tout est **par processus et réversible** : les pilotes sont sélectionnés par
chemin ICD absolu `VK_DRIVER_FILES` et `LD_LIBRARY_PATH` limité au runtime
Zink. La Mesa système de `/usr/lib` n'est jamais remplacée. Aucun root
Android n'est requis ; rien n'est écrit dans `/vendor`, le noyau ou la pile
GPU d'Android.

## Documentation

- [Architecture](docs/ARCHITECTURE.md) — assemblage, détection et sélection
  par processus, activation/réversibilité.
- [Build](docs/BUILD.md) — pins amont exacts, options Meson, notes de
  toolchain (dont l'exigence GLIBC 2.43).
- [Validation](docs/VALIDATION.md) — ce qui a été exécuté, sur quel matériel,
  avec les hashes de pixels attendus ; ce que la CI peut et ne peut pas prouver.
- [Compatibility](docs/COMPATIBILITY.md) — GPU validés, supportés en amont, non validés.
- [Integration OmaLauncher](docs/INTEGRATION-OMALAUNCHER.md) — différentiel
  graphique minimal proposé en amont, et ce qui en a été délibérément exclu.
- [Provenance](docs/PROVENANCE.md) — chaîne de la baseline v0.2 figée vers ce
  dépôt et inventaire des contributions.
- [Présentation Wayland](docs/PRESENTATION-WAYLAND.md) — audit du pacing,
  des buffers/échelles/damage et feuille de route du chantier présentation.

Sécurité : voir [SECURITY.md](SECURITY.md). Contribution : [CONTRIBUTING.md](CONTRIBUTING.md).

## Statut

Publication publique des sources, synchronisée depuis la baseline
expérimentale vc66 figée (`ruraam-xclipse-v0.3.0-vc66-exp`, 2026-12-14)
par-dessus la lignée v0.2.4. Aucun binaire de release
n'est publié depuis ce dépôt ; le mainteneur d'OmaLauncher reste
responsable de la compilation, de la signature et de la distribution de
tout APK officiel.

Projets liés du même auteur : [Ruraam/omalauncher](https://github.com/Ruraam/omalauncher)
(fork portant les branches proposées, PR #524 correctif Pacman,
PR #525 accélération Xclipse en brouillon).

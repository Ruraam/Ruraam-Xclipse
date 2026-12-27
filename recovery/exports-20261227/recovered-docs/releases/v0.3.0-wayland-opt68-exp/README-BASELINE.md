# Baseline expérimentale vc68 — `wayland-opt68` (gelée le 2026-12-15)

Build de validation des optimisations Wayland P-A/P-B (opt-in, désactivées par
défaut dans vc68), sur la base vc66 (`v0.3.0-vc66-exp`, stable, préservée) et
vc67 (référence instrumentation, APK unsigned conservé sous
`/sdcard/Download/Ruraam-Xclipse/wayland-trace67/`, SHA-256 `7baa829e…`).

## Empreintes

- APK signé installé : `29ae0f0e8cddd4b0744701d63cca8046d6c3010644023c21f3448c53ab358372`
- APK unsigned exporté : `a1ee61271c9241d27196adde5230c407b82655bb1b3b4b80fdfa40828b4cca5c`
  (462/462 entrées identiques au signé ; certificat `bf8453e0…02f2`, v2)
- Sources : archive Git `95b094f5` de la branche locale
  `experiment/wayland-presentation` (contient vc67 `58487e1a`/`1fb06321`,
  P-B `cd7dd01e`, P-A `5bcda4f1`, bump vc68 `95b094f5`).
- Restauration vérifiée le 2026-12-15 : extraction de
  `sources/omalauncher-xclipse-exp-95b094f5.tar.gz`, `wlbridge.c`,
  `Compositor.kt`, `WindowRenderer.kt`, `build.gradle.kts` identiques au
  commit (SHA-256 comparés à `git show 95b094f5:<path>`).

## Contenu

- `apk/` : signé + `.sha256` d'origine + unsigned.
- `sources/` : archive Git complète au commit `95b094f5`.
- `reports/` : rapport de validation consolidé (vc66 + compléments
  Phase 1/vc67 et Phase 2/vc68), protocole, études, roadmap.
- `evidence/` : diagnostic vc68 (`hardware-identity=true`), sorties des runs
  par cellule, snapshots de trace, scores Glmark2, captures Nestopia,
  journaux du client multicouche et du plein écran, microbenchmarks P-A2
  (téléchargés pendant la Phase 3, sur une copie de travail séparée),
  sources des outils de mesure (`evidence/tools/`). Les journaux
  `WAYLAND_DEBUG` bruts (~3,5 Go) ne sont pas copiés ici ; ils restent dans
  l'espace de travail de validation (`validation-vc66-20261214/logs/vc68-compare/`)
  et leurs statistiques sont dans les rapports.

## Réserves connues (ne pas présenter P-A comme un gain global)

- P-A supprime la copie store mais son blit générique par pixel dégrade la
  cadence callback sur les surfaces Vulkan ×3/pleine surface (mesures vc68).
- Un segfault RetroArch isolé au démarrage de surface en cellule P-A+P-B/Vulkan
  n'a jamais été reproduit (5 runs P-A+P-B + ~50 runs ultérieurs) ; sa cause
  n'est pas démontrée — classé transitoire de négociation de surface préexistant.
- Artefacts visuels observés en multicouche et plein écran : identiques avec
  les optimisations désactivées (défaut préexistant du chemin de présentation).
- vc68 ne contient pas P-A2 (chemins spécialisés natifs) ni l'activation par
  défaut de P-B : ce sont les objets de la Phase 3 / du prochain candidat vc69,
  en attente de GO avant signature et installation.

## Vérification

```sh
sha256sum -c SHA256SUMS.sha256   # SHA256SUMS: OK
sha256sum -c SHA256SUMS          # tous les fichiers du bundle
```

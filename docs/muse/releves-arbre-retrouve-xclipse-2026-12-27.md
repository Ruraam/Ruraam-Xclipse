# Relevés — arbre arbre de travail Xclipse expérimental retrouvé — 2026-12-27

Captures terminal relayées par Rom le 2026-12-27 entre 21 h 55 et
22 h 05 CET, dans l'environnement invité de l'OmaLauncher encore
installé. Transcription des faits, sans modification de l'arbre.

## Découverte

`arbre de travail Xclipse expérimental` existe dans l'environnement invité de
l'OmaLauncher installé. Rom : « Tout est dans ruraam-xclipse dev
depuis le debut ». OpenCode ne s'ouvre pas dans cet environnement ;
les relevés ont été faits au terminal, en lecture seule.

## Racine de l'arbre

- `.git` présent mais vide : `git status` répond « No commits yet
  on master », tout est non suivi, `git log --all` et
  `git branch -a` ne renvoient rien. C'est un espace de travail,
  pas un dépôt.
- Répertoires : `.tools`, `.venv-dev`, `.work` (14 déc. 21 h 29),
  `audit-v1.20.0`, `docs-dev`,
  `investigation-benchmarks-20261212`, `kit-transport`,
  `portage-v0.2.3-20261212`, `releases` (15 déc. 01 h 32),
  `toolchain-recovery`, `v0.1.0-vulkan`, `v0.1.1-vulkan`,
  `v0.2-zink`, `v0.2.2-zink`, `v0.2.3-zink`, `v0.2.4-zink`,
  `v0.2.4-zink-prep`, validations phase0 à phase4 GLVND du
  13 décembre, phase4a à 4e, validations v0.2.1/v0.2.2/v0.2.3,
  `validation-vc66-20261214` (15 déc. 03 h 16),
  `validation-vc66-nightly-20261214`.
- Archives à la racine : `ruraam-xclipse-v0.2.2-zink.tar.zst`
  (1,0 Go), `v0.2.3-zink` (801 Mo), `v0.2.4-zink` (786 Mo),
  **`ruraam-xclipse-v0.3.0-vc66-exp.tar.zst` (346 Mo,
  14 déc. 20 h 44)**.
- Documents du 11 décembre : `AGENTS.md`, `AUDIT-TERMINAL.md`,
  `AUDIT-UI-REGRESSIONS.md`, `NON-REGRESSION-MATRIX.md`,
  `PLAN-V0.1.1-VULKAN.md`, `RESTORATION-STATUS.md`,
  `SIGNING-PROCEDURE.md`, `TOOLCHAIN-ARM64-RECOVERY.md`,
  `TOOLCHAIN-STATUS.md`, `V1-Z1-KICKOFF.md`, `mise.toml`.

## `.work`

`kit-tools-test`, `mesa-upstream`, `oma-toolchain-test`,
`omalauncher-pacman-fix` (14 déc. 23 h 53),
`omalauncher-upstream`, `pr-prep-20261212`,
`radv-xclipse-upstream`, `v0.1.1`, `v0.2`, `v0.2.3-ruraam120`,
`zink` (13 déc. 12 h 30).

`omalauncher-pacman-fix` est un worktree OmaLauncher (`.git` de
98 octets), branche `fix/pacman-dropunfinished-guard` à
`94c88441`, `main` en worktree lié, remotes `origin` et `fork`.
Ce n'est pas l'arbre vc66.

## `releases`

`v0.1.1-vulkan`, `v0.2-zink`, `v0.2.1-zink`, `v0.2.2-zink`,
`v0.2.3-zink`, `v0.2.4-zink`, `v0.3.0-vc66-exp`
(14 déc. 20 h 24), `v0.3.0-wayland-opt68-exp` (15 déc. 01 h 55).

### Baseline opt68

`apk/`, `evidence/`, `reports/`, `sources/`,
`README-BASELINE.md`, `SHA256SUMS` (171 lignes), son `.sha256`.
`sources/` contient `omalauncher-xclipse-exp-95b094f5.tar.gz`
(240 Mo, 15 déc. 01 h 32).

README-BASELINE, faits saillants : baseline expérimentale vc68
gelée le 2026-12-15, optimisations Wayland P-A/P-B opt-in
désactivées par défaut, base vc66 stable préservée, vc67
référence instrumentation. APK signé installé
`29ae0f0e…358372` (conforme à l'export opt68 hashé par Iceman),
APK unsigned exporté `a1ee6127…`, 462/462 entrées identiques au
signé. Sources : archive Git `95b094f5` de la branche locale
`experiment/wayland-presentation`, contenant vc67 `58487e1a` /
`1fb06321`, P-B `cd7dd01e`, P-A `5bcda4f1`, bump vc68
`95b094f5`. Restauration vérifiée le 2026-12-15 par extraction
et comparaison SHA-256 à `git show 95b094f5:<path>` pour
`wlbridge.c`, `Compositor.kt`, `WindowRenderer.kt`,
`build.gradle.kts`. Réserves connues documentées : P-A dégrade
la cadence callback des surfaces Vulkan ×3, segfault RetroArch
isolé non reproduit classé transitoire, artefacts multicouche
préexistants, vc68 sans P-A2 ni activation P-B par défaut, en
attente de GO pour le candidat vc69.

### Baseline vc66

`apk/`, `evidence/`, `patches/`, `reports/`, `sources/`,
`EMPREINTES-APK.json`, `pacman-Q-freeze-423.txt`,
`README-BASELINE.md`, `SHA256SUMS` (13 Ko) et son `.sha256`.
`sources/` contient **`omalauncher-xclipse-exp-780ba030.tar.gz`**
(240 Mo, 14 déc. 20 h 23) : `780ba030` est un des quatre commits
cités par la provenance publique et déclarés absents des exports
et du PRoot plus tôt dans la soirée. Listing de tête de
l'archive : `.claude/`, `.github/`, `AGENTS.md`, `CHANGELOG.md`,
`app/`, etc.

## `validation-vc66-20261214`

`logs/`, `wl-multi-client/`, `AUDIT-PRESENTATION-WAYLAND.md`,
`bench-blit-pipeline.c`, `bench-blit-pipeline2.c`,
`ETUDE-PHASE2-OPTIMISATIONS.md`,
`ETUDE-PHASES-SUIVANTES-PRESENTATION.md`, `gen-pa2-test.py`,
`PROTOCOLE-PHASE1-PRESENTATION.md`,
`RAPPORT-SIMON-1-IDENTIFICATION-DRM-VULKAN.md`,
`RAPPORT-SIMON-2-DROPUNFINISHED-VC66.md`,
`RAPPORT-UPSTREAM-PACMAN-DROPUNFINISHED.md`,
`RAPPORT-VALIDATION-VC66.md` (42 Ko, 15 déc. 03 h 28),
`RESTORE-TEST-V03-FINAL.txt`, `RESTORE-TEST-V03.txt`,
`ROADMAP-PRESENTATION-WAYLAND.md`, `run-vc68-batch.sh`,
`run-vc69-batch.sh`, `run-vc69-fault2.sh`, `run-vc69-glmark.sh`,
`run-vc69-safety.sh`, `test-pa2-ext.c`, `logs/vc69-compare/`.

## Recherche GLVND

Les fichiers `*glvnd*` visibles sont surtout les builds
no-glvnd (`docs-dev/zink-prep/build-zink-noglvnd.sh`, logs meson
et ninja, `v0.2-zink/toolchain/zink-build/build-zink-noglvnd.sh`
et équivalents v0.2.2/v0.2.3/v0.2.4), les APK fix66 de la
baseline vc66, les preuves `multi-glvnd-*.out` opt68 et les
rapports des phases GLVND. Le script de build du bundle GLVND
v0.3 n'est pas encore localisé à ce stade des relevés.

## État après relevés

Sources vc66 (`780ba030`), vc67 et vc68 (`95b094f5`) localisées
en archives Git complètes dans l'environnement invité. Scripts
et validations vc69 présents. Restent à inventorier proprement
par Iceman selon le mandat consolidé (`359ae30`) : contenu des
archives sources, branches et commits, script GLVND, état vc69,
puis sauvegarde GitHub. Aucune modification faite pendant les
relevés.

# Bilan de sauvegarde pré-v0.1.1-vulkan — P5 (2026-12-11)

Préparée depuis le PRoot expérimental OmaLauncher-Xclipse
(`omalauncher version` : `1.19.0-xclipse-exp`, versionCode 55).
Aucune signature, aucune installation, aucune modification d'un composant
actif, aucune suppression de fichier source pendant cette préparation.

## Écart de procédure constaté

Le fichier demandé `P5-BACKUP-AND-ROLLBACK.md` est **absent** de
`/sdcard/Download/Ruraam-Xclipse/v0.1.1-vulkan/`. Le document présent est
`SIGNING-AND-ROLLBACK.md` (§4 « Sauvegarde des données importantes avant
mise à jour », §8 rollback), également copié dans
`docs-dev/p3p4/SIGNING-AND-ROLLBACK.md` du workspace. C'est lui qui a été
suivi, élargi au périmètre demandé (workspace complet, Git, toolchain,
config, environnement Linux).

## Destinations

- Locale (PRoot, procédure §4) : `~/backup-v011-pre-2026-12-11/`
  (+ copie brute locale `config-omalauncher-raw/`, **jamais transférée**)
- Partagée (copie sanitisée, aucun secret) :
  `/sdcard/Download/Ruraam-Xclipse/v0.1.1-vulkan/backup-pre-v011-2026-12-11/`
- Les empreintes SHA-256 de tous les fichiers du jeu sanitisé sont dans
  `SHA256SUMS` (à côté de ce bilan), vérifiables par `sha256sum -c SHA256SUMS`
  dans le dossier. La copie brute locale `config-omalauncher-raw/` est
  hors jeu partagé et hors `SHA256SUMS`.

## Contenu sauvegardé (vérifié)

| Fichier | Taille (o) | Entrées tar | Contrôle |
|---|---|---|---|
| `01-workspace-sources-rapports.tar.zst` | 1 202 287 713 | 9 051 | `zstd -t` OK |
| `02-toolchain-arm64.tar.zst` | 2 063 508 492 | 55 239 | `zstd -t` OK |
| `03-config-omalauncher.tar.zst` | 265 920 | 101 | `zstd -t` OK |
| `git-bundles/omalauncher-xclipse-exp-v0.1.1.bundle` | 216 318 839 | — | `git bundle verify` : OK, historique complet |

Archive 01 : rapports et preuves du workspace
(`AGENTS.md`, audits, `PLAN-V0.1.1-VULKAN.md`, `RESTORATION-STATUS.md`,
`SIGNING-PROCEDURE.md`, `TOOLCHAIN-*.md`, `docs-dev/` dont `p3p4/`,
`toolchain-recovery/`, `kit-transport/`, `releases/v0.1.1-vulkan/`),
baseline `v0.1.0-vulkan/` complète (sources `src/radv-xclipse` +
`src/omalauncher-xclipse-exp`, bundles reconstruits `src/git/*.bundle`,
`docs/reports|evidence|build-logs|manifests|freeze`, `verification/`,
licences, APK interne), et copies de travail `.work/` :
`v0.1.1/omalauncher-xclipse-exp` (source + `.git`, hors `build/`/`.gradle`/
`local.properties`), `radv-xclipse-upstream`, `mesa-upstream`,
`omalauncher-upstream` (`.git` inclus).
Sous-comptage `v0.1.0-vulkan/` dans l'archive 01 : **4 915 entrées**,
identique au listage de l'archive kit d'origine (RESTORATION-STATUS §3).

Archive 02 : toolchain ARM64 isolée `.tools/` (SDK, NDK, Arch extrait,
JDK, `aapt2` linux_arm64, wrappers, `env.sh`, scripts adaptés,
téléchargements épinglés) hors caches régénérables ci-dessous.
Procédure de reconstruction : `TOOLCHAIN-ARM64-RECOVERY.md`,
`toolchain-recovery/BUILD-REPRODUCTION-V011.md` (docs-dev/p3p4),
`TOOLS-FINGERPRINTS.txt` — tous dans l'archive 01.

Archive 03 : `~/.config/omalauncher` — `style/style.toml` (actuellement
`version = 1` seul, donc valeurs par défaut ; aucune clé `terminal.*`),
`style/defaults.toml`, `home/layout.toml` (2 pages, tuiles
10-today/20-fetch/45-terminal/50-koi puis 60-owl), `widgets/`
(actifs, stock, exemples, docs, `.check/`).

Dossier `04-linux-env/` : `system.txt`, `pacman-Q.txt`, `mise.txt`,
`tools-versions.txt` (dont `pip freeze` du venv : meson 1.12.1,
ninja 1.13.2, mako 1.4.3…), `disk-and-apk.txt`, `git-inventory.txt`,
`env-var-names.txt` (noms seuls, aucune valeur), `archive-tars.txt`,
copies `bashrc`, `mise-config.toml`, `AGENTS.md.home`.
Note : `pacman -Q` ressort **vide** (exit 0) dans ce PRoot EXP
(`/var/lib/pacman/local/` ne contient que `ALPM_DB_VERSION`) ;
l'inventaire de versions utile est celui de `mise` + `.tools/`
ci-dessus. `make-backup.sh` et `make-backup.log` (provenance).

## État Git consigné (`04-linux-env/git-inventory.txt`)

- `Ruraam-Xclipse-dev/` : dépôt **sans commit** (`master` vide,
  tout en `??` non suivi) — les fichiers sont sauvegardés par l'archive 01.
- `.work/v0.1.1/omalauncher-xclipse-exp` : arbre propre,
  `consolidation/v0.1.1-vulkan` = `f0156cc91ae409e2b96f0588aafce86e6a92874b`,
  `exp/xclipse-native-shm` = `02a9d94…`, tag `ruraam-xclipse-v0.1.0-vulkan`.
  Bundle neuf « historique complet » ci-dessus (6 refs).
- `.work/radv-xclipse-upstream` : détaché `cc87fdf71267dd0acc3b470920a6566a1a46f0be`,
  `main` = `1fb017b…` (clone partiel blob:none, `.git` archivé en 01).
- `.work/mesa-upstream` : détaché `f390577d…`, `main` = `b674f36c…`
  (clone partiel blob:none, `.git` archivé en 01).
- `.work/omalauncher-upstream` : `main` = `e0d3d74…`, arbre de travail
  élagué (sparse, suppressions apparentes) — `.git` (306 M) archivé en 01.

## Exclusions explicites (aucun secret transféré)

- **Keystore / signature** : `~/.android/debug.keystore` est **absent**
  de ce PRoot EXP (seuls `analytics.settings`/`cache/` présents).
  Rien n'a été généré ni copié. La signature reste l'étape du
  propriétaire dans le PRoot officiel (§3/§5 de la procédure,
  empreinte attendue du certificat public `bf8453e0…02f2`) —
  la règle STOP de §3 s'appliquerait ici telle quelle.
- Non copiés : `~/.ssh/`, `~/.codex/`, `~/.pi/`, `~/.qwen/`
  (sessions/auth), tout `*.keystore|*.jks|*.p12`, `keystore.properties`,
  `.env`, `auth.json`, `local.properties` (seul un
  `local.properties.example` placeholder `sdk.dir=/opt/android-sdk`,
  « Aucun secret ici », figure dans l'archive 01), valeurs
  d'environnement (noms seuls en `env-var-names.txt`).
- Fichier `~/.config/omalauncher/agent` (9 o) : présent dans la copie
  brute **locale** prévue par §4, exclu de l'archive partagée 03.
- Caches régénérables : `.tools/gradle-home`, `.tools/pacman-cache`,
  `.tools/home-isolated`, `.venv-dev` (pins en `pip freeze`),
  `build/` et `.gradle` des copies de travail, copies de test
  `.work/kit-tools-test` et `.work/oma-toolchain-test`,
  gros doublons de transport `~/Downloads/*.tar.zst|*.apk`
  (originaux en place, contenus déjà dans l'archive 01).

Scan pré-export : aucun nom de fichier credential dans les périmètres
inclus (hors `local.properties` exclu et exemples de documentation
stock des widgets). Aucun `PRIVATE KEY` dans la config.

## Contrôles d'intégrité réalisés

- APK kit non signé : SHA-256
  `290cbb292a5b71fee76d30b85c17c82756e02fe36bd20103445e0dc01e90a557`
  identique sur `/sdcard/.../v0.1.1-vulkan/` et
  `releases/v0.1.1-vulkan/` (conforme à `SHA256SUMS` du kit).
- `zstd -t` OK sur les 3 archives ; listages tar comptés (ci-dessus) ;
  absence vérifiée de `local.properties` réel, `*.keystore`, `*.jks`
  dans les listages.
- `git bundle verify` OK (historique complet, 6 refs).
- `SHA256SUMS` du jeu sanitisé généré après ce bilan, puis revérifié
  (`sha256sum -c`) **après copie** dans le stockage partagé.

## Rappel pour la mise à jour (à faire personnellement, hors périmètre)

1. Dans le **PRoot officiel uniquement** : contrôle keystore §3
   (absence/empreinte divergente = STOP, ne rien générer).
2. Signature §5 puis vérification §6 (certificat
   `bf8453e038ac…02f2`, schéma v2) avant toute installation.
3. Installation par le propriétaire §7 (même `applicationId`
   `dev.omalauncher.xclipseexp`, versionCode 56 > 55, données préservées).
4. Rollback §8 : repli fonctionnel `terminal.built-in = false` dans
   `style.toml` de l'exp ; baseline v0.1.0 (APK `240c1658…`, vc55)
   conservée dans l'archive 01 (`v0.1.0-vulkan/artifacts/`) ;
   retour complet = `adb install -d` depuis un hôte adb ou
   désinstallation (perte des données exp) — d'où cette sauvegarde.

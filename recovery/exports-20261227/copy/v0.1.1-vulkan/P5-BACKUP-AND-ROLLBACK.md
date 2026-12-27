# P5 — Sauvegarde avant installation v0.1.1 et faisabilité du rollback

Préparée le 2026-12-11, **avant** l'installation de
`/sdcard/Download/Ruraam-Xclipse/v0.1.1-vulkan/Ruraam-Xclipse-v0.1.1-vulkan-signed.apk`
(SHA-256 `8497e279e0ff67a78e8546d4b7fbdf5ff0f1b9fa40d4d37056f8c3b14dc5125b`).
Cette procédure doit être exécutée **dans la session Linux
d'OmaLauncher-Xclipse** (`dev.omalauncher.xclipseexp`), pas seulement
dans le PRoot officiel : chaque lanceur Android a ses données
privées, son rootfs et sa configuration séparés. Une sauvegarde faite
dans le PRoot officiel ne contient pas le rootfs, les widgets,
thèmes, sessions ni le workspace du lanceur Xclipse.
Aucune sauvegarde n'a été exécutée pour produire ce document ;
aucune installation n'est faite ici.

## 1. Principe

La mise à jour manuelle prévue (même `applicationId`, même certificat
`bf8453e0…02f2`, `versionCode` 56 > 55) est une mise à jour Android
ordinaire : le gestionnaire de paquets **préserve les données de
l'application**, dont le rootfs installé par l'application Xclipse.
La sauvegarde ci-dessous est une précaution indépendante de cette
garantie, pas un substitut. Ne jamais désinstaller pour installer.

## 2. Préparation dans la session Xclipse

1. Fermer ou laisser finir les terminaux/agents actifs ; noter les
   versions en service (`mise list`, versions OpenCode/Codex vues
   dans les réglages Linux). Les sessions terminal *vivantes* ne se
   restaurent pas : seuls leurs données et configurations le sont.
2. Créer le dossier de sauvegarde **sur stockage partagé, sans
   secrets** (étape 3) et, séparément, garder les données d'agents
   sensibles **dans le stockage privé de l'application** (étape 4).
3. Vérifier l'espace libre (`df -h /sdcard`) avant toute copie.

Chemins à préserver (relatifs à la session Linux Xclipse, même
organisation que les autres PRoots OmaLauncher ; adapter le nom du
workspace — « Ruraam-Xclipse-dev » côté Xclipse) :

| Élément | Chemins types | Poids observés à titre d'exemple dans un PRoot comparable |
|---|---|---|
| Rootfs Arch Linux | racine de la session Linux du lanceur Xclipse (stockage privé Android de `dev.omalauncher.xclipseexp`, invisible depuis l'autre PRoot) | non mesurable depuis le PRoot officiel |
| Workspace Ruraam-Xclipse-dev | `~/Ruraam-Xclipse-dev` (ou le dossier de travail réel de la session Xclipse) | workspace comparable ≈ 1–1,5 Go |
| Sources OmaLauncher Xclipse | `~/omalauncher-src` si présent dans cette session | ≈ 1 Go |
| Toolchain ARM64 | `/opt/android-sdk`, JDKs, `~/.gradle/wrapper`, wrappers NDK/CMake | SDK ≈ 3,2 Go, caches Gradle ≈ 1,7 Go |
| Configurations et thèmes | `~/.config/omalauncher/style/style.toml`, `~/.config/omalauncher/home/layout.toml` | quelques Ko |
| Widgets | `~/.config/omalauncher/widgets/` (+ pins de `home/`) | ≈ 4 Mo |
| Données OpenCode / Codex | données d'agents de la session Xclipse (`~/.local/share/opencode`, `~/.codex`, configs associées) | ≈ 117 Mo + 249 Mo dans l'exemple mesuré |
| Paramètres et sessions | réglages du lanceur Xclipse et de sa Linux (côté application), bases et sessions d'agents | voir étape 4 |

## 3. Sauvegarde partageable (sans secrets) — à exécuter côté Xclipse

```sh
BACKUP=/sdcard/Download/Ruraam-Xclipse/v0.1.1-vulkan/backup-pre-p6
mkdir -p "$BACKUP"

# Configurations, thème, widgets, pins — le cœur restaurable sans secret
tar -I zstd -cf "$BACKUP/config-omalauncher.tar.zst" \
  -C ~/.config omalauncher

# Workspace et sources (adapter WORKSPACE au chemin réel côté Xclipse)
WORKSPACE=~/Ruraam-Xclipse-dev
tar -I zstd -cf "$BACKUP/workspace.tar.zst" \
  --exclude='*/.git/objects' --exclude='*/build' \
  --exclude='*/.gradle' --exclude='*/node_modules' \
  -C ~ "$(basename "$WORKSPACE")"
tar -I zstd -cf "$BACKUP/omalauncher-src.tar.zst" \
  --exclude='*/.git/objects' --exclude='*/build' --exclude='*/.gradle' \
  -C ~ omalauncher-src 2>/dev/null || true

# Toolchain : manifeste d'abord (suffisant pour réinstaller à l'identique
# grâce au kit P2), copie complète seulement si l'espace est large
"$ANDROID_HOME/cmdline-tools/latest/bin/sdkmanager" --list_installed \
  > "$BACKUP/sdk-packages.txt" 2>/dev/null || true
java -version > "$BACKUP/java-versions.txt" 2>&1 || true
# optionnel, volumineux (~3,2 Go) :
# tar -I zstd -cf "$BACKUP/android-sdk.tar.zst" -C /opt android-sdk

# Empreintes et contrôle de lisibilité de chaque archive
cd "$BACKUP" && sha256sum *.tar.zst *.txt > SHA256SUMS
for f in *.tar.zst; do tar -I zstd -tf "$f" >/dev/null && echo "$f OK"; done
sha256sum -c SHA256SUMS
```

À ne **jamais** mettre dans cette sauvegarde partagée :
`~/.android/debug.keystore` (ni aucun keystore), `~/.ssh/`,
les fichiers d'authentification des agents (p. ex. les fichiers
`auth.json` d'OpenCode/Codex et équivalents), tokens, mots de passe,
historiques contenant des secrets. Les exclure explicitement si un
`tar` large les inclurait :

```sh
--exclude='*/.android/debug.keystore' --exclude='*/.ssh' \
--exclude='*/auth.json'
```

Les caches régénérables (`~/.gradle/caches`, `~/.cache`) peuvent être
omis : leur perte impose seulement de retélécharger Gradle/Maven.

## 4. Données d'agents et sessions (privées)

Les données OpenCode/Codex de la session Xclipse (sessions,
bases locales, éventuels identifiants) ne doivent pas passer sur le
stockage partagé en clair. Deux options, au choix du propriétaire :

- les laisser en place : la mise à jour même-signature les conserve
  dans le stockage privé de l'application (cas normal) ;
- en faire une copie **dans le rootfs privé** avant l'installation,
  p. ex. `~/backup-pre-p6-agents/` dans la session Linux Xclipse,
  avec la même liste d'exclusions de secrets que ci-dessus si la
  copie doit un jour sortir de l'appareil.

Dans les deux cas, aucun fichier de credentials ne doit être
joint à un rapport, un kit ou une archive partagée.

## 5. Rootfs intégral — limite réelle

Une copie intégrale fiable du rootfs ne se tarballle pas depuis
l'intérieur d'une session en cours (bases ouvertes, `/proc`, liens
du PRoot). La méthode propre est côté application Xclipse :
arrêter la session Linux dans ses réglages, puis copier le dossier
rootfs du stockage privé de `dev.omalauncher.xclipseexp` depuis
Android (fichiers de l'application / hôte adb), ce qui est hors de
portée d'un terminal PRoot. À défaut, la garantie qui protège le
rootfs est la mise à jour ordinaire **sans désinstallation** (§1),
complétée par les archives du workspace et des configurations (§3),
qui sont les données irremplaçables ; le reste du système se
réinstalle. Ne pas présenter une copie partielle comme un clone
complet du rootfs.

## 6. Rollback — faisabilité réelle, sans garantie de downgrade

- **Repli immédiat sans toucher aux paquets** : remettre
  `terminal.built-in = false` dans `style.toml` de l'application
  Xclipse ramène au chemin terminal historique (foot) si le nouveau
  moteur intégré pose problème. C'est le seul « retour » instantané
  et sans perte.
- **Retour officiel à la v0.1.0** : l'APK baseline
  (`240c1658…`, `versionCode` 55, même certificat) est conservé,
  mais Android **refuse en général une installation en downgrade**
  (55 < 56) par-dessus la v0.1.1 installée, même à signature égale.
  Un retour complet suppose donc l'une de ces voies, **aucune
  n'est garantie depuis ce PRoot** :
  1. `adb install -d` (downgrade) depuis un poste muni d'`adb` et
     d'un appareil joignable — l'`adb` du SDK ici est un binaire
     x86-64 inutilisable dans ce PRoot aarch64 et aucun hôte adb
     n'est connecté dans cette session : à préparer côté poste,
     essai à vos risques après sauvegarde ;
  2. désinstallation de la v0.1.1 puis installation de la v0.1.0 —
     supprime les données de l'application Xclipse, rootfs inclus :
     à n'envisager qu'après les sauvegardes des §3–§4, en sachant
     que sessions et identifiants seront à refaire.
- Aucune migration de données n'est introduite par la v0.1.1
  (schémas inchangés d'après le kit P5) : les données survivent à
  la mise à jour, et resteraient a priori lisibles par la v0.1.0 si
  un downgrade aboutissait — sans que cela transforme le downgrade
  en procédure garantie.

## 7. Ordre recommandé avant P6

1. Exécuter les §2–§4 **dans la session Xclipse** ; vérifier les
   `SHA256SUMS` de la sauvegarde et un `tar -t` par archive.
2. Conserver l'APK v0.1.0 (`240c1658…`) à portée, sans désinstaller.
3. Installer manuellement, en mise à jour, l'APK signé v0.1.1
   (`8497e279…`) depuis Android.
4. Valider P6 manuellement (terminal intégré, Linux, Vulkan)
   avant tout usage prolongé ; en cas de problème immédiat,
   appliquer le repli `terminal.built-in = false` (§6).

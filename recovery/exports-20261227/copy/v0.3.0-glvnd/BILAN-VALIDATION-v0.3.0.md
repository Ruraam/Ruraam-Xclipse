# Bilan validation post-installation v0.3.0-glvnd vc62 — 2026-12-13

Session d'exécution : proot **officiel** OmaLauncher `1.19.0` vc55
(`omalauncher version`), PAS le proot Xclipse `dev.omalauncher.xclipseexp`.
Artefact fourni via picker : `Ruraam-Xclipse-v0.3.0-glvnd-unsigned.apk`
(+ `.sha256`), copié dans `~/Downloads` du proot officiel.

Contraintes respectées : aucun push GitHub, aucune modification des PR
(git en lecture seule, arbre `omalauncher-src` propre sur `cc48305`),
aucun `pacman -Syu`, aucun gel de baseline.

## Résultats

| # | Contrôle | Verdict | Preuve |
|---|---|---|---|
| 1 | Signature APK vc62 | **FAIL** (sur l'artefact fourni) | `apksigner verify` → `DOES NOT VERIFY`, `Missing META-INF/MANIFEST.MF` : l'APK du picker est **non signé**. Signature du vc62 signé et continuité du certificat avec vc61 : **NOT RUN** (fournir l'APK signé ; contrôle v0.2.4 : cert `bf8453e0…`, SHA `0747fa5f…ab0f5`). |
| 2 | Version | **PASS** | `apkanalyzer` : `dev.omalauncher.xclipseexp`, versionCode **62**, versionName `1.20.0-ruraam-0.3.0-glvnd`. SHA-256 `110e7bee…bb98` conforme au `.sha256` fourni. |
| 3 | Préservation données utilisateur | **NOT RUN** | Données/rootfs de l'app Xclipse inaccessibles depuis le proot officiel (autre app Android, pas de `/data`). Même `applicationId` + vc62 > vc61 rend la mise à jour en place compatible en principe, sous réserve du même certificat (point 1). |
| 4 | Détection stricte Xclipse | **PASS statique / NOT RUN runtime** | Dex v0.3.0 : `xclipseIdentity(File,File,File)` = nœud présent **et** vendor `0x144d` **et** device `0x73a0`, rien d'autre. Le repli `Build.HARDWARE/BOARD/SOC_MODEL` de l'ancien code a disparu. |
| 5 | Modes OFF / DIRECT / GLVND | **PASS statique / NOT RUN runtime** | Nouvel enum `ZinkMode` (`OFF`, `DIRECT`, `GLVND` — ces deux derniers absents du dex v0.2.4) ; `zinkModeFromPrefs` parse les trois valeurs stockées. |
| 6 | DIRECT initial, comme v0.2.4 | **PASS statique partiel / NOT RUN runtime** | Assets DIRECT **bit-identiques** à v0.2.4 (5/5 : `d0915f95…`, `c75075ca…`, `0904513e…`, `83fe1f08…`, `41c81b48…`), RADV `a38bd547…` et tar mesa-zink inchangés. Migration : préférence inconnue + ancien toggle → `DIRECT` (jamais GLVND par défaut). Rendu au démarrage : à vérifier sur device. |
| 7 | GLVND : manifeste vendor, bibliothèques, dispatch libGL | **PASS statique / NOT RUN runtime** | Manifeste généré : `{"file_format_version":"1.0.0","ICD":{"library_path":"/usr/local/share/omalauncher/ruraam-glvnd/lib/libEGL_mesa.so.0"}}` + `__EGL_VENDOR_LIBRARY_FILENAMES=…/50_ruraam.json`. Bundle sans `libEGL.so.1`/`libGLESv2.so.2`/`libGL` (dispatcher système `/usr/lib` conservé). 4 hashes = `METADATA.txt` (`2ebf3122…`, `ad4a4290…`, `9d030e9c…`, `932a99ad…`). `ldd`/`LD_DEBUG` réels : à lancer dans le proot Xclipse. |
| 8 | RetroArch glcore non patché, Beetle PSX HW, Qt6, Glmark2 | **NOT RUN** | Binaires absents de cette session (`retroarch`, `glmark2*`, `eglinfo`, `vulkaninfo` introuvables). À lancer dans le proot Xclipse sur GPU. |
| 9 | Rejeu P7, Z2–Z5 | **NOT RUN** | Sondes absentes ici. `METADATA.txt` GLVND affirme des hashes identiques aux références v0.2.4 (validation-phase2) : affirmation du fournisseur, non revérifiée indépendamment. Réserves connues conservées (P7 multiframe, etc.). |
| 10 | Isolation des deux runtimes | **PASS statique / NOT RUN runtime** | Dossiers séparés `ruraam-zink` / `ruraam-glvnd` (chacun avec `.staging`/`.backup`), env distincts, garde-fou `GLVND_FORBIDDEN_LIBS`, assets DIRECT inchangés par l'ajout GLVND. |
| 11 | Repli GLVND → DIRECT sans downgrade d'APK | **PASS statique / NOT RUN runtime** | `resolveZinkMode` : GLVND non stagé → DIRECT stagé → sinon OFF ; journal `glvnd bundle missing or invalid, falling back to direct v0.2.4`. Aucun downgrade d'APK impliqué. |
| 12 | Persistance après arrêt/redémarrage de session | **NOT RUN** | Impossible depuis le proot officiel. Procédure : fermer/rouvrir la session Xclipse, relancer `VALIDATION-v0.3.0.sh post` (compare widgets/config + mode résolu). |
| 13 | 423 paquets Pacman avant/après chaque transition | **NOT RUN** (mauvaise racine) | Dans cette session : `pacman -Qq` = **0**, `/var/lib/pacman/local/` ne contient que `ALPM_DB_VERSION`. Le compteur 423 concerne le rootfs Xclipse, inaccessible ici. Aucun `pacman -Syu` exécuté. |
| 14 | Protection `dropUnfinished()` (sans test destructeur réel) | **PASS** | Décodage smali v0.3.0 : suppression seulement si entrée vide ou `mtree` seul, ≤ 10 candidates ; toute anomalie (symlink, `desc` existant non-fichier, fichier parasite, `list()` null, >10) → **abort total**, retour `[]`, log `…; nothing deleted`, aucune suppression. Réplique Python testée sur fausse base jetable (`/tmp/opencode/fakedb-local`) : **5/5 cas conformes**, base réelle jamais touchée. |

## Verdict global

**VALIDATION INCOMPLÈTE — baseline NON gelée.**
Statique APK/dex : solide (version, assets, modes, détection stricte,
manifeste GLVND, repli, `dropUnfinished`). Signature du vc62 installé :
non prouvée (artefact non signé fourni). Tout le runtime GPU/device
(RetroArch, Beetle, Qt6, Glmark2, P7/Z2–Z5, `ldd`, persistance, compteur
Pacman Xclipse) reste **NOT RUN** depuis cette session officielle vc55.

## Suite à exécuter dans la tuile terminale Xclipse (vc62 installé)

1. Fournir l'APK **signé** via picker pour le contrôle de signature
   (attendu : même certificat que v0.2.4, `bf8453e0…02f2`).
2. `bash VALIDATION-v0.3.0.sh off|direct|glvnd` pour chaque mode
   (sélectionné dans Réglages Linux), compteur Pacman avant/après inclus.
3. Fermer/rouvrir la session Linux, puis `bash VALIDATION-v0.3.0.sh post`.
4. Rejouer P7/Z2–Z5 et les tests RetroArch/Beetle/Qt6/Glmark2 avec leurs
   invocations baseline, en conservant les réserves connues.
5. Rapporter les dossiers `validation-v030-*` pour le bilan définitif.
   **Ne pas geler la baseline avant ce GO.**

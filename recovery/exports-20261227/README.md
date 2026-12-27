# Récupération Ruraam-Xclipse — exports 2026-12-27

Branche : `recovery/exports-20261227` (depuis `main` `f8d3f4a`). Aucune fusion sur `main`, aucun tag, aucune release.
Contexte : audit Muse (`a466895`), inventaire local (`9e75e72`), rapport Iceman PRoot (`71c17a4`), récupération exports sdcard (`c4c2282`), mandat consolidé (`359ae30`), relevés arbre retrouvé (`ea366c7`), extraction sources (`86e0012`).

## Ce qui est sauvegardé ici (texte uniquement)

- `copy/` (162 fichiers) : copie documentaire/légère récupérée depuis le folder exposé `Ruraam-Xclipse` (sdcard) via `omalauncher get` — toolchain-recovery/ entier, docs/manifestes/SHA256SUMS/logs/scripts/patchs/sources Kotlin+XML des baselines et kits PR, BILAN/VALIDATION v0.2.x-v0.3.0, PR525, etc. Structure préservée. Vérification : contrôle taille à la copie (162/162 OK). Les SHA256SUMS/`.sha256` fournis ont été vérifiés (153 entrées OK, 0 mismatch, 3 non vérifiables car cible .so non présente en fichier lâche / non extraite).
- `preuves/` : `inventory.json` (inventaire complet exports sdcard, 206 fichiers / 89 dossiers / ~9.47 Go), `archive-listings/` (TOC sans extraction pour 12 archives + 3 archives recovery), `hash-results*.json`, `sha256-verifications.json`, `copy-failures.json`, `recovery-src-verification.json` (hashes des 3 fichiers extraits par Rom).
- `scripts-extraits/` : extraction ciblée (fichiers nommés uniquement, archive temp supprimée après extraction ; hash + chemin d'origine consignés dans `manifest.json`) :
  - `v0.1.0/v0.1.0__verify-baseline.sh` (sha256 `9b35140a…5f9f9`, 4910 B) ← `Ruraam-Xclipse/v0.1.0-vulkan/Ruraam-Xclipse-v0.1.0-vulkan-reconstruction.tar.zst :: v0.1.0-vulkan/scripts/verify-baseline.sh`
  - `v0.1.1/v0.1.1__verify-baseline.sh` (sha256 `667eddcd…ce9fd`, 3024 B) ← `baselines/v0.1.1-vulkan/...reconstruction.tar.zst :: v0.1.1-vulkan/scripts/verify-baseline.sh`
  - `v0.2-zink/v0.2-zink__verify-baseline.sh` (sha256 `5af8ad25…4a8e`, 3872 B) ← `baselines/v0.2-zink/...reconstruction.tar.zst :: v0.2-zink/scripts/verify-baseline.sh`
  - `v0.2-zink/build-zink-configfix.sh` (sha256 `ecfe4609…3e786`, 1968 B) ← même archive :: `v0.2-zink/toolchain/zink-build/build-zink-configfix.sh`
  - `v0.2-zink/build-zink-noglvnd.sh` (sha256 `6b531cc7…6af5b`, 1944 B) ← même archive :: `v0.2-zink/toolchain/zink-build/build-zink-noglvnd.sh`
- `recovered-docs/` : documents/scripts texte extraits de `documents-vc66-vc69.tar.gz` (recovery 2026-12-27, voir `preuves/recovery-src-verification.json`) — READMEs/SHA256SUMS/EMPREINTES baselines vc66 & opt68, rapports/roadmap/audit/études/protocoles vc66, scripts `run-vc69-*.sh` + `run-vc68-batch.sh`, scripts/bench C/Python, summaries/logs texte sélectionnés. **Exclus de ce dossier (non poussés)** : logs bruts `.out`/`.waylanddebug` et WAV binaires (volumineux / traces brutes) ; `.png`/`.rgba` (binaires).

## Vérification des archives sources récupérées (Lot 1)

Source : `Ruraam-Xclipse/recovery-20261227/` (folder exposé), extraites par Rom hors de l'environnement invité OmaLauncher (2026-12-27 22:07-22:09 CET). Copies PRoot par `omalauncher get`, originaux intouchables.
- `omalauncher-xclipse-exp-780ba030.tar.gz` (240 427 397 B) — SHA-256 `a001eb093d4f5e9f22a1fc247bf067b478dc5adc697c55ace9243c84efec987b` = **OK** (correspond au hash consigné).
- `omalauncher-xclipse-exp-95b094f5.tar.gz` (240 432 858 B) — SHA-256 `0fd023c6ade81fbaa01b9626b06ae762e15c38215aa2979d0874af1cd16599ae` = **OK**.
- `documents-vc66-vc69.tar.gz` (48 095 713 B) — SHA-256 `3dfc6fadafdfa633d0ca0c71180aec15743970deda9b8297e18e6e3679fe775f` (calculé localement, hash non consigné dans la note d'extraction).

Inventaire (TOC, sans extraction) :
- `780ba030` : 1417 entrées, snapshot source (pas de `.git`). `app/build.gradle.kts` : `applicationId=dev.omalauncher.xclipseexp`, `versionCode=66`, `versionName=1.20.0-ruraam-0.3.0-glvnd-fix66`. Contient `app/src/main/assets/xclipse-glvnd/` (METADATA + 4 libs), `xclipse-zink/`, `xclipse/` (RADV). `xclipse-glvnd/METADATA.txt` indique Mesa `f390577db1`, `-Dglvnd=enabled`, validation `validation-phase2-glvnd-20261213`, double build bit-identical, hashes Z2/Z3/Z4/P7 identiques v0.2.4.
- `95b094f5` : 1421 entrées, snapshot source. `versionCode=68`, `versionName=1.20.0-ruraam-0.3.0-wayland-opt68`. Mêmes assets GPU (hashes identiques). README opt68 (relevés/docs) : archive Git `95b094f5` branche locale `experiment/wayland-presentation`, contient vc67 `58487e1a`/`1fb06321`, P-B `cd7dd01e`, P-A `5bcda4f1`, bump vc68 `95b094f5`.
- `documents-vc66-vc69.tar.gz` : 2961 entrées (dont logs bruts exclus ici) — baselines vc66/opt68 (README, SHA256SUMS, EMPREINTES-APK.json) + `validation-vc66-20261214/` (rapports, roadmap/audit/études, scripts vc68/vc69, logs vc69-compare).

## Ce qui reste uniquement sur sdcard (non copié / non poussé)

- APK signés/non signés de tous les builds (v0.1.0 → wayland-opt69) et toutes les grosses archives (`.tar.zst`, `.zip`, `.bundle`) des exports — ~9.46 Go (inventoriés + hashés, voir `preuves/`). 
- Les 3 archives recovery (`omalauncher-xclipse-exp-780ba030.tar.gz`, `omalauncher-xclipse-exp-95b094f5.tar.gz`, `documents-vc66-vc69.tar.gz`) — ~528 Mo (hashes vérifiés, TOC inventorié ; archives non poussées).
- Originaux intouchables.

## Ce qui reste absent (après Lot 1 + recovery)

- Arbre Git de travail vc66 avec `.git` + branche `integration/v0.3-glvnd-exp` : **absent** (les sources récupérées sont des snapshots `git archive`, sans `.git` ni refs). Les bundles git présents couvrent v0.1.1 et PR-01/PR-02 uniquement.
- Commits `f450e379`, `89decf01`, `1fbae767` : **non matérialisés** dans les exports/archives récupérées (aucune mention/objet trouvé). `780ba030` est matérialisé comme snapshot source (archive nommée+hashée). `95b094f5` matérialisé (snapshot opt68).
- Script de build du bundle GLVND v0.3 (`-Dglvnd=enabled`, phase 13 déc.) : **absent** comme script dédié dans les exports/archives récupérées. Preuve indirecte : `xclipse-glvnd/METADATA.txt` documente la build (`-Dglvnd=enabled`, Mesa `f390577db1`, validation-phase2-glvnd-20261213). Présents : `build-zink-noglvnd.sh` / `build-zink-configfix.sh` (v0.2-zink, extraits) ; build PR-02 `-Dglvnd=disabled`.
- Sources des builds 67 à 69 (wayland-trace67/opt68/opt69) : **archive source opt68 (95b094f5) récupérée** (couvre vc67/vc68 selon README baseline) ; **pas d’archive source distincte vc69** ni trace67. Docs/logs/scripts vc69 présents (validation), mais pas de snapshot source vc69 ni binaire vc69 dans ces exports.
- Freeze inventory v0.3 : **absent**.
- Manifeste baseline « 1 712 / 1 722 entrées » : **absent** (SHA256SUMS trouvés = petits manifestes).

## Scan avant push (résumé)

- Scan réalisé sur les fichiers ajoutés (motifs : tokens/clés privées/emails/chemins personnels/home, identifiants). Aucune clé privée/token détecté. Aucune donnée appareil. 
- Redaction appliquée : email noreply personnel dans `copy/Contributions-OmaLauncher/EXPORT-VERIFICATION.md` remplacé par `noreply@users.noreply.github.com` (copie de travail ; original sdcard intact). 
- Faux positifs conservés : chemins `ui/home/...` (code), `/home/user/lib` (test), `/sdcard`/`/data/data/com.termux` génériques, empreinte certificat signature projet (SIGNING-STATUS), IP-like `5.1.107.105` = version PRoot.
- Exclusions : binaires/archives/APK non poussés ; logs bruts `.out`/`.waylanddebug` et `.wav` exclus de `recovered-docs/`.

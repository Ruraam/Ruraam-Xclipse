# Extraction des sources Xclipse hors de l'environnement invité — 2026-12-27

OpenCode ne s'ouvrant pas dans l'environnement invité de
l'OmaLauncher installé, Rom a extrait les pièces au terminal,
guidé par Muse, entre 22 h 07 et 22 h 09 CET le 2026-12-27.
Copies uniquement, arbre d'origine non modifié. Destination :
`répertoire Android de récupération Xclipse (27-12-2026)`.

## Fichiers extraits

- `omalauncher-xclipse-exp-780ba030.tar.gz` (240 Mo) — sources
  vc66. SHA-256 avant et après copie, identiques :
  `a001eb093d4f5e9f22a1fc247bf067b478dc5adc697c55ace9243c84efec987b`.
- `omalauncher-xclipse-exp-95b094f5.tar.gz` (240 Mo) — sources
  vc67/vc68, archive Git complète branche
  `experiment/wayland-presentation`. SHA-256 avant et après
  copie, identiques :
  `0fd023c6ade81fbaa01b9626b06ae762e15c38215aa2979d0874af1cd16599ae`.
- `documents-vc66-vc69.tar.gz` (48 Mo) — README-BASELINE et
  SHA256SUMS des baselines vc66 et opt68,
  `EMPREINTES-APK.json`, et tout `validation-vc66-20261214`
  (rapports, scripts vc68/vc69, logs).

## Suite

Iceman récupère ce dossier depuis le PRoot DebAI par le moyen
déjà utilisé pour les exports, vérifie les hashes ci-dessus,
inventorie le contenu des archives sources (branches, commits
`f450e379`, `89decf01`, `1fbae767`, `780ba030`, script de build
GLVND, état vc69), puis exécute la sauvegarde GitHub du mandat
consolidé (`359ae30`, branche `recovery/exports-20261227`).

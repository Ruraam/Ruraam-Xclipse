# Rapport Iceman — blocage dossier recovery et préparation lot 2 — 2026-12-27

Rapport relayé par Rom le 2026-12-27 à 22 h 14 CET. Mandat
consolidé (`359ae30`), relevés et extraction lus. Lecture seule
sur les originaux, aucun push effectué.

## Blocage lot 1

Les dossiers exposés par le launcher sont `debai-backup-20261215`,
`debai-signing`, `Ruraam-Xclipse` et `ulpm-patched`.
`Ruraam-Xclipse-recovery-20261227` n'est pas exposé : le dossier
est visible comme nom depuis le PRoot mais son contenu est
invisible (FUSE), et `omalauncher get` refuse. Iceman ne peut
donc ni récupérer les 3 fichiers extraits, ni vérifier leurs
hashes, ni inventorier les archives sources.

Déblocage au choix de Rom : exposer le dossier dans les réglages
du launcher, ou copier les 3 fichiers dans le dossier déjà
exposé `Ruraam-Xclipse`, par exemple sous `recovery-20261227/`.

## Préparation lot 2 déjà faite

Extraction ciblée depuis les archives de reconstruction, fichiers
nommés uniquement, sauvegardés dans
`/root/work/xclipse-recovery-20261227/extracted/` avec manifest
(chemin d'origine, SHA-256, taille) :

- `v0.1.0__verify-baseline.sh` — 4 910 octets —
  `9b35140a4b6e2cd1bcac9bb61294e808a735f8a0343364b86fca96dec105f9f9`
- `v0.1.1__verify-baseline.sh` — 3 024 octets —
  `667eddcd70ba0d71cd4118c0a95e6902e03ba57a02b7e874323a51ebbbfce9fd`
- `v0.2-zink__verify-baseline.sh` — 3 872 octets —
  `5af8ad25993c7ccfcf6135e3d8f9729dc70ac402b0edba1c9f4f0c03554b4a8e`
- `build-zink-configfix.sh` — 1 968 octets —
  `ecfe46092830fe8abcaacdee3f2000c73f247bfe7f65b0141280ceb4df13e786`
- `build-zink-noglvnd.sh` — 1 944 octets —
  `6b531cc7f9bdf1b82a76678903ca78baa02a9db3b375fea88504b8129756af5b`

Déjà prêts localement : les 162 fichiers documentaires de
`copy/`, inventaire, listings et résultats de hashes. Aucune
branche `recovery/exports-20261227` créée, aucun push.

## Reste à faire après déblocage

Lot 1 : copier les 3 fichiers vers le PRoot, vérifier les
SHA-256 consignés (`a001eb09…987b`, `0fd023c6…99ae`), hasher
`documents-vc66-vc69.tar.gz`, lister le contenu des archives
sources et documents, répondre point par point. Lot 2 : branche
`recovery/exports-20261227` depuis `main`, `copy/`, `preuves/`,
`scripts-extraits/`, scripts et documents retrouvés si confirmés,
README de provenance, scan, push, relecture distante. Aucune
fusion sur `main`.

# Rapport Iceman — lots 1 et 2 recovery Ruraam-Xclipse — 2026-12-27

Rapport relayé par Rom le 2026-12-27 à 22 h 28 CET, mandat
consolidé (`359ae30`). Vérification Muse : branche distante
`recovery/exports-20261227` à `7a1b9df`, `main` intact à
`f8d3f4a`, 503 fichiers au total dont 332 sous
`recovery/exports-20261227/`, un seul commit au-dessus de `main`.

## Lot 1 — récupération, vérification, inventaire

Dossier exposé `Ruraam-Xclipse/recovery-20261227/` confirmé, 3
fichiers copiés vers le PRoot sans modification des originaux.
Hashes vérifiés conformes aux valeurs consignées : vc66
`780ba030` `a001eb09…987b` (240 427 397 octets), opt68
`95b094f5` `0fd023c6…99ae` (240 432 858 octets) ;
`documents-vc66-vc69.tar.gz` hashé
`3dfc6fad…775f` (48 095 713 octets).

Archives sources : snapshots type `git archive` sans `.git`
(1 417 et 1 421 entrées). vc66 : versionCode 66,
`1.20.0-ruraam-0.3.0-glvnd-fix66`, assets GPU GLVND/Zink/RADV
conformes au manifeste public, métadonnées GLVND Mesa
`f390577db1`, `-Dglvnd=enabled`, validation phase2 du
13 décembre, double build bit-identique. opt68 : versionCode 68,
mêmes assets, contexte baseline `experiment/wayland-presentation`
(vc67, P-A, P-B, bump vc68). Commits `f450e379`, `89decf01`,
`1fbae767` non matérialisés dans ces archives ; branche
`integration/v0.3-glvnd-exp` non matérialisée.

Documents : 2 961 entrées, baselines vc66/opt68 et
`validation-vc66-20261214` complet (rapports, scripts vc68/vc69,
benchs, logs).

Réponses ciblées : aucun script dédié de build GLVND v0.3, preuve
indirecte par métadonnées ; scripts configfix/noglvnd et
verify-baseline extraits ; vc69 évalué par scripts et logs, sans
snapshot source ; trace67/opt69 sans archive source ; freeze
inventory v0.3 et manifeste 1 712/1 722 absents.

## Lot 2 — sauvegarde GitHub exécutée

Branche neuve `recovery/exports-20261227` depuis `main`, commit
`7a1b9df`, push vérifié par `ls-remote`, aucune fusion, aucun
tag, aucune release. 332 fichiers ajoutés : `copy/` (162),
`preuves/`, `scripts-extraits/` (5 scripts et manifest),
`recovered-docs/` (140 fichiers filtrés), README de provenance.

Scan avant push : aucun secret, aucun identifiant d'appareil ;
faux positifs techniques conservés et nommés ; un email noreply
rédacté dans la copie de travail, original intact. Exclus :
binaires, archives, APK, logs bruts `.out`/`.waylanddebug`/`.wav`,
images. Zéro fichier binaire détecté. Relecture distante par
témoin brut, hash identique.

## Conclusion Iceman

Sauvegardé sur GitHub : documents, preuves, scripts extraits,
rapports vc66/opt68/vc69, vérification des hashes. Confirmé
récupéré : snapshots source vc66 et opt68 hash-conformes, assets
GPU conformes. Reste uniquement sur le téléphone : APK et
grosses archives des exports (~9,46 Go) et les 3 archives
recovery (~528 Mo). Reste absent : arbre Git vc66 avec sa
branche, trois commits cités, script GLVND dédié, snapshot
vc69/trace67/opt69, freeze v0.3, manifeste 1 712/1 722.

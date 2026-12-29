# Message à Iceman — retrouver l'arbre local Ruraam-Xclipse — 2026-12-27

Iceman, mission de recherche en lecture seule sur le téléphone de Rom.

## Contexte

Audit Muse du dépôt public `Ruraam/Ruraam-Xclipse` le 2026-12-27 :
`main` à `f8d3f4a` (14 décembre 2026, tag `v0.3.0-glvnd`), 10 commits
du 11 au 14 décembre, puis plus rien. Le dépôt est une extraction :
la couche v0.3 vient d'une branche locale
`integration/v0.3-glvnd-exp` explicitement « not pushed »
(`docs/PROVENANCE.md`), commits cités `f450e379` (GLVND),
`89decf01` et `1fbae767` (diagnostics), `780ba030` (identité
native, arbre vc66). Rom a cherché ses sessions OpenCode : elles
s'arrêtent au 17 décembre, donc la session du 14 n'est plus visible
dans l'interface. Il faut retrouver l'arbre de travail lui-même.

Inventaire complet de référence, sur GitHub branche
`docs/audits-muse` du dépôt Ruraam-Xclipse :
`docs/muse/inventaire-local-ruraam-xclipse-2026-12-27.md`
(commit `9e75e72`) et audit
`docs/muse/audit-ruraam-xclipse-2026-12-27.md` (commit `a466895`).

## Ce qu'il faut retrouver, par priorité

P0 — L'arbre OmaLauncher expérimental vc66 complet (répertoire +
`.git`) : chemin exact, remote, branches locales et leurs heads,
présence de `integration/v0.3-glvnd-exp`, existence des commits
`f450e379`, `89decf01`, `1fbae767`, `780ba030`, état non commité
(status, stash, fichiers non suivis), version de l'APK vc66.

P0 — Scripts de build absents du dépôt public :
`scripts/mesa/build-aarch64.sh` et ses patches Mesa 26.2.4
(producteur de `mesa-zink.tar.xz`), commande/script de build du
bundle GLVND (`-Dglvnd=enabled`, validation
`validation-phase2-glvnd-20261213` du 13 décembre),
`toolchain/zink-build/build-zink-configfix.sh`,
`app/src/main/cpp/CMakeLists.txt` complet, `scripts/add-string.py`,
`fetch-proot.sh`, `fetch-ghostty-vt.sh`, `fetch-sherpa.sh`,
configuration Gradle de l'arbre vc66, scripts de packaging des
assets `.so`.

P1 — Baselines gelées `ruraam-xclipse-v0.2.4-zink` et v0.2.3,
`scripts/verify-baseline.sh`, manifestes `SHA256SUMS` (1 712 ou
1 722 entrées), archive de reconstruction, bundles Git,
« v0.3 freeze inventory », `TEST-REPORT` du kit PR #525, preuves
matérielles brutes (~534 Mio).

P1 — Binaires validés et leurs hashes : RADV
`a38bd5478344…`, bundles `assets/xclipse-zink/` et
`assets/xclipse-glvnd/`, `assets/mesa-zink/mesa-zink.tar.xz`,
APK vc66 signée. Relevé de chemins, tailles et SHA-256 seulement.

Pistes de recherche : environnement PRoot/Debian de DebAI-Launcher
(home de root, répertoires de projets), stockage des sessions
OpenCode sur l'appareil (fichiers de session antérieurs au
17 décembre, même si l'interface ne les montre plus), stockage
Android partagé, tout répertoire contenant `omalauncher`,
`xclipse`, `vc66`, `glvnd`, `baseline` dans son nom. Mots-clés :
`vc66`, `v0.3-glvnd`, `integration/v0.3-glvnd-exp`, `780ba030`,
`xclipseprobe`, `verify-baseline`, `mesa-zink.tar.xz`.

## Garde-fous stricts

- Lecture seule : ne rien déplacer, renommer, nettoyer, rebuilder,
  committer, pousser ni supprimer. Aucun `git checkout`, `git
  clean`, `git gc`, aucun build Gradle/Meson.
- Ne pas casser les sessions PRoot/OpenCode actuelles de Rom, ne
  pas toucher au rootfs APKarchy existant (~19,8 Go, jamais
  remplacé ni retéléchargé).
- Ne jamais afficher ni transmettre de keystore, mot de passe,
  token, `local.properties` ou historique personnel. Si tu croises
  du matériel de signature, signale seulement son existence et son
  chemin, sans contenu.
- Si un chemin est ambigu ou si une action risque de modifier
  l'état, arrête-toi et rapporte, ne devine pas.

## Rapport attendu

Pour chaque élément de l'inventaire : trouvé / non trouvé /
incertain, avec chemin exact, taille, date de modification, et
pour les arbres Git : `branch -a -vv`, `status --porcelain=v1 -b`,
`stash list`, `log --all --oneline --decorate -n 40`, résultat de
`cat-file -t` sur les 4 commits cités, `remote -v`. Pour les
binaires : SHA-256. Termine par la liste des endroits cherchés
sans résultat, pour qu'on sache ce qui est réellement absent.
Aucune sauvegarde ni aucun push sans validation distincte de Rom :
ce lot est uniquement de la localisation et du relevé d'état.

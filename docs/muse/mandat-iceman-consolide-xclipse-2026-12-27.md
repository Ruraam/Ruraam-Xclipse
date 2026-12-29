# Mandat Iceman consolidé — Ruraam-Xclipse — 2026-12-27

GO de Rom le 2026-12-27 au soir. Ce mandat remplace et consolide
les deux mandats précédents non encore transmis
(`mandat-iceman-sauvegarde-github-recuperation-xclipse-2026-12-27.md`
commit `b2605aa` et
`mandat-iceman-launcher-installe-xclipse-2026-12-27.md` commit
`e87552d`). Contexte : audit Muse (`a466895`), récupération des
exports sdcard terminée (`c4c2282`), et **Rom vient de retrouver
`arbre de travail Xclipse expérimental` dans l'environnement invité de
l'OmaLauncher encore installé**, avec
`validation-vc66-20261214` (22 éléments), les validations phase
du 13 décembre 2026, `.gitignore` et `AGENTS.md`. Apparemment tout
le travail d'origine y est. Le travail Xclipse vivait dans le
rootfs Arch de l'app, pas dans le PRoot Debian, ce qui explique
les recherches négatives précédentes.

## Ordre des lots

### Lot 1 — Inventaire de l'arbre retrouvé (priorité absolue, lecture seule)

Dans l'environnement invité de l'OmaLauncher installé,
`arbre de travail Xclipse expérimental` :

- Arborescence complète avec dates et tailles, répertoires de
  sources, scripts, validations, archives éventuelles.
- Présence de `.git` (ou de plusieurs) : branches et heads,
  état non commité, stash, remotes, existence des commits
  `f450e379`, `89decf01`, `1fbae767`, `780ba030` et de la branche
  `integration/v0.3-glvnd-exp`.
- Recherche nommée : script/commande de build du bundle GLVND
  v0.3, `build-zink-configfix.sh`, `build-zink-noglvnd.sh`,
  `verify-baseline.sh`, sources des builds 67 à 69
  (wayland-trace67/opt68/opt69), freeze inventory v0.3,
  manifeste baseline 1 712/1 722, sources Kotlin vc66 et tests.
- Versions des applications installées OmaLauncher original et
  DebAI-Launcher, hashes des APK installées comparés aux exports
  déjà hashés, assets graphiques et comparaison au manifeste
  public `runtime/validated-artifacts.sha256`, bundles stagés et
  diagnostic d'identité dans les environnements invités.
- Recherche du code graphique vc66 dans l'historique
  DebAI-Launcher (toutes branches) : `Gpu.kt`, `GpuDrivers.kt`,
  `xclipseprobe.c`, `ZinkMode`, identité native, staging GLVND.

Aucune modification, aucun build, aucun nettoyage, aucune
désinstallation, aucun effacement de données, aucun changement de
launcher par défaut dans ce lot. Rapport complet avant le lot 2
si quoi que ce soit est ambigu.

### Lot 2 — Sauvegarde GitHub des fichiers récupérés

Dépôt `Ruraam/Ruraam-Xclipse`, branche neuve
`recovery/exports-20261227` depuis `main` (`f8d3f4a`), aucune
fusion sur `main`, aucun tag, aucune release. Sauvegarder, texte
uniquement, aucun binaire ni archive :

- les 162 fichiers documentaires de
  `/root/work/xclipse-recovery-20261227/copy/`, structure
  préservée, sous `recovery/exports-20261227/copy/` ;
- inventaire, listings d'archives et preuves de hashes sous
  `recovery/exports-20261227/preuves/` ;
- extraction ciblée depuis les archives de reconstruction :
  `verify-baseline.sh` v0.1.0/v0.1.1/v0.2-zink,
  `build-zink-configfix.sh`, `build-zink-noglvnd.sh`, seuls les
  fichiers nommés, hash et chemin d'origine consignés ;
- si le lot 1 confirme l'arbre `arbre de travail Xclipse expérimental`, y
  ajouter les scripts et documents de build GLVND/vc66 retrouvés,
  dans un sous-dossier daté et sourcé, après le même scan ;
- README de provenance dans `recovery/exports-20261227/` : ce qui
  est sauvegardé, ce qui reste uniquement sur sdcard (APK et
  grosses archives ~9,46 Go), ce qui reste absent après le lot 1.

Scan de chaque fichier avant push : aucun matériel privé, aucun
chemin personnel absolu, aucun identifiant d'appareil. Documents
sensibles relus en entier ; en cas de doute, exclure, lister avec
la raison, continuer sans. Aucun fichier binaire. Push, puis
relecture distante : head exact, nombre de fichiers, hashes
témoins comparés aux copies locales.

## Garde-fous

Originaux sdcard et arbre retrouvé intouchables hors lecture et
copies. Aucune installation d'APK, aucun build. Ne pas casser les
sessions PRoot/OpenCode de Rom ; ne pas toucher au rootfs
APKarchy existant. Aucune fusion ni PR sans GO distinct de Rom.

## Rapport attendu

Lot 1 : état complet de l'arbre retrouvé et des applications
installées, réponses point par point sur les éléments cherchés.
Lot 2 : branche et head exacts, fichiers poussés, exclusions avec
raisons, hashes des scripts extraits et retrouvés, relectures
distantes. Conclusion : ce qui est désormais sauvegardé sur
GitHub, ce qui reste uniquement sur le téléphone, ce qui reste
absent.

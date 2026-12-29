# Mandat Iceman — sauvegarde GitHub des fichiers récupérés Ruraam-Xclipse — 2026-12-27

GO de Rom le 2026-12-27 au soir. Suite à la récupération des
exports (`rapport-iceman-recuperation-exports-xclipse-2026-12-27.md`,
commit `c4c2282`) : les fichiers documentaires copiés dans
`/root/work/xclipse-recovery-20261227/` du PRoot doivent partir sur
GitHub, pour ne plus dépendre du seul téléphone. Règle permanente
de Rom : tout document de projet sur GitHub, dans la bonne branche,
vérifié par relecture.

## Périmètre

Dépôt `Ruraam/Ruraam-Xclipse`. Branche neuve dédiée :
`recovery/exports-20261227`, créée depuis `main` (`f8d3f4a`).
Aucune fusion sur `main`, aucun tag, aucune release dans ce lot.
La branche `docs/audits-muse` n'est pas touchée.

## À sauvegarder

1. **Copies documentaires récupérées** : les 162 fichiers de
   `/root/work/xclipse-recovery-20261227/copy/`, structure
   préservée, sous `recovery/exports-20261227/copy/` dans le
   dépôt. Uniquement du texte : `.md`, `.txt`, scripts, patches,
   sources `.kt`/`.xml`, manifestes, logs. Aucun binaire, aucune
   APK, aucune archive, aucun `.so`.
2. **Inventaire et preuves** : `inventory.json`, les listings
   d'archives (`archive-listings/`), les résultats de hashes et
   de vérification, sous `recovery/exports-20261227/preuves/`.
   Si un fichier dépasse une taille raisonnable pour Git, le
   signaler et le laisser de côté plutôt que de le tronquer.
3. **Extraction ciblée depuis les archives** (copies de travail
   dans le PRoot, originaux sdcard intouchables) :
   - `scripts/verify-baseline.sh` des reconstructions v0.1.0,
     v0.1.1 et v0.2-zink, chaque version dans un sous-dossier
     nommé par version ;
   - `toolchain/zink-build/build-zink-configfix.sh` et
     `build-zink-noglvnd.sh` de la reconstruction v0.2-zink ;
   - tout script ou document de build GLVND si un listing en
     révèle un passé inaperçu.
   Extraction des seuls fichiers nommés, pas des archives
   entières. Hash de chaque fichier extrait, chemin d'origine
   dans l'archive consigné dans le rapport.
4. **README de la récupération** dans
   `recovery/exports-20261227/README.md` : provenance (exports
   sdcard du 11 au 15 décembre 2026, récupération du
   2026-12-27), ce qui est sauvegardé ici, ce qui reste
   uniquement sur sdcard (APK et grosses archives, ~9,46 Go,
   hashes dans les preuves), ce qui est absent (arbre Git vc66,
   sources 67 à 69, script GLVND v0.3, freeze v0.3, manifeste
   1 712/1 722).

## Contrôles avant push

- Scan de chaque fichier à pousser : aucun matériel privé, aucun
  chemin personnel absolu, aucun identifiant d'appareil, aucune
  donnée sans rapport avec le projet. Le document
  `SIGNING-STATUS.md` et les empreintes d'outils sont relus en
  entier avant inclusion ; en cas de doute, exclure le fichier,
  le lister dans le rapport avec la raison, et continuer sans
  lui. Ne jamais afficher de contenu exclu dans le rapport.
- Vérifier qu'aucun fichier binaire ne part : contrôle par type
  et par taille, liste finale des fichiers poussés.
- Comparer les copies aux manifestes déjà vérifiés ; tout écart
  arrête le lot et se rapporte, sans correction silencieuse.

## Push et vérification

Commits lisibles sur `recovery/exports-20261227` uniquement,
push, puis relecture distante : head exact, nombre de fichiers,
arborescence, et hash d'au moins un fichier témoin par catégorie
(document, script extrait, inventaire) comparé à la copie locale.
Aucune fusion, aucune PR dans ce lot sans GO distinct de Rom.

## Garde-fous

Originaux sdcard intouchables. Aucune installation d'APK, aucun
build. Ne pas casser les sessions PRoot/OpenCode de Rom, ne pas
toucher au rootfs APKarchy. En cas d'ambiguïté sur un fichier,
l'exclure et le rapporter plutôt que deviner.

## Rapport attendu

Branche et head exacts poussés, nombre de fichiers et taille
totale, liste des exclusions avec raisons, hashes des scripts
extraits et leurs chemins d'origine dans les archives, résultat
des relectures distantes, et confirmation de ce qui reste
uniquement sur sdcard.

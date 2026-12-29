# Scanner Xclipse — périmètre arbre courant — 2026-12-29

## Décision de Rom

Décision explicite de Rom du 2026-12-29 : scanner uniquement
l'arbre courant. Aucune réécriture de l'historique Git. Les anciens
chemins locaux qui subsistent dans des objets Git historiques sont
une limite assumée et documentée ; aucun secret n'est concerné.

## Modifications

- `scripts/scan-secrets.sh` conserve à l'identique les motifs
  `patterns` (clés privées et tokens) et `paths` (chemins locaux).
- Le scanner vérifie les noms de fichiers et le contenu du checkout
  courant ; les contrôles `git rev-list`, `git grep` et `git log`
  sur l'historique ont été retirés.
- Aucune exception par fichier ni allowlist de documents n'est
  ajoutée. Le script exclut uniquement son propre fichier source
  des recherches de contenu, car il contient les motifs littéraux ;
  les métadonnées `.git` sont naturellement hors de l'arbre de travail.
- Le workflow nomme explicitement le contrôle « working tree only »
  et utilise un checkout superficiel, désormais suffisant.
- Le présent rapport documente la limite ; aucune réécriture Git
  n'a été effectuée ni ne sera tentée dans ce mandat.

## Preuve du diagnostic antérieur

Le run #32 sur `0946108faf604e540228ee39da808637062b0df2`
a échoué uniquement à l'étape `Secret scan (tree and history)`.
Le journal identifie un ancien message de commit contenant
un ancien nom de répertoire local et des blobs des commits
`6bc47ef6aa97346acdee0a13085b1cfbd74155b4` et
`856e1e60d29d210c74fd5ee94c92b32fd6bb6acd` contenant les chemins
locaux désormais corrigés dans l'arbre courant. Les signalements
observés sont des chemins et un nom de répertoire, pas des clés,
tokens ou identifiants d'accès : aucun secret n'est concerné.

## Critères de clôture

Le run CI de la branche doit être entièrement vert, tous jobs.
Seulement ensuite, créer et fusionner la PR vers `main`, puis
vérifier le run CI déclenché sur `main`. Interdits maintenus :
réécriture historique, PR OmaLauncher #525, APKarchy et release.

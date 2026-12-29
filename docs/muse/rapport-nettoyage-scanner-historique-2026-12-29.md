# Nettoyage du scanner de secrets — 2026-12-29

## Nettoyage du contenu courant

Les sept documents historiques de récupération et d'audit Xclipse
dans `docs/muse/` ont été nettoyés : les chemins absolus personnels
et le nom de répertoire local identifiant ont été remplacés par des
descriptions génériques. Le contenu technique et les conclusions
des rapports sont conservés.

Le scanner n'a pas été modifié, aucune règle n'a été ajoutée et
aucune exception n'a été introduite.

## Blocage restant : objets Git historiques

Le run CI #31, commit `6bc47ef6aa97346acdee0a13085b1cfbd74155b4`, montre que les fichiers courants
sont signalés par la passe « working tree » et que la passe
« history » retrouve aussi les mêmes chemins dans des blobs de
commits déjà publiés. Le journal cite notamment les commits
`6bc47ef6aa97346acdee0a13085b1cfbd74155b4` et
`856e1e60d29d210c74fd5ee94c92b32fd6bb6acd`.

Le même journal signale un ancien message de commit contenant
l'identifiant de répertoire local. Les messages et blobs de ces
commits ne peuvent pas être nettoyés par un commit correctif
ordinaire : il faudrait réécrire les références/historiques
concernés, ce qui est explicitement hors de ce GO.

## Décision d'arrêt

Aucune réécriture d'historique n'a été effectuée ni tentée.
Le scanner doit rester strict et inchangé. Le nettoyage courant
est regroupé dans un seul commit, mais le contrôle historique
restera rouge tant que les objets historiques signalés restent
accessibles depuis les références scannées.

Arrêt avant nouveau run CI, avant fusion dans `main`, et avant
toute réécriture. Soumettre à Rom la liste des références
historiques à traiter et obtenir un GO distinct avant toute
opération de réécriture.

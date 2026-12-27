# Mandat Iceman — launcher installé et rootfs invité Ruraam-Xclipse — 2026-12-27

GO de Rom le 2026-12-27 au soir. Contexte : récupération des
exports terminée (`c4c2282`), arbre Git vc66 absent des exports et
du PRoot. Rom indique avoir travaillé au début depuis l'APK
OmaLauncher encore installée, en mettant à jour DebAI-Launcher
pour tester. Mission : relever ce que les applications installées
et leurs environnements invités contiennent encore, en lecture
seule.

## À relever

1. **Applications installées** : OmaLauncher original et
   DebAI-Launcher — nom de paquet, versionCode, versionName, date
   d'installation et de dernière mise à jour, taille de l'APK et
   des données si lisibles. Situer chaque version dans la série
   des exports (v0.1.0 à wayland-opt69, versionCodes 55 à 69 pour
   la lignée Xclipse ; DebAI-Launcher vc56 connu dans le PRoot).
2. **APK installées** : hash SHA-256 de chaque APK installée,
   comparaison avec les APK des exports sdcard déjà hashées
   (inventaire de récupération). Liste des assets graphiques
   embarqués (noms, tailles, SHA-256 des `.so`) et comparaison au
   manifeste public `runtime/validated-artifacts.sha256`.
   Présence ou absence de `xclipseprobe` natif et de son
   chargement.
3. **Environnements invités** (via les moyens déjà utilisés :
   dossier exposé par le launcher, terminal invité, ADB en
   lecture seule selon ce qui est disponible) :
   - bundles stagés sous `/usr/local/share/omalauncher/` et
     équivalents DebAI : arborescence, dates, hashes des `.so` ;
   - diagnostic d'identité éventuel
     (`/var/log/omalauncher-xclipse-diagnostic.txt` ou
     équivalent) : contenu rapporté ;
   - état des réglages GPU/Zink/GLVND si lisible ;
   - home invité : répertoires et fichiers de premier niveau,
     tout ce qui évoque xclipse, vc66, glvnd, mesa, zink, radv,
     baseline, diag, wayland — chemins, dates, tailles ;
   - tout répertoire `.git` ou archive de sources dans
     l'environnement invité.
4. **Historique DebAI-Launcher** dans les clones PRoot déjà
   connus : recherche, toutes branches, des fichiers
   `Gpu.kt`, `GpuDrivers.kt`, `xclipseprobe.c`, `ZinkMode`,
   identité native, staging GLVND — dates d'entrée/sortie,
   commits concernés, état actuel sur les branches principales.
   Objectif : dire si le code graphique vc66 survit dans
   DebAI-Launcher sous une forme plus récente.

## Garde-fous stricts

- Lecture seule : aucune désinstallation, aucun effacement de
  données, aucune mise à jour d'application, aucun changement de
  launcher par défaut sans GO distinct de Rom dans ce lot.
- Aucune installation d'APK, aucun build, aucune modification des
  environnements invités ni des réglages GPU.
- Ne pas casser les sessions PRoot/OpenCode de Rom ; ne pas
  toucher au rootfs APKarchy existant.
- Originaux sdcard intouchables, comme au lot précédent.
- Aucun push GitHub dans ce lot : rapport d'abord.
- Si un contenu semble privé et sans rapport avec le projet, le
  signaler par son seul chemin, sans l'afficher.

## Rapport attendu

Versions installées situées dans la série des exports, hashes des
APK installées comparés aux exports, assets graphiques et
comparaison au manifeste, contenu des environnements invités
(bundles, diagnostic, home), résultat de la recherche dans
l'historique DebAI-Launcher, et conclusion : ce qui survit dans
les applications installées, ce qui n'y est pas, et si le code
vc66 vit encore quelque part sous une autre forme.

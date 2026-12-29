# Audit révisé Ruraam-Xclipse après récupération des sources — 2026-12-27

Suite à l'audit du dépôt public (`a466895`), à la récupération
des exports (`c4c2282`), à la découverte de l'arbre
`arbre de travail Xclipse expérimental` (`5013bac`), à l'extraction vérifiée
des sources (`4b2f3a7`) et à la sauvegarde GitHub
(`recovery/exports-20261227` à `7a1b9df`, rapport `f37fbe3`).
Périmètre lu pour cette révision : rapport de validation
vc66/vc67/vc68/vc69 (508 lignes), audit présentation Wayland,
feuille de route présentation, README des baselines vc66 et
opt68, relevés et rapports de récupération. Les archives sources
elles-mêmes (snapshots `780ba030` et `95b094f5`) n'ont pas été
extraites par Muse ; leur contenu est connu par l'inventaire
Iceman et les hashes vérifiés.

## Avis révisé

Le projet est nettement plus fort que ce que le dépôt public
laissait voir. Le NO-GO de l'audit initial portait sur le dépôt
public comme artefact reconstructible et intégrable proprement ;
il ne portait pas sur la réalité du travail. Les pièces
retrouvées montrent une validation matérielle d'un niveau rare
pour un projet de cette taille : matrice PASS/FAIL/NOT RUN
explicite, réserves préexistantes reproduites à l'identique
plutôt que masquées, mesures de pacing par timestamps
`wl_callback`, séparation rendu/fluidité/audio, protocoles
répétés avec caches préchauffés et températures relevées,
comparaisons à géométrie identique, pixel-exact vérifié par
hash, tests de faute par injection (memfd tronqué, gardes
SIGBUS), et recommandations par optimisation qui acceptent un
résultat négatif (P-A2 ne transfère pas ses gains microbench aux
géométries réelles, utilisation des chemins spécialisés 0 %).

Trois conclusions techniques sont solidement établies par les
preuves retrouvées :

1. Le goulot de fluidité est le chemin de présentation `wl_shm`
   du compositeur, pas RADV : cadence irrégulière présente aussi
   en llvmpipe, copies CPU proportionnelles à la surface
   (~0,7 à 1,1 ms/Mpixel), surdimensionnement Vulkan ×3 par
   `buffer_scale`, absence de backpressure et de
   `wp_presentation`. Le diagnostic est démontré, pas supposé.
2. P-B mérite son activation par défaut en vc69 : aucune
   régression d'intégrité sur toute la matrice, risque résiduel
   borné et testé par injection. P-A/P-A2 doivent rester opt-in :
   la copie store est bien éliminée, mais le blit direct coûte
   plus cher que le blit store sur les géométries réelles.
3. GLVND est le mode le plus complet : RetroArch glcore et Qt
   passent en GLVND et échouent en DIRECT, réserve préexistante
   documentée. Le bundle GLVND a été validé en double build
   bit-identique, même si le script de build dédié reste absent.

## Ce qui ne change pas

Les constats de l'audit du dépôt public restent valables pour
l'artefact public : débordement de tas de la sonde native dans
les copies `files/`, trois générations incohérentes, régression
pacman `-Sy`, assets défectueux déclarés résolus, staging non
atomique, replis silencieux, CI sans couverture du code vc66.
La récupération ne corrige pas le dépôt public ; elle rend le
lot correctif faisable sur les vraies sources.

Restent absents : historique Git vc66 et branche
`integration/v0.3-glvnd-exp`, commits `f450e379`, `89decf01`,
`1fbae767`, script de build GLVND dédié, snapshot source vc69
(les commits locaux `8b0df205`, `5fa88515`, `a4a0650f` sont
cités par le rapport, sans archive), freeze v0.3, manifeste
1 712/1 722. Les APK et grosses archives restent en un seul
exemplaire sur le téléphone.

## Verdict

Socle graphique réel, validation matérielle exemplaire,
diagnostic de présentation démontré, décisions P-B/P-A2
correctement arbitrées par les mesures. Le projet mérite le lot
correctif P0 de l'audit initial, sur les sources retrouvées,
avant toute intégration amont. Décision de Rom le 2026-12-27 au
soir : Xclipse en réserve, finir APKarchy d'abord. Aucun lot
lancé par cette révision.

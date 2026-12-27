# Étude Phase 2 — copies wl_shm et scaling (propositions, aucune implémentation)

Base : audit `AUDIT-PRESENTATION-WAYLAND.md`, mesures vc67 normalisées
(`RAPPORT-VALIDATION-VC66.md`, complément Phase 1). Branche concernée :
`experiment/wayland-presentation` (instrumentation seule à ce jour).
Chaque proposition est indépendante et mesurable isolément par les
compteurs `PresentationTrace` (copies ms, draws ms, blits scalés, écrasements)
avant tout changement de pacing ou de `wp_presentation`.

## Chemin actuel et copies redondantes constatées
1. Client GPU → wl_shm (copie WSI/côté client, incompressible en wl_shm).
2. `storeCopy` CPU : pool shm → `PixelStore` (swizzle ARGB→RGBA par pixel,
   `synchronized(pool)` puis `synchronized(store)`), sur les rects endommagés
   — en pratique la frame entière chez Mesa (3,7 ms Vulkan ×3 surface,
   7,8 ms DIRECT ×3, 0,66–2,6 ms à 885×672 selon backend ; ~1 ms/Mpixel).
3. `windowClear` : remplissage du rect sale par la couleur de fond.
4. `windowBlit` : store → fenêtre Android (memcpy si non scalé/opaque,
   sinon par pixel avec alpha/scale voisin).
Redondances : (a) à échelle ×3, l’étape 2 copie 2655×2016 puis l’étape 4
re-scale vers le bas — deux passes pleine surface ; (b) l’étape 3 remplit
le rect sale même quand un calque opaque le couvre entièrement ;
(c) `PixelStore` réalloué à chaque changement de taille (find alloc
+ copie pleine au premier commit de la nouvelle taille) pendant les
négociations de géométrie au démarrage des clients.

## Propositions classées

| # | Proposition | Gain potentiel | Complexité | Risque | Conformité |
|---|---|---|---|---|---|
| P-A | Blit direct pool→fenêtre pour le cas mono-calque opaque plein écran : holding de la référence pool jusqu’au blit, swizzle+scale fusionnés en une passe, `release` du buffer après blit (fallback store complet dès que multi-calques ou damage partielle complexe) | **Élevé** à ×3 (supprime la copie store 3,7–7,8 ms/frame) | Moyenne | Moyen (durée de vie pool, sémantique damage à préserver par fallback) | Conforme : aucune dimension/cadence imposée |
| P-B | Sauter `windowClear` quand les calques opaques couvrent tout le rect sale | Faible–moyen (un memset pleine surface/frame) | Faible | Faible (calcul de couverture dans `collectDirty`) | Conforme |
| P-C | Pool de `PixelStore` par (taille, opacité) réutilisé lors des resizes | Faible (démarrage/transitions) | Faible | Faible (borne mémoire à fixer) | Conforme |
| P-D | Conserver les rects de dommage disjoints dans le store (au lieu de la boîte bornante) | Nul pour les clients pleine-frame (Mesa), réel pour UI/texte | Faible–moyenne | Faible | Conforme |
| P-E | Chemin rapide non-scalé/opaque déjà présent (`memcpy`) : l’étendre au cas pool→fenêtre via P-A ; ne pas retoucher le chemin alpha générique | Inclus dans P-A | — | — | — |

## Explicitement hors propositions
- Plafonner les dimensions de surface ou forcer `buffer_scale=1` côté
  serveur : non conforme (état client) et non comptabilisé comme un gain ;
  les leviers conformes relèvent de la phase scaling/viewporter séparée.
- Modifier la cadence des callbacks ou le throttle 12,5 ms dans le même
  changement que les copies : chaque variable se mesure isolément.
- `wp_presentation` dans le même chantier que P-A : mesure de présentation
  d’abord (Phase 1), optimisation ensuite.

## Critère de décision
Une proposition ne passe en implémentation expérimentale que si, au
protocole Phase 1 rejoué (mêmes cellules, copies/draws par frame depuis
les snapshots de trace), elle réduit le temps CPU de copie/blit sans
dégrader la cadence callback ni les compteurs d’écrasement, et sans
toucher aux chemins Mali/Adreno ni aux binaires graphiques.

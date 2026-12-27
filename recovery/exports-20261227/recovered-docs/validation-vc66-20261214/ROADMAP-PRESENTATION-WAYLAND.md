# Feuille de route — branche expérimentale `experiment/wayland-presentation`

Branche locale créée sur `780ba030` (vc66), **aucun changement de code pour l’instant**.
Référence d’audit : `AUDIT-PRESENTATION-WAYLAND.md` (même dossier).
Règle permanente : `unlockAndPost` n’est **pas** une preuve de présentation physique
effective ; toute affirmation de fluidité exige des timestamps de présentation mesurés.

## Priorités
1. **Instrumentation de la présentation réelle** (sans changement de comportement) :
   compteurs par surface (commits, copies store, présentations, frames écrasées avant
   présentation, intervalles wl_callback), export dans le diagnostic du rootfs.
   Critère : pouvoir rejouer les runs Phase 4 (Nestopia Vulkan/llvmpipe/GLVND,
   Beetle) et comparer avant/après à métriques identiques.
2. **`wp_presentation` à timestamps fiables** : feedback `presented` sur le tick vsync du
   post Android, `discarded` pour les frames écrasées dans le store et les surfaces
   orphelines ; horloge `CLOCK_MONOTONIC` alignée sur les timestamps `wl_callback`
   actuels ; conserver l’identité du `wl_buffer` présenté au-delà de sa copie.
3. **Buffers et backpressure** : libération du `wl_buffer` seulement après présentation
   effective de son contenu, ou double `PixelStore` rotatif — à mesurer en latence
   (callback→présentation) et en risque de blocage client (garde-fous/timeout).
4. **Réduction des copies wl_shm** : blit direct pool→fenêtre Android quand non scalé
   (référence pool maintenue jusqu’à présentation, au lieu du store intermédiaire) ;
   conserver les rects de damage disjoints au lieu de la boîte bornante unique.
5. **Scaling/viewporter** : adoption `wp_viewporter` + `wp_fractional_scale_v1` pour
   découpler taille de buffer et échelle de sortie ; toute évolution de l’échelle
   annoncée (`wl_output.scale` = densité) testée en conformité Wayland (le serveur ne
   redimensionne pas les buffers clients ; `buffer_scale` reste l’état du client).
6. **Damage** : préserver les rects disjoints de bout en bout (store → dirty Android),
   mesurer le gain réel (les clients Mesa endommagent souvent la frame entière).

## Critères de non-régression (bloquants à chaque étape)
- **Xclipse** : `hardware-identity=true` (DRM+Vulkan), menu OFF/DIRECT/GLVND, probeScript
  durci vert, vulkaninfo RADV `0x144d:0x73a0`, glmark2 ES+Desktop, RA glcore/Vulkan,
  Beetle HW, Z2/Z3 surfaceless, métriques de pacing ≥ baseline Phase 4
  (moyenne/p95/%≥25 ms par backend), Pacman 423 inchangé.
- **Mali** : sélection `gpuKind` et scripts PanVK inchangés (tests unitaires), aucun
  changement aux chemins Mali dans le compositeur (buffers wl_shm identiques).
- **Adreno** : sélection Turnip et parsing `gpu_model` inchangés (tests unitaires),
  probeScript Turnip inchangé.
- **Transverse** : suite unitaire complète + lint Foss/Play, `owl-check` widgets,
  pas de nouveau keystore, aucun binaire graphique re-packagé sans réépinglage explicite.

## Hors périmètre pour l’instant
Aucune modification du compositeur, aucun rebuild APK, aucune publication v0.3 avant GO.

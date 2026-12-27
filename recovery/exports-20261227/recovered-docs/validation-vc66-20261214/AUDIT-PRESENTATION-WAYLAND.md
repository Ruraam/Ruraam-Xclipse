# Audit présentation Wayland (lecture seule, aucune modification)

Périmètre : serveur Wayland maison du launcher — `wayland/Compositor.kt`,
`WaylandServer.kt`, `WindowRenderer.kt`, `BufferDamage.kt`, `cpp/wlbridge.c`
(`storeCopy`, fenêtre ANativeWindow). Aucun code modifié.

## Chaîne de présentation constatée
1. Client : `wl_surface.attach(commit)` → `Surface.commit()` (`Compositor.kt:172`).
2. Copie CPU différée (`client.defer`) : `Native.storeCopy` dédommage les rects
   `damage_buffer` + `damage` (mis à l’échelle, clampés) depuis le pool shm vers un
   `PixelStore` possédé par le compositeur (swizzle ARGB→RGBA, `wlbridge.c:174ff`),
   puis `buffer.release()` **immédiatement après la copie**, avant toute présentation.
3. `contentChanged/surfaceCommitted` → `WindowRenderer.requestFrame()` : coalescence
   par `AtomicBoolean`, callback Choreographer posté sur le thread `wl-render`.
4. Au tick vsync : throttle `MIN_INTERVAL = 12,5 ms` (1e9/60×3/4, `WindowRenderer.kt:250`)
   qui reposte le callback sans rien présenter si <12,5 ms depuis la frame précédente ;
   sinon `buildScene` (échelle = `output.scale × fitScale` plafonnée à la fenêtre Android),
   `collectDirty` (dommage bornant des stores → rect sale fenêtre ; `BufferDamage` suit,
   par empreinte canari du buffer ANativeWindow, les rects manqués par ce buffer),
   `draw` : `ANativeWindow_lock`, repaint des rects manqués, `windowClear` du rect sale,
   `windowBlit` par calque (memcpy si non scalé/opaque, sinon plus proche voisin par pixel),
   `windowEnd` (`unlockAndPost`).
5. Après le post : `flushFrames(temps Choreographer)` envoie `wl_callback.done(ts)` puis
   supprime l’objet callback (`Compositor.kt:257`).

## Constates
- **Pas de backpressure de présentation** : le buffer client est libéré dès sa copie dans
  le store ; plusieurs commits entre deux ticks s’écrasent dans le même `PixelStore`.
  Les frames intermédiaires ne sont jamais présentées (perte visible en saccades),
  et la cadence mesurée (8–14 % d’intervalles ≥25 ms, tous backends y compris llvmpipe)
  est la signature de ce pipeline : throttle 12,5 ms sur écran 120 Hz + coalescence +
  phase du commit client vs tick vsync.
- **Surdimensionnement Vulkan** : `wl_output.scale` = `displayMetrics.density` (3, `Runtime.kt:506`)
  ; Vulkan WSI pose `buffer_scale=3` → buffers 2655×2016 pour une fenêtre logique 885×672,
  copiés (swizzle CPU intégral, ~21 Mio/frame) dans le store puis re-scalés vers le bas par
  le blitter CPU (plus proche voisin). Le chemin GL/Zink, lui, ignore l’échelle (pas de
  viewporter) et reste à 885×672. Trois passes CPU par frame Vulkan (WSI→shm, storeCopy, blit).
- **Damage partiel** : implémentée de bout en bout (`damage_buffer`/`damage` → rects →
  copie partielle → rect sale → repaint partiel du buffer Android avec canaris), mais
  coalescée en **une seule boîte bornante** par store (`PixelStore.addDamage`), et les
  clients Mesa/WSI endommagent en pratique la frame entière.
- **Synchronisation** : pas de fence ; `ANativeWindow_lock` bloque le thread de rendu
  jusqu’à disponibilité d’un buffer SurfaceFlinger. Les callbacks sont émis après
  `unlockAndPost` avec le temps vsync Choreographer (domaine monotone cohérent avec
  `wl_callback.done`), mais sans mesure de la présentation effective côté SurfaceFlinger.
- **Sous-surfaces** : `set_sync/set_desync` sont des no-op ; la position est bien
  double-bufferisée sur le commit parent, mais un contenu de sous-surface commité avant
  le parent peut être associé à l’ancienne frame parente (déchirure entre calques possible).

## Faisabilité `wp_presentation`
Élevée dans cette architecture : le serveur est un dispatch protocolaire manuel
(`WaylandServer.globals`, classes `Resource` par interface). Ajouter
`wp_presentation` + les objets feedback suit le même patron ; l’horloge (`CLOCK_MONOTONIC`)
correspond au temps Choreographer déjà utilisé pour `wl_callback`. Les points à concevoir :
conserver l’identité du `wl_buffer` présenté (aujourd’hui libéré après copie), associer
chaque feedback à la frame vsync du post, marquer `discarded` les frames écrasées dans le
store avant présentation. Estimation : quelques centaines de lignes Kotlin + tests de
protocole existants à étendre. Bénéfice attendu : mesure vraie présenté/jeté côté clients
(Mesa WSI, RA) — pas un correctif de cadence en soi.

## Propositions (non implémentées)
1. `wp_presentation` + journalisation présenté/jeté pour corréler drops et vsync Android.
2. Rendre le throttle conscient du taux de rafraîchissement réel (période vsync de l’écran)
   plutôt que 12,5 ms fixe — arbitrage CPU/batterie déjà commenté dans le code.
3. Backpressure : ne libérer le buffer client qu’après ≥1 présentation de son store, ou
   double `PixelStore` rotatif pour ne pas écraser une frame non présentée (latence à mesurer).
4. Adopter `wp_viewporter`/`wp_fractional_scale` et/ou revoir l’échelle de sortie annoncée
   pour découpler taille de buffer et échelle d’affichage — toute modification de cadence ou
   de plafond de surface doit rester conforme à la sémantique Wayland (`buffer_scale` est
   l’état du client ; le serveur ne peut pas redimensionner ses buffers).
5. Conserver les rects de dommage disjoints dans le store (au lieu de la boîte bornante).
6. À terme, DMA-BUF (`zwp_linux_dmabuf`) pour supprimer les copies CPU — réserve actuelle :
   le compositeur n’expose que `argb8888/xrgb8888` en wl_shm.

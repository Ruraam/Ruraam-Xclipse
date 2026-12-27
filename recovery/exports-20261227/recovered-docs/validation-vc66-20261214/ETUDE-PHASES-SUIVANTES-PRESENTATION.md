# Étude des phases suivantes — présentation Wayland (aucune implémentation)

Base : audit `AUDIT-PRESENTATION-WAYLAND.md` + instrumentation Phase 1
(`PresentationTrace`, désactivée par défaut, branche locale
`experiment/wayland-presentation`). Aucun changement de comportement
n’est proposé ici sans mesures avant/après.

## 1. `wp_presentation` — conception
- Contrat : global `wp_presentation` (v1 ; v2 si `content_id` requis),
  objets feedback par frame callback, horloge `CLOCK_MONOTONIC`
  cohérente avec les timestamps `wl_callback.done` déjà émis
  (temps Choreographer).
- `presented` : émis au post Android (`unlockAndPost` effectif) avec le
  timestamp vsync ; `discarded` : frame écrasée dans le store avant
  présentation, fenêtre cachée, ou callback orphelin purgé.
- Travail requis : conserver l’identité du buffer présenté (aujourd’hui
  libéré juste après copie dans le store ; le `ShmPool` a déjà un
  compteur de références exploitable), file de feedback par surface
  parallèle aux frame callbacks, destruction propre des objets.
- Rappel : `unlockAndPost` + `done` ne prouvent pas la présentation
  physique (SurfaceFlinger arbitre ensuite) ; le feedback rapporte le
  point de présentation du compositeur, ce qui est la sémantique du
  protocole — à ne jamais présenter comme une preuve physique dans les rapports.

## 2. Backpressure / double store
- Option A (release-on-present) : ne pas envoyer `wl_buffer.release`
  avant que le contenu copié ait été présenté ≥1 fois. Effet : le client
  (pool fini, typiquement 3 buffers Vulkan) se bloque naturellement.
  Risques : fenêtre masquée → client bloqué ; prévoir un timeout de
  rétention avec `discarded` + release forcé.
- Option B (double `PixelStore` rotatif) : le commit écrit dans le store
  non présenté pendant que l’autre est en cours de blit/présentation.
  Coût mémoire ×2 le store (surface Vulkan 2655×2016 ≈ 21 Mio → ~42 Mio
  par surface) ; supprime l’écrasement de frame non présentée sans
  bloquer le client. Latence +1 frame.
- Choix à trancher après mesures Phase 1 (taux d’écrasement actuel).

## 3. Réduction des copies wl_shm
- Aujourd’hui : copie WSI GPU→shm, `storeCopy` CPU (swizzle), blit CPU
  (rescale voisin, ou memcpy si non scalé). Piste : blit direct depuis le
  pool maintenu référencé jusqu’à présentation (supprime la passe store
  quand non scalé ; la conversion de format reste au blit).
- Le dommage disjoint (rects multiples conservés au lieu de la boîte
  bornante) n’aide que si les clients le produisent : Mesa WSI/Zink
  endommage la frame entière en pratique — gain attendu faible pour les jeux,
  réel pour les clients texte/UI.

## 4. Scaling / viewporter
- Conformité : `wl_surface.set_buffer_scale` est un état client ; le serveur
  ne peut pas redimensionner les buffers. Les leviers conformes sont
  l’échelle annoncée sur `wl_output` (impacte tous les clients, texte compris)
  et l’adoption de `wp_viewporter` + `wp_fractional_scale_v1`, qui
  permettent aux clients (Mesa WSI) de découpler taille de buffer et
  échelle d’affichage proprement. À évaluer avec la matrice de conformité
  des clients existants (RA, glmark2, terminaux) avant tout changement.

## 5. DMA-BUF / zéro-copie (faisabilité, long terme)
- Le compositeur n’annonce que `argb8888/xrgb8888` en wl_shm. Un chemin
  DMA-BUF exigerait d’exposer des formats/modifiers `zwp_linux_dmabuf_v1`
  adossés à des `AHardwareBuffer` Android importables par Mesa dans le
  guest PRoot (fds, SELinux, gralloc) — chantier séparé, hors ROADMAP
  courte. Aucun gain ne doit être promis avant une sonde de faisabilité.

## Critères de passage d’une phase à l’autre
Chaque phase proposée ne démarre qu’avec : métriques Phase 1 rejouées
avant/après à protocole identique, non-régression Xclipse/Mali/Adreno
(identité vc66, modes, scripts, suites unitaires + lint), et GO explicite.
La cadence des callbacks et les dimensions de surface clientes ne sont
jamais modifiées arbitrairement.

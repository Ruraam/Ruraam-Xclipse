# Validation matérielle vc66 — matrice PASS/FAIL/NOT RUN (2026-12-14)

Environnement : PRoot expérimental `dev.omalauncher.xclipseexp`, app vc66
(`1.20.0-ruraam-0.3.0-glvnd-fix66`, process démarré 19:36), logs bruts sous
`logs/{glvnd,direct,off,glvnd-return}/` et `logs/diag-vc66/`.
Aucun push, aucune PR touchée, aucune transaction Pacman, aucun gel de baseline.
Les modes ont été sélectionnés **dans les paramètres** à chaque transition
(bundle restagé horodaté par l'app à chaque bascule : DIRECT 19:49:13,
GLVND 19:53:15, DIRECT 19:54:08). L'env GLVND a été héritée telle quelle de la
session proot lancée par l'app ; les envs DIRECT/OFF, appliquées par processus
aux binaires de test, sont celles calculées par `activate()`/`zinkModeEnv()`
dans le code (session agent figée à 19:36, aucun chemin inventé).

## Matrice

| # | Contrôle | Verdict | Preuve / réserve |
|---|---|---|---|
| 1 | `hardware-identity=true` (DRM+Vulkan) | **PASS** | drm-version true, drm-dev-info true, native-vulkan true ; lib installée `cf280b2f…`, stages 0xff/0xdb canaris OK |
| 2 | Menu GPU Xclipse réapparu | **PASS** | Visuel propriétaire confirmé à chaque bascule (ligne GPU + OFF/DIRECT/GLVND) ; chemin code `supported=true` + `isXclipseExperimental` |
| 3 | Sysfs synthétique auto-préparé | **PASS** | Marker + uevent synthétiques présents dès 19:36 ; fixture launcher vérifiée non modifiée par P7 |
| 4 | probeScript RADV renforcé | **PASS** | Activation vc66 réussie (ICD + bundles présents, env RADV des proots) : les greps vendor **et** device bloquants sont verts sur le RADV réel |
| 5 | Vendor GLVND Mesa 27 chargé | **PASS** | `calling init: …/ruraam-glvnd/lib/libEGL_mesa.so.0` + `libgallium-27.0.0-devel.so` (LD_DEBUG), renderer Zink Mesa 27.0.0-devel |
| 6 | Vulkan RADV (tous modes) | **PASS** | `AMD Radeon Graphics (RADV MAGELLAN CARL)`, vendor `0x144d`, device `0x73a0`, `DRIVER_ID_MESA_RADV`, api 1.4.368 |
| 7 | OpenGL ES 3.2 | **PASS** | GLVND/DIRECT : Zink/RADV Mesa 27 ; OFF : llvmpipe Mesa 26.3.1 (attendu, Zink désactivé) |
| 8 | OpenGL Core 4.6 | **PASS** | eglinfo Core+Compat 4.6 (GLVND Mesa 27, DIRECT Mesa 27, OFF llvmpipe Mesa 26) ; limites RA/Qt en DIRECT §10/13 |
| 9 | Appels directs libGL | **PASS** | glmark2 desktop + RA glcore + Qt (voir réserves DIRECT) |
| 10 | RetroArch glcore non patché (master-unpatched) | **GLVND PASS / DIRECT FAIL / OFF PASS(SW)** | GLVND 300f 4.6 Core Mesa 27 ; DIRECT segfault 139 `Vendor: (null)` — réserve préexistante de la limitation direct-libGL, reproduite à l’identique ; OFF llvmpipe fonctionnel |
| 11 | RetroArch Vulkan (stock) | **PASS** (3 modes) | GPU0 RADV MAGELLAN, 300f, sorties propres |
| 12 | Beetle PSX HW | **GLVND PASS / DIRECT PASS / OFF NOT RUN** | GLVND : HW glcore forcé 600f ; DIRECT : HW Vulkan natif 600f ; firmware absent (réserve inchangée, HLE) |
| 13 | Qt6 (qt-test) | **GLVND PASS / DIRECT FAIL / OFF PASS** | GLVND 4.6 Compat Mesa 27 ; DIRECT `(null)/(null)/(null)` exit 0 — réserve préexistante reproduite ; OFF llvmpipe 4.6 |
| 14 | Glmark2 | **PASS** (3 modes) | ES2 480×600 + Desktop shading : GLVND 74/202 + 233 FPS ; DIRECT 116/234 + 261 ; OFF llvmpipe 10/324 + 139 |
| 15 | P7 offscreen | **PASS** | Harnais d’origine (fixture vérifiée non modifiée) : TARGET `0x144d:0x73a0 render=226:128`, VERIFY 4096/4096, garde de soumission OK |
| 16 | Z2 clear surfaceless | **PASS** GLVND+DIRECT | VERIFY mismatch=0, RUN success=1 |
| 17 | Z3a triangle | **PASS** GLVND+DIRECT | RUN success=1 |
| 18 | Z3b texture | **PASS** GLVND+DIRECT | RUN success=1 |
| 19 | Z4 multiframe (Z4b 120f Wayland) | **PASS GLVND / NOT RUN DIRECT** | 120 frames présentées en GLVND ; non rejoué en DIRECT dans cette session |
| 20 | Z5 lifecycle + desktop-final | **PASS** GLVND+DIRECT | Lifecycle surfaceless : réouverture EGL OK ; desktop-final : RUN success=1 dans les deux modes — le segfault 139 symétrique du postinstall vc62 n’est pas reproduit avec ces invocations surfaceless (réserve historique documentée, invocation différente possible) |
| 21 | Modes depuis les paramètres, sans env manuelle | **PASS** | Séquence GLVND→DIRECT→OFF→GLVND→DIRECT uniquement par les réglages ; bundles restagés par l'app à chaque bascule (horodatages) |
| 22 | Retour GLVND→DIRECT | **PASS** | Testé deux fois (19:49 et 19:54), staging DIRECT par l'app, batterie verte hors réserves §10/13 |
| 23 | Persistance après redémarrage | **PASS prefs/UI / NOT RUN process** | DIRECT conservé après relance confirmé par l'utilisateur + bundle 19:54:08 ; mais le process app (pid 5728, démarré 19:36) n’a pas été recréé et le diagnostic n’a pas été réécrit (mtime 19:36) : un vrai force-stop+relaunch reste à prouver avant tout gel |
| 24 | Pacman 423 après chaque transition | **PASS** | 423 vérifié après GLVND, DIRECT, OFF, retour GLVND et en fin de session (liste courante post-montées auto du 14/12, aucune transaction de validation) |
| 25 | Widgets | **PASS** | 22/22 `owl-check` verts |
| 26 | Thème/style/home | **PASS** | `style.toml`/`layout.toml` présents (SHA relevés), thèmes `nord`/`android-time`, fonds présents, widgets rendus avec le thème live |
| 27 | Ghostty | **PASS** | `libterminal.so` chargé dans le process app ; la session terminal de validation elle-même fonctionne |
| 28 | Sherpa | **PASS présence / NOT RUN vocal** | `libsherpa-onnx-jni.so` + `libonnxruntime.so` dans l'APK vc66 ; interaction vocale non exerçable en headless (micro/UI) |
| 29 | Données utilisateur | **PASS** | Installation par-dessus vc65 sans désinstallation : rootfs, widgets, thèmes, saves RetroArch et configurations préservés |

## Verdict

Les deux seuls FAIL sont les réserves préexistantes et reproduites à l’identique
de la limitation direct-libGL en mode DIRECT (RA glcore segfault, Qt `(null)`) —
aucune régression vc66. Le point ouvert principal est le redémarrage process
réel (§23) : à prouver par force-stop + relance avant tout gel de baseline.

**Aucun push, aucune PR touchée, aucune transaction Pacman, aucun gel de
baseline avant votre GO.**

## Complément Phase 4 (observations propriétaire, investigation en cours)

- Nestopia (240pee) : compteur ~60 FPS mais scintillement/tremblement perceptible et zones sombres.
- Nestopia : aucun son entendu.
- Beetle PSX HW : cube correctement rendu, mais saccades/coupures visuelles malgré ~55 FPS annoncés.
Séparer réussite du rendu (framebuffer correct), fluidité visuelle (pacing présentation) et audio.

## Complément Phase 4 — pacing, wl_shm, audio, persistance réelle, envs par mode (investigation, aucune modification)

Observations du propriétaire intégrées au § précédent (Nestopia scintillement + zones sombres + pas de son ; Beetle saccades malgré ~55 FPS). Investigation séparant rendu (framebuffer), fluidité (pacing de présentation) et audio.

### Pacing Wayland mesuré (timestamps `wl_callback.done`, WAYLAND_DEBUG=client, 900 frames Nestopia / 600 Beetle)
| Run | Moyenne | Médiane | p95 | ≥25 ms | Max |
|---|---|---|---|---|---|
| Nestopia Vulkan RADV | 17,79 ms | 17 | 33 | 88 (9,6 %) | 50 |
| Nestopia GL llvmpipe (OFF) | 17,38 ms | 17 | 25 | 74 (8,1 %) | 42 |
| Nestopia GL Zink GLVND | 18,00 ms | 17 | 25 | 124 (13,6 %) | 50 |
| Beetle PSX HW Vulkan | 17,86 ms | 17 | 33 | 90 (14,4 %) | 59 |

Le compteur FPS de RA compte les frames produites, pas la cadence présentée. L’irrégularité existe aussi en rendu logiciel (llvmpipe) à contenu et fenêtre identiques : la composante commune est le chemin de présentation wl_shm du compositeur, pas RADV seul. GLVND est légèrement plus irrégulier en %≥25 ms, même ordre de grandeur.

### wl_shm / surfaces
Vulkan RA : surface imposée 2655x2016 BGRA8888, 3 images swapchain (~21 Mio/image copiée en wl_shm). GL glcore (scale1) : 885x672. Le compositeur n’expose ni `wp_presentation`, ni `wp_viewporter`, ni `wp_fractional_scale` : aucun retour de timestamp de présentation aux clients. Le scintillement plein écran Vulkan était déjà documenté en Phase 4A (framebuffer correct, présentation défaillante).

### Audio
Chaîne : RA (driver pulse, 48 kHz, buffer demandé 24576 obtenu 20480, taux core 47921 Hz resynchronisé) → sink `android` (module-pipe-sink vers `/run/user/0/audio.fifo`, s16le 48 kHz stéréo) → lecteur AudioTrack de l’app. Preuves : (1) bip 880 Hz explicite émis dans le sink par défaut, capturé au moniteur à pleine amplitude (RMS 6000, Goertzel) **et entendu par le propriétaire** ; (2) capture moniteur pendant Nestopia avec sink maintenu éveillé (flux silencieux concurrent) : burst d’init (pic 5159) puis silence numérique pendant tout le run — le pattern inactif de la 240p ne produit pas de programme audio. L’interface réseau RA n’expose que les commandes MENU_* (pas d’injection d’entrée core) : la navigation headless jusqu’au test audio de la suite reste **NOT RUN** (à valider au doigt sur le téléphone).

### Persistance après arrêt forcé réel
Processus Android recréé (pid 27255 démarré 20:08, contre 5728 à 19:36), diagnostic réécrit à 20:08:17 avec `hardware-identity=true` (3 sous-verdicts vrais), Pacman **423** après relance. Le mode persisté au force-stop était GLVND (bundle restagé 20:02:37) : le nouveau terminal de session a hérité l’env GLVND complète.

### Envs réellement héritées par de nouveaux terminaux (capturées dans /proc)
| Mode | Processus | LD_LIBRARY_PATH | __EGL_VENDOR… | GBM | MESA_LOADER |
|---|---|---|---|---|---|
| GLVND | session rouverte 20:08 | `…/ruraam-glvnd/lib:/usr/lib` | `…/ruraam-glvnd/…/50_ruraam.json` | `…/ruraam-glvnd/lib/gbm` | zink |
| OFF | bash pid 29325 (nouveau terminal) | — | — | — | — (VK ICD RADV seul) |
| DIRECT | bash pid 29809 (nouveau terminal) | `…/ruraam-zink/lib` | — | `…/ruraam-zink/lib/gbm` | zink |

Chaque bascule a été exécutée dans les paramètres (OFF supprime les deux bundles, DIRECT restagé 20:11:42) ; les envs correspondent trait pour trait à `activate()`/`zinkModeEnv()`.

### Causes démontrées / hypothèses / propositions
Démontrées : cadence `wl_callback` irrégulière tous backends y compris logiciel (composant compositeur commun) ; surface Vulkan 3× plus grande que GL scale1 (copies wl_shm ~21 Mio/frame) ; absence de `wp_presentation` ; chaîne audio fonctionnelle et silence du pattern inactif expliquant l’absence de son sur Nestopia au repos.
Hypothèses non tranchées : présentation des buffers wl_shm désynchronisée de la vsync Android (rotation/damage) causant les scintillements et flashes sombres — d’autant que la suite 240p contient des mires entrelacées qui scintillent par conception ; compteur FPS RA décorrélé de la présentation réelle (mailbox/swap interval).
Propositions (aucune implémentée, en attente de GO) : implémenter `wp_presentation` côté compositeur et journaliser les timestamps présentés/pour chaque buffer ; ne signaler le frame callback qu’après présentation Android effective (backpressure) ; plafonner la taille de surface WSI à la géométrie fenêtre (éviter le 3× wl_shm) ; optimisation damage partielle wl_shm ; côté RA, essais `video_swap_interval`/`threaded_video` en config utilisateur ; test audio programme par navigation tactile du propriétaire dans la suite 240p.


## Complément Phase 1 (vc67, 2026-12-14) — instrumentation et mesures comparatives

Protocole : `PROTOCOLE-PHASE1-PRESENTATION.md`. Trois répétitions par cellule,
températures batterie 36–39 °C relevées entreassistant lots, modes sélectionnés dans
les paramètres, envs DIRECT/OFF appliquées par processus depuis le calcul
`activate()`/`zinkModeEnv()` (session agent figée au spawn), GLVND héritée.
Instrumentation activée par fichier `wayland-trace.enable` (dossier style lié),
désactivée entre les lots ; snapshots bornés lus dans `wayland-trace.log`.
Ni `unlockAndPost` ni `wl_callback.done` ne sont présentés comme des preuves
de présentation physique.

### Callbacks wl_callback (agrégat 3 runs) — instrumentation OFF vs ON
| Scénario | OFF ≥25 ms | ON ≥25 ms | Lecture |
|---|---|---|---|
| Nestopia Vulkan | 1,2 % (méd. 17, p95 17-25) | 1,1 % | identique : surcoût trace non mesurable |
| Nestopia llvmpipe (gl) | 98,4 % (méd. 34-41, prod. lente) | 66,8 % | run OFF n°1 froid (cache shaders, 94 s) ; production-borne |
| Nestopia DIRECT (gl) | 88,2 % (méd. 33) | 83,7 % | production ~30 fps aux surfaces ×3 |
| Nestopia GLVND (gl) | 41,4 % (méd. 17-25) | 53,5 % | production ~40 fps, variance inter-runs |
| Beetle Vulkan 600f | 14,8 % (p95 33) | 15,1 % | inchangé par la trace |
| Multiframe 120f DIRECT/GLVND (OFF) | 48,0 % / 48,0 % (médiane 42 ms) | NOT RUN trace | sonde à cadence propre ~24 fps présentés |

Références Phase 4 (vc66, glcore+scale1) : llvmpipe 8,1 %, Vulkan 9,6 %,
GLVND 13,6 %, Beetle 14,4 % — non directement comparables aux runs GL
ci-dessus (surfaces ×3 sans scale1, production différente).

### Snapshots trace (par lot activé, jusqu’à la désactivation en cours de run)
- Vulkan : copies 8862 ms/2367 (3,7 ms moy., max 42), draws 12935 ms/2376 (5,4 ms),
  écrasements 0, callbacks présentés 2367/2367, latence commit→callback ≤17 ms : 1731.
- llvmpipe : copies 6171/2189 (2,8 ms), draws 7321/2203 (3,3 ms), écrasements 0.
- DIRECT : copies 16674/2126 (**7,8 ms moy.**), draws 16027/2136 (7,5 ms),
  blits scalés 2126/2126 (chaque frame re-scalée), écrasements 0.
- GLVND : copies 12999/2188 (5,9 ms), draws 13994/2198 (6,4 ms),
  dernier buffer 1440×2991 (surface pleine écran), écrasements 0.
- Beetle Vulkan : copies 6818/1531 (4,5 ms), draws 12543/1536 (8,2 ms),
  blits scalés 1530/1530, écrasements 0.
- Glmark2 (activation) : copies 10381/3332 (3,1 ms), **écrasements 323/3332 (9,7 %)**
  — seul producteur non auto-régulé par callbacks observé.
Attente de lock négligeable partout (8–28 ms cumulés par lot).

### Goulets démontrés (classés)
1. **Surdimensionnement des surfaces** (×3 via `buffer_scale`) : la copie wl_shm
   (3–8 ms) + le blit scalé (5–8 ms) approchent le budget 16,7 ms à eux seuls en
   DIRECT/Beetle — c’est le facteur limitant de production des modes GL ci-dessus,
   devant le rendu GPU lui-même.
2. **Écrasement store** uniquement pour les producteurs non régulés par callbacks
   (glmark2 9,7 %) ; RA s’auto-régule (0 écrasement partout).
3. **Cadence callback** irrégulière résiduelle à production rapide (Beetle 14,8 % ≥25 ms
   même en Vulkan à 1,2 % sur Nestopia) : corrélation avec le temps de production
   par frame, pas avec la trace (ON ≈ OFF).
Surcoût instrumentation : non détectable sur les callbacks (Vulkan ON ≈ OFF à 0,1 pt près ;
walls identiques) ; coût borné aux compteurs horodatés quand activée, nul quand désactivée
(test unitaire + snapshot absent par défaut vérifié).

### Audit db.lck (PR #543, lecture seule)
Sémantique flock confirmée entre processus indépendants (preneur en échec pendant
détention, succès après libération, fichier présent ≠ verrouillé — le test unitaire
`tryLock` couvre le même mécanisme). Fenêtre TOCTOU résiduelle identifiée dans le
code préparé : le `finally` ferme le verrou **avant** de supprimer `db.lck` ; entre les
deux, une nouvelle transaction pourrait verrouiller le fichier puis se le voir
supprimer sous elle. Correction proposée (non appliquée, en attente de GO) :
supprimer le `lockFile.delete()` du `finally` (un fichier de verrou déverrouillé est
inoffensif pour la transaction suivante) ou le déplacer avant la libération — la
première option élimine la fenêtre. Aucune modification ni push de la PR dans cette phase.


## Complément Phase 1 (vc67, mesures normalisées + audit libalpm)

### Mesures normalisées (surfaces GL 885×672 via scale1, caches préchauffés par un run écarté)
Callbacks wl_callback, instrumentation OFF (2 runs mesurés) vs ON (1 run, activation par fichier avant échauffement) :
- llvmpipe : OFF 5,8 % / 10,2 % ≥25 ms (moy. 17,2/17,6) ; ON 6,3 % (17,1) — l’écart vc67 brut (98,4 % OFF en surface ×3 à froid) était un artefacts de dimension + cache froid, pas de l’instrumentation.
- GLVND (glcore scale1) : OFF 29,6 % / 30,9 % (19,5) ; ON 39,1 % (20,5) — un seul run ON, variance inter-runs du même ordre, surcoût non concluable.
- DIRECT (gl, surface pleine 1440×2991 faute de scale1 effectif) : OFF 28,2 % / 15,2 % ; ON 21,7 %.
- Copies wl_shm (trace ON, par megapixel) : llvmpipe 0,66 ms/frame à 885×672 (1,1 ms/MP) ; GLVND 2,6 ms/frame (4,4 ms/MP, variance thermique) ; DIRECT 4,5 ms/frame à 1440×2991 (1,0 ms/MP) ; Vulkan (vc67, 2655×2016) 0,70 ms/MP. Le coût de copie compositeur est un coût mémoire proportionnel à la surface, commun aux backends.
Surcoût propre de l’instrumentation : non détectable au-delà de la variance inter-runs dans ce protocole (Vulkan ON≈OFF à 0,1 pt). Aucune conclusion générale d’absence de surcoût n’est tirée des seuls runs Vulkan.

### Audit libalpm (PR #543 non modifiée dans cette phase)
Versions installées : pacman 7.1.0.r9.g54d9411-4, libalpm 16.0.1. Source auditée au commit exact `54d94116164b…` : le verrou est la **création exclusive** du fichier (`open(O_WRONLY|O_CREAT|O_EXCL, 0000)`, handle.c:139), sans aucun `flock` ; le déverrouillage est `close()` puis `unlink()` (alpm_unlock). Preuves empiriques sur base factice isolée (supprimée ensuite, 423 réels intacts) :
- pendant une vraie transaction pacman concurrente : un `flock(LOCK_EX|LOCK_NB)` **réussit** (libalpm ignore flock — le tryLock de la première version de la branche ne détectait pas la transaction vivante), tandis qu’une création `O_EXCL` échoue EEXIST (détection correcte) ;
- un `db.lck` présent bloque la transaction suivante même sans détenteur (fichier périmé = transaction refusée, d’où le nettoyage du stale lock par l’app).
Correctif préparé localement sur la branche PR (commit `7785668a`, non poussé) : remplacement du tryLock par le même protocole token que libalpm (création exclusive tenue pendant tout le cleanup, séquence close→unlink identique à libalpm, abort si le token existe). Fenêtre résiduelle analysée : entre notre close et unlink, une transaction démarrant échoue proprement sur EEXIST (sens sûr, à retenter) ; après unlink elle crée un fichier neuf — aucune exclusion cassée. Les deux processus flock indépendants ne prouvent donc pas la compatibilité libalpm : seul le protocole token la partage. Proposition supplémentaire non appliquée : ne pas supprimer le fichier stale du tout (un fichier déverrouillé est inoffensif) — à arbitrer au GO de push du correctif.


## Complément Phase 2 (consolidation vc67 + audit libalpm définitif + P-A/P-B préparées)

### Audit libalpm (remplace la conclusion flock de la section Phase 1)
Versions installées : pacman 7.1.0.r9.g54d9411-4, libalpm 16.0.1. Source auditée au
commit exact `54d94116164b…` : verrouillage par `open(db.lck, O_WRONLY|O_CREAT|O_EXCL, 0000)`
(handle.c:139), déverrouillage `close()` puis `unlink()` — aucun flock. Preuves sur base
factice isolée avec le vrai pacman (supprimée après, base réelle intacte à 423) :
token tenu → pacman refuse (`unable to lock database`) ; token retiré → il procède ;
pendant une transaction réelle, `flock(LOCK_EX|NB)` réussit (libalpm ignore flock) alors
que la création O_EXCL échoue EEXIST ; transaction tuée par SIGKILL → `db.lck` périmé
(mode 0000) + entrée mtree-only (signature #273 reproduite), puis après retrait du stale
au point de vie sûr (prepare/stop après killAll), cleanup tokenisé, réinstallation de
récupération et transaction suivante normales, `-Qk` propre. Correctif PR #543 mis à jour
en conséquence (protocole token identique à libalpm, commit local `7785668a` poussé en
fast-forward dans le merge `94c88441`, commentaire technique publié) ; la fenêtre
close→unlink ne peut que faire échouer proprement un démarrage concurrent, jamais
casser l’exclusion (le fichier existe encore pendant la fenêtre, comme chez libalpm).

### Mesures normalisées vc67 (surfaces GL 885×672 scale1, caches préchauffés, 36–39 °C)
Callbacks wl_callback — OFF (trace désactivée) vs ON (mesure unique par backend) :
llvmpipe 5,8–10,2 % ≥25 ms (OFF) contre 6,3 % (ON) ; GLVND 29,6–30,9 % contre 39,1 % (1 run) ;
DIRECT (surface pleine 1440×2991 faute de scale1 effectif via le driver gl) 15,2–28,2 % contre 21,7 %.
L’écart llvmpipe de la première série vc67 (98,4 %) était dû à la surface ×3 et au cache
froid — normalisé, la production llvmpipe est comparable aux autres. Coûts copie mesurés
par la trace : ~0,66 ms/frame à 885×672 (llvmpipe), 2,6 ms (GLVND scale1), 4,5 ms (DIRECT
pleine surface), 3,7 ms à 2655×2016 (Vulkan) — soit ~0,7–1,1 ms/Mpixel, borne mémoire CPU
de la copie wl_shm, commune aux backends. Surcoût d’instrumentation : non détectable
au-delà de la variance inter-runs dans ce protocole (Vulkan ON≈OFF à 0,1 pt près) —
ce n’est pas une preuve générale d’absence de surcoût.

### Optimisations préparées sur `experiment/wayland-presentation` (aucun rebuild APK)
- **P-B** (`cd7dd01e`) : saut du remplissage `windowClear` uniquement si la couverture
  opaque complète du rect sale est démontrée par soustraction de rectangles (toute
  incertitude → chemin actuel) ; nouveau natif `windowSetDirty` (pose le clip sans fill).
- **P-A** (`1c1fc1c9`) : blit direct pool→ANativeWindow pour surface mono-calque opaque
  à dommage complet (rétention du buffer sous référence pool, swizzle+scale fusionnés
  en une passe dans `windowBlitShm` avec garde SIGBUS, fallback store resynchronisé
  synchronement si inéligible ou en échec de blit) ; verrou dédié `fastLock` entre thread
  client (commit/relâche) et thread de rendu (blit) pour empêcher toute réutilisation
  concurrente du buffer pool.
Chaque optimisation est activable séparément sans recompilation (fichiers
`wayland-opt-pb.enable` / `wayland-opt-pa.enable` dans le dossier style, revérifiés
périodiquement), désactivée par défaut, et testable isolément au protocole
(vc67 off/on, vc68 PB seule, PA seule, PA+PB) — à exécuter après un GO de compilation vc68.

## Complément vc68 (optimisations P-A/P-B, instrumentation, mesures comparatives)

Installation vérifiée : APK signé vc68 (SHA-256 `29ae0f0e…`, certificat
`bf8453e0…02f2`, v2, entrées identiques à l’unsigned exporté `a1ee6127…`),
`hardware-identity=true` réécrit au lancement, Pacman 423 avant/après,
widgets/Ghostty/Sherpa/données intacts, P-A/P-B et trace désactivées par
défaut (aucun fichier d’activation présent au démarrage).
Protocole : `PROTOCOLE-PHASE1-PRESENTATION.md` — 3 répétitions/cellule,
caches préchauffés par un run écarté, températures 36–43 °C relevées entre lots,
dimensions identiques pour les modes GL scale1 (885×672 ; DIRECT gl en surface
pleine 1440×2991 faute de scale1 effectif via le pilote gl), Vulkan à sa surface
×3 native (normalisation par Mpixel pour les copies). Référence vc66/vc67 archivée
(Phase 4) : llvmpipe 8,1 %, Vulkan 9,6 %, GLVND 13,6 %, Beetle 14,4 % ≥25 ms —
mesurées dans des conditions différentes (driver glcore+scale1), à ne pas confondre
avec les cellules ci-dessous.

###Callbacks ≥25 ms (agrégats 3 runs) et coûts trace (snapshots par lot)
| Backend | OFF | P-B | P-A | P-A+P-B |
|---|---|---|---|---|
| Nestopia Vulkan | 9,7 % | 3,3 % | 16,5 % | 53,6 %* |
| Nestopia llvmpipe | 8,8 % | 8,4 % | 9,3 % | 8,1 % |
| Nestopia DIRECT | 69,3 % | 68,7 % | 89,5 % | 87,5 % |
| Nestopia GLVND | 32,9 % | 34,5 % | 38,7 % | 37,7 % |
| Beetle Vulkan | 32,7 % | — | 46,3 % | 52,8 % |
*run3 de la cellule both/Vulkan interrompu par un crash RA au démarrage de surface
(23 callbacks, exclu de l’agrégat ci-dessus pour both : 991/1848) — voir ci-dessous.

Copies store par frame d’instrumentation : P-A élimine 94–100 % des copies
(Vulkan 107/2597, llvmpipe both 0/2671, DIRECT both 0/2377, GLVND both 0/2639,
Beetle both 0/1776) pour un coût blit direct par pixel supérieur au blit store
(memcpy/swizzle optimisé) : draws Vulkan PA 7,8 ms vs OFF 6,6 ms, DIRECT PA 8,9 ms
vs OFF 7,4 ms — d’où la cadence dégradée en P-A sur les surfaces ×3/pleine surface,
malgré la copie éliminée. P-B supprime le remplissage du rect sale : draws
Vulkan 5,3 ms (vs 6,6 OFF) et DIRECT 6,1 ms (vs 7,4), sans effet mesurable à
885×672 (llvmpipe 4,5 ms dans les deux cas). Glmark2 : aucun mode en régression,
scores PA/both ≥ OFF dans la plupart des cellules (bruit ±10 %).

### Intégrité visuelle et sécurité native
- Pixel-exact : hashes des captures Nestopia identiques entre OFF/P-B/P-A/both
  pour llvmpipe, DIRECT et GLVND (mêmes dimensions) ; Vulkan OFF/P-B/P-A identiques,
  both capturé à une résolution de surface différente (2654×2016) avec contenu
  identique (luma moyenne 173,5 vs 174,9). Frames de la sonde multiframe
  bit-identiques entre toutes les configurations DIRECT/GLVND.
- Utilisateur : aucune différence visuelle perçue pendant les runs optimisés.
- Un segfault RA isolé au démarrage de surface en cellule both/Vulkan (commit
  initial vide, avant tout blit rapide) n’a pas été reproduit sur 5 runs suivants
  en P-A+P-B activées ni sur les runs suivants de toutes les cellules : classé
  transitoire de négociation de surface RA/compositeur (famille préexistante
  « Surface has no formats »), processus app intact, aucun SIGBUS ni deadlock observé.
- Fallbacks P-A exercés à chaque frame inéligible/partielle (copies restantes
  comptées par la trace) ; bascules répétées des fichiers d’activation sans
  recompilation ni crash pendant toute la session.

### Recommandation (en attente de GO)
P-B est conservative et gagne au temps de draw sur les grandes surfaces sans
aucune régression mesurée : candidate à l’activation par défaut dans un futur vc69
après les répétitions du protocole. P-A élimine bien la copie store mais son blit
direct par pixel est plus lent que le blit store sur les surfaces ×3/pleines :
à conserver opt-in expérimentale, avec piste d’optimisation ultérieure
(swizzle/scale vectorisés NEON dans `windowBlitShm`) avant toute reconsideration
en défaut. Aucune optimisation n’a été activée par défaut dans le vc68 livré.

## Phase 3 (2026-12-15) — consolidation P-B, P-A2 natif, préparation vc69

### A. Gel vc68
Bundle `releases/v0.3.0-wayland-opt68-exp/` scellé : signé `29ae0f0e…`,
unsigned `a1ee6127…`, sources Git `95b094f5`, preuves vc68, manifeste
171 fichiers vérifié (`SHA256SUMS` OK). Restauration testée : extraction de
l’archive, `wlbridge.c`/`Compositor.kt`/`WindowRenderer.kt`/`build.gradle.kts`
identiques au commit. vc66 stable revérifié intégralement (manifeste complet
OK, 0 écart) ; vc67 préservé (`7baa829e…`, `/sdcard/Download/Ruraam-Xclipse/wayland-trace67/`).
Le segfault RetroArch isolé vc68 reste **non reproduit, cause non démontrée**
(classé transitoire de négociation de surface préexistant).

### B. Validation complète de P-B
| Scénario | Résultat |
|---|---|
| Beetle Vulkan P-B seule (3×600f) | callbacks ≥25 ms : OFF 32,8 %, **P-B 32,9 %** (neutre), P-A 46,3 %, both 52,8 % ; draws P-B ≈ OFF |
| Multicouche/transparence réelle (client wl_shm ad hoc : parent opaque + sous-surface ARGB translucide, damage partiel 1 frame/3) | 120f exit 0 en OFF/P-B/P-A/both ; P-A inéligible par construction (`children.isEmpty()` requis) ; artefacts visuels observés **identiques en OFF** (défaut préexistant, pas une régression P-B/P-A) |
| Dommage partiel / clipping | wl-multi (damage buffer partiel alterné) + clients réels (rects INT32_MAX clampés) : aucun pixel résiduel nouveau ; captures Nestopia vc68 bit-identiques OFF/P-B/P-A/both (llvmpipe/DIRECT/GLVND, mêmes dimensions) |
| Redimensionnement / plein écran | RA `-f` 4320×9360 en P-A+P-B : exit 0 ; rejeu OFF : mêmes artefacts perçus (préexistant) ; cycles création/fermeture de surfaces exercés par des dizaines de runs |
| GLVND variance (3 répétitions/config, logs vc68) | inter-runs ≥25 ms : OFF 31,9–34,9 %, P-B 33,2–36,1 %, P-A 35,8–41,1 %, both 35,3–40,8 % ; moyennes 19,8–20,4 ms toutes configs. P-B neutre à 885×672 (remplissage négligeable), P-A légèrement défavorable |

Preuve d’innocuité P-B (code) : si le rect sale est intégralement couvert par
des couches opaques (store opaque sync au commit, ou fast buffer format 1),
chaque pixel sale est réécrit par la dernière couche opaque le couvrant avant
tout blend translucide au-dessus — le remplissage est donc redondant dans tous
les ordres de dessin. Réserve : si une couche « couvrante » échoue ensuite à se
synchroniser (pool invalide/SIGBUS), le pixel reste à l’ancienne frame repeinte
au lieu du fond — chemin pathologique client fautif uniquement.

**P-B passe donc candidate à l’activation par défaut** (aucune régression
mesurée sur 4 backends × Nestopia/Beetle/Glmark/multicouche, gains draw/callback
Vulkan 885→2655 et DIRECT pleine surface).

### C/D. P-A2 — audit, microbenchmarks entrelacés, décision
Audit du cycle de vie (inchangé par P-A2, les chemins restent synchrones dans
le blit verrouillé) : éligibilité P-A = mono-couche toplevel + format 0/1 +
damage complet ; rétention sous `fastLock`, blit sous `synchronized(pool)`
(les resize de pool attendent le même moniteur) ; release du buffer précédent
seulement après remplacement atomique sous `fastLock` ; garde SIGBUS active
sur tous les chemins (le `tmpRow` est alloué **avant** le `sigsetjmp` et libéré
dans tous les cas). Point durci : `blitFast` vérifie désormais
`offset + stride·height ≤ pool.size` avant lecture directe (fallback store sinon).

Microbenchmarks (`bench-blit-pipeline2.c`, clang `-O3`, rounds entrelacés
rotation des candidats, 5 runs, vérification pixel-exacte systématique ;
mêmes buffers pour hist/P-A générique/P-A2 ; attention : affinité proot
limitée aux cœurs 0–3, ordres de grandeur relatifs) :

| Cas | Historique | P-A générique | P-A2 retenu | Verdict |
|---|---|---|---|---|
| 480×600 x1 | 0,52 ms | **0,410 ms** | générique inchangé | déjà −21 % |
| 885×672 x1 | 1,26 ms | **0,96 ms** | générique inchangé | déjà −24 % |
| 1440×3120 x1 | 8,6 ms | **6,5 ms** | générique inchangé | déjà −24 % |
| x1 NEON explicite (tbl) | — | 0,96 ms | 1,03 ms (885²) | **rejeté** (−12 % vs scalaire auto-vectorisé) |
| 885×672 → ×2 | 7,3 ms | 11,6 ms | **réplication directe temp-row 2,3–2,9 ms** | ×2,9 vs hist |
| 885×672 → ×3 | 15,0 ms | 25,8 ms | **Bresenham point-fixe temp-row 8,5–8,7 ms** | ×1,8 vs hist |
| → /3 et /2 downscale | 10,7 / 5,7 ms | 3,5 / 3,3 ms | **stepping entier 2,3 ms** | −33 % vs générique |

Faits clés : (1) en x1 le générique P-A actuel bat déjà l’historique — aucun
chemin x1 ajouté ; (2) le NEON intrinsèque perd partout en rounds entrelacés
(les runs séquentiels qui le donnaient gagnant étaient un artefact de fréquence
CPU) — **aucun intrinsèque NEON retenu**, le scalaire `-O3` (flag explicite du
target `wlbridge`) est auto-vectorisé (`zip1/zip2` présents dans le `.so` vc69) ;
(3) l’upscale idéal ×3 est **faux en pixels** face au mapping historique en
point fixe tronqué (premier pixel répété 4×) — le Bresenham reproduit
exactement les bornes `ceil(j·65536/fix)` sans division ;
(4) aucun cas « copie directe identité » n’existe (les formats wl_shm 0/1
exigent tous le swizzle R/B vers le store). Code extrait de `wlbridge.c`
testé tel quel contre la référence générique : **2400 cas, 0 écart**
(géométries, clips partiels haut/gauche/bas, offsets, strides src/dst,
formats 0/1). Chemins retenus uniquement sous format 1 + conditions du banc ;
tout le reste retombe sur la boucle générique historique (blend ARGB inclus),
aucune autre architecture n’est contrainte (aucun intrinsèque).

### E. Préparation vc69 (unsigned, en attente de GO signature/installation)
Commits locaux branche `experiment/wayland-presentation` (aucun push) :
`8b0df205` P-A2 + bornes pool, `5fa88515` P-B par défaut
(`wayland-opt-pb.disable` = opt-out ; `wayland-opt-pb.enable` reste sans effet),
`a4a0650f` bump vc69. P-A2 reste derrière `wayland-opt-pa.enable` (désactivée
par défaut), cadence/callbacks/pilotes inchangés.
APK unsigned : `/sdcard/Download/Ruraam-Xclipse/wayland-opt69/Ruraam-Xclipse-v0.3.0-wayland-opt69-unsigned.apk`,
SHA-256 `ca0b065724df845347cd3c976d50b2733f06c9c7ae61d9fc2eafc610b42c209b`
(versionCode 69 vérifié par aapt2) ; `libwlbridge.so` extrait : chemins
spécialisés présents (malloc/memcpy + zip NEON auto-générés).
Contrôles : Foss 714 tests (seul échec : `WebSocketConnectTest`, timeout réseau
externe préexistant identique à vc68 ; 1 skipped) ; ciblés
`WaylandOptsTest`+`CommentPolicyTest` Foss **et** Play verts ; lint Foss/Play
0 erreur ; Pacman 423 avant/après ; app installée toujours vc68.

**NOT RUN** : suite Play complète vc69 (seuls les tests ciblés ont tourné en
Play) ; mesure sur appareil de P-A2 (nécessite l’installation vc69 — GO
signature/installation requis) ; microbenchmark sur gros cœurs (affinité proot
0–3) ; transitions resize pilotées par un client xdg dédié (couvertes par
plein écran RA + cycles de surfaces réels).

### Recommandation
Signer/installer vc69 en expérimental, refaire le protocole vc68 restreint
(3 configs : OFF-machine P-B défaut seul, P-A+P-B, P-A2 seul via PA) pour
mesurer le gain P-A2 sur appareil avant toute activation par défaut de P-A.
Risques résiduels : défaut visuel préexistant multicouche/plein écran
(identique OFF, à traiter séparément) ; cause du segfault RA isolé non
démontrée ; chemin P-B pathologique ci-dessus. Aucun push, aucune PR modifiée,
aucune transaction Pacman dans cette phase.

## Phase 4 (2026-12-15) — validation matérielle vc69 signé installé

Aucun changement de code, aucun rebuild, aucun push, aucune transaction.
Matrice : `run-vc69-batch.sh` (semantique vc69 : OFF = `wayland-opt-pb.disable`,
P-B = défaut sans fichier, P-A2 = `wayland-opt-pa.enable`), 3 répétitions +
warmup 300 écarté par cellule, logs `logs/vc69-compare/` (analyse :
`analysis.txt`). Batterie branchée pendant toute la matrice (17→27 %,
36–42 °C) — les comparaisons absolues avec vc68 (débranché) sont indicatives
seulement. État final restauré : aucun fichier d’opt/trace (P-B défaut on,
P-A2 off, trace off), app vc69 vivante, Pacman 423.

### Contrôles initiaux — PASS
Signé `838204f2…`, certificat `bf8453e0…02f2` v2, 462/462 entrées identiques à
l’unsigned `ca0b0657…` ; `hardware-identity=true` ; Pacman 423 ; 22 widgets ;
Ghostty (`libterminal.so`) et Sherpa (`libsherpa-onnx-jni.so`) présents dans
l’APK installé ; données utilisateur intactes. Défauts initiaux confirmés par
comportement (cellule P-B sans fichier = P-B on ; `pa` sans fichier = off).

### Géométries réelles (point de protocole critique)
Les buffers Vulkan sont **bistables selon la course de démarrage** au
configure xdg : OFF/P-B/run3-both = 1440×2991 (P-B : 1440×1359), P-A = 2655×2016 ;
`retroarch -f` (config `retroarch-vulkan.cfg` + `-f`) produit **4320×9360 —
identifié et exclu** de toute comparaison équivalente. llvmpipe/GLVND stables
885×672, DIRECT stable 1440×2991, Beetle stable 2637×2160. Comparaisons brutes
uniquement à géométrie identique ; métriques normalisées (ms/frame de draw,
Mpx/s par `scaledPixels`/`drawMs`) sinon.

### Résultats vc69 (callbacks ≥25 ms agrégés 3 runs ; draws = snapshot trace)
| Cellule | OFF | P-B | P-A2 | P-A2+P-B | draws OFF→P-A2 ms |
|---|---|---|---|---|---|
| Nestopia Vulkan | 5,7 % (1440×2991) | 10,9 % (1440×1359) | 29,5 % (2655×2016) | **0,9 %** (1440×2991, p99 17 ms) | 5,16 → 8,72 (géo. diff.) |
| Nestopia llvmpipe | 6,1 % | 7,0 % | 5,6 % | 5,6 % | 2,86 → 3,08 |
| Nestopia DIRECT | 30,6 % | 40,8 % | 91,5 % | 83,3 % | 5,52 → 9,47 |
| Nestopia GLVND | 16,1 % | 16,2 % | 24,2 % | 23,2 % | 3,94 → 4,62 |
| Beetle Vulkan | 22,0 % | 30,5 % | 44,7 % | 54,9 % | 8,92 → 11,26 |

Références archivées vc68 (débranché, mêmes cellules) : Vulkan 9,7/3,3/16,5/53,6*,
llvmpipe 8,8/8,4/9,3/8,1, DIRECT 69,3/68,7/89,5/87,5, GLVND 32,9/34,5/38,7/37,7,
Beetle 32,7/32,9/46,3/52,8 (*run3 crashé). L’ordre des cellules (off,pb,pa,both)
avec dérive thermique 36→42 °C défavorise systématiquement les dernières
configurations — à lire dans les écarts relatifs intra-backend.

**Utilisation des chemins spécialisés P-A2 : 0 % dans toute la matrice.**
Les géométries réelles sont soit x1 (885×672 GL scale1, 1440×2991 DIRECT/Vulkan),
soit fractionnaires (Beetle 2637→~1440, Vulkan P-A 2655→2654) : jamais le ×2
exact, le ×3 entier ni le downscale entier du banc. Sur appareil, P-A2 ≡ P-A
générique vc68 (copies éliminées : restantes 0–151 selon cellule = warmup +
fallbacks de resynchronisation ; overwrites 0 partout en matrice RA).
Les gains microbench (×2,9 en ×2, ×1,8 en ×3 sur petits cœurs) ne se
transfèrent **pas** aux géométries de ce compositeur — ils pourraient en
théorie s’engager pour de petites surfaces upscalées ×3 à la fenêtre (type
480×600 → 1440, cf. scores Glmark desktop P-A/both légèrement supérieurs :
médianes direct 266/262 vs 241, glvnd 246/263 vs 234 ; attribution non prouvable
sans compteur par chemin). Glmark2 : 36/36 runs exit 0, médianes ES/desktop
dans le bruit ±10 % sauf llvmpipe (P-B/both ES 140/133 vs OFF 152).

### Sécurité / non-régression
- **release/reuse** : `wl_buffer.release` ≈ `attach` (899–901 pour 900 frames)
  dans chaque run analysé ; alternance de 2 buffers du client sans blocage.
- **Destruction/recréation pools+surfaces** : chaque run RA/Glmark/multicouche
  est un cycle complet ; ~120 process clients dans la session, app unique
  vivante (pid stable), aucun crash applicatif.
- **Gardes SIGBUS + cas P-B couvrant défaillant (testé par injection)** :
  client ad hoc tronquant son memfd après commit (20 fautes/run) —
  P-A2+P-B : `abandoned=21`, P-B seule : `abandoned=20`, contrôles sans faute : 0 ;
  60/60 callbacks délivrés, reprise immédiate, aucun deadlock ni corruption
  durable (observation utilisateur : aucun défaut nouveau). Le pixel sale non
  couvert par la couche défaillante reste donc à l’ancienne frame repeinte —
  comportement dégradé borné, documenté, sans crash.
- **Correctness pixels** : captures Nestopia bit-identiques entre les 4
  configurations à géométrie égale (llvmpipe/GLVND `d0b16d8b…`, DIRECT +
  Vulkan 1440 `daccc929…`) ; P-A Vulkan à géométrie différente
  (2654×2016, luminance 173,6 vs 174,9). Frames du client multicouche
  complètes (1200/1200) en OFF/P-B/P-A2+P-B.
- **Resize xdg** : Glmark 480×600→800×400→320×240→480×600 exit 0 sous
  P-A2+P-B ; les tailles de buffer RA suivent les configure du compositeur
  (variabilité ci-dessus) sans rupture. Resize initié par le serveur sur une
  fenêtre existante : non produit par ce compositeur dans les logs.
- **Artefacts multicouche** : observés par l’utilisateur **identiques en OFF**
  sur vc69 comme vc68 — défaut préexistant du chemin de présentation,
  documenté séparément, non imputable à P-B/P-A2.
- **Échecs RA au démarrage** : un run3 both/Vulkan vc69 en exit 1 propre
  (« Surface has no formats » → « Failed to set video mode »), même famille
  que le segfault vc68 au même endroit ; cellule rejouée ensuite proprement
  (3/3). Cause non démontrée ; logs du run fautif écrasés par le rejeu.
  Un run3 P-B/GLVND vc69 a aussi duré 232 s (épisode externe de lenteur,
  classé outlier, cellule rejouée propre).
- **Play complète** : 710 tests, seul échec persistant `WebSocketConnectTest`
  (réseau externe préexistant) ; `TerminalSessionTest` échoué en suite,
  **vert en rejeu isolé** (flaky connu, comme en vc68).

**NOT RUN** : CPU% par cellule (pas d’échantillonnage dédié ; heap trace
47–88 Mio sans corrélation configuration) ; compteurs natifs par chemin
spécialisé (code figé — utilisation déduite des géométries) ; surfaces
transparentes au-delà du client ad hoc ; présentation physique (les callbacks
ne prouvent pas la présentation effective).

### Recommandation par optimisation
- **P-B (défaut vc69)** : **conserver**. Aucune corruption/régression
  d’intégrité sur toute la matrice et le test de faute ; effet perf neutre à
  favorable selon backend (draws DIRECT −12 %), callbacks bruités par la
  dérive thermique d’ordre. Risque résiduel borné et testé (frame stale sur
  client fautif uniquement).
- **P-A2 (opt-in)** : **conserver opt-in, ne pas activer par défaut**.
  Sur appareil il se comporte comme P-A générique (géométries réelles hors
  des cas spécialisés) : gain réel = suppression de la copie store
  (copies ≈0), mais draws et callbacks dégradés en DIRECT/GLVND/Beetle comme
  vc68. Aucun gain applicatif des chemins ×2/×3 démontré dans ce compositeur ;
  les conserver dans le code est sans risque mesuré (pixel-exact, gardes
  vérifiées) mais ne justifie pas une activation par défaut.
- **P-A comme défaut** : toujours déconseillé au vu de DIRECT/Beetle.
Aucun push, aucune PR modifiée, aucune transaction Pacman, état final par
défaut restauré (P-B on, P-A2/trace off).

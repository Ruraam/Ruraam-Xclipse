# Protocole comparatif Phase 1 — présentation Wayland (préparé, à exécuter après instrumentation)

Objectif : comparer llvmpipe, Vulkan RADV, Zink DIRECT et Zink GLVND à
contenu, résolution, configuration et conditions thermiques identiques,
sans confondre FPS produits, callbacks Wayland et images présentées.

## Conditions de départ (toutes les cellules)
- Appareil au repos ≥5 min entre runs lourds ; relever `omalauncher battery`
  (température) avant/après chaque run ; ne pas comparer de runs dont la
  température diffère de plus de 3 °C ; même état de charge branché/débranché.
- Même harness que Phase 4 : configs isolées `validation-phase4a-…/config/`,
  ROMs libres du dossier de validation, `--max-frames` borné, timeout externe.
- Mode sélectionné **dans les paramètres**, env du mode capturée sur un vrai
  nouveau terminal (environ `/proc/<pid>/environ`), jamais composée à la main
  (méthode Phase 4, traces dans le rapport vc66).
- Capture : `WAYLAND_DEBUG=client` → fichier, parsing des timestamps
  `wl_callback.done` (médiane, p95, p99, % d’intervalles ≥25 ms, max,
  callbacks/frame produit). Avec l’instrumentation Phase 1 (vc67
  éventuelle) : snapshot `PresentationTrace` (reçues/écrasées/soumises/
  abandonnées) en plus — les deux mesures se complètent, aucune ne prouve
  à elle seule la présentation physique.

## Matrice de runs (3 répétitions par cellule, médiane des 3)
| Contenu | llvmpipe OFF | Vulkan RADV | Zink DIRECT | Zink GLVND |
|---|---|---|---|---|
| RetroArch Nestopia 240pee.nes, 900 frames, Vulkan cfg / glcore cfg selon backend | ✓ | ✓ | ✓ | ✓ |
| Beetle PSX HW game.iso, 600 frames (Vulkan cfg ; glcore cfg en GLVND) | réf. logicielle si dispo | ✓ | ✓ | ✓ |
| Glmark2 ES2 480×600 (terrain+build 2 s) + Desktop (shading 2 s) | ✓ | n/a (Vulkan direct via vulkaninfo) | ✓ | ✓ |
| Sonde Wayland indépendante du GPU : `zink-egl-multiframe` 120 frames (EGL platform wayland, même binaire) | ✓ (EGL système) | n/a | ✓ | ✓ |

Références actuelles (1 run/cellule, vc66) : Nestopia llvmpipe 8,1 % ≥25 ms ;
Vulkan 9,6 % ; GLVND 13,6 % ; Beetle Vulkan 14,4 % (max 59 ms).
Le protocole vise à refaire ces cellules en triple exemplaire avec
thermique relevée, puis à ajouter les compteurs d’instrumentation
(écrasées avant présentation, latence commit→callback→post).

## Règles d’interprétation
- FPS compteur RA = frames produites ; `wl_callback.done` = signal du
  compositeur ; présentation physique = inconnue sans `wp_presentation`.
- Toute optimisation ultérieure se compare à métriques identiques
  (même parsing), jamais au seul compteur FPS.
- Un run dont la température dérive ou dont le mode n’a pas été capturé
  sur un nouveau terminal est marqué NOT RUN dans la matrice.

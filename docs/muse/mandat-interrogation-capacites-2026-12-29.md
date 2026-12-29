# Mandat interrogation capacités Xclipse S24+ (GO Rom 2026-12-29 22:02)

Suite étude APKarchy docs/audits-muse@2426002 : A réfutée, B primitive
valide mapping UML non prouvé, C virtio-gpu prioritaire, D repli.
Avant prototype C+B (37-56 j-p), interroger le pilote réel.

## Questions, réponses mesurées sur S24+ uniquement
1. Vulkan RADV : extensions import AHardwareBuffer, external memory,
   external semaphore/fence, formats XRGB8888/ARGB8888 importables.
2. AHardwareBuffer : allocation 1920x1080, usage GPU+CPU, fd/handle,
   import Vulkan réel, lecture/écriture, mesure temps.
3. Fences : sync fd, acquire/release, attente sans busy-wait.
4. Cohérence mémoire : cache, flush/invalidate nécessaires.
Sonde xclipseprobe étendue ou outil jetable étiqueté, exécution
Iceman ADB sur S24+ si nécessaire, rapport brut intégral.
Interdits : code produit APKarchy, noyau, rootfs, fusion sans GO.
Livrable : capacités prouvées/réfutées, verdict B viable ou non.

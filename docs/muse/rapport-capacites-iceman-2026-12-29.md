# Rapport capacités Xclipse Iceman ADB (2026-12-29 22:14)
SM-S926B, Samsung Xclipse 940, pilote propriétaire 24.0.534, Vulkan 1.3.279.
Déclaré : VK_ANDROID_external_memory_android_hardware_buffer,
VK_EXT_external_memory_dma_buf/host, fences/sémaphores OPAQUE_FD+SYNC_FD
export/import, timeline semaphore, formats B8G8R8A8/R8G8B8A8 UNORM,
types mémoire HOST_COHERENT.
PRoot glibc : seul llvmpipe énuméré, RADV réel non énuméré ici.
Non prouvé : allocation AHB 1920x1080 + import Vulkan réel, faute de
NDK/binaire Android de test. Fences et cache non mesurés runtime.
Verdict : B toujours non prouvé, pas réfuté. Prochain pas : binaire
de test Android compilé en CI NDK, exécuté ADB par Iceman.

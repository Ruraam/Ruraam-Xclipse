# Rapport d’interrogation capacités Xclipse S24+ — arrêt faute d’accès ADB (2026-12-29)

## Verdict

**B (AHardwareBuffer hôte d’abord) : NON VALIDÉE — NO-GO pour engager le prototype C+B.**

Ce verdict ne signifie pas que le pilote Xclipse refuse l’import AHardwareBuffer. Il signifie qu’aucun résultat d’exécution sur le SM-S926B n’a pu être recueilli dans cette session : aucun outil ADB, terminal Android ou canal d’exécution Iceman n’est disponible dans les outils connectés. Ne pas transformer une absence de mesure en résultat négatif.

Les éléments publiés prouvent RADV-for-Xclipse 1.4.368 sur le GPU Xclipse 940 dans le PRoot glibc, avec rendu Vulkan offscreen et WSI wl_shm. Ils ne prouvent ni AHardwareBuffer, ni external memory, ni external semaphore/fence, ni cohérence AHB↔Vulkan.

## Périmètre contrôlé

- Dépôt : Ruraam/Ruraam-Xclipse.
- Branche de référence : main.
- Tête main vérifiée via l’historique GitHub : fc9ba5ed3c5afaf104f12fe47e98e9e3937effd8 (fusion T0).
- Mandat : docs/audits-muse/docs/muse/mandat-interrogation-capacites-2026-12-29.md.
- Matériel visé : Samsung Galaxy S24+ SM-S926B, Exynos 2400, Xclipse 940, Android 16/API 36.
- Périmètre interdit respecté : aucun code produit APKarchy, noyau, rootfs, APK, signature, fusion ou installation modifiés; aucun build ni CI lancé.

## Distinction impérative des deux contextes Vulkan

1. **RADV-for-Xclipse dans PRoot/glibc** : ICD Mesa/RADV épinglé par le dépôt, utilisé par les probes Vulkan existantes. La validation publiée rapporte Vulkan 1.4.368 et le renderer RADV MAGELLAN CARL.
2. **Pilote Vulkan Android natif** : contexte bionic/Android dans lequel AHardwareBuffer est une API native. Il peut s’agir d’un autre pilote et d’un autre loader que RADV PRoot.

Un succès AHardwareBuffer importé par le pilote Vulkan Android natif ne prouve pas que RADV dans le PRoot peut importer les mêmes pages. Inversement, la présence de VK_KHR_external_memory_fd dans RADV ne prouve pas que le pilote Android accepte un handle de mémoire exporté par ce processus.

La question de B est l’allocation hôte AHardwareBuffer et son import GPU Android; la question supplémentaire du pont C+B est l’accès du guest UML au même backing. Les deux doivent être mesurées séparément.

## Éléments disponibles, sans nouvelle mesure matérielle

### Preuves déjà publiées

La documentation actuelle du dépôt indique :

- appareil testé : SM-S926B, Exynos 2400 / Xclipse 940, identité 0x144d:0x73a0;
- Vulkan device API 1.4.368;
- renderer rapporté : zink Vulkan 1.4 (AMD Radeon Graphics (RADV MAGELLAN CARL) (MESA_RADV));
- probes Vulkan offscreen, triangle, texture et Wayland SHM précédemment PASS;
- transport Wayland limité à wl_shm; aucune DMA-BUF zero-copy exercée.

Source : docs/VALIDATION.md, main, blob b69220eee6bbab74e1b88a008500f246ac66296d.

### Sonde existante

tests/vulkan/device/vulkan-device.c (blob c7c00ebd8be71bc0872d792418bdf1c5a5725ebc) inventorie les extensions Vulkan et propriétés du device dans le contexte RADV PRoot. Elle n’alloue pas d’AHardwareBuffer et ne réalise pas d’import externe AHB.

scripts/build/build-probes.sh (blob c847767dfb10969d538f59f7799d903a20524d65) compile les probes; son commentaire précise que leur exécution nécessite le GPU physique et reste une étape manuelle. Aucune exécution n’a été lancée depuis cette session.

### Capacités spécifiées par les API — pas des résultats Xclipse

- Vulkan définit VK_ANDROID_external_memory_android_hardware_buffer, l’interrogation de propriétés AHB et l’import via VkImportAndroidHardwareBufferInfoANDROID. La réussite dépend du device et des paramètres réels du buffer.
- Vulkan définit VK_KHR_external_memory_fd pour les fd mémoire POSIX.
- Vulkan définit VK_KHR_external_semaphore_fd et VK_KHR_external_fence_fd; l’existence de ces extensions dans la spécification ne signifie pas qu’elles sont exposées par ce pilote.
- AHardwareBuffer_allocate, AHardwareBuffer_lock et AHardwareBuffer_unlock sont des API NDK. lock peut attendre une fence; unlock peut retourner une fence de fin. Cela ne démontre pas la compatibilité avec un device Vulkan donné.

Références :
- https://docs.vulkan.org/spec/latest/chapters/memory.html
- https://docs.vulkan.org/refpages/latest/refpages/source/vkGetAndroidHardwareBufferPropertiesANDROID.html
- https://docs.vulkan.org/guide/latest/extensions/external.html
- https://docs.vulkan.org/refpages/latest/refpages/source/VK_KHR_external_fence_fd.html
- https://developer.android.com/ndk/reference/group/a-hardware-buffer

## Matrice de résultats demandés

| Mesure | Résultat S24+ dans cette session | Verdict |
|---|---|---|
| VK_ANDROID_external_memory_android_hardware_buffer | Non interrogé sur l’appareil | INCONNU |
| VK_KHR_external_memory_fd / DMA_BUF handle | La sonde existante peut lister les extensions RADV, mais aucun nouveau dump brut disponible | INCONNU pour le run demandé |
| VK_KHR_external_semaphore_fd | Non interrogé sur l’appareil | INCONNU |
| VK_KHR_external_fence_fd | Non interrogé sur l’appareil | INCONNU |
| AHB allocation 1920×1080 GPU+CPU | Aucun appel AHardwareBuffer_allocate exécuté | NON MESURÉ |
| Import Vulkan réel du même AHB | Aucun import effectué | NON MESURÉ |
| XRGB8888 / ARGB8888 importables | Aucun query format/usage exécuté | INCONNU |
| Durée allocation/import/lecture/écriture | Aucun chronométrage | NON MESURÉ |
| Acquire/release sync fd | Aucun transfert ni attente exécuté | NON MESURÉ |
| Attente sans busy-wait | Aucun essai | NON MESURÉ |
| Cache flush/invalidate/cohérence | Aucun essai CPU↔GPU sur AHB | NON MESURÉ |

Aucun temps, format ou résultat de fence n’est inféré à partir de la seule version Vulkan.

## Protocole d’exécution requis par Iceman ADB

Ce protocole est le prochain pas de mesure; il n’a pas été exécuté ici.

### A. Inventaire séparé des deux drivers

1. Dans le PRoot, lancer la sonde RADV existante avec l’environnement runtime Xclipse exact (VK_DRIVER_FILES, LD_LIBRARY_PATH inchangés), capturer intégralement stdout/stderr, exit status, vulkaninfo ou équivalent et SHA-256 du binaire.
2. Dans un processus Android natif bionic, interroger le loader Vulkan Android natif séparément; capturer deviceName, driverName, driverInfo, driverUUID/deviceUUID, API version, extensions instance/device et propriétés externes.
3. Ne pas fusionner les deux inventaires sous l’étiquette générique « Vulkan Xclipse ».

### B. AHardwareBuffer sur le pilote Android natif

1. Tester AHardwareBuffer_isSupported avant allocation pour chaque tuple format/usage.
2. Allouer 1920×1080, layers=1, usage combinant GPU_SAMPLED_IMAGE et CPU_READ_OFTEN/CPU_WRITE_OFTEN, en testant séparément RGBA_8888 et RGBX_8888. Consigner stride, format, usage, layers, allocation size si exposée, identifiant AHB et temps monotone.
3. Interroger vkGetPhysicalDeviceImageFormatProperties2 avec VK_EXTERNAL_MEMORY_HANDLE_TYPE_ANDROID_HARDWARE_BUFFER_BIT_ANDROID pour chaque format et usage Vulkan correspondant.
4. Appeler vkGetAndroidHardwareBufferPropertiesANDROID et consigner allocationSize, memoryTypeBits, VkAndroidHardwareBufferFormatPropertiesANDROID.format, externalFormat et formatFeatures.
5. Créer une VkImage dédiée aux dimensions/format/usages correspondants; importer exactement l’AHardwareBuffer avec VkImportAndroidHardwareBufferInfoANDROID; binder la mémoire dédiée; effectuer une opération GPU déterministe, puis lecture CPU après synchronisation. Consigner chaque VkResult et durée.
6. Mesurer le chemin inverse CPU-write → unlock fence → attente GPU/import/sample → GPU-write → release fence → lock/read CPU. Comparer les motifs et vérifier la cohérence; comparer les timings avec et sans flush/invalidate uniquement si l’API/driver autorise explicitement ces opérations. Ne pas supposer qu’un flush Vulkan s’applique à AHardwareBuffer verrouillé par l’API NDK.
7. Mesurer les fd de fence réellement retournés par AHardwareBuffer_unlock, l’import sync_fd vers Vulkan semaphore/fence si pris en charge, le wait non busy-wait, puis le chemin de release inverse. Consigner les transferts de propriété et fermetures fd.

### C. RADV PRoot et la frontière AHB

Un test séparé doit déterminer si le backing AHB peut être présenté à RADV comme un handle mémoire externe supporté (par exemple DMA_BUF), sans interpréter arbitrairement le native_handle Android. Il faut une primitive Android documentée qui transfère le handle correctement ou un exporteur hôte contrôlé. La simple transmission d’un numéro fd, d’une GPA, d’un pointeur CPU ou d’un native_handle opaque n’est pas une preuve d’import.

Pour valider B comme architecture guest-host, il faut en plus prouver que les mêmes pages AHB sont visibles dans le guest UML sans copie shadow, puis mesurer l’écriture guest → lecture GPU et les fences acquire/release sur ce chemin exact.

## Critères d’acceptation B

B ne devient VIABLE que si les quatre niveaux passent :

1. Allocation AHB 1920×1080 GPU+CPU sur le S24+.
2. Import Vulkan réel par le pilote Android natif, avec format et usages compatibles, opérations GPU vérifiées.
3. Synchronisation acquire/release par sync fd ou mécanisme documenté, sans busy-wait, avec cohérence CPU/GPU vérifiée.
4. Pour le pont C+B complet : preuve que le guest UML accède au même backing, sans shadow buffer/copie.

Si les niveaux 1–3 passent mais pas le niveau 4, AHardwareBuffer hôte est viable comme ressource GPU Android, mais **B n’est pas viable comme mémoire directement mappée dans le guest**. C doit alors être conçu comme un backend de ressources/commandes ou le projet doit arbitrer D; ne pas prétendre au zéro-copy guest.

## Blocage opérationnel et portée

- Aucun outil ADB, terminal Android ou canal Iceman n’est exposé à cette session; je ne peux donc pas exécuter le protocole sur le SM-S926B ni produire les logs bruts demandés.
- Aucun outil jetable n’a été compilé ou lancé; aucun nouveau fichier source n’a été ajouté.
- Aucun log brut matériel de cette campagne n’existe. Le rapport ne reconstitue pas de sorties supposées.
- Aucun code produit APKarchy, noyau, rootfs, APK ou signature touché.
- Aucun build, CI, installation, fusion ou release déclenché.

## Conclusion

**B reste NON VALIDÉE et reçoit un NO-GO provisoire pour le prototype C+B.** La capacité d’import AHB du pilote Android natif du S24+ reste inconnue; la capacité d’importer le même backing depuis RADV PRoot reste également inconnue. Les seules capacités prouvées par le dépôt sont le rendu RADV Vulkan 1.4.368 et la présentation wl_shm.

La campagne matérielle demandée doit être exécutée par Iceman ADB sur le S24+ avec le protocole ci-dessus. Il faudra joindre les sorties intégrales, les codes retour, les timings, les hashes des sondes et les identifiants de driver/device avant de prononcer B viable ou réfutée.

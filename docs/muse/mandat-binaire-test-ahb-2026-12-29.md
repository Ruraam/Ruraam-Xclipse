# Mandat binaire test AHB CI NDK (GO Rom 2026-12-29 22:15)

Suite rapport Iceman docs/audits-muse@5ed842b : primitives déclarées,
import réel non prouvé faute de NDK.

## Livrable
Binaire Android arm64 jetable étiqueté, compilé en CI avec le NDK
r27c épinglé du T0, artefact + SHA-256. Exécution ADB Iceman S24+.
Tests, sorties brutes et codes d'erreur exacts :
1. AHardwareBuffer_allocate 1920x1080 B8G8R8A8 usage GPU+CPU.
2. vkGetAndroidHardwareBufferPropertiesANDROID, memoryTypeBits,
   allocationSize, format.
3. Import Vulkan VkImportAndroidHardwareBufferInfoANDROID, bind
   image, temps allocation/import/bind mesurés.
4. Écriture CPU lock, lecture GPU ou copie, vérification contenu.
5. Fence sync fd export/import, attente poll mesurée.
6. Cohérence cache : flush/invalidate nécessaires ou non, prouvé.
Verdict B viable/réfuté sur mesures. Aucun code produit, aucune
fusion main sans GO distinct, branche dédiée, CI verte exigée.

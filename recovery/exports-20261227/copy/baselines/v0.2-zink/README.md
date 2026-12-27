# Ruraam-Xclipse v0.2-zink — kit de transport de la baseline

Baseline expérimentale figée le 2026-12-11 (tag local
`ruraam-xclipse-v0.2-zink`, aucun push). Indépendante des
baselines `v0.1.0-vulkan` et `v0.1.1-vulkan`, préservées.

Contenu de ce dossier :

- `Ruraam-Xclipse-v0.2.0-zink-reconstruction.tar.zst` — archive
  autonome de la baseline complète (sources, APK signé et non
  signé, artefacts RADV/Zink validés, patchs, sondes, rapports,
  preuves brutes, toolchain, manifestes internes).
- `Ruraam-Xclipse-v0.2.0-zink-signed.apk` — APK signé vc57
  (`1d9314b6…`, certificat `bf8453e0…02f2` inchangé).
- `verification-baseline.log` — sortie de
  `scripts/verify-baseline.sh` exécutée sur l'arbre restauré
  depuis l'archive exportée (sans GPU).
- `SHA256SUMS` — empreintes des fichiers de ce dossier.

Vérification après transfert :

```sh
sha256sum -c SHA256SUMS
tar --zstd -xf Ruraam-Xclipse-v0.2.0-zink-reconstruction.tar.zst
cd v0.2-zink && ./scripts/verify-baseline.sh   # RESULT: PASS attendu
```

Restauration et limites explicites : voir
`docs/freeze/RESTORE-v0.2.md` et `PROVENANCE.md` dans l'arbre
(wl_shm sans DMA-BUF, resize effectif non validé, incident
callback B1 isolé non reproduit, conformité Vulkan/OpenGL non
démontrée au-delà des tests réalisés, GLIBC 2.43 requise pour
libgallium, validation limitée au Xclipse 940 du SM-S926B
testé, Mali/Adreno non validés matériellement). Aucun secret
dans le kit (scan du script de vérification) ; les clés privées
ne sont jamais transportées.

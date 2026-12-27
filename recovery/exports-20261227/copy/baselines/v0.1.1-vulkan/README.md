# Kit de transport — baseline ruraam-xclipse-v0.1.1-vulkan (gel 2026-12-11)

Contenu de ce dossier :

- `Ruraam-Xclipse-v0.1.1-vulkan-reconstruction.tar.zst` — baseline
  indépendante complète (974 Mio décompressée, 3313 fichiers avec
  manifestes) : APK signé + non signé, sources et bundles Git
  (tag local `ruraam-xclipse-v0.1.1-vulkan`), pilote RADV validé
  `a38bd547…` + correctif WSI `561da398…`, Ghostty dans les sources,
  toolchain ARM64 et scripts corrigés, rapports P2→P7, preuves
  matérielles P7, matrice de non-régression, licences, provenance,
  manifestes SHA-256 internes (`SHA256SUMS` + `SHA256SUMS.sha256`).
- `Ruraam-Xclipse-v0.1.1-vulkan-signed.apk` — copie autonome de l'APK
  installé (v2, certificat `bf8453e0…02f2`).
- `verification-baseline.log` — `scripts/verify-baseline.sh` rejoué sur
  l'archive extraite dans un dossier temporaire : **RESULT: PASS**
  (manifeste 3311/3311, pins, clones de bundles, scan anti-secrets).
- `SHA256SUMS` — empreintes des fichiers de ce dossier de transport.

Vérification :

```sh
sha256sum -c SHA256SUMS
zstd -t Ruraam-Xclipse-v0.1.1-vulkan-reconstruction.tar.zst
tar -I zstd -xf Ruraam-Xclipse-v0.1.1-vulkan-reconstruction.tar.zst
cd v0.1.1-vulkan && ./scripts/verify-baseline.sh
```

Aucune clé privée, aucun token, aucun secret dans le kit. La baseline
`ruraam-xclipse-v0.1.0-vulkan` reste préservée intégralement dans le
workspace de développement (non incluse ici, voir `PROVENANCE.md`).

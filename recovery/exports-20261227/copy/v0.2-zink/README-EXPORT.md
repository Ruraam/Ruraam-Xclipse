# Export v0.2.0-zink — import dans le PRoot OmaLauncher officiel

Kit préparé depuis OmaLauncher-Xclipse (expérimental), **non signé**,
aucune installation effectuée. Fichiers de ce dossier :

- `Ruraam-Xclipse-v0.2.0-zink-unsigned.apk` — APK non signé
  (applicationId `dev.omalauncher.xclipseexp`,
  versionName `1.19.0-ruraam-0.2.0-zink`, versionCode 57)
  SHA-256 `f27f49ec2ddc62d91a6e2566b6595fc933fa8f65285f6f2283726b3d2f0aaf4f`
- `APK-INTEGRATION-REPORT.md` — rapport d'intégration (différentiel
  vs v0.1.1, tests, contrôles)
- `APK-V02-SIGNING-AND-ROLLBACK.md` — procédure de signature
  (PRoot officiel uniquement) et rollback réaliste
- `SHA256SUMS` — manifeste des fichiers ci-dessus

## Import dans le PRoot officiel

1. Depuis le terminal du PRoot officiel :
   `omalauncher pick` puis choisir
   `Download/Ruraam-Xclipse/v0.2-zink/Ruraam-Xclipse-v0.2.0-zink-unsigned.apk`
   (les fichiers seront copiés dans `~/Downloads`).
2. Vérifier l'intégrité avant toute signature :
   `sha256sum <apk copié>` doit afficher `f27f49ec…` ci-dessus
   (ou `sha256sum -c SHA256SUMS` après avoir aussi récupéré ce
   fichier et les deux rapports par le picker).
3. Suivre `APK-V02-SIGNING-AND-ROLLBACK.md` : garde-fou keystore
   (empreinte du certificat inchangée `bf8453e0…`), signature
   apksigner v2, vérification des certificats, puis installation
   par le propriétaire par-dessus la v0.1.1 (vc57 > 56).
   Le runtime Zink reste **éteint par défaut** après installation
   (toggle dans les réglages Linux, Xclipse uniquement).
4. Rollback en cas de problème : couper le toggle Zink (retour au
   Mesa système), ou réinstaller la v0.1.1 signée conservée
   (`8497e279…`, baseline `v0.1.1-vulkan/`) via `adb install -d`
   — aucun downgrade direct n'est supposé.

Aucune clé privée, aucun token, aucun secret dans ce kit.
Les baselines v0.1.0/v0.1.1 et l'APK signé v0.1.1 sont préservés.

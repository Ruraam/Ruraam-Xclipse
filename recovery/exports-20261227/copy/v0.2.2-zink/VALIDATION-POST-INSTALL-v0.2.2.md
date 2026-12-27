# Validation post-installation v0.2.2-zink (à dérouler APRÈS signature/installation autorisées)

APK non signé : `Ruraam-Xclipse-v0.2.2-zink-unsigned.apk`
SHA-256 `39b8190abe739db4365bcd457c8259789488485ae75c55162e98a66fba71aa36`,
vc59, `dev.omalauncher.xclipseexp`. Rien de ceci n’a été exécuté avec le nouvel APK.

## 1. Signature (PRoot officiel uniquement, comme v0.2.0/v0.2.1)
Transférer l’unsigned vers le PRoot officiel par le canal habituel, signer avec le
keystore d’origine (certificat `bf8453e0…`), relever le SHA-256 du signé.
Puis partager le signé vers ce PRoot (`~/Downloads/`) pour la baseline.

## 2. Snapshot avant installation (guest)
```sh
pacman -Qq | wc -l   # 293 attendu ; -Qqe = 36
```

## 3. Installation par-dessus vc58 (jamais de désinstallation)
Même applicationId, vc59 > 58 : rootfs, thème, widgets, données conservés.

## 4. Critère principal : lancement NORMAL (sans LD manuel, sans sonde)
Depuis une tuile terminale fraîche ouverte après installation :
```sh
omalauncher version                       # 1.19.0-ruraam-0.2.2-zink, vc59
echo $LD_LIBRARY_PATH                     # /usr/local/share/omalauncher/ruraam-zink/lib...
ldd /usr/bin/eglinfo | grep -E 'libEGL|libgallium|libSPIRV'
timeout 30 eglinfo -p surfaceless -a gles -B | grep -E 'renderer|Mesa 27'
timeout 30 eglinfo -p wayland -a gles -B | grep -E 'renderer|Mesa 27'
```
Attendu : `libEGL.so.1 => /usr/local/share/omalauncher/ruraam-zink/lib/libEGL.so.1`,
`libSPIRV-Tools.so => /usr/lib/libSPIRV-Tools.so`, renderer
`zink Vulkan 1.4(…RADV MAGELLAN…)`, version `Mesa 27.0.0-devel (git-f390577db1…)`.
Puis lancer une vraie app graphique Linux depuis le drawer et vérifier visuellement.

## 5. Test négatif Zink désactivé
Réglages Linux → désactiver Zink → nouvelle tuile :
```sh
echo $LD_LIBRARY_PATH     # sans ruraam-zink
timeout 30 eglinfo -p surfaceless -a gles -B | grep -E 'renderer|version'
ls /usr/local/share/omalauncher/ruraam-zink   # absent (bundle + staging supprimés)
vulkaninfo --summary | grep -E 'deviceName|driverName'   # RADV toujours OK
```
Réactiver ensuite : le bundle est re-stagé (swap atomique) ; répéter le §4.

## 6. Pacman / persistance (inchangé depuis v0.2.1)
Contrôle de MAJ effectif (Réglages→Linux) : `/tmp/omalauncher-updates/local`
répertoire (pas un lien), 0 symlink, copie 293 ; vraie base 293/36.
Arrêt/relance Linux puis `pacman -Qq | wc -l` = 293.

## 7. Non-régression visuelle
Thème Android Time, 23 widgets (fetch = 293), zsh/Oh My Zsh, agents IA,
terminal Ghostty. Ne pas lancer de sonde GPU supplémentaire sans votre GO dédié.

## 8. Rollback
Réinstaller l’APK signé v0.2.1 (vc58) par-dessus ; base restaurable depuis
`/root/backup-pacman-restore-20261211/pacman-local-validated-v2-20261212.tar.zst`.

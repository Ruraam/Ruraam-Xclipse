# Validation post-installation — v0.2.1-zink (correctif Pacman)

À dérouler **après** signature et installation décidées par l'utilisateur.
Rien de cette liste n'a été exécuté : l'APK livré est non signé et non
installé (v0.2.0 code 57 toujours active).

## 1. Signature (OmaLauncher original uniquement)

1. Transférer `Ruraam-Xclipse-v0.2.1-zink-unsigned.apk`
   (SHA-256 `b9d57b7a2530c75d5fec230805d2c258396b3fa47d7dfcbb21896fbdb8bcd688`)
   vers le PRoot officiel par le canal habituel (partage / picker), sans
   jamais générer de nouvelle clé ni transférer de keystore.
2. Signer avec le keystore d'origine selon `SIGNING-AND-ROLLBACK.md`
   (certificat attendu `bf8453e0…`).
3. Contrôler : `apksigner verify --print-certs` affiche le certificat
   d'origine ; relever le SHA-256 de l'APK **signé** (différent de
   l'unsigned, normal) et le consigner avec la date.
4. Conserver l'unsigned tel quel dans `releases/v0.2.1-zink/` (preuve du
   build intermédiaire).

## 2. Snapshot avant installation (dans le guest, avant tout remplacement)

```sh
pacman -Qq | wc -l          # attendu : 293
pacman -Qqe | wc -l         # attendu : 36
tar --zstd -cf /root/backup-pacman-restore-20261211/pacman-local-pre-v021-install.tar.zst -C /var/lib/pacman local
```

## 3. Installation

Installer l'APK signé par-dessus (même applicationId, code 58 > 57) :
données, rootfs, widgets et thème sont conservés par Android/OpenCode.
Ne jamais désinstaller d'abord (la désinstallation efface le rootfs).

## 4. Validation du nouveau `CHECK_SCRIPT` (point critique)

1. `omalauncher version` → versionCode **58**, `1.19.0-ruraam-0.2.1-zink`.
2. Lancer Linux, puis déclencher un contrôle de mises à jour effectif :
   ouvrir l'écran Réglages → Linux (le retour au premier plan relance
   `updates.check()`) ou utiliser le bouton « rechercher des mises à jour »
   s'il est visible ; attendre la fin du contrôle.
3. Vérifier dans le guest :
   ```sh
   ls -la /tmp/omalauncher-updates/        # 'local' doit être un RÉPERTOIRE, pas un lien
   test ! -L /tmp/omalauncher-updates/local && echo "OK: copie indépendante"
   find /tmp/omalauncher-updates/local -type l | wc -l   # attendu : 0
   pacman --dbpath /tmp/omalauncher-updates -Qq | wc -l  # attendu : 293 (copie complète)
   pacman -Qq | wc -l                                    # attendu : 293 (base réelle intacte)
   ```
4. Attendre au minimum un second contrôle (throttle) ou forcer via l'UI,
   puis répéter le point 3 : la copie est régénérée (`rm`+`cp`) sans que
   la base réelle bouge (`pacman -Qq` toujours 293, `-Qqe` 36).

## 5. Persistance de la base Pacman

- Arrêt/relance de Linux depuis les réglages → `pacman -Qq` toujours 293
  (chemin `prepare()`/`dropUnfinished()` : aucune entrée sans `desc`).
- Redémarrage du lanceur (force-stop + relance) → 293
  (chemin `discardTmp()` : l'ancien `/tmp` et son éventuel symlink sont
  supprimés sans suivi).
- Redémarrage du téléphone (si acceptable) → 293.
- À chaque étape : `ls /var/lib/pacman/db.lck` absent hors transaction,
  `pacman -Dk` sans erreur, `pacman -Qk` propre sauf `filesystem:/boot`.

## 6. Non-régression fonctionnelle (sans GPU sauf GO dédié)

- Tuile terminale : `zsh -l` s'ouvre, prompt Oh My Zsh, historique présent.
- Agents : `opencode --version`, `codex --version` (shims mise).
- Widgets : le fetch affiche `293 (pacman)` ; thème Android Time inchangé.
- Projets : `/root/Ruraam-Xclipse-dev`, dépôts et `.work` présents.
- **Ne pas lancer** `vulkaninfo`/sondes GPU sans autorisation explicite
  séparée (gate GPU existant).

## 7. Preuve complémentaire optionnelle (développement)

Depuis le guest, dans l'arbre corrigé uniquement
(`.work/v0.2/omalauncher-xclipse-exp`, jamais depuis une baseline) :

```sh
./gradlew :app:testFossDebugUnitTest --tests 'dev.omalauncher.linux.SystemUpdatesTest'
pacman -Qq | wc -l   # doit rester 293 : le test ne touche que sa fausse base
```

## 8. Rollback

- Réinstaller l'APK v0.2.0 signé (même procédure de signature), code 57 :
  l'ancien `CHECK_SCRIPT` revient, mais la base restaurée reste valide
  tant qu'aucun test de l'ancien arbre n'est lancé dans le guest.
- Si la base était un jour retrouvée vide malgré tout :
  `tar --zstd -xf /root/backup-pacman-restore-20261211/pacman-local-validated-v2-20261212.tar.zst -C /var/lib/pacman/`
  (293 entrées), puis `pacman -Qq | wc -l` = 293. Ne jamais relancer les
  tests depuis les arbres figés non corrigés.

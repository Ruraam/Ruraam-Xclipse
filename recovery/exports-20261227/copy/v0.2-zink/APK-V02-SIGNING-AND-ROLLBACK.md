# Signature et rollback — APK v0.2.0-zink (procédure, PRoot officiel uniquement)

APK non signé de build : `releases/v0.1.1` analogue →
`Ruraam-Xclipse-v0.2.0-zink-unsigned.apk`
SHA-256 `f27f49ec2ddc62d91a6e2566b6595fc933fa8f65285f6f2283726b3d2f0aaf4f`
(applicationId `dev.omalauncher.xclipseexp`, versionName
`1.19.0-ruraam-0.2.0-zink`, versionCode **57** > 56).

## Signature (identique à la procédure P5 v0.1.1)

Dans le **PRoot officiel uniquement** — jamais de clé générée ni
transportée ; le keystore d'origine ne quitte pas ce PRoot :

1. Récupérer l'APK non signé (picker Android → `~/Downloads`) et
   vérifier `f27f49ec…` par `sha256sum` (sinon STOP).
2. Garde-fou keystore : `~/.android/debug.keystore` présent, alias
   `androiddebugkey`, empreinte du certificat **inchangée**
   `BF:84:53:E0:…:02:F2` (SHA-256 du certificat
   `bf8453e038ac…02f2`). Empreinte différente/absent → STOP absolu,
   ne rien générer.
3. Signer avec `apksigner` (build-tools 36.0.0) :
   mots de passe saisis à la main dans la session uniquement,
   via variables d'environnement éphémères (`--ks-pass env:…`),
   jamais écrits dans un fichier.
4. Vérifier : `Verifies`, schéma **v2**, 1 signataire, digest
   certificat `bf8453e038ac…02f2`. Tout écart → STOP, ne pas installer.
5. Consigner le SHA-256 de l'APK signé au rapport de validation
   post-installation.

## Installation (propriétaire uniquement)

Copier l'APK signé sur le stockage partagé et l'installer par-dessus
la v0.1.1 (même applicationId, même certificat, vc57 > 56) :
mise à jour ordinaire préservant données, rootfs, thèmes, widgets
et sessions. Le runtime Zink est **éteint par défaut** : activation
manuelle via le toggle « zink runtime » des réglages Linux
(uniquement visible sur Xclipse 940 détecté).

## Rollback réaliste (sans supposer un downgrade Android)

Android refuse en général l'installation d'un versionCode inférieur
par-dessus le vc57. Chemins réalistes, par ordre de préférence :

1. **Désactivation fonctionnelle immédiate** : couper le toggle
   Zink (retour au Mesa système du rootfs, aucun autre effet) ;
   repli historique terminal : `terminal.built-in = false` dans
   `style.toml` de l'exp.
2. **Retour v0.1.1 complet** : `adb install -d` de l'APK signé
   v0.1.1 conservé (`8497e279…`, baseline `v0.1.1-vulkan/`)
   depuis un hôte adb, ou désinstallation préalable (perte des
   données de l'application expérimentale — d'où la sauvegarde
   préalable exigée avant installation, même procédure que P5 §4 :
   copie de `~/.config/omalauncher` dans le PRoot, jamais de secret).
3. Aucune migration de données n'est introduite par la v0.2
   (schémas inchangés ; le runtime Zink est un préfixe de
   bibliothèques séparé, supprimable sans effet sur le reste).

## Validation post-installation (avant gel v0.2)

Rejouer sur l'appareil : P6 manuelle (terminal, animations, zoom),
suite Vulkan P7 abrégée, sondes Z2/Z3/Z5 depuis le préfixe installé
(mêmes lanceurs, préfixe `/usr/local/ruraam-zink` de l'APK), matrice
de non-régression v0.1.1 + lignes Zink du plan d'intégration.
Gel de la baseline v0.2 seulement après PASS post-installation.

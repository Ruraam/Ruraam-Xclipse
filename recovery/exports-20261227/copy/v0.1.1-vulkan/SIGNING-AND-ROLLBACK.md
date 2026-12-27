# Signature P5 et rollback — v0.1.1-vulkan (procédure exacte, PRoot officiel)

Kit de transfert déposé le 2026-12-11 dans
`/sdcard/Download/Ruraam-Xclipse/v0.1.1-vulkan/` :

- `Ruraam-Xclipse-v0.1.1-vulkan-unsigned.apk`
  SHA-256 `290cbb292a5b71fee76d30b85c17c82756e02fe36bd20103445e0dc01e90a557`
- `SHA256SUMS` (même empreinte, nom de fichier seul)
- `SIGNING-AND-ROLLBACK.md` (ce document)

Aucune signature n’a été apposée pendant P3/P4 ni pendant la préparation
du transfert. Aucune clé privée n’a voyagé. Aucune installation
automatique n’est effectuée par ces étapes : l’installation finale est
faite par le propriétaire.

## 1. Dans le PRoot officiel — récupération et contrôles

```sh
# 1) Picker Android : choisir Download/Ruraam-Xclipse/v0.1.1-vulkan/
#    Ruraam-Xclipse-v0.1.1-vulkan-unsigned.apk (+ SHA256SUMS si proposé)
omalauncher pick
# -> ~/Downloads/Ruraam-Xclipse-v0.1.1-vulkan-unsigned.apk

cd ~/Downloads
# 2) Integrite du transfert (doit afficher ...unsigned.apk: OK, sinon STOP)
sha256sum -c <(echo "290cbb292a5b71fee76d30b85c17c82756e02fe36bd20103445e0dc01e90a557  Ruraam-Xclipse-v0.1.1-vulkan-unsigned.apk")
# ou, si SHA256SUMS a ete copie avec l'APK : sha256sum -c SHA256SUMS

# 3) Identite conservee (applicationId / versionCode 56)
"$ANDROID_HOME/build-tools/36.0.0/aapt2" dump badging Ruraam-Xclipse-v0.1.1-vulkan-unsigned.apk 2>/dev/null | head -1 \
  || /opt/android-sdk/build-tools/36.0.0/aapt2 dump badging Ruraam-Xclipse-v0.1.1-vulkan-unsigned.apk | head -1
# attendu : package: name='dev.omalauncher.xclipseexp' versionCode='56' versionName='1.19.0-ruraam-0.1.1-vulkan'
# (le aapt2 du SDK est x86_64 : s'il refuse de demarrer, utiliser plutot
#  le badging deja consigne au rapport P3/P4 et cette verification :
python3 -c "import zipfile; z=zipfile.ZipFile('Ruraam-Xclipse-v0.1.1-vulkan-unsigned.apk'); print('entries', len(z.namelist())); print('libterminal', z.getinfo('lib/arm64-v8a/libterminal.so').file_size)")
# attendu : entries 449 ; libterminal 2103840
```

Si `aapt2` x86_64 ne démarre pas (attendu sur ARM64), ne pas utiliser
QEMU pour ce contrôle : l’inventaire Python ci-dessus et le badging
consignés en P3/P4 suffisent, et `apksigner` (jar Java) reste utilisable.

## 2. Vérification de l’alignement avant signature

Les binaires `zipalign` du SDK sont x86_64 (inutilisables ici) ; l’APK
livré a été aligné par AGP (`apkzlib`) dans le même pipeline que le build
d’origine. Vérification équivalente (règle zipalign : entrées stockées
alignées 4, `.so` stockées alignées 4096 — dans cet APK les `.so` sont
deflate, donc seule la règle 4 s’applique aux 83 entrées stockées) :

```sh
python3 - Ruraam-Xclipse-v0.1.1-vulkan-unsigned.apk <<'EOF'
import struct, sys, zipfile
path = sys.argv[1]
raw = open(path, "rb").read()
z = zipfile.ZipFile(path)
bad = []
for info in z.infolist():
    off = info.header_offset
    nlen = struct.unpack("<H", raw[off + 26:off + 28])[0]
    elen = struct.unpack("<H", raw[off + 28:off + 30])[0]
    data_off = off + 30 + nlen + elen
    if info.compress_type == zipfile.ZIP_STORED and data_off % 4 != 0:
        bad.append(info.filename)
print(path, len(z.infolist()), "entries")
print("MISALIGNED:", bad) if bad else print("ALIGNED")
sys.exit(1 if bad else 0)
EOF
# attendu : "449 entries" puis "ALIGNED" (resultat P3/P4 sur ce meme APK)
```

Tout résultat autre que `ALIGNED` => STOP, rapporter, ne pas signer
un APK différent de celui-ci.

## 3. Garde-fou keystore (empreinte complète)

```sh
test -f ~/.android/debug.keystore || { echo "STOP: keystore d'origine absent - ne rien generer"; exit 1; }
keytool -list -v -keystore ~/.android/debug.keystore -alias androiddebugkey | grep -E "Alias|SHA256:|Valid:"
# attendu obligatoirement :
#   Alias name: androiddebugkey
#   SHA256: BF:84:53:E0:38:AC:52:4D:45:82:90:65:CE:EB:92:B0:B1:C3:AF:E4:28:F8:D9:B2:8E:E7:38:CD:65:7A:02:F2
#   Valid: 2026-12-10 -> 2056-12-02
```

Empreinte différente ou absente => **STOP absolu** : aucune génération
de clé de remplacement, aucun autre keystore. Le mot de passe du
keystore n’est jamais écrit dans un fichier ni transmis ici : il est
saisi localement dans les variables d’environnement de l’étape 5,
dans la session du PRoot officiel uniquement.

## 4. Sauvegarde des données importantes avant mise à jour

La mise à jour même-signature préserve les données Android, mais une
sauvegarde préalable est exigée avant l’installation :

```sh
mkdir -p ~/backup-v011-pre-2026-12-11
cp -a ~/.config/omalauncher ~/backup-v011-pre-2026-12-11/config-omalauncher 2>/dev/null || true
cp -a ~/.config/omalauncher/style/style.toml ~/backup-v011-pre-2026-12-11/ 2>/dev/null || true
ls ~/backup-v011-pre-2026-12-11/
# consignes manuelles a joindre a la sauvegarde (hors script) :
# - widgets/pins en place, sessions terminal ouvertes, etat des TUI
# - versions codex/opencode du rootfs officiel (mise list)
# La sauvegarde reste dans le PRoot officiel ; ne jamais y inclure
# ~/.android/debug.keystore ni aucun secret.
```

## 5. Signature (PRoot officiel uniquement)

```sh
export ANDROID_HOME=/opt/android-sdk
# mots de passe saisis a la main dans cette session uniquement :
read -rsp "KS_PASS: " KS_PASS; echo
export KS_PASS
KEY_PASS="$KS_PASS"   # keystore debug : meme mot de passe (confirmer a la saisie si different)

"$ANDROID_HOME/build-tools/36.0.0/apksigner" sign \
  --ks ~/.android/debug.keystore \
  --ks-key-alias androiddebugkey \
  --ks-pass env:KS_PASS \
  --key-pass env:KEY_PASS \
  --out ~/Downloads/Ruraam-Xclipse-v0.1.1-vulkan-signed.apk \
  ~/Downloads/Ruraam-Xclipse-v0.1.1-vulkan-unsigned.apk

unset KS_PASS KEY_PASS
```

## 6. Vérification de l’APK signé (avant toute installation)

```sh
"$ANDROID_HOME/build-tools/36.0.0/apksigner" verify --verbose --print-certs \
  ~/Downloads/Ruraam-Xclipse-v0.1.1-vulkan-signed.apk
# attendu :
#   Verifies
#   Verified using v2 scheme (APK Signature Scheme v2): true
#   Number of signers: 1
#   Signer #1 certificate SHA-256 digest: bf8453e038ac524d45829065ceeb92b0b1c3afe428f8d9b28ee738cd657a02f2
#   (SHA-1 95ea60033472db53dc6fa10c89f03464f4026ff8, DN C=US, O=Android, CN=Android Debug)
sha256sum ~/Downloads/Ruraam-Xclipse-v0.1.1-vulkan-signed.apk   # a consigner au rapport P5
```

Certificat ou schéma différent => **STOP**, ne pas installer, rapporter
l’empreinte obtenue (donnée publique) sans aucun secret.

## 7. Installation par le propriétaire (mise à jour, données préservées)

```sh
cp ~/Downloads/Ruraam-Xclipse-v0.1.1-vulkan-signed.apk \
   /sdcard/Download/Ruraam-Xclipse-v0.1.1-vulkan-signed.apk
```

Puis, depuis Android (Files / installateur de paquets), installer ce
fichier par-dessus l’expérimental actuel : même `applicationId`
`dev.omalauncher.xclipseexp`, même certificat, `versionCode` 56 > 55 —
mise à jour ordinaire préservant Arch Linux, paramètres, thèmes,
widgets, sessions et données de développement. Aucune désinstallation.

## 8. Rollback

- Repli fonctionnel immédiat (sans désinstall) : `terminal.built-in = false`
  dans `style.toml` de l’exp ramène au chemin foot historique.
- Retour v0.1.0 : APK baseline `240c1658…` (versionCode 55, même
  signature) conservé. Android refusant en général le downgrade direct,
  un retour complet exige `adb install -d` depuis un hôte adb, ou une
  désinstallation préalable (perte des données exp) — d’où la sauvegarde
  de l’étape 4 et la validation manuelle P6 avant usage prolongé.
- Aucune migration de données n’est introduite par v0.1.1 (schémas,
  rootfs steps et `Versioned` inchangés).

# SIGNING-STATUS — signature de l'APK expérimental

## 1. Réponse courte

- **Keystore ayant signé l'APK expérimental fonctionnel :**
  `/root/.android/debug.keystore` dans le PRoot d'origine
  (alias `androiddebugkey`). C'est le keystore de debug standard
  qu'AGP crée/utilise automatiquement pour les builds `debug`.
- **Empreinte SHA-256 du certificat (publique) :**
  `bf8453e038ac524d45829065ceeb92b0b1c3afe428f8d9b28ee738cd657a02f2`
  — conforme à l'attendu `bf8453e0…`.
- **Aucune nouvelle clé n'a été générée pour ce kit, aucun keystore
  n'a été copié, aucune clé privée n'est exposée ni incluse ici.**
  Seuls l'emplacement et les empreintes publiques sont rapportés,
  comme demandé. Le fichier keystore lui-même (2 618 octets,
  SHA-256 du fichier
  `5b58ac5680454f87405ba1f5bde103c28003ac40f6816510550924222c0a0230`)
  reste dans le PRoot d'origine et ne doit pas être transféré
  dans ce kit ni publié ailleurs.

## 2. Preuves (revérifiées en lecture seule le 2026-12-11)

Keystore local (`keytool -list`, alias uniquement) :

```
Alias name: androiddebugkey
Owner:    C=US, O=Android, CN=Android Debug
Issuer:   C=US, O=Android, CN=Android Debug
SHA1:     95:EA:60:03:34:72:DB:53:DC:6F:A1:0C:89:F0:34:64:F4:02:6F:F8
SHA256:   BF:84:53:E0:38:AC:52:4D:45:82:90:65:CE:EB:92:B0:B1:C3:AF:E4:28:F8:D9:B2:8E:E7:38:CD:65:7A:02:F2
Valid:    2026-12-10 → 2056-12-02
Algorithm: SHA256withRSA, clé RSA 2048 bits
```

APK fonctionnel (`apksigner verify --print-certs`, jar Java du
build-tools 36.0.0, exécuté en lecture seule) :

```
Verifies
Verified using v2 scheme (APK Signature Scheme v2): true
Number of signers: 1
Signer #1 certificate DN: C=US, O=Android, CN=Android Debug
Signer #1 certificate SHA-256 digest: bf8453e038ac524d45829065ceeb92b0b1c3afe428f8d9b28ee738cd657a02f2
Signer #1 certificate SHA-1 digest:   95ea60033472db53dc6fa10c89f03464f4026ff8
Signer #1 certificate MD5 digest:     3419717e6fcb2edfa0e5c75806adcc21
Signer #1 public key SHA-256 digest:  fda3f324df5e396de16fc221f7bbf1c9a6486961aa6af357048df973e146786c
```

Les deux empreintes sont **identiques**. Elles concordent aussi
avec `baselines/v0.1.0-vulkan/verification/apk-signature.txt`
(copie dans `evidence/apk-signature.txt` de ce kit) et la date de
validité du certificat (émis le 2026-12-10 19:02) précède
immédiatement le premier build réussi de 19:05 — cohérent avec une
création automatique du keystore de debug par AGP/Gradle pendant
cette session, et non avec le keystore de publication amont.

Les trois copies de l'APK fonctionnel sont identiques
(SHA-256 `240c16583ef2a263f91a4eb2b02436c7466af85559a1ab9c64ba67a52964abe8`) :
`/sdcard/Download/omalauncher-xclipse-exp-1.19.0-55.apk`,
`app/build/outputs/apk/foss/debug/app-foss-debug.apk` et
`artifacts/apk/omalauncher-xclipse-exp-1.19.0-55.apk` de la baseline.

## 3. Ce qui n'existe pas ici

- **Pas de `keystore.properties`** dans `/root/omalauncher-src` :
  le build `release` retomberait donc sur la signature `debug`
  (`signingConfigs.getByName(if (uploadKey != null) "release" else "debug")`
  dans `app/build.gradle.kts`), et l'APK de référence est bien un
  `assembleFossDebug` signé debug v2 uniquement.
- **Aucun autre `.jks`/`.keystore`** trouvé dans `/root` ni dans le
  checkout au moment de l'inventaire. Le keystore de publication
  amont (celui des releases GitHub `SimonSchubert/omalauncher`,
  via secrets CI `KEYSTORE_*` dans `.github/workflows/release.yml`)
  n'est pas présent dans ce PRoot et n'est pas celui de l'APK
  expérimental.
- Aucun mot de passe, token ou secret n'est reproduit dans ce kit.
  Le mot de passe par défaut du keystore de debug Android est un
  secret public notoire et n'est volontairement pas écrit ici ;
  `keytool`/`apksigner` de contrôle ci-dessus peuvent être rejoués
  par le propriétaire dans son propre environnement.

## 4. Conséquences pour le nouvel environnement

- Un build dans un workspace neuf générera **son propre**
  `~/.android/debug.keystore` (ou échouera à signer en debug selon
  AGP) : l'empreinte sera alors différente de `bf8453e0…`, et
  l'APK ne pourra pas être installé en mise à jour par-dessus
  l'APK de référence sans désinstallation préalable.
- Reproduire exactement la même signature exigerait de réutiliser
  le même fichier keystore — décision du propriétaire, hors kit :
  **ne pas l'inclure dans le kit, ne pas le copier via le picker,
  ne pas le générer à sa place dans cette étape.**
- Si une signature de publication est requise ensuite, elle relève
  du flux `release.yml` amont (secret CI côté maintainer) ou d'un
  `keystore.properties` local créé par le propriétaire dans le
  workspace cible — jamais d'un fichier fourni par ce kit.

## 5. Périmètre de sécurité de ce kit

Exclus volontairement : clés privées, keystores,
`keystore.properties`, mots de passe, tokens, identifiants,
données personnelles. Inclus uniquement : emplacement du keystore
d'origine (`/root/.android/debug.keystore`), alias public,
empreintes SHA-256/SHA-1/MD5 du certificat et de la clé publique
— toutes déjà publiques via le certificat embarqué dans l'APK
signé et consignées dans la baseline gelée.

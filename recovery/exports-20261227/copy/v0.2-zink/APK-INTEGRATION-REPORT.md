# Intégration APK v0.2.0-zink — rapport (APK non signé, aucune installation)

**Date :** 2026-12-11 · **Autorisation :** GO explicite APK-INTEGRATION
(appliquer `APK-V02-INTEGRATION-PLAN.md` : runtime Zink isolé,
compilation non signée, contrôles exhaustifs, procédure de
signature préparée). **Aucune installation, aucune signature,
aucun gel dans cette phase.**

## Préservation des acquis (vérifié avant/après)

- Baselines v0.1.0 (4028/4028) et v0.1.1 (3311/3311) revérifiées
  par manifeste avant et après l'intégration — inchangées.
- Source v0.1.1 sauvée par sa baseline figée + bundle ; branche
  dédiée créée depuis le bundle figé :
  `.work/v0.2/omalauncher-xclipse-exp`, base `f0156cc`
  (consolidation/v0.1.1-vulkan), branche locale
  **`integration/v0.2-zink`** — commit local `9cfd4ea`
  (aucun push).
- RADV/ICD/WSI bit-identiques (asset `a38bd547…` inchangé dans
  l'APK, voir différentiel) ; Ghostty préservé (même artefact
  `libghostty-vt.a` `51bfbd7e…`, `libterminal.so` même taille
  2 103 840 o et mêmes symboles dynamiques) ; aucune zone
  fonctionnelle du launcher touchée hors les 7 fichiers listés
  ci-dessous (animations, zoom, widgets, TimeMachine, agents IA
  intacts — les seuls changements de code sont l'env gatée, le
  staging du runtime et son toggle, tous inactifs par défaut).

## Changements (7 fichiers + assets, chacun justifié)

| Fichier | Changement | Justification |
|---|---|---|
| `app/build.gradle.kts` | versionCode 56→**57**, versionName `1.19.0-ruraam-0.2.0-zink` | identité v0.2, mise à jour supercédante |
| `assets/xclipse-zink/` (nouveau, 6 entrées) | libs du préfixe config-fix validé (noms SONAME) + METADATA.txt | runtime Zink embarqué, voir plan |
| `linux/GpuDrivers.kt` | constantes `ZINK_*` + `zinkEnv(enabled)` gaté | env par processus uniquement si opt-in |
| `linux/Gpu.kt` | préférence `zinkWanted`, `setZink()` (contrôles identité/ABI/glibc ≥2.43 avant staging), `stageZinkBundle()`, fusion env dans `activate()` | activation explicite Xclipse-only, réversible |
| `linux/Proot.kt` | inchangé (l'env passe par `graphicsEnv` existant) | — |
| `Runtime.kt` | `setZink()` délégué | point d'entrée UI |
| `ui/settings/LinuxScreen.kt` | ligne toggle Zink dans le bloc Xclipse existant | opt-in utilisateur, invisible hors Xclipse |
| `res/values/strings_linux.xml` | 3 chaînes Zink | UI |
| `test/.../GpuTest.kt` | 1 test `zinkEnvIsOptInAndXclipseOnly` | couverture du gatage |

Aucun changement au compositeur, à Ghostty, aux schémas de données,
aux scripts rootfs existants (le runtime est stagé en
`/usr/local/share/omalauncher/ruraam-zink/lib`, préfixe séparé du
bundle Mesa amont `/usr/local/omalauncher-mesa` de Mali/Turnip,
jamais écrasé).

## Compilation et différentiel APK

Toolchain et procédure P3/P4 inchangées (JDK 25 Gradle / JDK 17
Sherpa, HOME isolé, init script anti-signature debug, artefacts
natifs validés repris au bit près de la copie v0.1.1) :

- **APK non signé** : `releases/v0.2-zink/Ruraam-Xclipse-v0.2.0-zink-unsigned.apk`,
  SHA-256 **`f27f49ec2ddc62d91a6e2566b6595fc933fa8f65285f6f2283726b3d2f0aaf4f`**,
  455 entrées ; `apksigner verify` → `DOES NOT VERIFY` (attendu) ;
  aucun keystore généré (`~/.android/debug.keystore` absent).
- **Diff vs v0.1.1 non signé** (449 entrées) : **+6** assets
  xclipse-zink, **0 suppression**, 16 modifiées justifiées :
  6 dex (code v0.2 + renumérotation), manifeste + arsc (version +
  3 chaînes), 2 xml compilés (ids de ressources décalés par les
  nouvelles chaînes, tailles identiques), 6 libs natives
  (tailles et **tables de symboles dynamiques strictement
  identiques** — écarts d'octets = non-déterminisme de build,
  aucune différence fonctionnelle ; libterminal incluse).
  Asset RADV **bit-identique** (`a38bd547…`).
- **Scan secrets** : aucun nom de fichier credential, aucun bloc
  `PRIVATE KEY` dans le contenu de l'APK.

## Validation avant installation

- **Tests unitaires** : suite complète relancée sur les sources
  finales — 622 tests, **1 seul échec préexistant environnemental**
  (`WebSocketConnectTest.fallsBackQuickly`, TEST-NET injoignable,
  déjà présent en P3/P4), 1 ignoré ; nouveau test
  `zinkEnvIsOptInAndXclipseOnly` vert ; `CommentPolicyTest` vert
  après retrait des commentaires ajoutés (aucun commentaire ajouté
  par l'intégration — conforme à la politique du projet).
  `checkFossDebugCompletePackaging` vert au build.
- **Scripts d'installation du runtime** : staging simulé hors
  appareil (assets extraits de l'APK vers un faux rootfs) —
  copies conformes aux empreintes du préfixe validé, ELF AArch64
  et SONAME vérifiés sur les fichiers stagés ; les refus gatés
  (identité non-Xclipse, ABI non-arm64, glibc < 2.43) sont dans
  `stageZinkBundle()` et journalisés.
- **Non-régression statique** : env par défaut inchangé quand
  Zink est éteint (testé), Mali/Adreno jamais concernés
  (constantes et staging conditionnés à `GpuKind.XCLIPSE` +
  identité matérielle), driver RADV et ICD inchangés.

## Signature et rollback (préparés, non appliqués)

Procédure complète dans `APK-V02-SIGNING-AND-ROLLBACK.md` :
signature dans le PRoot officiel uniquement (même certificat
`bf8453e0…`, garde-fou d'empreinte, mots de passe éphémères),
installation par le propriétaire par-dessus vc56, rollback
réaliste en trois voies (toggle Zink off → Mesa système ;
`terminal.built-in=false` ; retour v0.1.1 par `adb install -d`
de l'APK signé conservé, jamais de downgrade supposé).

| Critère | Résultat |
|---|---|
| Baselines/sources préservées, branche v0.2 dédiée | **PASS** |
| Runtime isolé gaté, aucun remplacement Mesa système | **PASS** |
| APK non signé compilé, packaging bloquant vert | **PASS** (`f27f49ec…`) |
| Différentiel exhaustif justifié (0 suppression) | **PASS** |
| Tests unitaires (hors échec environnemental préexistant) | **PASS** |
| Scan secrets / staging simulé | **PASS** |
| Installation / signature / gel v0.2 | **NOT RUN** (autorisation distincte) |

Journaux : `gradle-build-v02.log`, `gradle-final-v02.log`,
`gradle-test-v02*.log` (ce dossier) ; APK dans
`releases/v0.2-zink/` (+ `SHA256SUMS`).

**Conclusion : l'APK v0.2.0-zink non signé est compilé, contrôlé
dans son contenu et testé côté hôte, avec le runtime Zink isolé,
opt-in et réversible. La signature (PRoot officiel), l'installation
(par le propriétaire) et le gel définitif de la baseline v0.2
restent à autoriser séparément.**

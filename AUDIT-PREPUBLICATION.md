# Audit indépendant avant publication — Ruraam-Xclipse

**Date :** 11 décembre 2026  
**Objet :** audit technique, reproductibilité, licences, sécurité et intégration OmaLauncher du dépôt `Ruraam-Xclipse` avant publication sur GitHub.  
**Commit audité :** `ca0b6fd55fd030c8c34f4ac48f22df6c1c6b73da` (`main`, racine, 114 fichiers suivis).  
**Dépôt distant :** `https://github.com/Ruraam/Ruraam-Xclipse` — `main` = `5b7205a3baf00a6cd3911e042bd0c9a19945876a` (`Initial commit`, README de 2 lignes).  
**Mode :** lecture seule. Aucune source modifiée, aucun push, aucun test GPU, aucune activation de la v0.3, aucune modification de la baseline ni de l'installation personnelle.

---

## 1. Verdict

### **NO-GO en l'état.**

Le socle « couche graphique » (patchs, scripts de build/installation, configuration runtime, sondes, documentation) est globalement bien construit et publiable **après corrections**. En revanche, le dépôt contient aujourd'hui :

1. **un défaut critique** dans le chemin Zink de l'intégration OmaLauncher : l'environnement activé pointe vers un répertoire que le staging ne crée jamais ;
2. **une régression Mali/Adreno** dans le même patch : l'installation passe de `pacman -Syu` à `pacman -Sy` pour tous les GPU, contrairement à ce qu'affirme la documentation ;
3. **une CI qui ne teste pas ce qu'elle prétend tester** : l'auto-test des générateurs de référence échoue, mais est masqué par `|| true` ;
4. **une base OmaLauncher non récupérable publiquement** et une intégration qui n'a jamais été compilée ni testée avec Gradle ;
5. **des écarts de provenance et de licence** dans les assets destinés à l'APK.

Un **GO conditionnel** est possible après le plan P0 de la section 10. En l'état, publier reviendrait à publier un correctif Zink dont le chemin d'activation réel n'a pas été validé, et à laisser la CI donner une fausse assurance.

### Ce qui est solide

- Dépôt **source uniquement** : aucun `.so`, APK, rootfs, binaire de sonde, symlink ou fichier setuid suivi ; aucun fichier de plus de 153 Ko.
- Patchs **vérifiés** : `scripts/verify-patches.sh` passe (apply + reverse) sur les pins RADV et Mesa ; le patch Mesa `0002` reproduit **exactement** les deux fichiers de la baseline ; le patch WSI publié est bien le `recount-fixed` (`561da398…`), et non l'original corrompu.
- Le garde WSI est bien compilé dans le binaire validé `a38bd547…` (désassemblage de `wsi_drm_init_swapchain_implicit_sync`), et l'analyse du patch ne montre ni fuite ni modification du chemin DMA-BUF.
- Les patchs Zink sont **inertes par défaut**, gatés par variables d'environnement, avec vérification d'identité matérielle avant retour du fd ; les chemins d'erreur ferment correctement le fd.
- Licences globalement sérieuses : MIT avec carve-out, `LICENSES/` fourni, notices RADV/Mesa/OmaLauncher, pas de blob propriétaire Samsung.
- Sécurité : aucun secret détecté, aucun APK/rootfs/donnée personnelle, scan indépendant propre, `git fsck` ne trouve qu'un ancien `.gitignore` sans secret.
- Isolation et réversibilité : staging sous `/usr/local`, Mesa système non remplacé, sélection par processus, `--remove` dédié.

---

## 2. Périmètre, méthode et limites

### 2.1 Éléments examinés

- L'arbre complet `ca0b6fd` : 114 fichiers, 7 scripts exécutables, documentation EN/FR, CI, intégration OmaLauncher.
- Les patchs `patches/wsi/`, `patches/zink/` (fonctionnels et historique), leurs pins et leurs applies/reverses.
- Les scripts `scripts/build/`, `scripts/install/`, `scripts/verify-patches.sh`, `scripts/scan-secrets.sh`.
- Le runtime `runtime/` et les assets texte de `integration/omalauncher/`.
- Le patch d'intégration `integration/omalauncher/omalauncher-xclipse-graphics.patch`.
- Le dépôt distant `origin/main` et l'historique Git local.
- La baseline figée externe (validée en phase 1) et les artefacts binaires de référence, en lecture seule.

### 2.2 Preuves réellement produites

| Vérification | Résultat |
|---|---|
| `scripts/verify-patches.sh` sur les pins Mesa/RADV | **PASS** (apply + reverse, y compris l'historique Zink) |
| `0002` Mesa appliqué sur `f390577d` | `platform_wayland.c` = `04f54f6c…`, `zink_screen.c` = `841253a4…` — **identiques à la baseline** |
| Patch WSI publié vs asset d'intégration | Même SHA-256 `561da398e7c4039c8a72385eef4dd78a0bc86c09800773cd17381f5d4196b7d0` |
| Binaire RADV validé | `a38bd5478344b37d352d6bf1fc40f00700f9342805ff42f5f1e1e2e9246ed9df` (stripped) ; `55b582fc…` non patché |
| Binaire RADV non stripped | `a649d366…` ; désassemblage : garde `image_type != WSI_IMAGE_TYPE_DRM` présente |
| Source RADV de la baseline | Pristine par rapport au pin `cc87fdf` (aucun diff) |
| Build des sondes (phase 1) | 23 cibles compilées, aucune exécution GPU |
| `detect-xclipse.sh` | Cas positif et négatif OK |
| `sh -n` sur tous les scripts | OK |
| `python3 -m py_compile` des vérificateurs | OK |
| `scripts/scan-secrets.sh` | **clean** |
| Scan indépendant (tokens, clés, chemins personnels) | Aucun secret réel ; seules occurrences placeholder/génériques |
| `git fsck` | Un seul blob inaccessible : ancien `.gitignore`, 609 o, sans secret |
| Fichiers suivis | 107 en `100644`, 7 en `100755`, 0 symlink, 0 setuid, 0 binaire |
| Taille maximale | `tests/vulkan/device/feature-queries.inc`, 152 970 o |
| Patch OmaLauncher sur `f2515ce8` | `git apply --check` = 0 ; 14 entrées de diff ; 8 fichiers suivis modifiés + 6 nouveaux |
| Pré-images des 8 fichiers modifiés | Blobs **identiques** entre `7154055c` et `f2515ce8` |
| `libgallium` | ELF AArch64, NEEDED `libSPIRV-Tools.so`, GLIBC max **2.43** |
| `libEGL` / `libGLESv2` / `libgbm` | GLIBC max 2.38 |
| RADV patché | GLIBC max 2.38 |
| APK validé | signé `1d9314b6…`, non signé `f27f49ec…` ; assets Zink conformes aux hashes validés |

### 2.3 Limites de cet audit

- **Gradle non exécuté** : Java n'est pas configuré via `mise` et le SDK Android n'est pas installé. Le patch OmaLauncher n'a donc pas été compilé ni testé.
- **Aucun test GPU** : pas d'accès au Xclipse 940, pas d'autorisation d'exécution ; les résultats matériels cités sont ceux de la baseline, pas une revalidation indépendante.
- **Pas de rebuild complet** RADV/Mesa : les scripts et les patchs ont été vérifiés, pas la reconstruction effective des binaires.
- **Pas de CI GitHub live** : le workflow a été lu et le self-test reproduit localement, mais aucun run GitHub Actions n'a été observé.
- **Pas de revue juridique** : l'analyse de licence est technique, pas un avis juridique.
- La baseline et son `verify-baseline.sh` sont **externes au dépôt** ; un lecteur public ne peut pas rejouer la preuve des 17 487 fichiers.
- Les tests Mali/Adreno sont **statiques** ; aucun matériel Mali/Adreno n'a été utilisé.

Classification utilisée dans ce rapport : **Confirmé** = reproduit par commande ou lecture directe du code ; **Déduit** = conséquence logique fortement étayée ; **Non vérifié** = matériel/Gradle/CI live.

---

## 3. Constats par criticité

### Tableau de synthèse

| ID | Sévérité | Sujet | Emplacement principal |
|---|---|---|---|
| **C1** | **Critique** | Le toggle Zink exporte un `LD_LIBRARY_PATH` qui n'existe pas | `GpuDrivers.kt`, `Gpu.kt` |
| **M1** | **Majeur** | `pacman -Sy` imposé aussi à Mali/Turnip (régression) | `GpuDrivers.kt`, `GpuTest.kt` |
| **M2** | **Majeur** | CI : self-test en échec masqué par `\|\| true` | `.github/workflows/ci.yml` |
| **M3** | **Majeur** | Pin OmaLauncher `7154055c` inaccessible ; intégration non testée | `docs/BUILD.md`, patch |
| **M4** | **Majeur** | Hash RADV `a38bd547` codé en dur : un rebuild mainteneur est rejeté | `GpuDrivers.kt` |
| **M5** | **Majeur** | Provenance RADV erronée dans l'asset (`Samsung/mesa-termux`) | `assets/xclipse/METADATA.txt` |
| **M6** | **Majeur** | Dépendance `libSPIRV-Tools.so` non déclarée ni vérifiée | `stage-runtime.sh`, docs |
| **M7** | **Majeur** | L'asset « licence Mesa » de l'APK est un extrait, pas la licence MIT | `assets/xclipse/MESA-LICENSE.rst` |
| **M8** | **Majeur** | Docs : « post-installation » et « toggle » surévaluent la validation réelle | `README.md`, `docs/VALIDATION.md` |
| m1–m12 | Mineur | Liens, chemins, identité, hygiène CI, vérifications | voir §3.3 |

---

### 3.1 Critique

#### C1 — Le toggle Zink de l'intégration OmaLauncher pointe vers un répertoire inexistant

**Fichiers et lignes :**

- `integration/omalauncher/files/app/src/main/kotlin/dev/omalauncher/linux/GpuDrivers.kt:162-164` :
  ```kotlin
  const val ZINK_PREFIX = "/usr/local/ruraam-zink"
  const val ZINK_LIB = "$ZINK_PREFIX/lib"
  const val ZINK_BUNDLE_DIR = "/usr/local/share/omalauncher/ruraam-zink"
  ```
- `GpuDrivers.kt:175-181` : `zinkEnv(true)` retourne
  `LD_LIBRARY_PATH=/usr/local/ruraam-zink/lib`.
- `Gpu.kt:186-212` : `stageZinkBundle()` copie les cinq assets dans
  `${ZINK_BUNDLE_DIR}/lib`, c'est-à-dire `/usr/local/share/omalauncher/ruraam-zink/lib`.
- `Gpu.kt:160` : `activate()` applique `driver.env + zinkEnv(...)` au processus invité.
- `GpuTest.kt:194-211` : le test **entérine** le mauvais chemin
  (`LD_LIBRARY_PATH=/usr/local/ruraam-zink/lib`, `ZINK_PREFIX=/usr/local/ruraam-zink`) sans vérifier que le répertoire est créé.

**Preuve :**

```
stageZinkBundle()  -> /usr/local/share/omalauncher/ruraam-zink/lib
zinkEnv()          -> LD_LIBRARY_PATH=/usr/local/ruraam-zink/lib
```

Sur le rootfs actif :

```
/usr/local/ruraam-zink                     : absent
/usr/local/share/omalauncher/ruraam-zink   : présent (bundle APK)
```

Aucun bind, symlink ou script de l'intégration ne crée `/usr/local/ruraam-zink` : `grep -R "ruraam-zink"` dans `integration/omalauncher/files` ne trouve que les constantes, le test et les métadonnées ; `Proot.kt` et `Gpu.kt` ne créent pas ce chemin. `runtime/env.sh` et `stage-runtime.sh` utilisent bien `/usr/local/ruraam-zink`, mais **le toggle APK n'appelle pas `stage-runtime.sh`**.

**Pourquoi la validation Z5 ne l'a pas vu :**

Le rapport `Z5-POSTINSTALL-REPORT.md` indique que les sondes ont été recompilées contre le préfixe déployé, avec :

```
prefix=/usr/local/share/omalauncher/ruraam-zink
LD_LIBRARY_PATH="$prefix/lib"
```

Elles ont donc chargé le bundle **directement**, avec leur propre environnement, et non l'environnement produit par `zinkEnv()`. Le rapport dit lui-même que le toggle a servi au staging, pas que son environnement a été exercé. La validation couvre les **bibliothèques**, pas le **chemin d'activation du produit**.

**Impact :**

Sur une installation fraîche, activer Zink dans les réglages exporte un `LD_LIBRARY_PATH` vide de contenu. Le chargeur EGL ne trouve pas `libEGL.so.1` / `libgallium-27.0.0-devel.so` à cet endroit ; selon les cas :

- retour au Mesa système (non patché) avec `MESA_LOADER_DRIVER_OVERRIDE=zink` : le correctif EGL/Wayland n'est pas appliqué, donc risque de zéro config ou d'échec de présentation ;
- échec de création de contexte GL/EGL ;
- comportement différent de celui qui a été validé matériellement.

C'est un **blocage fonctionnel** de la fonctionnalité Zink de l'intégration, et la documentation la présente comme validée.

**Correctif recommandé :**

1. Choisir **un seul chemin canonique** pour Zink. Le plus simple est d'aligner `ZINK_PREFIX` sur `ZINK_BUNDLE_DIR` :
   ```kotlin
   const val ZINK_BUNDLE_DIR = "/usr/local/share/omalauncher/ruraam-zink"
   const val ZINK_PREFIX = ZINK_BUNDLE_DIR
   const val ZINK_LIB = "$ZINK_PREFIX/lib"
   ```
   ou, si l'on garde `/usr/local/ruraam-zink` comme chemin public, faire écrire `stageZinkBundle()` dans `ZINK_LIB` et mettre à jour `zinkStaged()`.
2. Mettre à jour `runtime/env.sh`, `runtime/README.md`, `docs/ARCHITECTURE.md` et les deux `METADATA.txt` pour refléter le chemin unique.
3. Ajouter un test qui, après staging, vérifie que `File(ZINK_LIB, "libEGL.so.1")` existe **et** que `zinkEnv(true)` contient exactement ce chemin.
4. Revalider sur matériel : toggle on → vérifier avec `LD_DEBUG=libs` ou `lsof` que `libEGL`/`libgallium` viennent du bundle ; rejouer Z2/Z3/Z4/Z5 ; toggle off → P7 Vulkan.

**Sévérité :** critique. **Statut :** confirmé par lecture du code et par l'état du rootfs.

---

### 3.2 Majeurs

#### M1 — `pacman -Sy` imposé à Mali/Turnip : régression et documentation fausse

**Fichiers et lignes :**

- `integration/.../GpuDrivers.kt:251-257` :
  ```kotlin
  val base = pacmanInstall(driver.packages, upgrade = false) + ...
  ```
  Cette ligne s'applique à **tous** les `GpuKind`.
- `Shell.kt:19-24` : `upgrade = true` par défaut, mais `upgrade=false` produit `pacman -Sy`.
- Upstream `f2515ce8` : `installScript()` appelait `pacmanInstall(driver.packages)`, soit `pacman -Syu`.
- `GpuTest.kt:174-184` : le test `maliAndTurnipKeepTheirDriverScripts` affirme
  `assertFalse(script.contains("pacman -Syu"))` — il **entérine** la régression au lieu de préserver le comportement amont.
- `docs/INTEGRATION-OMALAUNCHER.md:35-38` affirme que les scripts Mali/Turnip gardent leur forme, « no `-Syu` change ». C'est faux.

**Impact :**

Pour tous les utilisateurs Mali/Turnip, l'installation passe d'une mise à jour complète (`-Syu`) à un rafraîchissement de base + installation sans upgrade (`-Sy`). Sur Arch, `-Sy` sans `-u` est un **partial upgrade** non supporté : risques d'incohérence de dépendances, notamment autour de `mesa`, `vulkan-swrast`, `libdrm`, `wayland`. La régression est indépendante de Xclipse et contredit l'objectif de non-régression du patch.

**Correctif recommandé :**

```kotlin
val base = pacmanInstall(
    driver.packages,
    upgrade = driver.kind != GpuKind.XCLIPSE,
) + ...
```

Puis :

- tester que Mali/Turnip contiennent `pacman -Syu` et **pas** le probe lavapipe/sysfs ;
- tester que Xclipse contient `pacman -Sy` et le probe lavapipe ;
- mettre à jour `docs/INTEGRATION-OMALAUNCHER.md` et `GpuTest` en conséquence.

**Sévérité :** majeure. **Statut :** confirmé par comparaison upstream/patch et par le test ajouté.

---

#### M2 — CI : le self-test des vérificateurs échoue mais est masqué

**Fichiers et lignes :**

- `.github/workflows/ci.yml:33-34` :
  ```yaml
  python3 -m py_compile tests/gles/verify_*.py tests/vulkan/device/gen-features.py
  python3 tests/gles/verify_texture.py --selftest-baseline /dev/null /dev/null 2>/dev/null || true
  ```
- `tests/gles/verify_texture.py:42-56` : le mode `--selftest-baseline` existe et attend **deux fichiers baseline** ; avec `/dev/null`, il lit des buffers vides, l'assertion `pattern != baseline texture.rgba` échoue, et le script sort en erreur 1.
- `docs/VALIDATION.md:72` affirme pourtant : « ✅ CPU self-tests of the pixel verifiers' reference generators ».

**Preuve locale :**

```
$ python3 tests/gles/verify_texture.py --selftest-baseline /dev/null /dev/null
AssertionError: pattern != baseline texture.rgba
exit=1
```

Le `|| true` et le `2>/dev/null` transforment cet échec en succès de job. La CI **compile** les vérificateurs, mais ne teste pas leurs générateurs.

**Impact :**

Fausse assurance : une régression dans la génération des références (texture, triangle, multiframe) peut passer inaperçue. La documentation présente comme prouvé ce qui ne l'est pas. C'est un problème d'intégrité de la CI, pas seulement de confort.

**Correctif recommandé :**

- Supprimer `|| true`.
- Soit fournir les baselines `.rgba` (non publiées aujourd'hui), soit ajouter un mode `--selftest` sans fichiers qui compare les buffers générés aux SHA-256 publiés dans `tests/*/expected-sha256.txt` (`a4f8042f…`, `5a565756…`, etc.) et échoue en cas d'écart.
- Ajouter au minimum un test qui vérifie que le mode self-test **échoue** sur une baseline corrompue (test négatif).
- Mettre à jour `docs/VALIDATION.md`.

**Sévérité :** majeure. **Statut :** confirmé par exécution locale.

---

#### M3 — Pin OmaLauncher `7154055c` non récupérable ; intégration non compilée

**Fichiers et lignes :**

- `docs/BUILD.md:13`, `docs/INTEGRATION-OMALAUNCHER.md:12`, `THIRD_PARTY_NOTICES.md` : base `7154055c282ba9568ad46e008ec91e4448e4236a`.
- Le commit `7154055c` **n'existe plus** dans l'historique public actuel de `SimonSchubert/omalauncher` : `git cat-file` sur un clone frais échoue ; il n'est présent que dans un clone local ancien (avant réécriture upstream).
- `main` public actuel au moment de l'audit : `f2515ce8fd6ca3539408ce36f4a9b97962076ed1`.
- `docs/INTEGRATION-OMALAUNCHER.md:56-69` : la checklist est explicitement **non cochée** : rebase, remplacement du METADATA, `./gradlew test`, validation matérielle.

**Mitigation vérifiée :**

- Les blobs des **8 fichiers modifiés** par le patch sont **identiques** entre `7154055c` et `f2515ce8` (Runtime, Gpu, GpuDrivers, Proot, Shell, LinuxScreen, strings, GpuTest). Le patch s'applique donc textuellement sur `main` actuel.
- `git apply --check` sur `f2515ce8` passe ; les 6 nouveaux fichiers ne posent pas de conflit.
- Cela ne remplace pas une compilation : `git apply` ne prouve ni la compilation Kotlin, ni l'exécution des tests, ni l'absence de régression.

**Impact :**

- Un lecteur public ne peut pas cloner la base documentée : la provenance du patch n'est pas reproductible.
- L'intégration est présentée comme « préparée » mais n'a pas passé le minimum de validation (Gradle).
- La documentation mélange deux bases : `f0156cc` (branche expérimentale v0.1.1) et `7154055c` (base du diff PR) ; `docs/VALIDATION.md:21` et `docs/PROVENANCE.md:25` ne facilitent pas la distinction.

**Correctif recommandé :**

1. Remplacer le pin par un commit public actuel (`f2515ce8` au moment de l'audit, ou plus récent), puis re-générer le patch et re-vérifier `git apply --check`.
2. Exécuter `./gradlew test` sur cette base et joindre le résultat.
3. Si l'historique de `7154055c` doit être conservé, le documenter comme **base historique non récupérable** et fournir la base publique équivalente.
4. Distinguer explicitement dans `VALIDATION.md` : base expérimentale `f0156cc` ≠ base du PR `7154055c`/`f2515ce8`.

**Sévérité :** majeure. **Statut :** confirmé (fetch public, comparaison de blobs, apply).

---

#### M4 — Le hash RADV `a38bd547` codé en dur bloque le rebuild par le mainteneur

**Fichiers et lignes :**

- `GpuDrivers.kt:235` : le `DriverPayload.RawLibrary` du driver Xclipse porte
  `sha256 = "a38bd547…"` ; c'est ce hash que `fetch()` vérifie avant `install`.
- `GpuDrivers.kt:186` : `XCLIPSE_SO_SHA256` duplique la même valeur mais n'est
  pas utilisé par le flux d'installation (constante morte, à supprimer ou à
  utiliser comme source unique).
- `GpuDrivers.kt:350-384` : `fetch()` vérifie le hash de l'asset avant `install`.
- `docs/INTEGRATION-OMALAUNCHER.md:41-52` : le patch ne contient **aucun `.so`** ; le mainteneur doit fournir ou reconstruire le pilote.
- `docs/BUILD.md:15-16` : un rebuild peut légitimement différer (`build-id`, timestamps).

**Impact :**

Si le mainteneur reconstruit RADV (recommandation de la checklist), le binaire n'aura probablement pas le hash `a38bd547…` ; `fetch()` échouera et l'installation Xclipse sera refusée. Le patch n'est donc **pas fonctionnel après rebuild** sans modifier le code. Inversement, s'il utilise l'artefact validé, il doit se le procurer hors dépôt.

**Correctif recommandé :**

- Générer le hash au build (par exemple un fichier `SHA256SUMS` produit par le script et lu par Gradle/asset metadata) plutôt qu'une constante codée en dur.
- Ou documenter explicitement dans la checklist : « si rebuild, mettre à jour le hash du `DriverPayload.RawLibrary` (ligne 235), la constante dupliquée `XCLIPSE_SO_SHA256` (ligne 186) et `SHA256SUMS` », avec un test qui échoue si l'asset et le hash divergent.
- Décider avec le mainteneur de la provenance : artefact épinglé vs rebuild ; dans les deux cas, le hash doit être une donnée de build, pas une constante indépendante.

**Sévérité :** majeure. **Statut :** confirmé par lecture du code et des docs.

---

#### M5 — Provenance RADV erronée dans l'asset d'intégration

**Fichier :**

- `integration/.../assets/xclipse/METADATA.txt:2` :
  ```
  Source: https://github.com/Samsung/mesa-termux (Ruraam-Xclipse fork lineage)
  ```
- La provenance réelle est `https://github.com/JimVulkan/radv-xclipse` @ `cc87fdf…` (cf. `THIRD_PARTY_NOTICES.md`, `docs/PROVENANCE.md`, `patches/radv/README.md`).
- `docs/INTEGRATION-OMALAUNCHER.md:57-60` reconnaît que la ligne est fausse et demande de la retirer, mais **le patch publié la contient toujours**.

**Impact :**

Attribution et provenance fausses dans un artefact destiné à être distribué. Risque de confusion sur l'origine du code, sur la licence et sur le mainteneur à créditer. La checklist reconnaît le problème, ce qui aggrave l'écart entre le document et l'artefact.

**Correctif recommandé :**

Remplacer par :

```
Source: JimVulkan/radv-xclipse @ cc87fdf71267dd0acc3b470920a6566a1a46f0be
        + patches/wsi/0001-wsi-drm-no-implicit-sync-for-cpu-shm.recount-fixed.patch
```

Regénérer le patch et l'asset, mettre à jour `docs/INTEGRATION-OMALAUNCHER.md` (cocher la case), et vérifier qu'aucun test ne dépend de l'ancienne chaîne.

**Sévérité :** majeure. **Statut :** confirmé.

---

#### M6 — `libSPIRV-Tools.so` : dépendance runtime non déclarée ni vérifiée

**Preuve :**

```
$ objdump -p libgallium-27.0.0-devel.so | grep NEEDED
  NEEDED libdrm.so.2
  NEEDED libSPIRV-Tools.so
  NEEDED libm.so.6
  NEEDED libgcc_s.so.1
  NEEDED libc.so.6
  NEEDED ld-linux-aarch64.so.1
```

**Fichiers concernés :**

- `scripts/install/stage-runtime.sh:23` : `ZINK_LIBS` ne contient pas `libSPIRV-Tools.so` et aucun contrôle ne vérifie sa présence.
- `runtime/README.md` et `docs/ARCHITECTURE.md` ne mentionnent que GLIBC 2.43.
- `runtime/validated-artifacts.sha256` ne contient pas de hash pour cette bibliothèque.

**Mitigation :** dans le rootfs OmaLauncher validé, le paquet `mesa` dépend de `spirv-tools` (`pacman -Si mesa` le confirme) et `/usr/lib/libSPIRV-Tools.so` est présent. Le chemin validé fonctionne donc. Mais un rootfs minimal, ou un staging sur une autre image, peut réussir le staging puis échouer au chargement de `libgallium`.

**Correctif recommandé :**

- Ajouter un préflight dans `stage-runtime.sh` : `readelf -d` / `ldd` + `ldconfig -p` ou test de présence de `libSPIRV-Tools.so` ; message d'erreur explicite.
- Documenter `spirv-tools` comme prérequis runtime (ou le stager avec sa licence Apache-2.0 et son hash).
- Ajouter la mention dans `THIRD_PARTY_NOTICES.md` si le binaire est distribué (aujourd'hui le dépôt ne distribue pas de binaire, mais l'APK/mainteneur le fera).

**Sévérité :** majeure (complétude runtime). **Statut :** confirmé.

---

#### M7 — L'asset « licence Mesa » de l'APK est un extrait, pas la licence MIT

**Fichier :**

- `integration/.../assets/xclipse/MESA-LICENSE.rst` : 50 lignes, copie de l'introduction de `docs/license.rst` de Mesa.
- Il se termine par « You may find all the licenses used within this project in the licenses/ directory » — un répertoire qui n'est **pas** embarqué dans l'APK.
- Le texte MIT complet est dans `LICENSES/SPDX/MIT.txt` du dépôt, mais **pas** dans l'asset de l'APK.
- `LICENSES/Mesa-main-MIT.rst` est également un extrait de 50 lignes ; le dépôt compense avec `SPDX/`, mais l'APK non.

**Impact :**

Si le mainteneur ajoute les binaires Mesa/Zink à l'APK (ce que le patch prévoit), l'obligation de notice MIT n'est pas satisfaite par cet asset. Risque de non-conformité à la distribution, et information trompeuse pour l'utilisateur.

**Correctif recommandé :**

- Remplacer l'asset par le texte MIT complet (`LICENSES/SPDX/MIT.txt`) ou ajouter les fichiers de licence complets dans l'APK.
- Inclure également les notices RADV (`RADV-XCLIPSE-NOTICE.txt`) et, si `libSPIRV-Tools` est distribué, Apache-2.0.
- Ajouter une case « licences complètes dans l'APK » à la checklist du PR.

**Sévérité :** majeure pour la distribution APK ; le dépôt source, lui, contient les textes complets. **Statut :** confirmé.

---

#### M8 — La documentation surévalue la validation « post-installation » et le toggle

**Fichiers :**

- `README.md:21-38` : « post-installation replay », « toggling the runtime off removed it… toggling it on re-staged it bit-identically ».
- `docs/VALIDATION.md:26-38` : tableau « Post-installation replay… toggles ».
- `Z5-POSTINSTALL-REPORT.md` est plus précis : il dit que les sondes ont été recompilées contre le préfixe déployé et exécutées avec leur propre `LD_LIBRARY_PATH` ; il ne dit pas que l'environnement du toggle a été utilisé.

**Impact :**

Le lecteur comprend que le toggle Zink a été validé de bout en bout. En réalité, seules les bibliothèques déployées ont été validées ; le chemin d'activation du produit ne l'a pas été (C1). C'est une surinterprétation, même si le rapport Z5 contient les nuances.

**Correctif recommandé :**

- Après correction de C1, revalider le toggle et mettre à jour les tableaux.
- En attendant, ajouter une matrice explicite :
  - bibliothèques validées matériellement : oui ;
  - staging APK : oui ;
  - environnement du toggle APK : **non** ;
  - rebuild public : **non** ;
  - autres GPU : **non**.
- Reformuler « post-installation replay » en « replay des binaires déployés, environnement du toggle non exercé » tant que C1 n'est pas corrigé.

**Sévérité :** majeure (intégrité des affirmations). **Statut :** confirmé par confrontation du rapport Z5 et du code.

---

### 3.3 Mineurs

| ID | Constat | Emplacement | Correctif |
|---|---|---|---|
| m1 | `runtime/env.sh` ne définit pas `VK_DRIVER_FILES` ; le commentaire demande de le faire soi-même, alors que README/SECURITY/ARCHITECTURE parlent de sélection par chemin ICD absolu | `runtime/env.sh:6-9` | Exporter un défaut documenté ou ajouter l'export commenté dans le quick start |
| m2 | `stage-runtime.sh` saute le contrôle GLIBC si `objdump` est absent ; aucun contrôle de hash des libs Zink ; un hash RADV différent n'est qu'un warning | `stage-runtime.sh:48-57, 73-79` | Rendre le contrôle bloquant ou expliciter l'avertissement ; vérifier les hashes Zink |
| m3 | `docs/VALIDATION.md:17` cite `./scripts/verify-baseline.sh`, absent du dépôt ; la baseline n'est pas publique | `docs/VALIDATION.md` | Publier un vérificateur sanitizé ou présenter la preuve comme externe |
| m4 | `THIRD_PARTY_NOTICES.md:25` parle de « two small Mesa patches in `patches/wsi/` and `patches/zink/` » : le patch WSI est contre RADV, et `history/` contient 3 patchs de diagnostic | `THIRD_PARTY_NOTICES.md` | Corriger l'attribution et mentionner `history/` |
| m5 | Liens de licence cassés : `LICENSES/Mesa-THIRD_PARTY_NOTICES.md` référence `LICENSES/Apache-2.0.txt`, `MIT.txt`, etc., alors que les textes sont dans `LICENSES/SPDX/` ; `LICENSES/OmaLauncher-THIRD_PARTY.md:3` lie `[LICENSE](LICENSE)` au lieu de `../LICENSE` | `LICENSES/` | Corriger les chemins relatifs |
| m6 | « reproducible » / « reproductibles » peut laisser croire à une reproducibilité bit-à-bit ; `docs/BUILD.md` reconnaît que le build peut différer | `README.md:10`, `README.fr.md:11` | Parler de « reconstructible » / « scripts de reconstruction » |
| m7 | Identité Git placeholder : `Ruraam-Xclipse contributors <ruraam@localhost>` dans le commit et `From: Ruraam Xclipse <ruraam@localhost>` dans les patchs | commit `ca0b6fd`, patchs | Définir l'identité réelle avant le commit de publication |
| m8 | `scan-secrets.sh` ne scanne que l'arbre, pas l'historique ; un seul commit aujourd'hui, donc équivalent, mais fragile | `scripts/scan-secrets.sh` | Ajouter `git grep` sur `git rev-list --all` en CI |
| m9 | Actions GitHub épinglées à `@v4`, pas à un SHA | `.github/workflows/ci.yml` | Épingler les actions par SHA (hygiène supply-chain) |
| m10 | `runtime/README.md:16` affirme que staging script et toggle créent « identical paths » ; faux (C1) | `runtime/README.md` | Corriger avec le chemin canonique |
| m11 | `docs/ARCHITECTURE.md` dit que « disabling the toggle deletes the staged runtime directory » ; le toggle GPU (`turnOff`) ne supprime pas le bundle Zink, seul `setZink(false)` le fait | `docs/ARCHITECTURE.md:88-95` | Préciser quel toggle |
| m12 | `stage-runtime.sh --remove` ne supprime pas le bundle APK `/usr/local/share/omalauncher/ruraam-zink` ; la doc parle de revert complet | `stage-runtime.sh`, `runtime/README.md` | Documenter ou supprimer aussi le bundle |

---

## 4. Reproductibilité et chaîne de build

### 4.1 Pins

| Composant | Pin | Accessibilité publique | Vérification |
|---|---|---|---|
| RADV-for-Xclipse | `cc87fdf71267dd0acc3b470920a6566a1a46f0be` (tree `ad21588d…`) | Oui (`JimVulkan/radv-xclipse`) | Source baseline pristine ; patch WSI apply/reverse OK |
| Mesa | `f390577db1be8de4f694254f558a8ec6a48ab38e` (27.0.0-devel) | Oui (`gitlab.freedesktop.org/mesa/mesa`) | Patch `0002` apply/reverse OK ; fichiers identiques à la baseline |
| OmaLauncher | `7154055c282ba9568ad46e008ec91e4448e4236a` | **Non** (commit réécrit/disparu) | Présent uniquement dans un clone local ancien ; blobs des 8 fichiers modifiés identiques à `f2515ce8` |
| OmaLauncher actuel | `f2515ce8fd6ca3539408ce36f4a9b97962076ed1` | Oui | Patch textuellement applicable ; Gradle non exécuté |
| Meson wraps | libdrm 2.4.133, expat 2.5.0, zlib 1.3.1, wayland-protocols 1.41 | Oui | `source_hash` / `patch_hash` présents dans les `.wrap` de Mesa |

### 4.2 Patchs

| Patch | SHA-256 | Apply/reverse | Correspondance baseline |
|---|---|---|---|
| WSI `recount-fixed` | `561da398e7c4…` | OK sur RADV `cc87fdf` | Binaire `a38bd547…` ; garde désassemblée |
| Zink `0001` (intermédiaire) | `bdcec44fdf8c…` | OK sur Mesa `f390577d` | Sous-ensemble de `0002` |
| Zink `0002` (cumulatif fonctionnel) | `7d4b9e1b4267…` | OK sur Mesa `f390577d` | `platform_wayland.c` = `04f54f6c…`, `zink_screen.c` = `841253a4…` — identiques |
| Zink history `0003` | `79225ee62c65…` | OK | Log-only, non livré |
| Zink history `0004` | `ac09edb387d6…` | OK | Log-only, non livré |
| Zink history `0005` | `92dd5a740b2e…` | OK | Log-only, non livré |

**Ordre :** appliquer `0002` seul. `0001` puis `0002` échoue (contenu cumulatif) ; `0002` puis `0001 -R` est cohérent. C'est documenté dans `patches/zink/README.md` et vérifié.

### 4.3 Binaires validés vs reconstruction publique

| Élément | Hash / preuve | Statut |
|---|---|---|
| RADV patché stripped | `a38bd5478344b37d352d6bf1fc40f00700f9342805ff42f5f1e1e2e9246ed9df` | Artefact validé, **pas** reproductible bit-à-bit garanti |
| RADV non patché | `55b582fc…` | Référence upstream |
| RADV patché unstripped | `a649d366…` | Preuve de build |
| Zink `libEGL` | `d0915f95…` | Validé |
| Zink `libGLESv2` | `c75075ca…` | Validé |
| Zink `libgallium` | `0904513e…` | Validé ; GLIBC max 2.43 |
| Zink `libgbm` | `83fe1f08…` | Validé |
| `dri_gbm` | `41c81b48…` | Validé |
| ICD installé | `7698ff32…` | Identique à `runtime/icd/…` |
| APK signé | `1d9314b6…` | Validé |
| APK non signé | `f27f49ec…` | Validé |

**Distinction importante :**

- **Compilation** : les scripts publics peuvent compiler les mêmes sources avec les mêmes options.
- **Reconstruction** : le résultat est fonctionnellement équivalent, mais **pas nécessairement bit-à-bit** (build-id, timestamps, toolchain). `docs/BUILD.md` le reconnaît.
- **Validation matérielle** : elle porte sur les artefacts `a38bd547…` / Zink `0904513e…` et sur le Xclipse 940 testé, **pas** sur un rebuild public ni sur un autre GPU.

Le README emploie « reproducible » ; il faut lire « reconstructible », pas « bit-reproducible ». C'est acceptable si le mot est précisé (m6).

Les options Meson du script public ont été comparées à la configuration validée : elles sont identiques ; seuls les shims et chemins privés de la v0.2 ont été retirés. En revanche, la toolchain n'est pas hermétique (pas de `SOURCE_DATE_EPOCH`, pas de sysroot épinglé), ce qui explique qu'un rebuild public puisse différer du binaire validé même avec les mêmes sources et options.

### 4.4 CI

Le workflow ARM64 couvre :

- syntaxe shell (`sh -n`), ShellCheck si disponible ;
- `py_compile` des vérificateurs ;
- scan de secrets ;
- apply/reverse des patchs sur les pins ;
- compilation des sondes (jamais exécutées).

Il **ne couvre pas** :

- l'auto-test réel des générateurs (M2) ;
- le patch OmaLauncher (apply, Gradle, tests) ;
- les tests matériels (normal, documenté) ;
- la reconstruction RADV/Mesa.

Le job `patch-apply` clone Mesa/RADV via réseau ; c'est acceptable mais dépend de GitLab/GitHub. Le label `ubuntu-24.04-arm` n'a pas été vérifié en run réel.

### 4.5 Conclusion reproductibilité

**Suffisante pour une publication source expérimentale**, après correction de M2/M3/M4. **Insuffisante pour affirmer** que le binaire validé est reconstructible à l'identique ou que l'intégration APK est validée de bout en bout.

---

## 5. Licences, provenance et conformité

### 5.1 Dépôt source

- `LICENSE` : MIT pour le matériel original, avec carve-out explicite pour Mesa/RADV/Zink/Wayland/OmaLauncher. Correct.
- `LICENSES/` : Mesa MIT, JimVulkan MIT, OmaLauncher MIT, notices RADV compilées (367 lignes), textes SPDX (Apache-2.0, BSD, BSL, GPL-2.0, Linux-syscall-note, MIT, Zlib). Globalement solide.
- `THIRD_PARTY_NOTICES.md` : tableau correct pour Mesa, RADV, Zink, Wayland, OmaLauncher. Deux réserves :
  - ligne 25 : « two small Mesa patches in `patches/wsi/` and `patches/zink/` » — le patch WSI est contre RADV, pas Mesa (m4) ;
  - `libSPIRV-Tools` (Apache-2.0), dépendance de link de `libgallium`, n'est pas mentionné (M6).
- Liens cassés dans `LICENSES/Mesa-THIRD_PARTY_NOTICES.md` et `LICENSES/OmaLauncher-THIRD_PARTY.md` (m5). Ce sont des liens de documentation, pas des textes manquants : les textes sont dans `LICENSES/SPDX/`.
- Aucun blob propriétaire Samsung (`vulkan.samsung.so`, SPAL/PAL, gralloc) ; aucun APK/rootfs. Conforme à l'exigence de non-redistribution.

### 5.2 Assets d'intégration OmaLauncher

- `MESA-LICENSE.rst` : extrait de 50 lignes, **pas** la licence MIT complète (M7).
- `RADV-XCLIPSE-NOTICE.txt` : notices compilées, correct.
- `OmaLauncher-MIT.txt` : texte MIT, correct.
- `METADATA.txt` : provenance RADV erronée (M5).
- Pas de `.so` dans le patch : cohérent avec « mainteneur fournit/rebuild », mais M4 (hash codé en dur) rend le rebuild non trivial.
- `SHA256SUMS` de l'asset ne contient que `libvulkan_radeon.so` ; les hashes Zink sont dans `runtime/validated-artifacts.sha256`. Acceptable, mais à harmoniser.

### 5.3 Contribution OmaLauncher future

- Le patch est MIT-compatible avec OmaLauncher (MIT). Aucun CLA/DCO n'a été identifié dans l'analyse ; le mainteneur peut demander un DCO. À vérifier auprès de lui.
- Responsabilités mainteneur : build, signature, `applicationId`, `versionCode/Name`, distribution, notices complètes, tests Gradle, matrice matérielle. Le patch ne doit pas imposer l'APK expérimental ni l'identité Ruraam.
- Le patch ajoute des assets texte mais **aucun binaire** ; le mainteneur doit décider de la provenance (artefact épinglé vs rebuild) et mettre à jour le hash (M4).
- Ne pas introduire de dépendance Samsung propriétaire ; le patch reste sur RADV/Mesa open source.

### 5.4 Obligations supplémentaires

- Notice MIT de Mesa et RADV dans toute distribution binaire (APK/asset).
- Apache-2.0 pour `libSPIRV-Tools` si distribué (aujourd'hui dépendance système).
- MIT pour Wayland/xdg-shell généré (notice dans les fichiers).
- MIT pour OmaLauncher.
- Pas d'obligation de publier les sources de Mesa/RADV au-delà du MIT, mais conserver les notices et les textes.

---

## 6. Sécurité et données personnelles

| Contrôle | Résultat |
|---|---|
| Secrets dans l'arbre (tokens, clés PEM, keystores) | Aucun ; `scan-secrets.sh` clean ; scan indépendant clean |
| Secrets dans l'historique | Un seul commit ; `git fsck` ne trouve qu'un ancien `.gitignore` (609 o) sans secret |
| Données personnelles (email, téléphone, IMEI, chemins privés) | Aucune donnée réelle ; seules occurrences placeholder `ruraam@localhost` et chemins génériques `/root/.local` |
| APK / rootfs / binaires | Aucun fichier suivi ; `.gitignore` couvre `build/`, `dist/`, `*.so`, `work/` |
| Symlinks / setuid / permissions | 0 symlink, 0 setuid ; 7 scripts en `100755`, reste en `100644` |
| Gros fichiers | Max 153 Ko ; pas de bundle/rootfs |
| Téléchargements | Meson wraps avec `source_hash`/`patch_hash` ; `fetch()` vérifie SHA-256 ; `stage-runtime.sh` ne vérifie que RADV (warning) |
| Chemins d'extraction | `mesaZinkScript()` refuse les membres hors `usr/local/omalauncher-mesa/` et les `..` ; `packageDownload` vérifie le membre |
| Sysfs Android | Le fixture Xclipse est créé dans le `sysDir` privé de proot ; aucune écriture `/vendor`/sysfs Android |
| Root | Aucun root Android requis ; pas de modification noyau/firmware |

**Réserves :**

- `scan-secrets.sh` ne scanne pas l'historique (m8) ; aujourd'hui un seul commit, donc pas de risque résiduel, mais à corriger pour la suite.
- `stage-runtime.sh` ne vérifie pas les hashes Zink et ne bloque pas un RADV différent (m2).
- Les actions GitHub ne sont pas épinglées par SHA (m9).

---

## 7. Documentation : affirmations vs preuves

| Affirmation | Statut | Preuve / écart |
|---|---|---|
| « No binaries » | **Vrai** | Aucun `.so`/APK suivi ; max 153 Ko |
| « Reproducible build scripts » | **Partiellement vrai** | Reconstructible ; pas bit-à-bit (docs/BUILD) |
| « Hardware-validated » | **Vrai pour la baseline** | Xclipse 940, Z2–Z5, P7 ; pas pour un rebuild public |
| « Post-installation replay » | **Partiellement vrai** | Bibliothèques déployées validées ; environnement du toggle non exercé (C1/M8) |
| « Toggling on re-staged bit-identically » | **Vrai pour le staging** | Ne prouve pas l'activation Zink (C1) |
| « CI runs CPU self-tests » | **Faux** | Commande en échec masquée (M2) |
| « Staging script and toggle use identical paths » | **Faux** | C1 |
| « Mali/Adreno unchanged, no -Syu change » | **Faux** | M1 |
| « Absolute VK_DRIVER_FILES » | **Vrai dans l'app** | `driver.env` contient les deux variables ; `runtime/env.sh` ne le fait pas (m1) |
| « System Mesa never replaced » | **Vrai** | Staging sous `/usr/local`, pas `/usr/lib` |
| « No root / no vendor writes » | **Vrai par conception** | Non re-testé matériellement dans cet audit |
| « Patch applies to pinned base » | **Vrai textuellement** | `git apply --check` sur `f2515ce8` ; base `7154055c` non publique (M3) |
| « libgallium requires GLIBC 2.43 » | **Vrai** | Max GLIBC 2.43 ; `libEGL`/RADV 2.38 |
| « Wayland wl_shm only » | **Vrai** | Z4/Z5, pas de DMA-BUF |
| « No CTS / no exhaustive conformance » | **Vrai** | Limitation documentée |
| EN/FR cohérents | **Spot-check OK** | Pas de divergence matérielle vue dans les sections comparées ; revue complète non faite |

**Versions d'API vs fonctionnalités réellement testées.** Les versions `Vulkan 1.4 (apiVersion 1.4.368)`, `OpenGL ES 3.2`, `OpenGL 4.6 Core` et `EGL 1.5` sont celles **rapportées par le pilote et les contextes créés**. Les sondes couvrent un sous-ensemble précis : clear, triangle, texture NPOT, présentation Wayland, multiframe et cycle de vie. Aucun CTS n'a été exécuté ; les versions ne valent donc pas conformité complète. C'est documenté dans `README.md` et `docs/COMPATIBILITY.md`, et l'audit le confirme.

**Limites matérielles et de transport.** Transport `wl_shm` uniquement, sans DMA-BUF zéro-copie ; redimensionnement effectif non validé ; anomalie de callback B1 non reproduite ; GLIBC 2.43 sans marge ; validation matérielle limitée au seul Xclipse 940 testé ; Mali/Adreno non testés matériellement. Ces limites sont correctement énoncées dans le README et `docs/VALIDATION.md` ; elles doivent rester visibles après publication.

---

## 8. PR OmaLauncher : état réel

### 8.1 Contenu

- 14 entrées de diff :
  - 5 assets texte (`xclipse-zink/METADATA.txt`, `xclipse/0001-…patch`, `MESA-LICENSE.rst`, `METADATA.txt`, `SHA256SUMS`) ;
  - 7 fichiers Kotlin/XML modifiés (Runtime, Gpu, GpuDrivers, Proot, Shell, LinuxScreen, strings) ;
  - 2 tests (GpuTest modifié, ShellTest ajouté).
- 8 fichiers suivis modifiés (+439/−12) ; 6 nouveaux fichiers.
- Aucun `.so` : le patch n'est pas autonome pour produire un APK fonctionnel ; le mainteneur doit fournir les assets.

### 8.2 Application

- `git apply --check` sur `f2515ce8` : OK.
- Les pré-images des 8 fichiers modifiés sont identiques entre `7154055c` et `f2515ce8` : le patch est textuellement à jour.
- **Aucun `./gradlew test`** : Java/SDK absents ; le patch n'est pas compilé.
- Aucune validation matérielle du toggle (C1).

### 8.3 Non-régression Mali/Adreno

- La précédence `Mali → Turnip (KGSL ≥600) → Xclipse` est préservée.
- `MESA_VK_WSI_DEBUG=sw` reste dans `extraEnv` par défaut pour Mali/Turnip ; Xclipse le vide.
- **Mais** `pacmanInstall(..., upgrade=false)` s'applique à tous : régression M1, contrairement à la doc.
- Les tests statiques ajoutés ne couvrent pas le comportement runtime Mali/Adreno ; ils entérinent même `-Sy`.

### 8.4 Responsabilités mainteneur

- Build/signature/distribution : mainteneur.
- Hash RADV : à mettre à jour en cas de rebuild (M4).
- Licences complètes dans l'APK : à ajouter (M7).
- Tests Gradle et matrice matérielle : à faire (M3).
- Ne pas imposer l'APK expérimental, l'identité ou la version Ruraam.

### 8.5 Recommandation

**Ne pas ouvrir la PR en l'état.** Corriger C1, M1, M4, M5 et M7, exécuter Gradle, puis ouvrir une PR draft avec les résultats de test. La PR peut rester « draft » tant que la validation matérielle du mainteneur n'est pas faite.

---

## 9. Publication GitHub sans force-push

### 9.1 État constaté

```
local  main : ca0b6fd (racine, 1 commit, 114 fichiers)
remote main : 5b7205a (racine, README 2 lignes)
merge-base  : aucun (historiques non liés)
push        : aucun
identité    : Ruraam-Xclipse contributors <ruraam@localhost> (placeholder)
```

Le dépôt distant contient déjà un commit initial. Un push direct de `ca0b6fd` sur `main` serait **non fast-forward** et exigerait un force-push : à éviter.

### 9.2 Procédure recommandée

1. **Corriger d'abord** les points P0/P1 (section 10) sur une branche locale.
2. Récupérer le distant :
   ```sh
   git fetch origin
   ```
3. Créer une branche de publication **enfant de `origin/main`** :
   ```sh
   git switch -c publish/v0.2.0-zink origin/main
   git checkout ca0b6fd -- .
   git add -A
   git status
   ```
   Vérifier qu'aucun fichier du distant n'est supprimé par accident (le distant ne contient que `README.md`, qui sera remplacé).
4. Définir l'identité réelle :
   ```sh
   git config user.name  "Ruraam Technologies"
   git config user.email "112347754+Ruraam@users.noreply.github.com"
   ```
   (ou l'identité vérifiée choisie par le mainteneur).
5. Committer avec un message explicite, puis pousser la branche :
   ```sh
   git commit -m "Import Ruraam-Xclipse v0.2.0-zink graphics layer"
   git push -u origin publish/v0.2.0-zink
   ```
6. Ouvrir une PR vers `main`, laisser la CI tourner, puis merger en fast-forward. Aucun `--force`.

**Variante « arbre exact »** si l'on veut conserver exactement l'arbre de `ca0b6fd` sans checkout :

```sh
git fetch origin
tree=$(git rev-parse ca0b6fd^{tree})
commit=$(git commit-tree "$tree" -p origin/main -m "Import Ruraam-Xclipse v0.2.0-zink graphics layer")
git branch publish/v0.2.0-zink "$commit"
git push origin publish/v0.2.0-zink
```

Cette variante crée un commit enfant de `origin/main` avec l'arbre exact de `ca0b6fd` ; le merge est fast-forward. Elle ne remplace pas les corrections P0, à appliquer avant ou après.

### 9.3 Contrôles avant push

- `git merge-base --is-ancestor origin/main HEAD` → doit être vrai.
- `git diff --check` → propre.
- `scripts/scan-secrets.sh` → clean.
- `scripts/verify-patches.sh` → PASS.
- `sh -n` sur les scripts → OK.
- `python3 -m py_compile` → OK.
- Vérifier `git status` : aucun binaire, aucun fichier ignoré ajouté par erreur.
- Vérifier les liens README/docs.
- Vérifier l'identité : `git log -1 --format='%an <%ae>'`.

### 9.4 Après push

- Vérifier le rendu README et les liens relatifs sur GitHub.
- Vérifier le run CI (sans `|| true` après M2).
- Vérifier que `main` est bien fast-forward et que l'historique distant initial est conservé.
- Optionnel : tag `v0.2.0-zink` sur le commit de publication, après validation.

---

## 10. Plan de correction sans régression

### P0 — avant toute publication

| # | Action | Fichiers | Test d'acceptation |
|---|---|---|---|
| 1 | Unifier le chemin Zink (staging = env) | `GpuDrivers.kt`, `Gpu.kt`, `GpuTest.kt`, `runtime/env.sh`, docs, METADATA | Après staging, `ZINK_LIB/libEGL.so.1` existe ; `zinkEnv` pointe dessus ; test unitaire |
| 2 | Revalider le toggle sur Xclipse 940 | app + sondes | Toggle on → `LD_DEBUG`/`lsof` confirment le bundle ; Z2/Z3/Z4/Z5 ; toggle off → P7 Vulkan |
| 3 | Restreindre `-Sy` à Xclipse | `GpuDrivers.kt`, `GpuTest.kt` | Mali/Turnip = `pacman -Syu` ; Xclipse = `pacman -Sy` ; tests |
| 4 | Corriger le self-test CI | `ci.yml`, `verify_texture.py`, docs | CI échoue si le générateur est corrompu ; plus de `|| true` |
| 5 | Mettre à jour le pin OmaLauncher et re-générer | `docs/BUILD.md`, patch, docs | `git apply --check` sur base publique ; `./gradlew test` vert |
| 6 | Corriger la provenance RADV | `METADATA.txt`, patch, docs | Plus de `Samsung/mesa-termux` ; `JimVulkan/radv-xclipse @ cc87fdf` |
| 7 | Rendre le hash RADV rebuild-safe | `GpuDrivers.kt`, script/asset metadata, checklist | Un rebuild avec hash mis à jour s'installe ; test de cohérence |
| 8 | Déclarer/vérifier `libSPIRV-Tools` | `stage-runtime.sh`, docs, notices | Staging échoue clairement si absent ; doc à jour |
| 9 | Compléter la licence Mesa dans l'APK | `MESA-LICENSE.rst` / assets | Texte MIT complet présent ; checklist |
| 10 | Corriger les affirmations de validation | README, VALIDATION, ARCHITECTURE, runtime/README | Matrice « validé / non validé » explicite |

### P1 — avant le merge de la PR OmaLauncher

- Corriger les liens `LICENSES/SPDX` et `../LICENSE` (m5).
- Corriger l'attribution WSI/Mesa dans `THIRD_PARTY_NOTICES` (m4).
- Ajouter `VK_DRIVER_FILES` à `runtime/env.sh` ou au quick start (m1).
- Renforcer `stage-runtime.sh` : GLIBC bloquant, hashes Zink, avertissement RADV explicite (m2).
- Remplacer `verify-baseline.sh` par une preuve publiable ou présenter la baseline comme externe (m3).
- Remplacer « reproducible » par « reconstructible » (m6).
- Définir l'identité Git réelle (m7).
- Épingler les actions CI par SHA (m9).
- Scanner l'historique dans `scan-secrets.sh` (m8).
- Préciser les toggles et le périmètre de `--remove` (m10–m12).

### P2 — après publication / avant une release binaire

- Rebuild public RADV/Mesa et validation matérielle (Xclipse 940).
- Matrice Mali + Adreno (au moins une exécution réelle, toggle inchangé).
- Revue juridique des notices et de la licence APK.
- Vérification du run CI live et du label `ubuntu-24.04-arm`.
- Revue complète EN/FR.

### Critères d'acceptation globaux

- `./gradlew test` vert sur la base OmaLauncher publique.
- Toggle Zink validé sur matériel, avec preuve que les bibliothèques du bundle sont chargées.
- Mali/Turnip : scripts identiques à l'amont (`-Syu`, pas de sysfs/lavapipe).
- CI : self-test réel, aucune erreur masquée.
- `verify-patches.sh` PASS ; `0002` == baseline ; WSI == `561da398…`.
- Tous les liens de licence résolus ; notices complètes.
- Aucun secret, binaire, symlink ou setuid.
- Push fast-forward, sans force.

---

## 11. Vérifications restant à effectuer

1. **Gradle** : `./gradlew test` sur `f2515ce8` + patch ; Java/SDK à fournir.
2. **Matériel** : toggle Zink on/off sur Xclipse 940 ; vérifier `LD_LIBRARY_PATH` réel, `LD_DEBUG=libs`, Z2–Z5, P7.
3. **Rebuild public** : RADV et Mesa depuis les pins ; comparer le comportement, pas seulement les hashes ; mettre à jour le hash si rebuild.
4. **Mali/Adreno** : installation et probe sur au moins un appareil de chaque, toggle Xclipse absent.
5. **CI live** : run GitHub Actions, vérifier `ubuntu-24.04-arm`, le job patch-apply et la compilation des sondes.
6. **Licences** : revue juridique de l'APK et des notices ; vérifier la licence `libSPIRV-Tools`.
7. **Documentation** : revue complète EN/FR et rendu GitHub.
8. **Git** : vérifier la protection de branche, l'identité de l'auteur et le fast-forward avant push.

---

## 12. Annexes

### A. Hashes de référence

```
WSI recount-fixed                 561da398e7c4039c8a72385eef4dd78a0bc86c09800773cd17381f5d4196b7d0
Zink 0001                         bdcec44fdf8cdb59f047ef04c49e4c1c1806a6fc21d9f730c3047a00b8274d9b
Zink 0002                         7d4b9e1b4267783c13b82f29139b694ce3db70584a25c51da71820c74e68431f
RADV patché stripped              a38bd5478344b37d352d6bf1fc40f00700f9342805ff42f5f1e1e2e9246ed9df
RADV non patché                   55b582fcd07f60deb8406f02f388cb276f270a0de91fa506685ea3d9e9c71bf5
RADV patché unstripped            a649d366fbf5bc80ab335673d6883202825b1de5effe628c106e3280592e81f7
libEGL                             d0915f95e294c45a9e19a956ca34c1bcd417f32caf64453390c527344e70ee23
libGLESv2                          c75075cae8ed8b90e28707c1ca3440d75aeac51b5e5e44ea8c2f91878295196b
libgallium                         0904513eff49c217b15fa1c0506995fa1deb62bd4ea1bcb788b7686b64f61f34
libgbm                             83fe1f08073eb13dece884dac97c93758dbdbd0fe7173e09bde055ffec1d7060
dri_gbm                            41c81b48f9afdfe5b1e7554700b66205212e0029a48e728c93d9b581906cd3ba
ICD installé                       7698ff3232227f3478ccfb5ae1414e09d16c9df68a697277f47d7a24577cc647
APK signé                          1d9314b66bc6a61cb68f12b2825abab5bf349c2b0e81dab08d2052e0e30472df
APK non signé                      f27f49ec2ddc62d91a6e2566b6595fc933fa8f65285f6f2283726b3d2f0aaf4f
Mesa baseline platform_wayland.c  04f54f6c3bbb77509ab7a479d576afb84d298b851ea5099b4d66fc88a6fa1578
Mesa baseline zink_screen.c       841253a48a4931a987f09c5ae26bfc8f8eb522eccf24de0857e85720190de805
```

### B. Points de contrôle Git

```
HEAD local        ca0b6fd55fd030c8c34f4ac48f22df6c1c6b73da
Tree local        8048caefdf03c56697472fc17dd15ceb969b3694
Remote main       5b7205a3baf00a6cd3911e042bd0c9a19945876a
Merge-base        aucun
Fichiers suivis   114 (107 x 100644, 7 x 100755)
Push              aucun
```

### C. Commandes de vérification (reproductibles)

```sh
git status --short --branch
git ls-files -s | awk '{print $1}' | sort | uniq -c
git fsck --no-progress

MESA_GIT_DIR=<clone-mesa> RADV_GIT_DIR=<clone-radv> scripts/verify-patches.sh
sh -n scripts/build/*.sh scripts/install/*.sh scripts/*.sh runtime/env.sh
python3 -m py_compile tests/gles/verify_*.py tests/vulkan/device/gen-features.py
scripts/scan-secrets.sh

# Auto-test CI (doit échouer avec /dev/null, d'où M2)
python3 tests/gles/verify_texture.py --selftest-baseline /dev/null /dev/null

# Patch OmaLauncher
git -C <clone-omalauncher> apply --check integration/omalauncher/omalauncher-xclipse-graphics.patch
```

### D. Fichiers à corriger en priorité

```
integration/omalauncher/files/app/src/main/kotlin/dev/omalauncher/linux/GpuDrivers.kt
integration/omalauncher/files/app/src/main/kotlin/dev/omalauncher/linux/Gpu.kt
integration/omalauncher/files/app/src/test/kotlin/dev/omalauncher/linux/GpuTest.kt
integration/omalauncher/files/app/src/main/assets/xclipse/METADATA.txt
integration/omalauncher/files/app/src/main/assets/xclipse/MESA-LICENSE.rst
integration/omalauncher/omalauncher-xclipse-graphics.patch
.github/workflows/ci.yml
tests/gles/verify_texture.py
runtime/env.sh
runtime/README.md
runtime/zink-METADATA.txt
scripts/install/stage-runtime.sh
docs/BUILD.md
docs/VALIDATION.md
docs/ARCHITECTURE.md
docs/INTEGRATION-OMALAUNCHER.md
THIRD_PARTY_NOTICES.md
LICENSES/Mesa-THIRD_PARTY_NOTICES.md
LICENSES/OmaLauncher-THIRD_PARTY.md
```

---

## Conclusion

La couche graphique est un travail sérieux : patchs petits et réversibles, pins explicites, build scripts paramétrés, runtime isolé, documentation honnête sur les limites matérielles. Le dépôt est proche d'une publication source crédible.

Mais la publication en l'état serait prématurée : le chemin Zink de l'intégration OmaLauncher n'active pas les bibliothèques validées, la régression `pacman -Sy` touche Mali/Adreno, la CI masque un échec, et la provenance/licence de l'APK doit être corrigée. **Verdict : NO-GO jusqu'à la clôture des points P0.** Après P0, un GO conditionnel est réaliste, avec une validation matérielle du toggle et un rebuild public documenté.

---

## 13. Clôture au 2026-12-12 — publication v0.2.3-zink

Statut des points P0/P1 après synchronisation sur la baseline figée
`ruraam-xclipse-v0.2.3-zink` (OmaLauncher 1.20.0), l’intégration rebassée
sur le `main` public (`f63c5322…`, PR #525) et la relecture des
modifications locales non commitées du 11/12. « Résolu » = vérifié dans
le code publié et/ou par un test ou une exécution réelle.

| # | Point | Statut | Preuve |
|---|---|---|---|
| P0-1 | Chemin Zink staging = env | **Résolu** | Correctif v0.2.2 porté en v0.2.3/PR #525 : chemin canonique unique `/usr/local/share/omalauncher/ruraam-zink`, `GBM_BACKENDS_PATH` vers le backend stagé ; GpuTest |
| P0-2 | Toggle revalidé sur Xclipse 940 | **Résolu** | Lancement normal v0.2.3 sans injection (bundle résolu, `dri_gbm.so` stagé chargé), toggle off→on exercé sur l’appareil, persistance après redémarrage Linux vérifiée ; rejeux P7/Z2–Z5 bit-identiques (voir `docs/VALIDATION.md`) |
| P0-3 | `-Sy` restreint à Xclipse | **Résolu** | Code PR #525 + tests : Mali/Turnip conservent `pacman -Syu` amont, `-Sy` Xclipse uniquement |
| P0-4 | Self-test CI corrigé | **Résolu** | `tests/gles/selftest.py` réel (positif + négatifs corrompus), aucun `|| true` dans `ci.yml`, exécuté localement avec succès |
| P0-5 | Pin OmaLauncher public + régénération | **Résolu** | Base publique `f63c5322…` (PR #525), patch régénéré et vérifié (apply/reverse) ; tests Gradle ciblés combinés 39/39 sur cette base (suite complète non lancée — voir limites) |
| P0-6 | Provenance RADV | **Résolu** | Assets/docs : `JimVulkan/radv-xclipse @ cc87fdf` + patch WSI ; aucune mention `mesa-termux` dans les fichiers publiés |
| P0-7 | Hash RADV rebuild-safe | **Résolu** | Hash lu depuis l’asset `SHA256SUMS` (par build) ; staging refuse tout mismatch ; les pins Zink en code exigent une mise à jour délibérée documentée |
| P0-8 | `libSPIRV-Tools` déclaré/vérifié | **Résolu** | `stage-runtime.sh` bloque si absent (ainsi que libdrm/Wayland) ; `radelf` : NEEDED vérifiés (annexe ELF) ; doc à jour |
| P0-9 | Licence Mesa complète dans les assets | **Résolu** | `assets/xclipse/MESA-LICENSE.rst` (texte MIT complet) dans le patch PR #525 |
| P0-10 | Affirmations de validation corrigées | **Résolu** | README/VALIDATION/COMPATIBILITY : matrice validé / non validé explicite, toggle revalidé, aucun autre Xclipse revendiqué |
| P1 (m1) | `VK_DRIVER_FILES` dans `runtime/env.sh` | **Résolu** | `runtime/env.sh` exporte ICD absolu (les deux variables) |
| P1 (m2) | `stage-runtime.sh` renforcé | **Résolu** | GLIBC bloquant, vérification des hashes, dépendances ELF exigées, avertissement RADV par manifeste |
| P1 (m3) | `verify-baseline.sh` externe | **Résolu** | Présenté comme externe dans `docs/VALIDATION.md`/`PROVENANCE.md` ; la preuve publique est `scripts/verify-patches.sh` |
| P1 (m4) | Attribution WSI/Mesa | **Résolu** | `THIRD_PARTY_NOTICES.md` + `LICENSES/` relus |
| P1 (m5) | Liens SPDX/`../LICENSE` | **Résolu** | Liens relatifs vérifiés dans l’arbre |
| P1 (m6) | « reproducible » → reconstructible | **Résolu** | Wording corrigé (builds reconstructibles, pas bit-identiques garantis) |
| P1 (m7) | Identité Git réelle | **Résolu** | Commit de publication sous `Ruraam <112347754+Ruraam@users.noreply.github.com>` ; placeholder local supprimé |
| P1 (m8) | Scan d’historique | **Résolu** | `scan-secrets.sh` scanne arbre + tous les commits atteignables + messages |
| P1 (m9) | Actions CI épinglées par SHA | **Résolu** | `actions/checkout` épinglé par SHA complet (commentaire de version) |
| P1 (m10–12) | Toggles et périmètre `--remove` | **Résolu** | `stage-runtime.sh` documente les chemins exacts supprimés ; docs d’intégration précisent le cycle |

Non résolu / hors périmètre assumé (P2 inchangés) : rebuild public
complet RADV/Mesa par un tiers non encore exécuté (scripts et patches
vérifiés, binaires validés seulement en référence) ; non-régression
matérielle Mali/Adreno ; suite Gradle complète (seuls les tests ciblés
audités ont tourné) ; run CI live GitHub (workflow préparé et
syntaxiquement vérifié, à observer après push) ; revue juridique
formelle des notices.

**Verdict de clôture : GO pour le push fast-forward du commit de
publication** (enfant du commit initial distant préservé), sous réserve
de l’autorisation explicite du propriétaire. Aucun binaire, APK,
rootfs ou bundle volumineux ; aucun secret.

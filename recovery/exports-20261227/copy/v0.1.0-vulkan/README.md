# Ruraam-Xclipse v0.1.0-vulkan — kit de reconstruction

**Date :** 2026-12-11
**Statut :** copie de transport de la baseline figée, non publiée. Aucune installation active n'a été
modifiée et aucun test GPU n'a été lancé pour produire ce kit.

Ce dossier contient l'APK expérimental validé manuellement et une archive qui permet de retrouver
**tout** le reste : sources, pilote RADV glibc corrigé, correctif WSI, manifestes ICD, scripts,
rapports, preuves, licences et procédures de build/installation/rollback.

## 1. Fichiers

| Fichier | Rôle |
|---|---|
| `omalauncher-xclipse-exp-1.19.0-55.apk` | APK expérimental `dev.omalauncher.xclipseexp`, versionCode 55. |
| `Ruraam-Xclipse-v0.1.0-vulkan-reconstruction.tar.zst` | Archive complète de la baseline (répertoire `v0.1.0-vulkan/`). |
| `SHA256SUMS` | Empreintes SHA-256 des fichiers de ce dossier. |
| `REFERENCE-COMMIT.txt` | Scellement externe : commit/tag de la baseline et empreinte du manifeste. |
| `verification-baseline.log` | Sortie complète du script de vérification exécuté sur la baseline. |
| `VERIFICATION.txt` | Contrôles effectués sur cette copie (archive, extraction, hashes, absence de clés). |

## 2. Empreintes essentielles

```text
APK        240c16583ef2a263f91a4eb2b02436c7466af85559a1ab9c64ba67a52964abe8
pilote     a38bd5478344b37d352d6bf1fc40f00700f9342805ff42f5f1e1e2e9246ed9df  (strippé, dans l'APK)
manifeste  24c1a25e99cf660f511b7d7c82ea99332520c7c7e38fc8ee3d72fe7128ad5527  (SHA256SUMS de la baseline)
commit     9cb55ed7f476e9b83606301a95ed1881aad9db15  (baseline)
tag        ruraam-xclipse-v0.1.0-vulkan
```

## 3. Vérifier avant d'utiliser

```sh
cd /sdcard/Download/Ruraam-Xclipse/v0.1.0-vulkan
sha256sum -c SHA256SUMS
zstd -t Ruraam-Xclipse-v0.1.0-vulkan-reconstruction.tar.zst
```

## 4. Extraire

```sh
mkdir -p /tmp/ruraam-reconstruct && cd /tmp/ruraam-reconstruct
tar -I zstd -xf /sdcard/Download/Ruraam-Xclipse/v0.1.0-vulkan/Ruraam-Xclipse-v0.1.0-vulkan-reconstruction.tar.zst
cd v0.1.0-vulkan

# la baseline est figée en lecture seule ; rendre la COPIE inscriptible avant de compiler
chmod -R u+rwX .

sha256sum -c SHA256SUMS
./scripts/verify-baseline.sh
```

`SHA256SUMS` couvre les 4028 fichiers de la baseline. L'archive ne contient **pas** le `.git` de la
baseline (382 Mio qui dupliqueraient les mêmes fichiers) : le commit et le tag sont consignés dans
`REFERENCE-COMMIT.txt`, et l'historique des deux dépôts sources est dans `src/git/`.

## 5. Reconstruire

```sh
# pilote RADV glibc corrigé (aucune installation, aucun test GPU)
./scripts/reproduce-radv.sh /tmp/ruraam-build-radv

# APK expérimental (nécessite le SDK Android et le réseau pour Gradle)
ANDROID_HOME=/opt/android-sdk ./scripts/reproduce-apk.sh /tmp/ruraam-build-apk
```

Détails et options exactes : `docs/BUILD-REPRODUCIBLE.md`.
Installation, mise à jour et rollback : `docs/INSTALL-UPDATE-ROLLBACK.md` et
`scripts/install-linux.sh` / `scripts/rollback-linux.sh` (dry-run par défaut).

## 6. Sources et Git

| Composant | Commit d'origine | Arbre |
|---|---|---|
| RADV Xclipse | `cc87fdf71267dd0acc3b470920a6566a1a46f0be` (`v1.9.0`) | `ad21588d652d3c6a7962bc7b7097f7f5d6eda9fe` |
| OmaLauncher | `cc483051d2767e9aec04327ac782119b9082cfc7` | `5fbd250902a5a4b1b486caafdd6928d7ee77a0e5` |

Les clones de travail étaient superficiels. Les bundles `src/git/*.reconstructed.bundle` ont été
réexportés pour être autonomes : les identifiants de commit changent, mais **les arbres sont
strictement identiques**. Voir `src/git/GIT-STATE.md`.

```sh
git clone src/git/radv-xclipse.reconstructed.bundle /tmp/radv-restore
git clone src/git/omalauncher-xclipse-exp.reconstructed.bundle /tmp/oma-restore
```

## 7. Ce qui est validé, et ce qui ne l'est pas

Validation manuelle du propriétaire sur Samsung Galaxy S24+ `SM-S926B` (2026-12-11) : Arch/PRoot,
activation Xclipse depuis OmaLauncher, DRM/sysfs, Lavapipe, `vulkaninfo --summary` RADV
`MAGELLAN CARL` API `1.4.368` vendor `0x144d` device `0x73a0` Mesa `27.0.0-devel`, et
`vkcube --wsi wayland` visible.

C'est une **attestation**, pas une campagne de tests : aucun journal GPU nouveau n'est fourni.
DMA-BUF, Zink, Weston, Wine/DXVK/VKD3D et iDroid ne sont pas validés. Voir `VALIDATION-v0.1.0.md`
et `docs/PLAN-VULKAN-CONSOLIDATION-ZINK.md`.

## 8. Confidentialité et licences

Aucune clé privée, aucun keystore, aucun compte, aucun token et aucune donnée personnelle ne sont
inclus. L'APK est signé avec le certificat de debug Android public ; sa clé privée n'est pas fournie,
donc un APK reconstruit peut avoir une autre signature.

Les licences et notices sont dans `licenses/` (`LICENSE-MATRIX.md`, Mesa/RADV, OmaLauncher). Ne pas
publier ce kit sans revue de ces notices : il s'agit d'une sauvegarde de travail locale.

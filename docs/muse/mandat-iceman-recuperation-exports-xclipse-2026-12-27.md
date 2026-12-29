# Mandat Iceman — récupération des exports Ruraam-Xclipse — 2026-12-27

Suite à l'audit Muse (`a466895`), à l'inventaire local (`9e75e72`)
et à ton rapport de recherche dans le PRoot (`71c17a4`) : l'arbre
vc66 est introuvable dans le PRoot, mais Rom a retrouvé le dossier
`répertoire Android des exports Xclipse` (18 dossiers, 2 fichiers, ~9 Go).
GO de Rom le 2026-12-27 au soir : récupérer ce qui peut l'être.

## Contenu déjà relevé par Rom (captures)

- Builds APK signée + non signée + `.sha256`, de
  `v0.1.0-vulkan` (11 déc.) à `wayland-opt69` (15 déc. 02:30),
  en passant par v0.2.x-zink, `v0.3.0-glvnd`, diag63/64/65,
  `v0.3.0-glvnd-fix66`, `wayland-trace67`, `wayland-opt68`.
- `baselines/v0.2-zink` (5 fichiers, 990 Mo) et
  `baselines/v0.1.1-vulkan` (5 fichiers, 821 Mo).
- `Contributions-OmaLauncher/` : `PR-02-Xclipse-GPU` (51 fichiers,
  363 Mo) + zip, `PR-01-Pacman-Fix` (14 fichiers) + zip,
  `EXPORT-VERIFICATION.md`, `README.md`.
- `toolchain-recovery/` (25 fichiers, 94 Ko) : `scripts/`,
  `config/`, `wrappers/`, `evidence/`, `BUILD-REPRODUCTION.md`,
  `TOOLCHAIN-INVENTORY.md`, `TOOLS-FINGERPRINTS.txt`,
  `GHOSTTY-BUILD.md`, `SIGNING-STATUS.md`, `SHA256SUMS` ; plus
  `toolchain-recovery.tar.zst` et son `.sha256` à la racine.
- `v0.1.1-vulkan` à la racine : 29 fichiers, 3,42 Go.

## Mission

1. **Inventaire complet en lecture seule** du dossier : chaque
   répertoire et fichier, taille, date. Pour les archives
   (`.tar`, `.tar.zst`, `.tar.xz`, `.zip`, `.bundle`), lister le
   contenu sans extraire (`tar -tf`, `unzip -l` ou équivalent),
   au moins le premier niveau et les entrées qui ressemblent à
   des sources, scripts, manifestes ou rapports.
2. **Hashes** : SHA-256 des APK signées de chaque build, des
   archives de `baselines/`, des zip de contributions et de
   `toolchain-recovery.tar.zst`. Vérifier les `.sha256` fournis
   quand ils existent, rapporter OK/KO par fichier.
3. **Récupération des petits fichiers** : copier dans le PRoot,
   dans un répertoire neuf dédié (p. ex.
   `/root/work/xclipse-recovery-20261227/`), tout ce qui est
   documentaire et léger : `toolchain-recovery/` entier, les
   `.md`, `.txt`, manifestes et `SHA256SUMS` des kits PR et des
   baselines, les listes de contenu des archives. Vérifier les
   copies par hash. Ne pas copier les APK ni les grosses archives
   dans ce lot ; relever seulement leurs chemins et hashes.
4. **Chercher nommément** dans les listes d'archives et les kits :
   `verify-baseline.sh`, `build-zink-configfix.sh`, commande ou
   script de build du bundle GLVND, `TEST-REPORT`, freeze
   inventory v0.3, manifestes de baseline (1 712/1 722 entrées),
   sources Kotlin, répertoire `.git` ou bundle Git. Pour chaque
   élément : trouvé (chemin exact, dans quelle archive) ou absent.
5. **APK opt69 et fix66** : relever versionCode/versionName et
   lister les assets graphiques embarqués (noms et tailles,
   lecture de l'archive APK sans installation). Si les `.so`
   assets sont lisibles, calculer leurs SHA-256 et les comparer
   au manifeste public `runtime/validated-artifacts.sha256` du
   dépôt Ruraam-Xclipse.

## Garde-fous

- Originaux intouchables : aucune suppression, aucun déplacement,
  aucun renommage dans `répertoire Android des exports Xclipse`. Copies
  uniquement, dans le répertoire neuf du PRoot.
- Aucune installation d'APK, aucun build, aucune extraction des
  grosses archives dans ce lot (listes de contenu seulement).
- Ne pas casser les sessions PRoot/OpenCode de Rom ; ne pas
  toucher au rootfs APKarchy existant.
- Aucun push GitHub dans ce lot : rapport d'abord, sauvegarde
  décidée ensuite par Rom.
- Si un fichier semble contenir du matériel privé sans rapport
  avec le projet, le signaler par son seul chemin, sans en
  afficher le contenu.

## Rapport attendu

Inventaire par répertoire, hashes vérifiés, liste de ce qui a été
copié dans le PRoot avec hashes des copies, réponse point par
point sur les éléments cherchés au point 4, assets et hashes des
APK fix66/opt69, et conclusion : ce qui est récupéré, ce qui
reste uniquement dans les exports sdcard, ce qui est définitivement
absent (arbre Git vc66, sources des builds 67 à 69, commande
GLVND) si c'est le cas.

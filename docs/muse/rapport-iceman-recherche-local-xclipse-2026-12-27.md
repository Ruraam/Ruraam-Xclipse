# Rapport Iceman — recherche arbre local Ruraam-Xclipse — 2026-12-27

Transcription intégrale du rapport relayé par Rom le 2026-12-27 au
soir, suite au message de recherche en lecture seule
(`message-iceman-retrouver-local-xclipse-2026-12-27.md`, commit
`545c6b2`) et à l'inventaire (`9e75e72`).

---

## Périmètre (lecture seule)

Recherche effectuée dans le proot Debian uniquement ( `/sdcard` ignoré : exports). Aucune modification faite.

Commandes/sondages (lecture seule) :
- `find /root -mindepth 6 -maxdepth 10 -name ".git" -type d` (git profonds)
- `find / -maxdepth 5 -name ".git" -type d` (git)
- `find /root -mindepth 2 -maxdepth 10 -type d` sur motifs `xclipse|vc66|glvnd|radv|zink|mesa|baseline|diag65|fix66|wayland-trace|omalauncher`
- `find /root /tmp /opt ... -type f` sur `build-aarch64.sh|mesa-zink*|*glvnd*|build-zink-configfix.sh|verify-baseline.sh|add-string.py|fetch-proot.sh|fetch-ghostty-vt.sh|fetch-sherpa.sh|SHA256SUMS*|*freeze*inventory*|TEST-REPORT*`
- recherche des commits `f450e379 89decf01 1fbae767 780ba030` dans tous les dépôts git trouvés (`git cat-file -t`)
- inspection DB OpenCode (lecture seule, sqlite `mode=ro`) : `/root/.local/share/opencode/opencode.db`
- inspection refs/branches/reflog des dépôts candidats.

## P0 — Arbre OmaLauncher expérimental `vc66` (répertoire + `.git`)

**Non trouvé sur le filesystem Linux (proot).**

- Aucun répertoire correspondant à `xclipse|vc66|glvnd|radv|fix66|diag63|diag64|diag65|wayland-trace|baseline` sous `/root` (profondeur 10, cachés inclus), hors assets `mesa-zink` des arbres DebAI existants.
- Aucun dépôt git contenant les commits cités `f450e379`, `89decf01`, `1fbae767`, `780ba030` (scan de tous les `.git` trouvés sur `/`).
- Aucune branche `integration/v0.3-glvnd-exp` (ni ref contenant `glvnd|xclipse|vc66|zink`) dans les dépôts locaux inspectés.
- Aucun clone/working tree `Ruraam-Xclipse` sur `/root`/`/tmp`/`/opt`. Les seules mentions "ruraam-xclipse" sur le proot sont : DB OpenCode, logs shell opencode, state opengh, sessions Codex, et docs dans des clones DebAI-Launcher (voir ci-dessous). Pas d'arbre source.

Dépôts git locaux (référence, aucun n'est l'arbre vc66/xclipse) :
- `/root/DebAI-Launcher` (`.git`) — remote `https://github.com/Ruraam/DebAI-Launcher.git`, branche courante `feat/omamobile-r1-r3` @ `96011611` (2026-12-25), worktree propre, pas de stash. versionCode=56 / versionName=1.20.0 (`app/build.gradle.kts`).
- `/root/work/debai-src` — même remote, branche `feat/debai-direct-spike` @ `6d5635e6`.
- `/root/work/debai-a` — même remote, branche `main` @ `a336218c`.
- `/root/work/omamobile-uml` — même remote, branche `feat/omamobile-uml-s1` @ `06b40258`.
- `/tmp/debai-audit` — `audit/agent-probe-blockage-2026-12-27` @ `0988bc0`.
- `/tmp/debai-doc` — `impl/lot2-event-driven-release` @ `abedd07`.
- `/root/debup`, `/root/work/*` (omamobile, kernel-src, etc.) : autres projets, sans rapport.

Conclusion P0 arbre : **l'arbre de travail vc66/Xclipse (avec `.git` et branche `integration/v0.3-glvnd-exp`) n'est pas présent sur ce proot** (ou a été supprimé). Aucun indice local de son chemin/remote/branches.

## P0 — Scripts/build artifacts Mesa/Zink/GLVND présents localement (dans les clones DebAI-Launcher, pas Ruraam-Xclipse)

Trouvés (identiques par taille/date dans les clones) :
- `scripts/mesa/build-aarch64.sh` (5705 B, 2026-12-15) — présent dans `/root/DebAI-Launcher/`, `/root/work/debai-src/`, `/root/work/debai-a/`, `/root/work/omamobile-uml/`, `/tmp/debai-audit/`, `/tmp/debai-doc/`.
  - Contenu clé (vérifié) : `Mesa 26.2.4` (`MESA_URL=.../mesa-mesa-26.2.4.tar.gz`), installe `libglvnd-dev`, configure meson `-Dglvnd=enabled` (build aarch64, zink+llvmpipe, GLES/EGL/GLX). Produit un bundle `mesa-zink` (tar.xz).
- Patches Mesa (à côté du script) : `0001-egl-wayland-keep-zink-on-shm.patch` (1549 B), `0002-zink-acquire-swapchain-resolve-before-use.patch` (2348 B).
- Bundle : `app/src/main/assets/mesa-zink/mesa-zink.tar.xz` présent dans `/root/DebAI-Launcher/` et les worktrees ci-dessus.
- `app/src/main/cpp/CMakeLists.txt` (2011 B, 2026-12-15) présent (DebAI-Launcher). (Pas de mention glvnd/zink/GLES/EGL dans ce CMakeLists par grep.)
- Scripts présents : `scripts/add-string.py` (3969 B), `scripts/fetch-proot.sh` (8107 B), `scripts/fetch-ghostty-vt.sh` (4029 B), `scripts/fetch-sherpa.sh` (3967 B) — dans les mêmes arbres.
- Config Gradle présente : `app/build.gradle.kts` (9631 B), `build.gradle.kts`, `settings.gradle.kts`.

**Absents du proot (non trouvés par nom, recherche `/`):**
- `toolchain/zink-build/build-zink-configfix.sh` — **absent**.
- `scripts/verify-baseline.sh` — **absent**.
- Aucun script/commande GLVND séparé distinct de `scripts/mesa/build-aarch64.sh` (lequel contient déjà `-Dglvnd=enabled`).
- Aucune "configuration Gradle de l'arbre vc66" spécifique (seules celles des clones DebAI-Launcher ci-dessus, vc56).

## P1 — Baselines / manifestes / archives / freeze / TEST-REPORT

**Aucun artefact "Ruraam-Xclipse baseline/freeze/TEST-REPORT PR #525" trouvé sur le proot.**

- Aucun répertoire `*baseline*`, `*v0.2.4*zink*`, `*v0.2.3*` (côté xclipse) sous `/root`.
- Aucun `SHA256SUMS` correspondant aux baselines xclipse (1 712/1 722 entrées). Les `SHA256SUMS` trouvés sous `/root` appartiennent à d'autres projets (debai-theme/debai-avant-import, apklatest, debup-official-4.2.3, k-a1 witness, release122/500, upstream-uml, uraam-debian/termux). Aucune correspondance xclipse.
- Aucun fichier `*freeze*inventory*`, `TEST-REPORT*`, `*verify-baseline*`, `*build-zink-configfix*`.

## Sessions OpenCode (stockage local)

- DB : `/root/.local/share/opencode/opencode.db` (212 MB, modifié 2026-12-27). Tables incluent `session_v2`, `project`, `session_message`, etc.
- Projets (2) : `cd31f212...` worktree `/root` ; `3d22f904...` worktree `/root/DebAI-Launcher` (git). **Aucun projet pointant vers un arbre Ruraam-Xclipse/vc66.**
- Sessions : 40 au total, plage `2026-12-15T13:10:45Z` → `2026-12-27T20:02:54Z` (jours présents : 15,16,17,18,19,20,21,22,23,24,25,26,27). Donc des sessions existent après le 17, mais **aucune** (hors la session courante) ne matche xclipse/glvnd/vc66/mesa/ruraam-xclipse/fix66. Les sessions du 10–17 déc. (7) sont toutes DebAI-Launcher (`/root/work/debai-src`, `/root`) ou sans rapport. **Aucune session du 14 décembre retrouvée dans la DB.**
- Session courante (seule correspondance "vc66") : `ses_d46e6ada3ffeVPCHr5O1GO5NxY` "Arbre vc66 sur téléphone Rom" (2026-12-27, `/root`).

## Autres traces locales (contexte)

- `/root/.config/opengh/repository-state.json.d/ruraam%2Fruraam-xclipse.json` → `{"ruraam/ruraam-xclipse":"commits"}` (trace de consultation, pas un arbre).
- Docs Xclipse présents dans clones DebAI-Launcher : `docs/XCLIPSE-DEBIAN-PORT.md` (ex. `/root/DebAI-Launcher/docs/XCLIPSE-DEBIAN-PORT.md`, 9008 B), `docs/phase0/ROADMAP.md` (mentionnent Ruraam-Xclipse) ; `/root/debai-theme-default-android-time-20261215/ANALYSE-XCLIPSE-vs-DEBAI.md` (8510 B).
- Les répertoires `répertoire Android des exports Xclipse/*` existent (noms v0.3.0-glvnd[-diag63/64/65|-fix66], wayland-trace67/opt68/opt69, baselines, toolchain-recovery, Contributions-OmaLauncher/PR-02-Xclipse-GPU etc.) mais leur contenu n'est pas lisible depuis le proot (exports Android) — conformément à ta consigne, non inspectés.

## Synthèse factuelle

1. **Arbre vc66 (P0) : introuvable sur le proot.** Pas de `.git`, pas de worktree, pas de branche `integration/v0.3-glvnd-exp`, pas des 4 commits cités.
2. **Scripts Mesa/Zink/GLVND (P0) : partiellement présents**, mais dans les clones DebAI-Launcher (pas Ruraam-Xclipse) : `build-aarch64.sh` (Mesa 26.2.4, `-Dglvnd=enabled`) + 2 patches + `mesa-zink.tar.xz` + scripts fetch/add-string + CMakeLists + Gradle. Manquent : `build-zink-configfix.sh`, `verify-baseline.sh`, script GLVND séparé.
3. **Baselines/manifests/freeze/TEST-REPORT (P1) : introuvables sur le proot.**
4. **Sessions OpenCode :** aucune session du 14 déc. / aucune session liée au travail xclipse/glvnd/vc66 dans la DB ; l'historique DB commence le 15 déc. et ne contient que les projets `/root` et `/root/DebAI-Launcher`. L'arbre demandé n'est pas reconstructible depuis le stockage OpenCode local présent.

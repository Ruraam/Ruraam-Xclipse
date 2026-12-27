# Integration — PR 1 (Pacman fix)

## Base

- Repository: `SimonSchubert/omalauncher`
- Base commit: `f63c53227095b58a3174246a8a152aa3c92a61ed` (`main` at
  preparation time, 2026-12-12). The only upstream commit between the
  v1.20.0 tag (`1d026c7d…`) and this base touches
  `app/src/main/assets/halloffame.txt`; this patch applies cleanly on both.
- Branch prepared locally: `pr1-pacman-copy-fix`
  (commit `5556a0b4…` on top of the base; author identity is a local
  placeholder — please amend to the submitting account).

## Rebase note (2026-12-12)

Rebased on current `main` (`f63c5322…`, Traditional Chinese localization commit) and re-attributed to the contributor account; tip commit updated accordingly. PR 2 also adds the new `values-b+zh+Hant` strings. Targeted tests re-run on the new base: combined 39/39 PASS.

## Apply

```sh
git clone <bundle>            # or: apply pacman-fix.patch on a clean checkout of the base
git apply pacman-fix.patch
```

`pacman-fix.patch` in this kit is `git diff origin/main..pr1-pacman-copy-fix`
and applies with `git apply --check` on a clean tree (verified separately
on the v1.20.0 tag and on current `main`, and combined with PR 2).

## Files changed (5)

| File | Change |
|---|---|
| `app/src/main/kotlin/dev/omalauncher/linux/SystemUpdates.kt` | `CHECK_SCRIPT`: real `cp -aL` copy of the local DB instead of a symlink |
| `app/src/main/assets/widgets/examples/95-updates.owl` | same fix in the widget source |
| `app/src/main/kotlin/dev/omalauncher/voice/ModelFiles.kt` | `deleteRecursively()` → no-follow `LauncherData.deleteTree()` |
| `app/src/main/kotlin/dev/omalauncher/wayland/Keymap.kt` | same |
| `app/src/test/kotlin/dev/omalauncher/linux/SystemUpdatesTest.kt` | strengthened: fake DB + sentinel, asserts copy isolation and real-DB survival |

Copies of the modified files with their original paths are under `sources/`.

## Independence

This patch touches no GPU code and shares no files with PR 2
(`PR-02-Xclipse-GPU`); the two cherry-pick onto the same base in either
order without conflict (verified). It can be reviewed and merged alone.

## Maintainer notes

- Behavior change is intentionally limited to *how* the `/tmp` copy is
  made. Output protocol (`#pacman`, `#pacman-error`, `#mise`), stale-lock
  handling (#322) and scheduling are untouched.
- If you prefer, the two `deleteTree()` call-site changes can be split
  into a follow-up commit; they are included because they remove the
  remaining follow-links recursive deletes reachable from user data dirs.

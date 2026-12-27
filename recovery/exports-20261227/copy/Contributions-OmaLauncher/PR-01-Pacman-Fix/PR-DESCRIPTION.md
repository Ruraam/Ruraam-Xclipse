# Fix destructive Pacman database cleanup: copy the local database instead of linking it

## Summary

The Pacman update check (`SystemUpdates.CHECK_SCRIPT` and the `95-updates`
example widget) used to expose the real local package database inside its
`/tmp` working copy through a symbolic link:

```sh
ln -sfn /var/lib/pacman/local "$t/local"
pacman -Sy --dbpath "$t"
```

Any recursive cleanup that walks the copy following links — Kotlin's
`File.deleteRecursively()` (a `walkTopDown()` traversal) — therefore descends
through `local` and deletes the entries of the **real** database at
`/var/lib/pacman/local`. This PR replaces the link with a real, independent
copy (`cp -aL`), so no cleanup of the copy can ever reach the real database,
and switches the two remaining `deleteRecursively()` call sites
(`ModelFiles`, `Keymap`) to the existing no-follow `LauncherData.deleteTree()`.

## Root cause

- `CHECK_SCRIPT` and `95-updates.owl` created `$t/local` as a symlink to
  `/var/lib/pacman/local`, then ran `pacman -Sy/-Qu` against the copy. All
  reads (and any write pacman performs on the local DB handle) went straight
  to the real database — the "copy" was not a copy at all for `local/`.
- Correctness then depended on every future cleanup of `/tmp` never
  following links. `File.deleteRecursively()` does follow them
  (`walkTopDown()` lists directories through symlinks), so deleting the
  temporary tree deletes the real database's package entries.
- A sandbox reproduction of exactly this mechanism (symlinked copy +
  follow-links recursive delete) deletes a sentinel file in the "real"
  database; with a `cp -aL` copy the sentinel survives. See
  `evidence/sandbox-reproduction.txt` in the contribution kit.

## Incident that motivated the fix

On a test device in December 2026, after several update checks, the local
Pacman database was found emptied and had to be rebuilt from package
archives and the pacman log (284 entries restored, validated with
`pacman -Dk`/`-Qk`/`-Qkk` before being put back). The pattern matched the
symlinked-copy cleanup path above. The fix was validated on device over
many subsequent update checks: the real database (293 packages) remained
intact throughout.

## Changes

- `SystemUpdates.kt` (`CHECK_SCRIPT`): remove any previous copy, create a
  real directory, and `cp -aL /var/lib/pacman/local/.` into it before
  running pacman against the copy. The stale-lock handling (#322) and the
  `#pacman`/`#mise` output protocol are unchanged.
- `95-updates.owl`: same change in the widget's `cmd(...)` source.
- `ModelFiles.kt`, `Keymap.kt`: `deleteRecursively()` →
  `LauncherData.deleteTree()`, which deletes entries with
  `Files.walkFileTree` (no `FOLLOW_LINKS`): a link inside the tree is
  removed itself, never traversed.
- `SystemUpdatesTest.kt`: strengthened. The test now builds a fake local
  database with a sentinel file, runs the real `CHECK_SCRIPT` against
  substitution paths with a fake `pacman`, and asserts that (a) the copy is
  a real directory containing no symlinks, (b) the copy enumerates the same
  packages, and (c) after the check and a recursive cleanup of the copy,
  the real database — sentinel included — is fully intact.

## Compatibility

No device- or GPU-specific code. Works on every device and rootfs layout:
the copy is created under the same `/tmp` directory as before, pacman still
only ever writes to the copy's sync databases, and the real databases are
only read (by `cp`). The extra cost is copying the local database
(a few hundred KB to a few MB) once per check.

## Tests

Targeted unit tests on the PR branch
(`:app:testFossDebugUnitTest`): `SystemUpdatesTest` (1),
`PacmanDbTest` (4), `CommentPolicyTest` (5) — **10/10 pass**.
Combined with the independent Xclipse PR on the same base: 30/30 pass
(see `TEST-REPORT.md`). On-device validation of the same fix is summarized
in `evidence/`.

This change is completely independent of any GPU work and can be merged
on its own.

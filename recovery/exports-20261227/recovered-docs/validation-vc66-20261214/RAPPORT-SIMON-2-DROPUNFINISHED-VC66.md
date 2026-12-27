# Pacman local database emptied by `dropUnfinished()` — mechanism reproduced, initial cause unknown (final update, vc66)

**To:** Simon Schubert (OmaLauncher maintainer) — technical report for upstream consideration. Local experimental fix prepared on the vc66 tree (commit `780ba030`, not pushed; supersedes the 2026-12-13 draft report).
**Context:** Arch Linux ARM rootfs under proot on Galaxy S24+ (SM-S926B), OmaLauncher experimental builds vc61→vc66. The #524 copy-instead-of-link fix for the update check is present and verified in the installed APKs (dex string inspection).

## What happened

At **2026-12-13 18:18:34** the rootfs pacman local database went from **423 registered packages to 0** in one event: every package directory under `/var/lib/pacman/local/` was deleted; only `ALPM_DB_VERSION` remained. Evidence that it was a real mass deletion, not a display artifact: direct `stat` of known `desc` paths returns ENOENT, `readdir` works normally elsewhere, the directory retains its high-water size (53248 bytes for one remaining file), and its mtime plus `ALPM_DB_VERSION`'s mtime share the same second.

No pacman transaction was logged at that moment (`pacman.log` is silent between 06:06 and 19:19). The same signature occurred on 2026-12-11 (database found empty, rebuilt in a sandbox from journal + sync versions, 284 packages then).

## The destructive mechanism (reproduced)

Upstream `Pacman.dropUnfinished()` deleted every local-db directory for which `File(entry, "desc").exists()` is false. It runs at **every** `Proot.prepare()` and every `Proot.stop()` (`releasePacman()`).

Reproduction on a fake database (never on the real one) confirmed:

- complete entries (regular `desc`, or `desc` as a valid symlink to a file) are kept;
- mtree-only, empty, and **dangling-symlink `desc`** entries are deleted — `exists()` is false for a dangling link, so any transient failure to resolve `desc` (missing, dangling, filesystem error) classifies a *complete* entry as "unfinished";
- if `desc` resolution fails for **all** entries, the old code deletes **all** of them: there was no count guard, no anomaly detection, and deletion was the default outcome.

So the plumbing for a total wipe exists upstream: one transient filesystem failure at session start/stop, and the "cleanup" empties the database, after which every later transaction behaves as if nothing were installed (and, in our case, a user's `pacman -Sy python python-gobject gtk4` failed at 19:19 as a *consequence* of the empty database).

What is **not** established is the initial trigger at 18:18:34 — why `desc` lookup would fail for all 423 entries at that moment. Possibilities (F2FS transient loss of small-file dentries under proot/Android storage, an interrupted write checkpoint) are hypotheses only; no logcat or filesystem trace survives to prove one. The update-check script (with the #524 fix verified present), session `/tmp` cleanup, Gradle unit tests (temporary directories only), and an unrelated installer script running later that evening were all audited and excluded. Please treat the trigger as **unknown**, and the mass-deletion path as **proven**.

## Recovery performed (local, no upstream change yet)

The database was rebuilt in a sandbox (`--dbonly --noscriptlet --nodeps` from exact package archives) starting from the validated 2026-12-12 backup (293 packages) plus the journalled delta to 18:18 (132 events), validated with `-Qk` against the real filesystem (0 missing files except the historic `filesystem:/boot/`), hash-checked against archive mtrees, then swapped in by directory rename. One package (`sdl2-compat 2.32.74-1`, exact archive purged from mirrors) could not be reconstructed without fabricating metadata; it was later regularised cleanly by installing the current sync version (2.32.76-1) with `--overwrite '*'`, restoring its original dependency install reason, and removing the single orphaned soname file. Final state since: **423 packages** (in-place version bumps only, count unchanged through vc66 validation), `-Qk` clean under the same conditions. One observation is explicitly **not** a conclusion: the official (non-experimental) install on this phone still shows 0 packages while the experimental rootfs keeps 423 — we do not claim the initial trigger is thereby resolved.

## Proposed fix (prepared locally, final form on the vc66 tree)

Two local commits harden `dropUnfinished()` (`3e2b89df`, then `b1ae7173` tightening the candidate pattern). Final classification, fail-safe by construction:

- `desc` is a regular file (valid symlink to a file included) → entry kept;
- entry contents are exactly `{mtree}` (or empty) → the killed-install candidate pattern #273 was written for;
- anything else — `desc` present in the listing but unresolved, a dangling/non-file `desc`, an unreadable entry folder, or any other file set — is an **anomaly: abort, delete nothing**;
- more than `MAX_DROPPED` (10) candidates → **anomaly: abort, delete nothing**;
- on abort, an error is logged (`dropUnfinished aborted for …: N of M entries look unfinished (…); nothing deleted`) and an empty result is returned, leaving recovery to an explicit, human-verifiable procedure instead of silent destruction.

Legitimate cleanup is unchanged for the cases #273 describes (one or a few mtree-only/empty entries from a killed install are still dropped). Unit tests (`PacmanDbTest`, temp dirs only) cover: mtree-only dropped, empty dropped, complete entries and `ALPM_DB_VERSION` kept, valid-symlink `desc` kept, **dangling `desc` aborts with zero deletions**, non-file `desc` aborts, a few vanished `desc`s still abort (entries keep their `files`/`mtree`), 11 candidates abort, exactly 10 still dropped, every-`desc`-vanishing aborts, unreadable `desc` kept. Full suites on the vc66 tree: Foss 700 tests and Play 696 tests pass except the one pre-existing environmental `WebSocketConnectTest` timeout (also the only failure before this change); lint Foss/Play 0 errors. No pacman transaction was run by the validation itself.

## Ask

1. Please confirm whether the guard thresholds (absolute 10, abort-on-anomaly, mtree-only candidates) are acceptable upstream, or whether you would prefer a different policy (e.g. ratio-based, or requiring the mtree-only pattern specifically before any deletion — the current local form already does the latter).
2. The abort path currently only logs to logcat; if you agree a persistent diagnostic (file in the rootfs) would help the next occurrence, we can add it in the same change.
3. The initial `desc`-loss trigger remains open on our side; if you have seen F2FS/proot directory-entry loss reports, that would help close it. Until then we recommend treating any future empty-database event as a filesystem incident first and a cleanup bug second — the guard ensures the cleanup can no longer turn the first into data loss.

No code from this report has been pushed to any PR; the fix sits on the local experimental branch (vc66, `780ba030`) pending your direction. GLVND is intentionally not part of this report.

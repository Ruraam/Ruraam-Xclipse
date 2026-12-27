# Pacman local database emptied by `dropUnfinished()` — recurrence report (prepared, not yet published)

**To:** Simon Schubert (OmaLauncher maintainer) — draft prepared 2026-12-14, awaiting owner's GO before posting/opening a PR.
**Upstream references:** issue #273 (killed install leaves mtree-only entry; fixed by `dc611cde` which introduced `dropUnfinished()`), PR #524 (copy-instead-of-link update-check fix, verified present in our installed builds by dex string inspection).

## Summary

Despite the #524 fix being present, our experimental rootfs lost its
entire pacman local database (423 → 0 packages) in one event on
2026-12-13. We reproduced a mechanism by which `dropUnfinished()`
itself can empty the database, we hardened it locally (two commits on
the experimental branch, now also ported to a standalone corrective
branch based on current upstream `main`, **not pushed**), and we
still do not know the initial trigger. This report separates what is
proven from what is unknown, including the limits of our current
0-vs-423 comparison between the official and experimental installs.

## Event and evidence

At 2026-12-13 18:18:34 the local database went from 423 registered
packages to 0: every directory under `/var/lib/pacman/local/` was
deleted; only `ALPM_DB_VERSION` remained. It was a real mass
deletion, not a display artifact (direct `stat` on known `desc`
paths returns ENOENT; the directory retains its high-water size;
directory and `ALPM_DB_VERSION` mtimes share the same second). No
pacman transaction was logged at that moment. The same signature
occurred on 2026-12-11 (rebuilt then from journal + sync versions).

## Destructive mechanism (reproduced on a fake database)

Upstream `dropUnfinished()` deletes every local-db directory whose
`File(entry, "desc").exists()` is false, at every `Proot.prepare()`
and `Proot.stop()`. On a synthetic database we confirmed: complete
entries are kept, but mtree-only, empty and **dangling-symlink**
`desc` entries are deleted, and if `desc` resolution fails for all
entries the old code deletes **all** of them — no count guard, no
anomaly detection, deletion as the default outcome. One transient
filesystem failure at session start/stop is therefore sufficient for
the cleanup to empty the database; every later transaction then
behaves as if nothing were installed (our 19:19 `pacman -Sy …`
failure was a consequence, not a cause).

The initial trigger — why `desc` lookup would fail for all 423
entries at 18:18:34 — remains **unknown**. F2FS transient dentry
loss under proot/Android storage and interrupted write checkpoints
are hypotheses only; no trace survives to prove one. The update
check (with #524 verified present), `/tmp` cleanup, unit tests
(temp dirs only) and a later installer script were audited and
excluded.

## Hardening (local experimental branch, commit `780ba030` tree)

Final classification in `Pacman.dropUnfinished()` is fail-safe:

- `desc` regular file (valid symlink included) → keep;
- entry contents exactly `{mtree}` or empty → killed-install
  candidate (the #273 pattern);
- dangling/non-file `desc`, other files beside a missing `desc`,
  unreadable entry folder → **abort, delete nothing**;
- more than `MAX_DROPPED` (10) candidates → **abort, delete nothing**;
- abort is logged (`dropUnfinished aborted for …; nothing deleted`)
  and returns an empty list. Recovery then stays an explicit,
  human-verifiable procedure instead of silent destruction.

The prepared upstream branch (`fix/pacman-dropunfinished-guard`,
based on current upstream `main` `b0d6febc`; the PR branch was
pushed to the fork and opened as PR #543, and a follow-up token
correction is prepared locally on top of it — **not yet pushed**)
ports exactly this logic and adds one cross-process guard the
experimental tree lacked: the cleanup claims `db.lck` with the same
exclusive-create token libalpm itself uses and aborts if the token
already exists (see concurrency audit below; an earlier `flock`
attempt was replaced after auditing libalpm 16 sources and testing
against the real pacman binary on an isolated fake root).

## Concurrency audit (cleanup vs transactions)

- Callers: `Proot.prepare()` (via `releasePacman()`, before guest
  work starts in a session) and `Proot.stop()` **after** `killAll()`.
- Transactions: bootstrap/GPU installs run under the in-process
  `pacman.lock` Mutex; shell `pacman` commands in terminals do not
  (they are only serialised by pacman's own `db.lck`).
- Residual race in the old code: a second live session running a
  transaction holds `db.lck` and briefly has an mtree-only entry
  mid-install; a concurrent `prepare()`/`stop()` cleanup in another
  session could classify that in-flight entry as unfinished.
  The mtree-only + ≤10 guards narrow this window but do not close
  it. What does close it is sharing libalpm's own lock token:
  libalpm 16.0.1 (audited at the installed commit `54d94116164b…`,
  `handle.c`) locks by `open(db.lck, O_WRONLY|O_CREAT|O_EXCL)` with
  **no flock at all**, and unlocks close-then-unlink. Verified
  empirically with the real pacman binary on an isolated fake root
  (removed afterwards; the real database was never transacted on):
  during a live transaction a `flock` try-lock *succeeds* (libalpm
  ignores flock, so a flock-based guard would miss the live
  transaction entirely), while an `O_EXCL` create fails with
  EEXIST; and a stale `db.lck` file alone blocks the next
  transaction until removed. The prepared follow-up therefore
  claims `db.lck` by exclusive creation for the whole cleanup
  (same token, same close-then-unlink order as libalpm): a live
  transaction makes the claim fail and cleanup aborts; a
  transaction starting during cleanup fails its own lock attempt
  safely. One residual refinement is identified but **not yet
  applied** (awaiting owner's GO): dropping the final unlink would
  remove even the tiny close-to-unlink window, since an unlocked
  stale file is harmless to the next transaction.
- `deleteTree` failures during an otherwise-valid cleanup are
  filtered from the returned names (entry remains, retried next
  session) — acceptable, no change proposed.

## Test evidence

`PacmanDbTest` (temp dirs only, never the real database) on the
prepared branch: killed-install mtree-only dropped, empty dropped,
complete + `ALPM_DB_VERSION` kept, valid-symlink `desc` kept,
**dangling `desc` aborts with zero deletions**, non-file `desc`
aborts, vanished `desc`s abort (even within the limit — the entries
still hold `files`/`mtree`), 11 candidates abort, exactly 10 still
dropped, every-`desc`-vanishing aborts, unreadable `desc` kept,
**present `db.lck` aborts**, plus the pre-existing `installedIn`
tests. After the token-protocol correction (local commit
`7785668a` on top of the PR branch, **not yet pushed**), the
`db.lck` test covers the exclusive-create semantics directly
(present token aborts and is left in place; absent token is
claimed, cleanup proceeds, token removed). Targeted result on the
prepared branch (rebased on upstream `main` `b0d6febc`, commits
`f7a4616c` + `7785668a`): **BUILD SUCCESSFUL** — `PacmanDbTest`
(14 tests) and `CommentPolicyTest` pass. Disclosure on the test environment: the branch worktree's
Sherpa AAR stamp check (`preFossDebugBuild`) was excluded on the
command line for this local run only, because Sherpa's own AAR
packaging needs an x86_64 aapt2 that cannot run on this arm64 guest
(its native build completes; packaging fails on the aapt2 daemon).
The pre-existing Sherpa AAR from the experimental tree compiles
against current `main` (API-compatible for compilation) and the
Pacman tests do not exercise it; no repository file was changed by
this workaround, and a normal CI run with a current Sherpa fetch is
unaffected.

## Current observation — with explicit limits

Today the **official** install on this phone reports **0 packages**
while the **experimental** install reports **423**. This comparison
must not be over-read: the two installs have separate rootfs
histories, different update/backup timelines, and we have no log
from the official side proving the same trigger or even the same
event; the experimental database was rebuilt and subsequently
guarded. We therefore treat the contrast as an observation to
investigate (with access to the official side) — not as proof that
the initial cause is resolved, and not as proof that the guard alone
explains the difference.

## Ask

1. Are the guard shape (mtree-only candidates, absolute cap 10,
   abort-on-anomaly, `db.lck` check) acceptable upstream, or would
   you prefer a ratio-based policy?
2. Should an abort also write a persistent diagnostic into the
   rootfs (today: logcat only) to catch the next trigger?
3. Any prior F2FS/proot directory-entry loss reports that could
   close the trigger question?

*Prepared locally 2026-12-14; not yet posted and no PR opened —
awaiting the owner's GO.*

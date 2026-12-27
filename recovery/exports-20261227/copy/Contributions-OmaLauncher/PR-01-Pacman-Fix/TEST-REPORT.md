# Test report — PR 1 (Pacman fix)

All tests were run on the prepared branch in an isolated worktree
(`./gradlew :app:testFossDebugUnitTest`, Temurin 25 for Gradle,
JDK 17 toolchain for compilation, Android SDK from the project's
documented setup). No test was run against a real Pacman database:
the unit test uses a fake database in a temporary directory with a fake
`pacman` executable, and the shell reproduction uses a disposable
sandbox tree.

## Unit tests (PR branch alone)

```
dev.omalauncher.linux.SystemUpdatesTest   1 test   PASS
dev.omalauncher.linux.PacmanDbTest        4 tests  PASS
dev.omalauncher.CommentPolicyTest         5 tests  PASS
Total: 10/10 PASS, BUILD SUCCESSFUL
```

`SystemUpdatesTest` (strengthened by this PR) asserts, with a sentinel
file in a fake real database:

- the check's copy of the local database is a real directory, contains
  zero symlinks, and enumerates the same packages as the original;
- after the check and a recursive cleanup of the copy, the original
  database — sentinel included — is fully intact;
- a stale pacman lock left by a killed check is still cleared (#322).

## Sandbox reproduction (mechanism)

`evidence/sandbox-reproduction.txt`: a follow-links recursive delete
(the `File.walkTopDown()` semantics behind `deleteRecursively()`) of a
**symlinked** copy deletes the sentinel in the "real" database, while
the same delete of a `cp -aL` copy leaves it intact (0 symlinks in copy).

## Combined with PR 2

Both branch commits cherry-picked onto the same base (no conflicts,
disjoint file sets), targeted run:

```
SystemUpdatesTest 1, PacmanDbTest 4, GpuTest 18, ShellTest 1,
CommentPolicyTest 5, HardcodedTextTest 1
Total: 30/30 PASS, BUILD SUCCESSFUL
```

## On-device validation of the same fix (prior build, same code)

- Real database: 293 packages / 36 explicit, `pacman -Dk` clean, before
  and after every update check; 0 symlinks in either database.
- `pacman -Sy` was only ever run against the `/tmp` copy
  (`--dbpath` copy); the copy after a UI-triggered check was a real
  directory with 293 entries and no links to the real database.
- Persistence verified in a session started after a Linux restart.

## Not run / limitations of this report

- Full `./gradlew :app:testFossDebugUnitTest` suite and lint were not
  run for this export (only the audited, targeted classes above);
  the maintainer's CI remains the full gate.
- The sandbox reproduction models `walkTopDown()` follow-links
  semantics in Python (`os.walk(followlinks=True)`); the authoritative
  regression test is the Kotlin unit test, which exercises the actual
  `CHECK_SCRIPT`.

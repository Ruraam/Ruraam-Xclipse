# OmaLauncher contributions — preparation kits (2026-12-12)

Two independent, ready-to-open pull requests for
`SimonSchubert/omalauncher`, prepared from current upstream `main`
(`092c7b56…`; hardware validation was performed on the v1.20.0 tag
build — the only upstream commit since touches `halloffame.txt`).

**Nothing in this directory has been pushed or opened.** Publishing is
a deliberate manual step by the account holder.

## Contents

| Kit | Folder | Archive | Base | What it is |
|---|---|---|---|---|
| PR 1 | `PR-01-Pacman-Fix/` | `PR-01-Pacman-Fix.zip` | `main` | Destructive Pacman cleanup fix: the update check copies the local database instead of symlinking it; no-follow deletes at two call sites; strengthened test |
| PR 2 | `PR-02-Xclipse-GPU/` | `PR-02-Xclipse-GPU.zip` | `main` | Experimental Samsung Xclipse 940 acceleration: per-process RADV ICD + opt-in Zink runtime, atomic staging, off by default. **No prebuilt binaries included** (build per `BUILD.md`) |

The two patches are independent: disjoint file sets, each applies
cleanly alone on the base and combined in either order (verified,
including a combined targeted unit-test run: 30/30 pass).

## How to open the PRs on GitHub

For each kit, either route works:

### Route A — patch file

1. Fork `SimonSchubert/omalauncher`, clone your fork, branch from `main`.
2. `git apply pacman-fix.patch` (PR 1) or `git apply xclipse-gpu.patch` (PR 2).
3. Commit (amend author identity to your GitHub account), push the branch to the fork.
4. Open the PR against `SimonSchubert/omalauncher:main`, using
   `PR-TITLE.txt` as the title and `PR-DESCRIPTION.md` as the body.

### Route B — bundle file

1. `git clone pr1-pacman-copy-fix.bundle` (resp. `pr2-xclipse-gpu.bundle`)
   — the bundle contains the branch with its single commit on top of
   the base (`origin/main` at preparation time).
2. Check out the branch, amend the author if needed, push to the fork,
   open the PR as above.

## Kit layout (each folder)

- `PR-TITLE.txt`, `PR-DESCRIPTION.md` — ready-to-paste PR title/body (English).
- `*.patch` — the contribution, text-only.
- `INTEGRATION.md` — base commit, file list, maintainer notes.
- `TEST-REPORT.md` — tests actually run, with results; failures and
  not-run items are stated, not hidden.
- `sources/` — the modified files with their original repository paths.
- `evidence/` — anonymized validation evidence (no accounts, serials,
  personal paths, APKs or rootfs anywhere in the kits).
- `SHA256SUMS` — integrity of every kit file except itself.
- PR 2 additionally: `BUILD.md`, `COMPATIBILITY.md`,
  `KNOWN-LIMITATIONS.md`, `THIRD_PARTY_NOTICES.md`, `licenses/`,
  `mesa-patches/`, `build-scripts/`.

## Deliberately excluded everywhere

Prebuilt graphics binaries (`*.so`), APKs, rootfs images, signing
keys/keystores, tokens, the experimental application id and personal
versioning of the validation build, and personal configuration
(themes/widgets). The graphics libraries for PR 2 are built from
source per `BUILD.md` and verified against pinned SHA-256 hashes at
staging time.

## Suggested order

PR 1 first (small, self-contained, safe on all devices), PR 2 after
when the maintainer is ready to discuss the asset-supply route
described in its `INTEGRATION.md`. Neither depends on the other.

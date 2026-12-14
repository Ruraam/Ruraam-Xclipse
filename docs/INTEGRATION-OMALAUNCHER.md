# OmaLauncher upstream integration — PR #525 (draft)

Status: opened as a **draft** pull request
([#525](https://github.com/SimonSchubert/omalauncher/pull/525)) to discuss
the integration and, in particular, how the graphics libraries should be
supplied. The companion Pacman fix is PR [#524](https://github.com/SimonSchubert/omalauncher/pull/524)
(ready for review, fully independent).

Goal: a **minimal, graphics-only, opt-in** diff against upstream
OmaLauncher, so Xclipse support can be built, signed and distributed by
the maintainer's own pipeline. Nothing here asks the maintainer to ship
Ruraam's experimental APK, identity, versioning or personal environment.

## Artefacts in this repository

- `integration/omalauncher/omalauncher-xclipse-graphics.patch` — text diff
  from public upstream base `f63c53227095b58a3174246a8a152aa3c92a61ed`
  (current `main` at PR opening; hardware validation was on the v1.20.0
  tag build, and the upstream commits since touch no overlapping file)
  to the PR #525 integration, restricted to the graphics files
  listed below. **Binary `.so` assets are excluded** (the maintainer
  supplies/rebuilds them, see below).
- `integration/omalauncher/files/…` — the same files at the integration
  revision, for review without applying the patch.
- `integration/omalauncher/EXCLUDED.md` — upstream→experimental changes
  deliberately **not** proposed, with reasons.

The patch is verified by `scripts/verify-integration-patch.sh` (apply and
reverse on the public base in a throwaway worktree). Targeted Gradle unit
tests were run on the rebased tree (see `TEST-REPORT` in the PR kit and
`docs/VALIDATION.md`); a full-suite run and the Mali/Adreno hardware
matrix remain maintainer-side gates.

## Proposed diff contents (by file)

| File | Change |
|---|---|
| `linux/GpuDrivers.kt` | `GpuKind.XCLIPSE` driver definition (RADV ICD, `/usr/local` paths, empty OpenGL env for Vulkan-only path), `xclipseIdentity()` sysfs/board detection, synthetic-sysfs setup/cleanup scripts, one canonical Zink staging path + `zinkEnv()` (opt-in), RADV hash read from `SHA256SUMS`, lavapipe-first install for Xclipse (no full rootfs upgrade) |
| `linux/Gpu.kt` | Xclipse recheck/install flow, per-process env assembly (`driver.env + zinkEnv(...)`), `setZink()` toggle with ABI/glibc/rootfs-dependency/identity gates, asset staging for both runtimes |
| `linux/Proot.kt` | `prepareXclipseSysfs()`/`clearXclipseSysfs()` inside the private sysDir only |
| `linux/Shell.kt` | `pacmanInstall(upgrade=false)` opt-out + `shellSyntaxError()` guard used before running generated GPU scripts |
| `Runtime.kt` | `setZink()` passthrough |
| `ui/settings/LinuxScreen.kt` | Zink toggle row in the existing GPU section (Xclipse only) |
| `res/values*/strings_linux.xml` (all locales incl. `values-b+zh+Hant`) | Xclipse/Zink settings strings, added with `scripts/add-string.py` |
| `assets/xclipse/…` | RADV metadata, per-build `SHA256SUMS`, full Mesa MIT text, WSI patch text (**`.so` binary excluded — maintainer adds the built driver**) |
| `assets/xclipse-zink/METADATA.txt` | Zink runtime metadata (**`.so` binaries excluded**) |
| `test/…/GpuTest.kt`, `ShellTest.kt` | non-regression tests: Mali/Turnip keep upstream `-Syu` and no Xclipse scripts, Xclipse identity/sysfs strings, lavapipe-without-upgrade, Zink staging path == activation path, manifest parsing and duplicate rejection, `sh -n` acceptance of every generated script |

Mali and Adreno behaviour: `gpuKind()` precedence is Mali → Adreno(KGSL,
≥600) → Xclipse. `installScript()` keeps upstream `pacman -Syu` for
Mali/Turnip and uses `-Sy` only for Xclipse. The new tests assert this
split (no sysfs fixture, no lavapipe probe, no Zink path for Mali/Turnip).
This is static/test-level non-regression only — the maintainer's device
matrix remains the hardware arbiter.

## Staging aliases (v0.2.4 addition)

Staging additionally creates two relative symlinks inside the bundle —
`libEGL.so → libEGL.so.1` and `libGLESv2.so → libGLESv2.so.2` — for
consumers that `dlopen` the unversioned names before the versioned
ones (glmark2 does exactly this, and previously fell back to the
system Mesa). Targets are bare filenames, verified to resolve inside
the bundle; a failed or escaping alias aborts staging with the
previous bundle intact. No `libgbm.so` alias: no tested consumer asks
for the unversioned GBM name. See `GpuTest` (`zinkAliases*`) and the
runtime staging test in `tests/runtime/`.

## Binary assets the maintainer must supply

The patch intentionally carries no `.so`. To build a functional APK the
maintainer needs, under `assets/`:

1. `xclipse/libvulkan_radeon.so` — RADV-for-Xclipse glibc build
   (`scripts/build/build-radv-xclipse-glibc.sh`). The build writes
   `SHA256SUMS`; copy it next to the `.so`. **No RADV hash is compiled into
   Kotlin**: the app reads `assets/xclipse/SHA256SUMS` and verifies the
   asset before installing. (The Zink bundle, by contrast, is pinned by
   SHA-256 in `GpuDrivers.kt` — update those pins together with any
   rebuild.) The validated hash remains
   `a38bd547…` in `runtime/validated-artifacts.sha256` for comparison.
2. `xclipse-zink/libEGL.so.1`, `libGLESv2.so.2`,
   `libgallium-27.0.0-devel.so`, `libgbm.so.1`, `gbm/dri_gbm.so` — Mesa
   Zink build (`scripts/build/build-mesa-zink.sh`), historically
   `d0915f95…`/`c75075ca…`/`0904513e…`/`83fe1f08…`.
3. The APK must also ship complete license texts: the patch includes
   `MESA-LICENSE.rst` (full MIT); keep it in the final APK (the full
   RADV notice set lives in this repository's `LICENSES/`)

`libgallium` also needs `libSPIRV-Tools.so`, `libdrm.so.2` and
`libwayland-client.so.0` from the rootfs; `libEGL` additionally needs
`libgbm.so.1` (staged). `spirv-tools` is listed in the Xclipse package set
and the launcher checks all required libraries before staging; if the
maintainer bundles `libSPIRV-Tools`, ship its Apache-2.0 text and
corresponding source.

## Pre-submission checklist

- [x] Rebase onto a public upstream base (`f63c5322…`, PR #525); apply and
      reverse checked by `scripts/verify-integration-patch.sh`.
- [x] Replace the RADV lineage line with
      `JimVulkan/radv-xclipse @ cc87fdf` + WSI patch reference.
- [x] Use the recount-fixed WSI patch (`561da398…`), not the corrupt
      pre-recount original (`9a677282…`).
- [x] Remove the single hard-coded RADV fingerprint; read the per-build
      `SHA256SUMS` from the signed APK (Zink hashes stay pinned in code
      by design — see above).
- [x] One canonical Zink path for staging and activation; a test checks it.
- [x] Restore upstream `pacman -Syu` for Mali/Turnip; `-Sy` is Xclipse-only.
- [x] Full Mesa MIT text and RADV notice in the APK assets.
- [x] Run targeted `./gradlew :app:testFossDebugUnitTest` classes on the
      rebased tree (GpuTest/ShellTest/HardcodedText/CommentPolicy and the
      Pacman classes): combined 39/39 PASS on `f63c5322`. Full suite not run.
- [x] Re-run the Zink toggle through OmaLauncher's normal launch mechanism
      on Xclipse 940 (v0.2.2 path fix, re-validated on v0.2.3): normal
      launch resolves the staged bundle, toggle off/on re-stages, state
      persists across a Linux restart; Z2–Z5 and P7 replayed bit-identical.
- [ ] Hardware-check one Mali and one Adreno device with the toggle
      untouched.
- [ ] Keep `applicationId`, `versionCode/Name` and release signing entirely
      on the maintainer side.

## v0.3.0-glvnd update (experimental — not part of PR #525)

The `files/` integration copies in this tree track the experimental
vc66 tree (commit `780ba030`, local experimental branch): native
DRM/Vulkan hardware identification (replacing the sysfs PCI check as
the activation gate), the hardened RADV `probeScript`, GLVND staging
and mode selection, and the synthetic-sysfs gating on the native
identity. **None of the GLVND work is proposed to PR #525 without
Simon's agreement**, and the v0.2.4 patch file
(`omalauncher-xclipse-graphics.patch`, public base `f63c5322…`) is
intentionally unchanged: `scripts/verify-integration-patch.sh` still
verifies that historical patch. A future rebase of the v0.3
integration onto PR #525 is a separate, maintainer-reviewed step.

| Artefact | Revision it represents | Status |
|---|---|---|
| `omalauncher-xclipse-graphics.patch` | v0.2.4 integration on public base `f63c5322…` (PR #525 as opened) | **unchanged by v0.3**, CI-verified apply/reverse |
| `files/…` copies | vc66 experimental tree (`780ba030`, local branch) | review copies for the v0.3 graphics layer; **not** yet generated as a patch against the public base, and **not** proposed to PR #525 |

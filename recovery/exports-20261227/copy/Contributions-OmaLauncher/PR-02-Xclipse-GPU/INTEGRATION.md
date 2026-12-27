# Integration — PR 2 (Xclipse GPU acceleration)

## Base

- Repository: `SimonSchubert/omalauncher`
- Base commit: `f63c53227095b58a3174246a8a152aa3c92a61ed` (`main` at
  preparation time, 2026-12-12). The hardware validation was performed
  on a build based on the v1.20.0 tag (`1d026c7d…`); the only upstream
  commit since that tag touches `halloffame.txt`, and this patch was
  re-verified (`git apply --check` + targeted unit tests) on both.
- Branch prepared locally: `pr2-xclipse-gpu`
  (commit `86790354…` on top of the base; author identity is a local
  placeholder — please amend to the submitting account).

## Rebase note (2026-12-12)

Rebased on current `main` (`f63c5322…`, Traditional Chinese localization commit) and re-attributed to the contributor account; tip commit updated accordingly. PR 2 also adds the new `values-b+zh+Hant` strings. Targeted tests re-run on the new base: combined 39/39 PASS.

## Apply

```sh
git clone <bundle>            # or: apply xclipse-gpu.patch on a clean checkout of the base
git apply xclipse-gpu.patch
```

The patch is text-only: **no `.so` binaries are included** (see
`BUILD.md`). Without built assets placed under
`app/src/main/assets/xclipse{,-zink}/`, the app compiles and runs
normally; enabling the toggle simply refuses to stage (with a log
line) and the system Mesa path stays in effect.

## Files changed (30)

Modified: `Runtime.kt`, `linux/Gpu.kt`, `linux/GpuDrivers.kt`,
`linux/Proot.kt`, `linux/Shell.kt`, `ui/settings/LinuxScreen.kt`,
`linux/GpuTest.kt`, and `strings_linux.xml` in all 17 resource locales
(`values/` + `values-ar/de/es/fa/fr/in/it/ja/ko/pl/pt/ru/tr/uk/vi/zh`,
added with `scripts/add-string.py`).

Added: `assets/xclipse/{0001-…recount-fixed.patch, MESA-LICENSE.rst,
METADATA.txt, SHA256SUMS}`,
`assets/xclipse-zink/METADATA.txt`,
`test/.../linux/ShellTest.kt`.

Copies of the modified/added files with their original paths are
under `sources/`. Mesa-side patches and build scripts are in
`mesa-patches/` and `build-scripts/` (kit material, not part of the
app patch).

## Runtime behavior after integration

1. Default: unchanged. Mali/Adreno selection and the system-Mesa
   fallback behave exactly as before; `LD_LIBRARY_PATH` of users is
   preserved (the Zink path is prepended only when the toggle is on
   and staging verified).
2. Toggle on (Settings → Linux): identity check (Samsung
   `0x144d:0x73a0`, sysfs compatible `samsung,xclipse-940`,
   ABI/glibc ≥ 2.43) → atomic staging with per-file SHA-256
   verification → environment (`LD_LIBRARY_PATH`,
   `GBM_BACKENDS_PATH`, `VK_DRIVER_FILES` absolute ICD,
   `MESA_LOADER_DRIVER_OVERRIDE=zink`,
   `RURAAM_EGL_RENDER_NODE`) inherited by newly opened processes.
3. Toggle off: staged bundle deleted; new processes fall back to the
   system Mesa (`llvmpipe` on Wayland-less surfaceless, RADV via the
   system ICD for Vulkan remains available independently).

## Asset supply (decision for the maintainer)

The validated hashes are pinned in `GpuDrivers.kt`. Options, in
decreasing order of reproducibility for upstream:

1. Build per `BUILD.md` in CI/release pipeline and bundle the
   resulting `.so` files as assets (update pins to the CI build).
2. Accept the validated hashes as-is and add the exact binaries
   through the project's normal asset channel.
3. Fetch at first enable (not recommended without a trusted source
   policy; the staging code already verifies hashes, so a fetch
   implementation would only need to land files in the staging dir).

Until one is chosen, this PR is safe to merge as opt-in experimental
code: no behavior changes unless a user enables it on matching
hardware with matching assets present.

## Independence

No file overlap with PR 1 (`PR-01-Pacman-Fix`); both cherry-pick in
either order (verified). Personal build configuration from the
validation build (experimental application id, personal version
names, sample theme, `app_name`) is deliberately excluded.

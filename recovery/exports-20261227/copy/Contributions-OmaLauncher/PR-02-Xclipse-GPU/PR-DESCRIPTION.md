# Experimental Samsung Xclipse 940 GPU acceleration (RADV + opt-in Zink runtime)

## Summary

Adds opt-in, experimental hardware GPU acceleration for Samsung's Xclipse
940 (GPU in the Exynos 2400) to the Linux environment, alongside the
existing Mali and Adreno paths whose behavior is unchanged:

- **RADV Vulkan driver** for Xclipse (`libvulkan_radeon.so` built from
  Mesa 27.0.0-devel / radv-xclipse, see `BUILD.md`), selected **per
  process** through an absolute `VK_DRIVER_FILES` ICD path. Nothing is
  written to system ICD directories; nothing needs Android root.
- **Mesa Zink runtime** (EGL/GLES on top of Vulkan) staged from app
  assets under the same per-process model: `LD_LIBRARY_PATH`,
  `GBM_BACKENDS_PATH`, `MESA_LOADER_DRIVER_OVERRIDE=zink` are added to
  the environment of subsequently opened Linux processes only.
- A toggle in **Settings → Linux**, **off by default**. Turning it on
  stages the runtime atomically; turning it off removes the staged
  bundle completely (reversible, see below).
- Strict hardware detection and staging guards: the Xclipse path is
  only taken when the DRM identity is Samsung `0x144d` / device
  `0x73a0` with the `samsung,xclipse-940` device-tree compatible, the
  guest ABI/glibc is sufficient (the Zink bundle requires
  `GLIBC_2.43`), and every staged file matches its pinned SHA-256.
  Any mismatch refuses staging and leaves the system Mesa in place.

**No prebuilt graphics binaries are included in this patch.** The
validated libraries are built from source with the scripts and Mesa
patches in this kit (`BUILD.md`); staging verifies the pinned hashes,
so a rebuild with a different toolchain must update the pins (or
reproduce the validated hashes). The code compiles and its unit tests
pass without the binaries, and the GPU path degrades safely without them.

## Validated hardware results (only this device)

Validated end-to-end on a **Samsung Galaxy S24+ (SM-S926B), Exynos 2400,
Xclipse 940 (`0x144d:0x73a0`)**, Arch Linux ARM (glibc) guest under
PRoot, Mesa 27.0.0-devel (`git-f390577db1`):

- Vulkan **1.4.368**, device `AMD Radeon Graphics (RADV MAGELLAN CARL)`,
  driver `radv` — enumerated per-process via the Xclipse ICD.
- OpenGL ES **3.2** and OpenGL **4.6 Core** through EGL on
  `zink Vulkan 1.4 (RADV MAGELLAN CARL)`, **Mesa 27.0.0-devel**, on the
  surfaceless, Wayland and GBM platforms. The staged GBM backend
  (`gbm/dri_gbm.so` from the bundle) is the one loaded.
- Native Wayland presentation (wl_shm) with no Weston dependency;
  frame callbacks and buffer releases verified at the wire
  (e.g. 120/120 frames with 120 releases in the multiframe test).
- Pixel-exact rendering: offscreen clear `458a58b5…`, Wayland
  1-frame `b2745a98…`, Zink clear/triangle/texture and 10/10 and
  120/120 multiframe sequences are **bit-identical** across many
  replays, including replays on the final integrated build.
  No software fallback (`llvmpipe`/`softpipe`/`swrast` never selected
  when the runtime is staged) and no `VK_ERROR_DEVICE_LOST` observed.
- Loading is automatic from the launcher's normal environment: a fresh
  terminal tile (no manual `LD_LIBRARY_PATH`, no probe) resolves
  `libEGL`/`libgallium` from the staged bundle and the system
  `libSPIRV-Tools.so`.
- Works entirely without Android root: driver selection is per-process
  environment only, libraries are staged from the app's own assets
  into the guest filesystem area the app already manages.

**No other Xclipse GPU is claimed compatible.** Only the Xclipse 940
in the SM-S926B was validated. Mali and Adreno support is untouched
(existing precedence and native paths preserved; not re-validated on
hardware for this PR).

## Code changes

- `GpuDrivers.kt`: Xclipse identity/ABI detection, asset inventory
  with pinned SHA-256 hashes, glibc floor (`ZINK_GLIBC_MIN = 2.43`),
  staged-bundle paths, per-process environment construction.
- `Gpu.kt`: atomic staging (write to `<bundle>.staging`, hash-verify
  every asset, rename to `<bundle>`, previous bundle kept as
  `<bundle>.backup` until the swap succeeds, then removed), and
  reversible un-staging when the toggle is turned off. A failed or
  mismatched asset aborts staging and leaves any previous bundle intact.
- `Proot.kt` / `Shell.kt` / `Runtime.kt`: guest sysfs fixture checks
  and environment inheritance for Xclipse processes.
- `LinuxScreen.kt` + `strings_linux.xml` (all locales, via
  `scripts/add-string.py`): the `Xclipse 940 (experimental)` and
  `zink runtime (experimental, opt-in)` settings, off by default,
  with a diagnostic summary (DRM / sysfs / lavapipe state).
- Assets (text only in this patch): `assets/xclipse/` and
  `assets/xclipse-zink/` metadata — provenance, pinned hashes
  (`SHA256SUMS`, `METADATA.txt`), the WSI patch source and the Mesa
  license text. The `.so` files built per `BUILD.md` belong beside them.
- Tests: `GpuTest` (identity, staging, hash refusal, environment
  construction) and `ShellTest` additions.

## Tests

- Unit tests on this branch: `GpuTest` 18, `ShellTest` 1,
  `CommentPolicyTest` 5, `HardcodedTextTest` 1 — **25/25 pass**.
  Combined with the independent Pacman PR: **30/30 pass**.
  See `TEST-REPORT.md`.
- Hardware validation (separate, on the v1.20.0-based build): Vulkan
  P7 suite and Zink Z2–Z5 probes replayed pixel-identical (details in
  `evidence/hardware-summary.txt`). The branch base differences
  v1.20.0 → current `main` are one `halloffame.txt` commit; the patch
  applies cleanly on both and was re-tested on `main`.

## Known limitations (explicit)

GLVND/`libGL` is **not** driven by the custom bundle (EGL-direct
consumers only); GLX is not supported (no X server; `glx=disabled` in
the validated build); DMA-BUF zero-copy is not exercised (wl_shm
transport was the validated path); effective surface resize was not
validated (the compositor kept its size in the lifecycle probe);
no exhaustive Vulkan/OpenGL CTS conformance is claimed; `drirc`
paths are frozen to the Mesa build prefix; one isolated frame-callback
anomaly (B1) was observed once and not reproduced; the P7 multiframe
probe exits 1 on a pre-existing internal assertion while producing
120/120 bit-identical frames; the Zink bundle needs `GLIBC_2.43`;
validation covers only the SM-S926B's Xclipse 940. Full text in
`KNOWN-LIMITATIONS.md`.

## Independence

No file overlap with the Pacman PR; both cherry-pick in either order.
This PR deliberately excludes any experimental application id,
personal versioning or sample theme from the development build it was
validated in.

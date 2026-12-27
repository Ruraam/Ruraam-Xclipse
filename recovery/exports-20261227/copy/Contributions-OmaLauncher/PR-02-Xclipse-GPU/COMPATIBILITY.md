# Compatibility

## Hardware

| GPU / device | Status |
|---|---|
| Samsung Xclipse 940 (`0x144d:0x73a0`), Galaxy S24+ SM-S926B (Exynos 2400) | **Validated** — Vulkan, Zink/EGL/Wayland/GBM, pixel-exact replays (see `TEST-REPORT.md`) |
| Other Xclipse GPUs (any other model/device id) | **Not validated, not claimed** — the identity check (`0x144d`/`0x73a0` + `samsung,xclipse-940` compatible) deliberately limits enablement to the validated device |
| Mali (existing support) | **Unchanged** — existing precedence and native paths untouched by this patch; not re-validated on hardware here |
| Adreno (existing support) | **Unchanged** — same as above |
| Devices without the Xclipse DRM identity | Toggle has no effect; staging is refused and the previous (system) path is used |

## Software environment (validated)

- Android: app's own assets staged into the guest; **no Android root**,
  no `/vendor` or system modifications, per-process environment only.
- Guest: Arch Linux ARM, glibc **2.43** (the Zink bundle requires
  `GLIBC_2.43`; staging refuses older). Guest packages: system Mesa
  26.3.1 remains installed and is the fallback; `libSPIRV-Tools.so`
  is taken from the system.
- Display: the launcher's native Wayland compositor over wl_shm.
  No Weston or X server is required or used.
- APIs obtained on the validated device: Vulkan 1.4.368 (RADV),
  OpenGL ES 3.2 and OpenGL 4.6 Core via EGL/Zink, EGL 1.5.

## App-level behavior

- Off by default; enabling affects only processes created after the
  toggle (its environment carries the staged paths).
- Staging is atomic and reversible: a hash mismatch, missing asset or
  insufficient glibc aborts the toggle with the previous state intact;
  disabling deletes the staged bundle.
- Existing installs keep working: no preference migrations, no rootfs
  changes, no changes to the Mali/Adreno env construction.

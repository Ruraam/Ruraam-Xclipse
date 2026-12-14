# Architecture

How Ruraam-Xclipse v0.3.0-glvnd (vc66) fits together, bottom to top.

```
Android (no root, no /vendor changes)
└── OmaLauncher (PRoot guest: Arch Linux ARM64, glibc)
    ├── synthetic sysfs fixture for the Xclipse render node (per-launch, reversible)
    ├── Vulkan loader ── VK_DRIVER_FILES=<absolute RADV ICD>
    │     └── RADV-for-Xclipse (JimVulkan @cc87fdf) + WSI wl_shm patch
    │           └── Xclipse 940 (/dev/dri/renderD128, amdgpu)
    ├── (opt-in) Zink runtime staged under /usr/local/share/omalauncher/ruraam-zink
    └── (opt-in, v0.3) GLVND vendor runtime staged under /usr/local/share/omalauncher/ruraam-glvnd
          └── system libEGL dispatcher + Mesa vendor (libEGL_mesa.so.0) via 50_ruraam.json
          ├── libEGL / libGLESv2 / libgbm (Mesa @f390577d, patched)
          ├── libgallium (Zink/Kopper) ── talks Vulkan to the same RADV ICD
          └── activation: LD_LIBRARY_PATH + MESA_LOADER_DRIVER_OVERRIDE=zink
                          + RURAAM_EGL_WAYLAND_SHM_FIX=1 + RURAAM_EGL_RENDER_NODE=…
```

## Why patches are needed at all

The host compositor (OmaLauncher's native Wayland compositor) advertises
**neither** `zwp_linux_dmabuf_v1` **nor** `wl_drm`. Two upstream paths assume
one of them:

1. **Vulkan WSI** falls back to CPU/`wl_shm` images, but swapchain init
   still created a dma-buf implicit-sync semaphore for them and present
   then imported a sync_file into fd `-1` → `VK_ERROR_FEATURE_NOT_PRESENT`
   before any `attach/commit`. Fix: `patches/wsi/` (skip the semaphore for
   non-DRM image types).
2. **EGL Wayland (Kopper/Zink)** never obtained a render-node fd
   (`wl_drm` absent, no dmabuf device) and never registered `wl_shm`
   formats on the DRM display queue, so zero EGL configs survived
   `_eglValidateConfig`. Fix: `patches/zink/0002-…functional` —
   a gated, identity-checked render-node fallback **plus** registration of
   the formats actually announced by the compositor. The intermediate
   Z4-A-FIX step is `0001-…` in the same directory.

Both fixes are inert unless explicitly enabled per process.

## Hardware detection

- **Launcher side (Kotlin, `integration/omalauncher/files/…/GpuDrivers.kt`):**
  `xclipseIdentity()` checks `/dev/dri/renderD128` plus sysfs
  `vendor=0x144d` / `device=0x73a0`; if sysfs identity is unreadable it
  falls back to Exynos 2400 board markers (`s5e9945`/`exynos2400`/`erd9945`)
  with vendor/device absent. Mali (`/dev/mali0`) takes precedence, then
  Adreno/KGSL with a supported model, then Xclipse — the existing
  Mali/Adreno paths are unchanged.
- **Mesa side (patch):** the render-node fallback re-verifies identity with
  the hardware itself — DRM version name `amdgpu`, `AMDGPU_INFO_DEVICE_ID
  == 0x73a0` ioctl, render-node char device (major 226, minor ≥128), and the
  synthetic fixture uevent `OF_COMPATIBLE_0=samsung,xclipse-940`. Any
  mismatch closes the fd and returns failure (upstream behaviour).
- **Shell equivalent:** `scripts/install/detect-xclipse.sh` implements the
  sysfs checks for manual/staging use.

## Per-process library selection

Selection is by environment only, inherited by the guest process tree:

| Variable | OFF (Vulkan-only) | DIRECT | GLVND (v0.3) |
|---|---|---|---|
| `VK_DRIVER_FILES` / `VK_ICD_FILENAMES` | absolute path to `runtime/icd/radeon_xclipse_icd.aarch64.json` | same | same |
| `LD_LIBRARY_PATH` | — | `/usr/local/share/omalauncher/ruraam-zink/lib` | `/usr/local/share/omalauncher/ruraam-glvnd/lib:/usr/lib` |
| `__EGL_VENDOR_LIBRARY_FILENAMES` | — | — | `…/ruraam-glvnd/share/glvnd/egl_vendor.d/50_ruraam.json` |
| `GBM_BACKENDS_PATH` | — | `…/ruraam-zink/lib/gbm` | `…/ruraam-glvnd/lib/gbm` |
| `MESA_LOADER_DRIVER_OVERRIDE` | — | `zink` | `zink` |
| `RURAAM_EGL_WAYLAND_SHM_FIX` | — | `1` | `1` |
| `RURAAM_EGL_RENDER_NODE` | — | `/dev/dri/renderD128` | `/dev/dri/renderD128` |

`runtime/env.sh` (`RURAAM_XCLIPSE_MODE=direct|glvnd|off`) is the snippet form
of the three columns. The system Mesa under `/usr/lib` is never
modified (GLVND sits beside it: the system dispatcher loads the bundle
vendor). Setting Zink mode OFF deletes both staged bundle directories;
turning the GPU driver itself off removes the ICD and leaves the bundles
on disk. Manual staging and `stage-runtime.sh --remove` mirror the same
canonical paths.

## Synthetic sysfs fixture

libdrm/Mesa hardware discovery expects `/sys/dev/char/226:{0,128}/device`
nodes that PRoot's fake `/sys` does not provide for this GPU. The launcher
creates a minimal synthetic fixture (uevent with
`OF_COMPATIBLE_0=samsung,xclipse-940`, `subsystem → /sys/bus/platform`, a
`226:128/device` symlink) inside its private sysDir only, marked by
`.omalauncher-xclipse-sysfs`, and removes it when the identity no longer
matches. Android's real sysfs is never modified. The fixture is a *discovery
aid*, not identity proof — the Mesa patch above re-checks the hardware via
ioctl before trusting the node.

## Activation / deactivation

1. Toggle on (Linux settings): native DRM/Vulkan identity re-checked,
   assets presence verified, ABI (arm64) and `GLIBC_2.43` presence in the
   rootfs checked, and the selected runtime (DIRECT or GLVND) staged to
   its canonical path. Previous preferences are preserved; nothing forces
   GLVND.
2. Processes launched afterwards get the Zink environment; already-running
   processes are unaffected.
3. Toggle off: staged directory deleted, environment reverts to Vulkan-only
   (or software fallback if the GPU driver itself is off). Post-install
   validation replayed both transitions bit-identically (see
   `docs/VALIDATION.md`).

## What this layer is not

- Not a Vulkan driver (RADV-for-Xclipse is upstream JimVulkan work).
- Not a GL stack (Zink/Kopper is upstream Mesa).
- Not an Android graphics HAL: presentation is Wayland `wl_shm` into the
  launcher compositor; there is no DMA-BUF zero-copy path yet.
- Not a distribution vehicle: no binaries are published here.

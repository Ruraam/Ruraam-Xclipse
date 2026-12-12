# Security policy and handling rules

## Reporting

This is a small experimental graphics project. Report vulnerabilities
privately to the repository owner (use GitHub's private vulnerability
reporting if enabled, or open a minimal issue asking for a private contact
channel — do not post keys, tokens, dumps or personal data in public
issues).

## What must never enter this repository

- Private keys, keystores (`*.jks`, `*.keystore`, `*.p12`),
  `keystore.properties`, API tokens, passwords, session cookies.
- Personal APKs, rootfs images, themes, home-screen layouts, shell/AI
  histories, Android personal data, caches and backup archives.
- Extracted proprietary vendor libraries (Samsung `vulkan.samsung.so`,
  SPAL/PAL, gralloc blobs, firmware) — never redistributable here.

`scripts/scan-secrets.sh` enforces a baseline scan (file names, PEM private
key blocks, common token shapes). Run it before every commit/push
(`scripts/scan-secrets.sh` exits non-zero on a hit). The scan is a safety
net, not a proof: review diffs manually.

## Runtime safety properties of the design

- **Per-process selection only.** Drivers are chosen with absolute
  `VK_DRIVER_FILES` ICD paths and, for Zink, `LD_LIBRARY_PATH` +
  `MESA_LOADER_DRIVER_OVERRIDE=zink` passed to the guest process tree.
  Nothing replaces the system Mesa in `/usr/lib`.
- **Opt-in and off by default.** The Zink runtime is staged only after an
  explicit toggle, an arm64 ABI check, a `GLIBC_2.43` presence check and a
  hardware identity check (`0x144d:0x73a0`, see `scripts/install/detect-xclipse.sh`).
  Toggling off deletes the staged runtime.
- **Gated fallback inside Mesa.** The EGL wl_shm render-node fallback only
  activates when *all* of `RURAAM_EGL_WAYLAND_SHM_FIX=1`,
  `RURAAM_EGL_RENDER_NODE=<explicit path>` and
  `MESA_LOADER_DRIVER_OVERRIDE=zink` are set, and it verifies the DRM
  version, the AMDGPU device id and the `samsung,xclipse-940` uevent
  before returning a render-node fd. See `patches/zink/README.md`.
- **No Android system modification.** No root, no `/vendor` writes, no
  kernel/firmware changes, no SELinux changes. GPU probes run under PRoot
  with environment isolation (`env -i`, timeouts, evidence snapshots).

## Known operational caveats

- The wl_shm path copies frames through the CPU (no zero-copy); expect CPU
  cost on 120-frame sequences.
- `libgallium` requires GLIBC 2.43; on older rootfs the loader will refuse
  to load it — the staging script checks this up front instead of failing
  obscurely at runtime.
- Only the Xclipse 940 (SM-S926B) identity is hardware-gated; do not force
  the runtime onto unvalidated GPUs.

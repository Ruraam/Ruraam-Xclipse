# Runtime layout (no binaries in this repository)

This directory carries the *configuration* of the validated runtime.
Compiled drivers are built by `scripts/build/` and staged by
`scripts/install/stage-runtime.sh`; they are deliberately not committed.

```
runtime/
├── icd/radeon_xclipse_icd.aarch64.json   # installed ICD (library /usr/local/lib64/libvulkan_radeon_xclipse.so, api 1.4.368)
├── env.sh                                 # per-process activation snippet (RURAAM_XCLIPSE_MODE=direct|glvnd|off)
├── zink-METADATA.txt                      # provenance of the validated direct Zink build
├── glvnd-METADATA.txt                     # provenance of the validated GLVND-vendor build (v0.3)
└── validated-artifacts.sha256             # v0.2 reference hashes + v0.3 GLVND pins (comparison only)
```

Staged layout inside the guest rootfs (created by the staging script and
by the launcher toggle — **one canonical path**):

```
/usr/local/share/omalauncher/ruraam-zink/lib/libEGL.so.1
/usr/local/share/omalauncher/ruraam-zink/lib/libGLESv2.so.2
/usr/local/share/omalauncher/ruraam-zink/lib/libgallium-27.0.0-devel.so
/usr/local/share/omalauncher/ruraam-zink/lib/libgbm.so.1
/usr/local/share/omalauncher/ruraam-zink/lib/gbm/dri_gbm.so
/usr/local/share/omalauncher/ruraam-glvnd/lib/libEGL_mesa.so.0     (GLVND mode, v0.3; + libgallium/libgbm/gbm)
/usr/local/share/omalauncher/ruraam-glvnd/share/glvnd/egl_vendor.d/50_ruraam.json
/usr/local/lib64/libvulkan_radeon_xclipse.so          (RADV, WSI-patched)
/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json
```

Activation is per process only (`runtime/env.sh`); removing the staged
tree (toggle off / `stage-runtime.sh --remove`) reverts to the system Mesa.
`libgallium`/`libEGL` require GLIBC 2.43 and link three libraries from the
rootfs: `libSPIRV-Tools.so` (Arch package `spirv-tools`, Apache-2.0),
`libdrm.so.2` (Arch package `libdrm`, MIT) and `libwayland-client.so.0`
(Arch package `wayland`, MIT). The staging script and the launcher preflight
refuse to stage if any is missing; the RADV driver's direct ELF dependencies
are checked as well.

## Integrity manifests

`validated-artifacts.sha256` is the **historical v0.2 hardware reference**,
not the only accepted build. A rebuild writes its own `SHA256SUMS`:

- RADV: `scripts/build/build-radv-xclipse-glibc.sh` writes
  `<build>/SHA256SUMS` next to `libvulkan_radeon.so`.
- Zink: `scripts/build/build-mesa-zink.sh` writes
  `<prefix>/SHA256SUMS` after install.

Pass them to the staging script with `RADV_MANIFEST` and `ZINK_MANIFEST`
(or rely on `<prefix>/SHA256SUMS` for Zink). The APK reads the RADV hash
from `assets/xclipse/SHA256SUMS`; a maintainer rebuild only regenerates
that file, and the APK signature protects it.

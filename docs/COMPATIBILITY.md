# Compatibility

## Hardware

| GPU | Device | Status in this project |
|---|---|---|
| Xclipse 940 (`0x144d:0x73a0`, MAGELLAN CARL) | Galaxy S24+ SM-S926B (Exynos 2400) | **Hardware-validated** (all gates in `docs/VALIDATION.md`) |
| Other Xclipse generations (920, 530, 540, 550, 950, 960) | various Exynos | Supported by upstream RADV-for-Xclipse (`cc87fdf`) per its README; **not** validated by this project. Note upstream warnings: ray tracing hangs/crashes on 950/960. |
| Mali | various | Upstream OmaLauncher path preserved (PanVK-kbase); not hardware-regressed here |
| Adreno 6xx+ | various | Upstream OmaLauncher path preserved (Turnip/KGSL); not hardware-regressed here |

The activation gates deliberately refuse to enable the Zink runtime on
anything but a positively identified Xclipse 940
(`scripts/install/detect-xclipse.sh`, and the in-Mesa identity checks).
Do not broaden the device-id gate without hardware validation.

## Software environment (validated)

- Android: no root, stock kernel/firmware; access to `/dev/dri/renderD128`
  via PRoot as in OmaLauncher.
- Guest: Arch Linux ARM64 (glibc), PRoot; **glibc ≥ 2.43 required** for
  `libgallium`; `libSPIRV-Tools.so` (package `spirv-tools`, Apache-2.0)
  and `libdrm.so.2` (package `libdrm`, MIT) must be present in the rootfs;
  Vulkan loader + `vulkan-tools` for probing, lavapipe
  (`vulkan-swrast`) as software fallback for the launcher's own check.
- Compositor: OmaLauncher native Wayland compositor advertising
  `wl_shm` only (no `zwp_linux_dmabuf_v1`, no `wl_drm`). On a compositor
  that *does* advertise DMA-BUF, the upstream paths take precedence and
  the wl_shm patches stay inert — that configuration was not the validated
  one and no zero-copy claim is made.

## APIs (as reported on the validated device)

- Vulkan 1.4 — device `apiVersion 1.4.368`, driver `Mesa 27.0.0-devel
  (git-cc87fdf712)`; Wayland surface via `wl_shm` swapchains.
- OpenGL ES 3.2 (GLSL ES 3.20) via Zink; EGL 1.5, surfaceless and Wayland
  platforms.
- OpenGL 4.6 Core (GLSL 4.60) via Zink, obtained without forcing a version
  through environment variables.

## Known gaps

See the limitation list in `README.md` / `docs/VALIDATION.md`: wl_shm-only
transport, unvalidated effective resize, one unreproduced frame-callback
anomaly, no CTS, GLIBC 2.43 floor, application compatibility beyond the
probes still to be explored.

Applications that `dlopen("libEGL.so")` / `dlopen("libGLESv2.so")`
before the versioned names (glmark2) are covered since v0.2.4 by the
unversioned links staged inside the bundle (`libEGL.so`,
`libGLESv2.so`); no application-specific handling is needed.

## v0.3.0-glvnd modes and reserves

Validated on the same SM-S926B hardware (vc66): three launcher modes —
OFF (Vulkan RADV only, GL from the system Mesa), DIRECT (direct Mesa
EGL bundle) and GLVND (system EGL dispatcher + Mesa vendor bundle) —
selectable in Linux settings, with per-mode environments verified in
freshly opened terminals. Presentation reserves (see
`docs/PRESENTATION-WAYLAND.md`): frame-callback cadence is irregular
in all backends including software rendering, so visual smoothness is
**not** claimed as fully validated even though framebuffer rendering
is verified bit-exact in offscreen/content captures. N64 hardware
cores, GLX contexts and DMA-BUF transport remain reserves as below.

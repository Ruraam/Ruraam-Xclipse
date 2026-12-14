# Changelog

## v0.3.0-glvnd — 2026-12-14 (experimental pre-release)

- Native DRM/Vulkan hardware identification replaces the sysfs PCI
  activation gate (absent on this platform device): DRM `amdgpu`
  version + `AMDGPU_INFO_DEV_INFO` (`0x73a0`/`0x2600200`) corroborated
  by native Vulkan (`0x144d`/`0x2600200`); the GPU menu (absent while
  the PCI gate could never pass) is restored with OFF / DIRECT / GLVND
  modes selectable in settings, preferences preserved, no forced
  GLVND. See `docs/ARCHITECTURE.md` and `docs/VALIDATION.md`.
- GLVND vendor runtime (system EGL dispatcher + Mesa vendor bundle)
  staged beside the direct bundle, isolated per process; staging and
  detection scripts updated accordingly, with fixture tests in CI.
- `probeScript` hardened: RADV vendor and device are both blocking
  checks (the vendor grep is no longer non-blocking, and the device
  no longer passes on a marketing name alone).
- RetroArch upstream fix series #20301 (`8f930fe`, `90cc456`,
  `0ab0e97`) validated with the 2026-12-14 nightly (`d691b5b01f28…`):
  DIRECT glcore no longer segfaults and renders content (GPU strings
  still null on that stack); the same nightly has a separate GLVND
  context-selection failure (`gl_sdl`) not present in the Arch/local
  builds. Baseline image still ships stock RetroArch — the fix is
  upstream, not in this image. See `docs/VALIDATION.md`.
- Presentation transparency: measured frame-callback irregularity in
  every backend including software rendering, Vulkan surface
  oversizing (output scale ×3), no `wp_presentation` — fluidity is
  explicitly **not** claimed as validated; audit and roadmap in
  `docs/PRESENTATION-WAYLAND.md`. N64, GLX and DMA-BUF reserves
  unchanged.
- Pacman protections from the experimental tree are documented for
  upstream review separately; no GLVND code is proposed to PR #525
  without the maintainer's agreement. No binaries in this repository
  (CI enforces it); previous releases/tags preserved.

## v0.2.4-zink — 2026-12-12 (experimental pre-release)

- Staging now creates unversioned `libEGL.so`/`libGLESv2.so` links
  inside the Zink bundle (relative, verified), so consumers that
  `dlopen` those names first (glmark2) use the validated Mesa
  27.0.0-devel instead of falling back to the system Mesa.
  Graphics binaries are bit-identical to v0.2.3; no SONAME changes.
- Comparative CPU/GPU benchmarks published (`docs/BENCHMARKS.md`):
  hardware up to ~9× llvmpipe on the terrain scene in the recorded
  protocol (scene-specific, not a general claim).
- vkmark mailbox+SRGB defect documented with validated FIFO/UNORM
  workarounds (`docs/VKMARK-DEFECT.md`); WSI intentionally unchanged.
- OmaLauncher integration updated on public base `f63c5322`
  (PR #525 series), with the alias staging and its GpuTest coverage.
- Validation: post-install replay on the Galaxy S24+ (P7/Z2–Z5
  bit-identical, glmark2 ES2/Desktop/off-screen on Mesa 27 with no
  extra variables, toggle cycle, full Linux-session restart
  persistence). See `docs/VALIDATION.md`.
- CI on the release commit: 4/4 green.

## v0.2.3-zink — 2026-12-12 (experimental pre-release)

- OmaLauncher 1.20.0-based integration: PR2 graphics (RADV ICD +
  opt-in Zink runtime, atomic staging), PR1 Pacman copy fix.
- Hardware validation on Galaxy S24+ (SM-S926B): Vulkan 1.4,
  OpenGL ES 3.2, OpenGL 4.6 Core via EGL/Zink, native Wayland.

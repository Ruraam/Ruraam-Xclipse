# Changelog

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

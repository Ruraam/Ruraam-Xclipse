# Ruraam-Xclipse

![Ruraam-Xclipse — animated project banner](assets/ruraam-xclipse-banner.gif)

English | [Français](README.fr.md)

Hardware-accelerated graphics for Samsung **Xclipse 940** GPUs running a
glibc Linux (Arch Linux ARM64) under PRoot inside the OmaLauncher Android
launcher — without Android root, without Weston, without X11.

This repository publishes the *graphics layer only* of Ruraam-Xclipse
v0.3.0-glvnd (vc66 experimental; upstream proposal: PR #525, draft,
plus the unrelated Pacman fix PR #524): the patches, reconstructible
build/install scripts, per-process
runtime selection, hardware probes and validation evidence summaries needed
to rebuild it. It contains **no binaries** (no `.so`, no APK) and no
personal launcher configuration.

> **Credit where it belongs.** The Xclipse Vulkan driver is the upstream
> port by **JimVulkan** (`radv-xclipse`, MIT). Zink/Kopper and the EGL/GLES
> stack are **Mesa**. The host launcher is **OmaLauncher** by Simon
> Schubert. The original Ruraam-Xclipse patches, staging design, probes
> and validation are by **Ruraam Technologies**. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Confirmed results (hardware-validated)

Validated on a **Samsung Galaxy S24+ (SM-S926B), Exynos 2400 / Xclipse 940
(`0x144d:0x73a0`)**, Arch Linux ARM64 under PRoot, on the signed vc66 build:
hardware activation is identified natively over DRM/Vulkan (not sysfs PCI
files, which this platform device does not expose), and the GPU menu with
OFF / DIRECT / GLVND modes is restored. Development, builds and hardware validation
were performed entirely on the smartphone — no PC was involved:

| API | Reported version | Path |
|---|---|---|
| Vulkan | 1.4 (device `apiVersion 1.4.368`) | RADV-for-Xclipse `cc87fdf` + WSI wl_shm patch → `a38bd547…` |
| OpenGL ES | 3.2 (GLSL ES 3.20) | Zink over the RADV ICD above |
| OpenGL Desktop | 4.6 Core (GLSL 4.60) | Zink, no version override forced |
| EGL | 1.5 | Mesa EGL/Wayland (Kopper) + wl_shm patches |
| Presentation | native Wayland, `wl_shm` transport | OmaLauncher compositor, then replayed 120-frame sequences |
| Runtime modes | OFF / DIRECT / GLVND, per-process | launcher settings; fresh-terminal environments verified per mode |
| GLVND vendor stack | EGL 1.5, `libEGL_mesa` vendor | system dispatcher + bundle vendor manifest (v0.3) |

Offscreen, texture, lifecycle and presentation probes passed with
bit-exact pixel comparisons against independent CPU references. The
deployed libraries were validated, and the launcher's own activation
path was re-validated on hardware on the v0.2.4 build: fresh processes
launched normally (no probe-injected environment) resolve the staged
bundle at the unified staging path, toggling the runtime off removes the
staged tree, toggling it on re-stages it, and the state persists across a
Linux-session restart (see [docs/VALIDATION.md](docs/VALIDATION.md)).

Details and hashes: [docs/VALIDATION.md](docs/VALIDATION.md).

Since v0.2.4 the staged bundle also carries unversioned
`libEGL.so`/`libGLESv2.so` links (relative, inside the bundle), so
consumers that `dlopen` those names first — glmark2 is the proven
example — load the validated Mesa 27.0.0-devel with no extra
variables or workarounds; comparative CPU/GPU benchmarks on complex
scenes are in [docs/BENCHMARKS.md](docs/BENCHMARKS.md) (hardware up to
~9× llvmpipe on the terrain scene at 480×600 — scene-specific, not a
general claim).

## Limitations (stated plainly)

- Wayland transport is **wl_shm only** — no DMA-BUF zero-copy was exercised.
  The compositor does not advertise `zwp_linux_dmabuf_v1`/`wl_drm` in this
  environment, hence the EGL wl_shm patches.
- **Effective resize was not validated** (the compositor kept its initial
  480×997 surface against the probes' 360×640 requests); surface
  destroy/recreate lifecycle was.
- **Presentation fluidity is not fully validated**: measured frame-callback
  cadence is irregular in every backend including software rendering
  (8–14 % of intervals ≥25 ms; Beetle up to 59 ms), the Vulkan surface is
  3× the GL surface, and the compositor exposes no `wp_presentation` —
  see [docs/PRESENTATION-WAYLAND.md](docs/PRESENTATION-WAYLAND.md). Framebuffer
  rendering is verified; smoothness is a separate open workstream.
- Stock RetroArch in the baseline image still segfaults in DIRECT glcore
  (null GPU strings on the non-GLVND EGL stack); the upstream fix series
  (#20301) is validated in the 2026-12-14 nightly — see `docs/VALIDATION.md`.
- `libgallium` requires **GLIBC 2.43** (satisfied, with zero margin, by the
  validated rootfs).
- **No exhaustive conformance claim**: the driver reports
  `conformanceVersion 1.4.5.3`, but this project did not run the CTS; only
  the probes in `tests/` were run.
- **vkmark default fails** on this stack (mailbox + `B8G8R8A8_SRGB`:
  wl_shm buffer rejected, stride = width); `-p fifo` and/or
  `--pixel-format B8G8R8A8_UNORM` work — see [docs/VKMARK-DEFECT.md](docs/VKMARK-DEFECT.md).
- Application compatibility beyond these probes/benchmarks is **to be explored**.
- Hardware validation covers **the tested Xclipse 940 only** (Galaxy S24+
  SM-S926B). No other Xclipse model is claimed compatible — other models
  are untested here; Mali/Adreno paths were not hardware-regressed.

## Repository layout

```
patches/radv/     upstream pin + build notes for JimVulkan/radv-xclipse
patches/wsi/      Vulkan WSI wl_shm fix (against RADV-for-Xclipse)
patches/zink/     EGL Wayland wl_shm + Zink/Kopper fixes (against Mesa)
scripts/build/    reconstructible ARM64 builds (RADV glibc, Mesa Zink, probes)
scripts/install/  hardware detection + isolated runtime staging
runtime/          ICD manifest, per-process env snippet, validated hashes
tests/vulkan/     Vulkan probes (contact → offscreen → Wayland presentation)
tests/gles/       OpenGL ES probes + independent CPU pixel verifiers
tests/opengl/     OpenGL Desktop probes
integration/omalauncher/  upstream integration as proposed in PR #525 (review copy)
docs/             architecture, build, validation, compatibility, integration
LICENSES/         upstream license texts (per-component, not one blanket license)
```

## Quick start

Rebuilding from the pinned upstreams (network needed for the first Meson
configure):

```sh
scripts/build/build-radv-xclipse-glibc.sh   # -> patched RADV .so + SHA256SUMS
scripts/build/build-mesa-zink.sh            # -> isolated Zink/EGL/GLES prefix + SHA256SUMS
scripts/install/stage-runtime.sh <prefix>   # stage runtime/ into a rootfs (opt-in paths only)
scripts/verify-patches.sh                   # patch-apply checks against the pins
scripts/verify-integration-patch.sh         # OmaLauncher patch apply + reverse
scripts/scan-secrets.sh                     # anti-secret scan of tree and history
```

Everything is **per-process and reversible**: drivers are selected by
absolute `VK_DRIVER_FILES` ICD path and `LD_LIBRARY_PATH` for the Zink
runtime only. The system Mesa in `/usr/lib` is never replaced. No Android
root is required; nothing is written to `/vendor`, the kernel or Android's
own GPU stack.

## Documentation

- [Architecture](docs/ARCHITECTURE.md) — how the pieces fit, detection and
  per-process selection, activation/reversal.
- [Build](docs/BUILD.md) — exact upstream pins, Meson options, toolchain
  notes (incl. the GLIBC 2.43 requirement).
- [Validation](docs/VALIDATION.md) — what was run, on what hardware, with
  expected pixel hashes; what CI can and cannot prove.
- [Compatibility](docs/COMPATIBILITY.md) — validated vs upstream-supported
  vs unvalidated GPUs.
- [OmaLauncher integration](docs/INTEGRATION-OMALAUNCHER.md) — the minimal
  graphics-only diff proposed upstream, and what was deliberately excluded.
- [Provenance](docs/PROVENANCE.md) — chain from the frozen v0.2 baseline to
  this repository, contribution inventory.
- [Wayland presentation](docs/PRESENTATION-WAYLAND.md) — pacing audit,
  buffer/scale/damage findings and the presentation workstream roadmap.

Security: see [SECURITY.md](SECURITY.md). Contributing: [CONTRIBUTING.md](CONTRIBUTING.md).

## Status

Public source release, synced from the frozen experimental vc66 baseline
(`ruraam-xclipse-v0.3.0-vc66-exp`, 2026-12-14) on top of the v0.2.4 lineage.
No release binaries are
published from this repository; the maintainer of OmaLauncher remains
responsible for building, signing and distributing any official APK.

Related projects by the same author: [Ruraam/omalauncher](https://github.com/Ruraam/omalauncher)
(fork carrying the proposed upstream branches; PR #524 Pacman fix,
PR #525 Xclipse acceleration draft).

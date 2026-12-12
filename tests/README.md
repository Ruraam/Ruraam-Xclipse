# Validation probes

Hardware probes written for the v0.1 → v0.2 gates. Sources are verbatim
from the frozen baselines (Vulkan: `v0.1.1-vulkan/scripts/p7`, GLES/Desktop:
`v0.2-zink/scripts/zink-probes`), restructured only by directory;
`window.{c,h}` and the generated xdg-shell protocol files were identical
in both probe sets and live once in `common/`. The original one-shot
runner scripts hard-coded private staging paths; use `scripts/build/build-probes.sh`
plus explicit environment instead (below). Diagnostic/pre-fix variants
superseded before the freeze are not included.

| Directory | Contents | Gate |
|---|---|---|
| `vulkan/contact/` | instance/device enumeration only, no submission | B-contact |
| `vulkan/device/` | device properties + AMDGPU ioctl identity, `drm-observer` LD_PRELOAD, `drm-b-sysfs` libdrm check, `gen-features.py` | B-device/B-sysfs |
| `vulkan/offscreen/` | clear/render offscreen + `submit-guard` LD_PRELOAD | B-offscreen |
| `vulkan/triangle/`, `vulkan/texture/` | deterministic triangle / NPOT texture (37×35) renders, caller compares pixels | P7 B-triangle/B-texture |
| `vulkan/wayland/` | single present, 120-frame multiframe, 3-phase lifecycle, `present-shm` | P7 B-wayland |
| `gles/` | `zink-egl-clear` (Z2), triangle/texture (Z3), Wayland present (Z4-A/C2), multiframe (Z4-B1), lifecycle (Z4-B2), config check, libdrm id check | Z2–Z4 |
| `opengl/` | `zink-desktop-final` (offscreen, Z5-A), `zink-desktop-wayland` (presentation, Z5-B) | Z5 |
| `common/` | `window.{c,h}`, `xdg-shell-{client.h,protocol.c}` (wayland-scanner 1.26.0 output, MIT) | shared |

All probes refuse software fallback (llvmpipe/softpipe/swrast in the
renderer string) and, for Zink probes, require `zink` + `radv`/`magellan`
in `GL_RENDERER` before rendering. Exit codes are documented in each
source header (0 = ok, distinct codes per failure stage).

## Building

```sh
scripts/build/build-probes.sh            # -> work/probes/
# needs only cc + EGL/GLES/Vulkan/Wayland headers
```

Vulkan shader sources (`.vert`/`.frag`) are kept next to their probes;
`shaders.inc` (generated SPIR-V arrays) is also checked in so the probes
build without recompiling shaders — regenerate with `glslangValidator`
exactly as in the original `build.sh` scripts if you change a shader.

## Running (manual hardware gate only)

```sh
# Vulkan only (absolute ICD path, per process):
VK_DRIVER_FILES=/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json \
  work/probes/vulkan-triangle pixels.rgba

# Zink runtime (adds the staged prefix + Mesa patch gates):
. runtime/env.sh
VK_DRIVER_FILES=/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json \
  work/probes/zink-egl-texture texture.rgba render.rgba
python3 tests/gles/verify_texture.py render.rgba
```

Expected pixel hashes for the validated runs are in
`vulkan/expected-sha256.txt`, `gles/expected-sha256.txt` and
`opengl/expected-sha256.txt`. The GLES `verify_*.py` scripts are
independent CPU references (also runnable in CI as code, without a GPU).
Wayland probes additionally need a running compositor and
`WAYLAND_DISPLAY`/`XDG_RUNTIME_DIR`; the synthetic sysfs fixture is the
launcher's job (see `docs/ARCHITECTURE.md`).

**Never run these unattended or in CI**: device creation needs the
physical Xclipse 940. The v0.2 discipline was one bounded run per gate
with external timeout and before/after snapshots (`docs/VALIDATION.md`).

Runtime staging (scripts/install/stage-runtime.sh) is covered by
`tests/runtime/staging-alias-test.sh` (temporary rootfs, alias
creation/verification and `--remove`).

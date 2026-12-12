# Mesa EGL Wayland / Zink patches — wl_shm-only compositors

**Applies to:** Mesa @ `f390577db1be8de4f694254f558a8ec6a48ab38e`
(27.0.0-devel), files `src/egl/drivers/dri2/platform_wayland.c` and
`src/gallium/drivers/zink/zink_screen.c`.

## Published patches

| File | Baseline name | SHA-256 | Role |
|---|---|---|---|
| `0001-egl-wayland-wl-shm-render-node-fallback.patch` | same | `bdcec44f…` | Z4-A-FIX step: identity-checked Xclipse render-node fallback (`ruraam_open_wl_shm_render_node`) + `zink_render_rdev` fstat dev_t fallback |
| `0002-wlshmfix-plus-config-fix-functional.patch` | `0005-wlshmfix-plus-config-fix-functional.patch` | `7d4b9e1b4267783c13b82f29139b694ce3db70584a25c51da71820c74e68431f` | **The v0.2 functional runtime**: 0001 **plus** Z4-CONFIG-FIX (bind `wl_shm` on the DRM display queue and register the formats really announced by the compositor) |
| `history/0003…`, `0004…`, `0005…` | baseline `0002/0003/0004` | see `docs/PROVENANCE.md` | Log-only diagnostic instrumentation (DIAG/DIAG2/DIAG4). **Not** shipped in the runtime; kept for auditability |

**Apply `0002` alone to a pristine tree for the v0.2 runtime.** It is
cumulative (it contains 0001's changes); applying 0001 *and* 0002 fails.
Apply `0001` alone only to reproduce the intermediate Z4-A-FIX milestone.

## Behaviour and gating

Both functional patches are **inert by default**. The render-node fallback
and the `wl_shm` format registration require all of:

```
RURAAM_EGL_WAYLAND_SHM_FIX=1
MESA_LOADER_DRIVER_OVERRIDE=zink
RURAAM_EGL_RENDER_NODE=/dev/dri/renderD128     (render-node fallback only)
```

Identity is re-verified against the hardware before any fd is returned:
DRM version name `amdgpu`, render-node char device, AMDGPU device-id
`0x73a0` via ioctl, and the synthetic-fixture uevent
`OF_COMPATIBLE_0=samsung,xclipse-940`. Any failure closes the fd and
restores strict upstream behaviour. No Wayland protocol is faked and no
format is invented: only real `wl_shm.format` events are registered, and
the DMA-BUF/`wl_drm` paths keep priority when advertised.

Diagnosis trail (why both fixes are needed): with only 0001, EGL
initialised but registered **zero** window configs — the listener on the
DRM queue never bound `wl_shm`, so the formats bitmap stayed empty and
`_eglValidateConfig` rejected every config (372 rejections observed).
0002's registration yields the 24 ARGB8888 window configs and the first
native presentation (480×997), then the 120-frame and lifecycle sequences.

The `zink_render_rdev` hunk is a narrow fallback: when libdrm's sysfs PCI
parsing fails (PRoot synthetic sysfs), the opened render node's own
`dev_t` (226:128) is used — the same identity RADV reports through
`VK_EXT_physical_device_drm`. Removing the hunk restores upstream
behaviour exactly.

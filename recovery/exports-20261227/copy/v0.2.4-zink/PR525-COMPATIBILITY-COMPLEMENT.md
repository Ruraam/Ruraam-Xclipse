# PR #525 complement — staging aliases for `dlopen("libEGL.so")` consumers (v0.2.4)

Status: ready to paste as a PR comment / follow-up commit description.
The change itself is commit `3b54dbac` on local branch
`v024-zink-aliases` (based on this PR's `pr2-xclipse-gpu` tip), prepared
but **not pushed** — please treat this as a proposed addition to #525.

## Problem found with external benchmarks

glmark2 (ES2 and Desktop, Wayland) loaded the *system* Mesa 26.3.1
(llvmpipe by default, or system Zink/RADV with `GALLIUM_DRIVER=zink`)
instead of the validated Mesa 27.0.0-devel bundle, even though
`eglinfo` in the same launcher environment correctly reports the
bundle. Root cause is in glmark2's loader
(`src/gl-state-egl.cpp`, `src/shared-library.cpp`):

```cpp
egl_lib_.open_from_alternatives({ "libEGL.so", "libEGL.so.1" });
// and for GLESv2: { "libGLESv2.so", "libGLESv2.so.2" }
```

The first successful `dlopen` wins. Our staged bundle only ships the
versioned names (`libEGL.so.1`, `libGLESv2.so.2`), so `dlopen("libEGL.so")`
falls through to `/usr/lib/libEGL.so` (system GLVND → Mesa 26.3.1) and
the second alternative is never tried. Any consumer with the same
"unversioned name first" pattern behaves the same way.

## Change

The atomic staging now also creates, inside the bundle only:

```
libEGL.so    -> libEGL.so.1
libGLESv2.so -> libGLESv2.so.2
```

(relative symlinks, targets verified to stay inside the bundle;
`zinkStaged()` requires them, so an incomplete or tampered bundle is
re-staged or refused; disabling removes them with the bundle).
No SONAME or binary changes. `libgbm.so` is deliberately **not**
aliased: no tested consumer asks for the unversioned name
(`LD_DEBUG` shows only `libgbm.so.1` via DT_NEEDED).

## Validation on hardware (Galaxy S24+ / Xclipse 940)

- With the aliases staged by the setting toggle, glmark2 ES2 Wayland,
  Desktop Wayland and off-screen runs report
  `zink Vulkan 1.4 (RADV MAGELLAN CARL)`, Mesa 27.0.0-devel, with
  **no extra environment variables** and no temporary prefixes.
  `LD_DEBUG=libs` confirms the bundle's `libEGL.so` (alias) and
  `libgallium-27.0.0-devel.so` are loaded.
- Scene presentation was visually confirmed on device (texture scene).
- Complex-scene medians (480×600, ×3): terrain 90 vs 10 FPS (CPU),
  refract 98 vs 17, shadow 204 vs 121, shading 224 vs 155;
  build/texture remain faster on llvmpipe at this size — see the
  full table in the v0.2.4 validation report.
- P7/Z2–Z5 replays remain bit-identical; toggle off→on re-stages
  the bundle including the aliases; state persists across a full
  Linux-session restart.

## Known unrelated defect (documented, not fixed here)

vkmark 2025.01 with its defaults (mailbox + best format =
`B8G8R8A8_SRGB`) fails on this stack:
`invalid buffer 800x600 stride 800 offset 0` from the compositor,
then `ErrorOutOfDateKHR`. Separately switching either variable
(`-p fifo`, or `--pixel-format B8G8R8A8_UNORM`) works; the cube scene
was visually confirmed. This looks like an upstream RADV WSI wl_shm
stride issue for the SRGB×mailbox combination and is left untouched
in v0.2.4, as a candidate for an upstream Mesa report.

## Tests

GpuTest 21 (3 new alias tests: bare-name inventory, in-bundle
resolution, escape/dangling/regular-file rejection), ShellTest,
CommentPolicyTest, HardcodedTextTest — 28/28 pass on the prepared
branch; combined with PR #524's branch the targeted set was 39/39
on the current base.

# Vkmark defect — mailbox + SRGB format (documented, WSI untouched)

Reproduced on the validated device (Galaxy S24+ / Xclipse 940,
vkmark 2025.01, Dec 2026). This is an upstream RADV WSI wl_shm
interaction; v0.2.4 deliberately does **not** modify the WSI code.

## Symptom (default invocation)

```
$ vkmark -b clear:duration=2
[destroyed object]: error 1: invalid buffer 800x600 stride 800 offset 0
 Failed with exception: vk::Device::acquireNextImageKHR: ErrorOutOfDateKHR
                                   vkmark Score: 0
```

## Variable separation (executed matrix, scene `clear`, 800×600)

| Run | Present mode | Pixel format | Result |
|---|---|---|---|
| default | mailbox | best = `B8G8R8A8_SRGB` (vkmark debug) | **FAIL** above |
| FIFO only | fifo | best | OK, 56 FPS |
| Unorm only | mailbox | `B8G8R8A8_UNORM` | OK, 606 FPS |
| FIFO + Unorm | fifo | `B8G8R8A8_UNORM` | OK, 58 FPS |
| FIFO + Unorm, 480×600 | fifo | `B8G8R8A8_UNORM` | OK, 57 FPS |

Each variable alone unblocks it; size does not matter. The error is
the compositor rejecting the wl_shm buffer: under mailbox+SRGB the
stride handed over is the width (800) instead of width×4. Candidate
for an upstream Mesa/RADV report; the validated workarounds are:

```sh
vkmark -p fifo
vkmark --pixel-format B8G8R8A8_UNORM
vkmark -p fifo --pixel-format B8G8R8A8_UNORM -b cube:duration=8   # cube visually confirmed
```

Notes: this vkmark build has no "horse" scene (vertex, texture,
shading, effect2d, desktop, cube, clear) — the cube scene served as
the visual proof. Full logs were kept with the v0.2.4 validation
evidence (outside this repository's binary-free scope: extracted
FPS/error lines only, see `benchmarks/raw/`).

# Wayland presentation — audit and open workstream

Status: **audit only** (2026-12-14, vc66). No compositor change is made
by v0.3.0-glvnd; this document records what was measured and where the
future work lies so fluidity is never overstated.

## Measured cadence (wl_callback timestamps, client side)

| Run | Mean | Median | p95 | ≥25 ms | Max |
|---|---|---|---|---|---|
| Nestopia, Vulkan RADV | 17,79 ms | 17 | 33 | 9,6 % | 50 |
| Nestopia, llvmpipe (OFF) | 17,38 ms | 17 | 25 | 8,1 % | 42 |
| Nestopia, Zink GLVND | 18,00 ms | 17 | 25 | 13,6 % | 50 |
| Beetle PSX HW, Vulkan | 17,86 ms | 17 | 33 | 14,4 % | 59 |

RetroArch's FPS counter counts produced frames, not presented ones.
The irregularity is present with software rendering at identical
content/window, which places a common component in the compositor's
wl_shm presentation path rather than in RADV/Zink alone.

## Presentation chain in the launcher compositor

Client commit → deferred CPU copy (`storeCopy`, protocol damage rects)
into a compositor-owned pixel store → client buffer released
immediately → Choreographer tick (12,5 ms minimum interval throttle,
request coalescing) → partial repaint of the Android window by dirty
rect (per-buffer canary tracking) → `unlockAndPost` → frame callbacks
flushed with the vsync timestamp.

Consequences demonstrated by the audit and the measurements:

- No presentation backpressure: the client buffer is released after
  the CPU copy, so commits between ticks overwrite the store before
  presentation (frame skipping under load).
- Vulkan buffers are 3× the logical surface (output scale ×3 from
  display density, honoured via `buffer_scale`): 2655×2016 w copies
  vs 885×672 for GL — three CPU passes per frame (WSI→shm, store copy,
  scaled blit).
- Partial damage is implemented end-to-end but coalesced to one
  bounding box per store, and Mesa clients typically damage the whole
  frame, so savings are limited for games.
- No `wp_presentation`, `wp_viewporter` or fractional-scale protocol:
  clients receive no presented/discarded feedback and cannot learn
  true presentation times.
- Subsurface sync mode is currently ignored (position is applied on
  parent commit), so layer tearing between parent/sub-content is
  possible in principle.

## `wp_presentation` feasibility

The compositor is a hand-written protocol implementation; adding
`wp_presentation` follows the existing resource patterns. The clock
domain (monotonic) already matches the timestamps used for
`wl_callback.done`. The design work is bookkeeping: retain the
presented buffer's identity past its copy, emit `presented` at the
post vsync, and `discarded` for frames overwritten before
presentation. `unlockAndPost` alone is not proof of physical
presentation; feedback timestamps must come from the compositor's
presentation point.

## Planned order of work (experimental branch, gated)

1. Presentation instrumentation (presented/discarded counters) with
   no behaviour change; re-measure the table above.
2. `wp_presentation` with reliable timestamps.
3. Buffer backpressure (release after presentation, or double store).
4. wl_shm copy reduction (direct blit from pool, disjoint damage).
5. Scaling/viewporter conformance work (no arbitrary surface caps:
   `buffer_scale` is client state; levers are the advertised output
   scale and the viewporter/fractional-scale protocols).
6. Damage optimisation measured per client.

Non-regression gates for every step: Xclipse identity/modes/probes
as in `docs/VALIDATION.md`, Mali/Adreno selection and scripts
unchanged (unit-tested), pacing metrics not worse than the table
above, full unit suites and lint green.

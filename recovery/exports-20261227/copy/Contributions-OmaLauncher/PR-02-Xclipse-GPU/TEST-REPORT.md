# Test report — PR 2 (Xclipse GPU acceleration)

## Unit tests (branch alone, prepared on current `main`)

```
./gradlew :app:testFossDebugUnitTest \
  --tests 'dev.omalauncher.linux.GpuTest' \
  --tests 'dev.omalauncher.linux.ShellTest' \
  --tests '*CommentPolicyTest*' --tests '*HardcodedTextTest*'

dev.omalauncher.linux.GpuTest        18 tests  PASS
dev.omalauncher.linux.ShellTest       1 test   PASS
dev.omalauncher.CommentPolicyTest     5 tests  PASS
dev.omalauncher.ui.HardcodedTextTest  1 test   PASS
Total: 25/25 PASS, BUILD SUCCESSFUL
```

Combined with the independent Pacman PR (both commits cherry-picked,
no conflicts): **30/30 PASS** including `SystemUpdatesTest` and
`PacmanDbTest`.

## Hardware validation (v1.20.0-based build, Galaxy S24+ / SM-S926B)

Device: Samsung Galaxy S24+, Exynos 2400, Xclipse 940 (`0x144d:0x73a0`),
Arch Linux ARM glibc guest under PRoot, no Android root.

- Normal launch (no manual environment): `ldd` resolves the staged
  bundle EGL/GLES/GBM + system `libSPIRV-Tools.so`; `eglinfo` on
  surfaceless, Wayland and GBM platforms reports renderer
  `zink Vulkan 1.4 (AMD Radeon Graphics (RADV MAGELLAN CARL) (MESA_RADV))`,
  version `Mesa 27.0.0-devel (git-f390577db1)`; `LD_DEBUG` confirms the
  staged `gbm/dri_gbm.so` is the loaded GBM backend. `vulkaninfo`
  reports RADV MAGELLAN CARL, API 1.4.368.
- Vulkan probe suite (P7): offscreen clear pixels `458a58b5…`;
  Wayland 1-frame render=presented `b2745a98…`; lifecycle
  `success=1`. The 120-frame multiframe probe exits 1 on a
  pre-existing internal probe assertion (2/4) while all 120 frames
  are bit-identical (`mismatch=0`) — unchanged across replays and
  builds; see `KNOWN-LIMITATIONS.md`.
- Zink probe suite (Z2–Z5, deployed runtime): clear `458a58b5…`,
  triangle `fe9c0b09…`, texture `a4f8042f…`, present render
  `b1081783…`; 10/10 and 120/120 multiframe frames bit-identical to
  the recorded baselines; frame callbacks and wl_buffer releases at
  the wire (120/120 in the 120-frame run); renderer contains
  zink/RADV/MAGELLAN in every context (fallback checks = 0);
  zero `VK_ERROR_DEVICE_LOST` in all runs.
- Replays on the final integrated build (after installation over the
  previous version) reproduced every hash above bit-for-bit.
- Negative test: with an empty environment the system Mesa is used
  (`llvmpipe`, Mesa 26.3.1) and Vulkan still enumerates RADV through
  the system ICD path; disabling the toggle removes the staged bundle.
- Toggle off→on and Linux-session restart persistence were exercised
  on device by the device owner (293-package Pacman state and staged
  bundle survived; new processes re-inherited the Zink environment).

Full anonymized evidence: `evidence/hardware-summary.txt`.

## Not run

- No other Xclipse GPU, and no Mali/Adreno hardware re-validation
  (their code paths are untouched by this patch).
- No CTS conformance suite; no GLX (disabled in the validated Mesa
  build); DMA-BUF zero-copy not exercised (wl_shm only); effective
  resize not confirmed (see limitations).
- Full upstream CI (all unit tests + lint) was not run for this
  export; only the audited targeted classes above. The maintainer's
  CI remains the full gate.

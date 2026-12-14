# Validation

What was actually run, on what hardware, and what it does (and does not)
prove. Raw frame dumps (hundreds of `.rgba` files, absolute private paths,
run directories) are **not** published; this page carries the anonymised
summary with the expected SHA-256 of every compared pixel buffer
(mirrored in `tests/*/expected-sha256.txt`).

## Baseline integrity (source of this extraction)

Extracted from the frozen baseline `ruraam-xclipse-v0.2.4-zink` (OmaLauncher
1.20.0-based, alias staging included). Before extraction its manifest was
verified read-only, and its reconstruction archive was test-restored
(extract → full manifest check → `verify-baseline.sh` PASS, including
bundle+patch reconstruction):

```
sha256sum -c SHA256SUMS.sha256   → SHA256SUMS.sha256: OK
sha256sum -c SHA256SUMS          → 1722/1722 OK
./scripts/verify-baseline.sh     → manifest OK · pins OK · bundles OK · reconstruction OK · secrets clean · PASS
```

The baseline and `verify-baseline.sh` are external to this repository; the
log above is the extraction-time proof, not a command a public reader can
replay. The published `scripts/verify-patches.sh` replays the patch-level
checks against the public pins.

Pins: RADV `cc87fdf`/tree `ad21588d`, stripped driver `a38bd547…`;
Mesa `f390577d`; OmaLauncher integration validated on the v1.20.0 tag
(`1d026c7d…`) and rebased onto public upstream `main` `f63c5322…` for
PR #525 (the only upstream commits since the tag touch `halloffame.txt`
and a localization file set, neither overlapping this diff); APK signed
`0747fa5f…` / unsigned `7ee3c5d4…`, versionCode 61 (zip content identical
outside the v2 signing block). Full chain in `docs/PROVENANCE.md`.

## v0.2.4 update — alias staging, glmark2, benchmarks (2026-12-12)

The staged bundle now also contains relative links
`libEGL.so → libEGL.so.1` and `libGLESv2.so → libGLESv2.so.2` (created
at staging time, verified to stay inside the bundle; `zinkStaged()`
requires them). This fixes consumers that `dlopen` the unversioned
names first — glmark2 tried `libEGL.so` before `libEGL.so.1` and fell
back to the system Mesa 26.3.1 (llvmpipe, or system Zink with
`GALLIUM_DRIVER=zink`). After the fix, on this build:

- glmark2 ES2 Wayland, Desktop Wayland and off-screen runs report
  Mesa 27.0.0-devel / Zink RADV **with no extra variables**;
  `LD_DEBUG=libs` confirms the bundle alias and gallium-27 load first.
- Presentation was visually confirmed on device (texture scene, and
  the complex benchmark scenes below).
- Alias staging is automatic after install and after a Settings toggle
  off→on cycle (bundle recreated, links present, hashes pinned), and
  persists across a full Linux-session restart (pre/post-restart logs
  in the v0.2.4 baseline evidence).
- Comparative CPU/GPU benchmarks (480×600, ×3 medians) and the vkmark
  mailbox/SRGB defect are documented in `docs/BENCHMARKS.md` and
  `docs/VKMARK-DEFECT.md`. No graphics binary changed in v0.2.4.

## Hardware validation summary (SM-S926B, Xclipse 940)

Post-installation replay of the deployed runtime (signature-installed
APK, runtime staged by the APK alone, probes recompiled against the
deployed bundle and run with their own `LD_LIBRARY_PATH`):

| Gate | Probe | Result | Key expected hash(es) |
|---|---|---|---|
| P7 replay (Zink off) | Vulkan offscreen / triangle / texture / Wayland present+multiframe+lifecycle | PASS, hashes identical to pre-install P7 | offscreen `458a58b5…`, Wayland `b2745a98…` |
| Z2 | ES surfaceless clear | PASS | `458a58b5…` (same clear colour) |
| Z3-A/B | ES triangle, NPOT texture | PASS | triangle `fe9c0b09…`, render `5a565756…`, texture `a4f8042f…` |
| Z4 | ES Wayland present 480×997, 120 frames @~25.8 fps, 3-phase lifecycle | PASS | frame-000 `b1081783…`, PNG `ab381db9…` |
| Z5-A | Desktop GL offscreen | PASS | render `5a565756…` (bit-identical to Vulkan/GLES) |
| Z5-B/C | Desktop GL Wayland present, 10 frames | PASS | frame-000 `b1081783…` |
| Reversibility | toggle off → runtime removed, fresh Vulkan OK; toggle on → re-stage bit-identical, Z2 re-PASS | PASS | — |

Everywhere: renderer reported
`zink Vulkan 1.4(AMD Radeon Graphics (RADV MAGELLAN CARL) (MESA_RADV))`,
no software fallback, no `DEVICE_LOST`. Reported versions: Vulkan device
`apiVersion 1.4.368` (`conformanceVersion 1.4.5.3` as reported by the
driver), OpenGL ES 3.2, OpenGL 4.6 Core / GLSL 4.60, EGL 1.5.

**Scope and toggle re-validation:** the replay above proves the deployed
libraries render correctly. The activation path flagged by the
pre-publication audit (staging directory ≠ exported environment) was
corrected in v0.2.2 (single canonical staging path) and re-validated on
hardware with the v0.2.3 build through the launcher's normal mechanism:
fresh processes resolve the staged bundle with no probe-injected
`LD_LIBRARY_PATH` (`LD_DEBUG=libs` confirms the staged GBM backend),
the Settings toggle off→on removes and re-stages the bundle, and the
staged state persists across a Linux-session restart. Mali/Adreno
non-regression on hardware remains open (below).

Pixel verifiers are independent CPU references (`tests/gles/verify_*.py`):
triangle coverage at pixel centres, the deterministic 37×35 texture
pattern, and texel-offset multiframe expectations — not screenshots
compared by eye.

## Honest limitations (carried over unchanged)

- Transport is `wl_shm` without DMA-BUF zero-copy.
- Effective resize not validated (compositor kept 480×997 vs requested
  360×640); destroy/recreate lifecycle was validated.
- Gate B1 frame-callback non-delivery: isolated anomaly, not reproduced,
  no definitive conclusion.
- No exhaustive conformance: no CTS run; API coverage is exactly the
  probes above.
- `libgallium`/`libEGL` need GLIBC 2.43 (zero margin in the validated
  rootfs) and link `libSPIRV-Tools.so`, `libdrm.so.2` and
  `libwayland-client.so.0` from the rootfs; the staging script and the
  launcher preflight check them explicitly, plus the RADV driver's own ELF
  dependencies.
- Only the tested Xclipse 940 is hardware-validated; Mali/Adreno were
  only statically checked for precedence.

## What CI can and cannot prove

CI (`.github/workflows/ci.yml`, ARM64):

- ✅ shell syntax (`sh -n`), Python compilation of the verifiers, secret scan
  of the working tree **and** reachable Git history
- ✅ patches apply (and reverse) against the pinned upstream files
  (`scripts/verify-patches.sh`, blobless sparse extraction)
- ✅ OmaLauncher integration patch applies and reverses on public commit
  `f63c5322` (`scripts/verify-integration-patch.sh`)
- ✅ probes compile (`scripts/build/build-probes.sh` in the compile job)
- ✅ CPU self-tests of the pixel verifiers' reference generators, with
  expected SHA-256 **and** negative cases: `tests/gles/selftest.py` corrupts
  one buffer per verifier and requires a non-zero exit

CI does **not** compile the Android app, run Gradle unit tests, rebuild
RADV/Mesa, or execute any GPU probe. Those are separate gates:

| Gate | Where it runs | Status after this correction |
|---|---|---|
| Targeted `./gradlew :app:testFossDebugUnitTest` on the integration patch | developer machine with JDK + Android SDK | **DONE** — GpuTest/ShellTest/HardcodedText/Shell + Pacman classes, combined 39/39 PASS on `f63c5322`; full suite not run |
| Toggle Zink on/off through the normal launcher | physical Xclipse 940 | **DONE** (v0.2.2 fix, re-validated on v0.2.3) |
| Deployed libraries (Z2–Z5) | physical Xclipse 940 | previously PASS; unchanged binaries |
| Mali/Adreno non-regression | physical devices | **to run** |
| Rebuild from public scripts | independent builder | **to run** |

CI cannot run: any probe execution. Vulkan/EGL device creation needs the
physical Xclipse 940, the synthetic sysfs fixture and the host compositor.
Those remain manual gates, exactly as in v0.2 (one bounded run per gate,
external timeout, before/after snapshots). Plan any hardware run
accordingly; never run GPU probes unattended in CI.

## Phase-1 checks performed for this repository

Run locally at preparation time (results in the Phase-1 report delivered
with the working copy, not committed as raw logs here):

- baseline manifest/pins/bundles: PASS (above)
- `git apply --check` + apply + reverse-check of every published
  functional patch on pristine pinned files: PASS
  (the superseded WSI "original" patch is corrupt — hunk recount —
  and is therefore **not** published; only `recount-fixed` is)
- OmaLauncher integration patch apply + reverse on public base
  `f63c5322`: PASS (`scripts/verify-integration-patch.sh`, re-run at publication),
  plus the PR #525 branch diff itself generated from that base
- secret scan over the new tree and history: clean (see `docs/PROVENANCE.md`)
- CPU reference self-tests, including corrupted-buffer negative cases:
  PASS (`tests/gles/selftest.py`)

## v0.3.0-glvnd (vc66) hardware validation — summary

Validated on Galaxy S24+ SM-S926B with the signed vc66 build:
native DRM/Vulkan identity (`hardware-identity=true` after a real
process restart), GPU menu restored with OFF/DIRECT/GLVND selectable
in settings, synthetic sysfs prepared automatically, hardened
`probeScript` (vendor and device both blocking) green, Mesa 27 Zink
in DIRECT and GLVND modes, per-mode environments captured in fresh
terminals, 423 pacman packages preserved at every transition.

Presentation fluidity is **not** fully validated: measured
`wl_callback` intervals are irregular in every backend including
software rendering (8–14 % ≥25 ms; Beetle max 59 ms), the Vulkan
surface is 3× the GL surface (output scale), and the compositor
exposes no `wp_presentation` — see `docs/PRESENTATION-WAYLAND.md`.
Framebuffers are verified (P7/Z2–Z5, RA, Qt, glmark2); smoothness is a
separate, open workstream. RetroArch nightly `d691b5b01f28…`
(fix series #20301): DIRECT glcore no longer segfaults and renders
Nestopia correctly (GPU strings still `(null)` on that stack);
the same nightly fails GLVND context selection (`gl_sdl`) where the
Arch/local builds pass — tracked separately from the fix.

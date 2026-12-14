# Provenance — from frozen baseline v0.2.4 to this repository

## Source baseline (verified intact before extraction)

Frozen experimental baseline **`ruraam-xclipse-v0.2.4-zink` (which itself builds on the preserved v0.2.3 baseline)** (2026-12-12,
OmaLauncher 1.20.0-based), verified read-only at extraction time and
test-restored from its reconstruction archive:

```
sha256sum -c SHA256SUMS.sha256  → OK
sha256sum -c SHA256SUMS         → 1712/1712 OK
scripts/verify-baseline.sh      → PASS (manifest, pins, bundle clones+fsck, reconstruction, secret scan)
```

The baseline, the installed APK and the active rootfs were **not**
modified by this extraction. The baseline and its verifier are external to
this repository; the log is provenance evidence, not a publicly replayable
command. `scripts/verify-patches.sh` replays the patch-level checks against
the public pins.

## Integrity manifests

The hashes in this file are the **validated v0.2.3 hardware references**
(the graphics libraries are bit-identical across v0.2.0–v0.2.4).
They are not compiled into the Android app as the only accepted build.
`scripts/build/build-radv-xclipse-glibc.sh` and
`scripts/build/build-mesa-zink.sh` write `SHA256SUMS` for each build;
`stage-runtime.sh` verifies against those manifests, and the app reads the
RADV hash from the APK asset `assets/xclipse/SHA256SUMS` (trusted through
the APK signature). A maintainer rebuild therefore regenerates the manifest
instead of editing Kotlin constants. The old hashes remain available in
`runtime/validated-artifacts.sha256` for comparison with the validated
material. (The Zink bundle hashes are additionally pinned in
`GpuDrivers.kt` by design; a rebuild must update them deliberately.)

## Pinned chain

| Layer | Pin |
|---|---|
| RADV-for-Xclipse (`JimVulkan/radv-xclipse`) | commit `cc87fdf71267dd0acc3b470920a6566a1a46f0be`, tree `ad21588d652d3c6a7962bc7b7097f7f5d6eda9fe`; stripped patched driver SHA-256 `a38bd547…` |
| Mesa (Zink/Kopper/EGL) | `f390577db1be8de4f694254f558a8ec6a48ab38e` (27.0.0-devel); functional patch SHA-256 `7d4b9e1b…` (repository file `patches/zink/0002-…`) |
| WSI wl_shm patch (against RADV tree) | recount-fixed SHA-256 `561da398…` |
| OmaLauncher upstream PR #525 (draft) | branch `pr2-xclipse-gpu` on public base `f63c53227095b58a3174246a8a152aa3c92a61ed` (validated on the `1d026c7d` v1.20.0-tag build; the diff was regenerated on this base). Historical experimental fork branch `integration/v0.2-zink` @ `9cfd4ea` (base `f0156cc` v0.1.1) superseded |
| Device | Galaxy S24+ SM-S926B, Exynos 2400, Xclipse 940 `0x144d:0x73a0` |

## Contribution inventory (who wrote what)

**Upstream, not ours**

- RADV Xclipse port, its glibc/Android/Wayland build variants — JimVulkan
  (`radv-xclipse` @ `cc87fdf`, MIT + Mesa notices).
- Mesa, Zink, Kopper, EGL/Wayland upstream code — Mesa project @ `f390577d`.
- OmaLauncher host application and its Mali/Adreno GPU paths — Simon
  Schubert (@ `f63c5322` public base for the integration diff, PR #525);
  PR #524 (Pacman copy fix) is a separate, independent proposal.
- Wayland/xdg-shell generated protocol files in `tests/common/` —
  `wayland-scanner` output (MIT, notices in-file).

**Ours (this project, MIT per `LICENSE`)**

- `patches/wsi/0001-…recount-fixed.patch` — skip dma-buf implicit-sync
  semaphore for CPU/`wl_shm` swapchains (1 file, 8 lines).
- `patches/zink/0001-…` (Z4-A-FIX: identity-checked render-node fallback +
  `zink_render_rdev` dev_t fallback) and `0002-…functional` (cumulative:
  0001 + wl_shm format registration on the DRM queue = the v0.2 runtime).
- Diagnostic-only patch history `patches/zink/history/0003–0005` —
  log-only instrumentation used to reach Z4-CONFIG-FIX; **not** part of
  the shipped runtime, kept for auditability.
- Cleaned, parameterised `scripts/build/` + `scripts/install/` (the v0.2
  build scripts hard-coded a private workspace path and toolchain shims;
  the public versions keep the exact Meson options and remove that).
- Probe sources in `tests/` (written for the v0.1→v0.2 gates; sources are
  verbatim from the baselines, runners were rewritten generically) and
  the independent CPU pixel verifiers.
- `runtime/` configuration and `integration/omalauncher/` minimal diff
  (the exact PR #525 diff, text-only).
- Documentation, including this file.

**Explicitly excluded from this repository**

- All binaries: RADV/Zink `.so` files, APKs (signed/unsigned), probe
  executables, `.spv` objects, Meson subproject downloads, the 223 MB Git
  bundles and full Mesa/RADV source trees (rebuild from the pins instead).
- The corrupt pre-recount version of the WSI patch (fails `git apply`).
  Note: the experimental OmaLauncher branch still carries that original
  as an APK asset; the integration patch prepared here intentionally
  substitutes the recount-fixed content (flagged in
  `docs/INTEGRATION-OMALAUNCHER.md`).
- Diagnostic/pre-fix probe variants superseded before v0.2 freeze
  (e.g. pre-`RESOLVE`-fix desktop probes, DIAG* variants) — superseded
  canonical sources are kept.
- Raw hardware evidence trees (~534 MB of `.rgba` frames and logs with
  absolute private paths): replaced by anonymised expected hashes in
  `tests/*/expected-sha256.txt` and `docs/VALIDATION.md`.
- Personal material: theme (`Android Time`), home layout, widgets,
  `local.properties`, keystores/signing material, shell/AI histories,
  caches, `/root/…` staging paths (ICD templates were sanitised to the
  installed `/usr/local/…` layout).

## Licence audit summary

Per-component (full matrix rationale in the baseline audit, summarised in
`THIRD_PARTY_NOTICES.md`): Mesa/RADV/Zink — MIT with per-file exceptions
(texts in `LICENSES/`); OmaLauncher — MIT with third-party exclusions;
Wayland generated code — MIT; libSPIRV-Tools (system runtime dependency of
libgallium) — Apache-2.0. No Samsung proprietary blob is included or
needed. Binary redistribution, if ever done by a maintainer, must ship
the corresponding sources + notices (checklist in
`THIRD_PARTY_NOTICES.md`). This is a technical summary, not legal advice.

## Security scan at preparation time

`scripts/scan-secrets.sh` over the assembled tree: clean (no keystore /
private-key / token-shaped hits; no personal absolute paths in authored
files). Git history of this new repository starts at extraction — no
baseline history was imported.

## v0.3.0-glvnd experimental chain

The v0.3 graphics layer derives from the local experimental branch
(`integration/v0.3-glvnd-exp`, not pushed): GLVND runtime
(`f450e379`), hardware diagnostic series (`89decf01`, `1fbae767`) and
native-identity activation (`780ba030`), on top of the v0.1.0/v0.2.4
lineage above. RADV (`cc87fdf` + WSI patch, `a38bd547…`) and Mesa
27.0.0-devel (`f390577db1…`) pins are unchanged; GLVND bundle pins are
in `runtime/validated-artifacts.sha256`. The RetroArch upstream fix
series for the DIRECT glcore crash (PR #20301 `8f930fe`, `90cc456`,
`0ab0e97`) is **not** in the baseline image (stock Arch RetroArch
1.22.2-6); it was validated with the 2026-12-14 nightly
(`d691b5b01f28…`) — see `docs/VALIDATION.md`.

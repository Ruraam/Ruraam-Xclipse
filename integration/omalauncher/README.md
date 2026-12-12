# OmaLauncher integration (proposed upstream diff)

Prepared for a future contribution to upstream OmaLauncher
(https://github.com/SimonSchubert/omalauncher). This directory is a
**review copy**, not a fork to submit blindly: the maintainer decides
what lands, builds, signs and distributes any official APK.

- `omalauncher-xclipse-graphics.patch` — minimal graphics-only diff,
  public upstream base `f63c53227095b58a3174246a8a152aa3c92a61ed` →
  experimental integration revision, text files only (binary `.so` assets
  excluded; see `docs/INTEGRATION-OMALAUNCHER.md`).
- `files/` — the same changed files at the experimental revision
  (`Gpu.kt`, `GpuDrivers.kt`, `Proot.kt`, `Shell.kt`, `Runtime.kt`,
  `LinuxScreen.kt`, `strings_linux.xml`, tests, asset metadata), laid out
  at their in-tree paths.
- `EXCLUDED.md` — upstream→experimental changes deliberately left out of
  the proposal (personal/experimental identity, versioning, and the
  ghostty/proot packaging checks from the v0.1.1 build fix).

The diff covers: Xclipse 940 detection (with Mali/Adreno precedence
preserved), RADV ICD deployment and per-process selection, synthetic-sysfs
fixture lifecycle, isolated opt-in Zink runtime staging and toggle,
Linux-settings UI strings, and non-regression unit tests
(`GpuTest`/`ShellTest`). Before opening the PR, work through the
checklist in `docs/INTEGRATION-OMALAUNCHER.md` (Gradle tests, binary
provenance/manifest, maintainer device matrix).

# Contributing

Contributions are welcome, with the same discipline that produced v0.2:

1. **Pin everything.** Any upstream change must name the exact commit it
   applies to. Patches that do not apply cleanly to their pinned upstream
   (check with `scripts/verify-patches.sh`) will not be merged.
2. **Keep attribution straight.** Do not present upstream Mesa/RADV/Zink/
   OmaLauncher work as new. New code in this repo goes under `LICENSE`
   (MIT); patches against upstream keep the upstream file licenses and
   must state their purpose in the patch/commit message.
3. **Per-process and reversible.** New runtime behaviour must be opt-in,
   selectable per process, and removable without touching the system Mesa
   or the Android installation.
4. **No binaries.** Do not commit `.so`, APKs, rootfs pieces, shader caches
   or evidence dumps (raw `.rgba` frame sequences). Small expected hashes
   in `tests/*/expected-sha256.txt` are fine.
5. **No secrets, no personal paths.** Run `scripts/scan-secrets.sh`; use
   environment variables instead of hard-coded home directories.
6. **Hardware gates.** GPU probes must refuse software fallback
   (llvmpipe/softpipe/swrast) rather than silently pass, and must be
   runnable under an explicit timeout with a clean environment.

## Building and checking locally

```sh
scripts/verify-patches.sh    # upstream patch-apply checks (needs network once)
scripts/scan-secrets.sh      # anti-secret scan
sh -n scripts/build/*.sh scripts/install/*.sh
python3 -m py_compile tests/gles/verify_*.py
```

CI (`.github/workflows/ci.yml`) runs the static, patch-apply and
probe-compile jobs on ARM64 runners. Tests that need a physical Xclipse
940 cannot run in CI — see `docs/VALIDATION.md` for the split.

## Scope

In scope: RADV-for-Xclipse enablement on glibc Linux/PRoot, the wl_shm WSI
and EGL/Kopper fixes, Zink runtime staging, probes, OmaLauncher graphics
integration.

Out of scope for now: Wine/DXVK/VKD3D work, Android-side driver shipping,
personal launcher themes/configuration.

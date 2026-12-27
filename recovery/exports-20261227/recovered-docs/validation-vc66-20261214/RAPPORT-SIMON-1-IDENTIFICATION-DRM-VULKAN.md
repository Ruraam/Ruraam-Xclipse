# Xclipse 940 hardware identification via native DRM + Vulkan probes — technical report for upstream consideration

**To:** Simon Schubert (OmaLauncher maintainer)
**Date:** 2026-12-14
**Context:** experimental vc66 build (local branch `integration/v0.3-glvnd-exp`, commit `780ba030`, not pushed). The GLVND runtime in this build is **not** proposed to PR #525 in this report and no change to any open PR is requested here; this report only asks for your direction on the identification approach, if you want it upstream at all.

## Problem

The strict identity gate used since the Exynos-fallback removal is
`renderD128 exists && sysfs vendor == 0x144d && device == 0x73a0`.
On the Galaxy S24+ (SM-S926B, Exynos 2400) those sysfs files do not
exist — all three probed paths (`/sys/class/drm/renderD128/device`,
the canonical `/sys/devices/platform/22200000.sgpu`, `/sys/dev/char/226:128/device`)
return ENOENT, not a permission error. The DRM device is a platform
device (`sgpu@22200000`), and `vendor`/`device` are PCI attributes it
does not expose, so the gate can never pass and the GPU menu
disappears (observed on vc62–vc65). Diagnostic evidence is in the
vc63/vc64/vc65 rootfs logs (`omalauncher-xclipse-diagnostic.txt`).

## What the hardware itself reports (vc65 diagnostic build)

Read by the app process on the real node, no root, no SELinux bypass:

- `DRM_IOCTL_VERSION`: success, `name=amdgpu`, version 3.42.0, date 20150101.
- `DRM_IOCTL_AMDGPU_INFO` / `AMDGPU_INFO_DEV_INFO`: success, errno 0 —
  `device_id=0x73a0`, `chip_rev=0x2600200`, `external_rev=0x2600200`,
  `family=147` (not present in the Mesa/NDK family enum), 1 shader
  engine, 2 arrays/engine, 12 active CUs.
- Native Vulkan (Samsung driver): 1 physical device,
  `vendorID=0x144d`, **`deviceID=0x2600200`**, type INTEGRATED_GPU,
  name "Samsung Xclipse 940", api 1.3.279, driverVersion 24.0.534.
- Device Tree uevent (both class and char paths, identical):
  `DRIVER=sgpu`, `OF_NAME=sgpu`, `OF_FULLNAME=/sgpu@22200000`,
  `OF_COMPATIBLE_0=samsung-sgpu,samsung-sgpu` (comma list, duplicated),
  `OF_COMPATIBLE_N=1`, modalias `of:NsgpuT(null)Csamsung-sgpu,samsung-sgpu`.

Note the deviceID conventions, which are easy to cross-wire:
the Samsung Vulkan driver publishes the **chip revision** as
`deviceID`, while RADV publishes the DRM **device_id** (`0x73a0`,
`info->asic_id = dev_info.device_id`). The vc66 gate therefore
requires each identifier only in its own domain.

## Implemented gate (vc66)

Mandatory, fail-closed, all required:

1. render node opens; `DRM_IOCTL_VERSION` succeeds, driver name `amdgpu`;
2. `AMDGPU_INFO_DEV_INFO` succeeds with `device_id == 0x73a0` and
   `chip_rev == 0x2600200`;
3. native Vulkan has a device with `vendorID == 0x144d` and
   `deviceID == 0x2600200`.

Logged but **not** gated on (no proven need for strict equality):
DRM version numbers, family, external_rev, topology/CU counts,
marketing names, Vulkan api/driverVersion, Device Tree markers,
sysfs/of_node statuses. The old sysfs PCI check remains only as a
diagnostic line (`sysfs-pci-identity=`) and cannot activate anything;
the guest's synthetic sysfs is never used as identity proof (it is
now prepared only after the native identity confirms, since the
guest-side Mesa/libdrm discovery needs it). Probes run once on an IO
dispatcher through a shared detector (`XclipseHardware`); callers
(`recheck`, `turnOn`, `setZinkMode`, `Proot.prepareXclipseSysfs`)
await the same result. Mali/Adreno selection and probe scripts are
unchanged; the guest RADV `probeScript` was additionally hardened
(vendor and device greps both blocking).

Evidence on hardware (vc66, signed build): `hardware-identity=true`
with all three sub-verdicts true, rewritten identically after a real
process restart; GPU menu and OFF/DIRECT/GLVND modes restored;
unit fixtures cover exact-evidence acceptance, contradictory IDs,
ioctl/probe failures, and non-gating field variations (full Foss
700 / Play 696 suites pass except the one pre-existing environmental
`WebSocketConnectTest` timeout; lint 0 errors).

## Deliberate limitations

- `chip_rev` is gated exactly: a different Xclipse 940 silicon
  revision will (safely) fall back to software. Widening it needs
  hardware evidence we do not have.
- `family=147` is unmapped in current Mesa/NDK headers; it is logged
  only.
- The gate identifies this validated device (SM-S926B / Exynos 2400
  build). Other Xclipse generations remain unclaimed here.

## Ask

1. Is the native-probe shape (small JNI probe + pure Kotlin parsers,
   fail-closed) acceptable in principle for upstream, vs. keeping
   sysfs-only identification and accepting no Xclipse menu on this
   device class?
2. If yes, would you prefer the probe result also gated into
   `setZinkMode`/staging exactly as in vc66, or identity at
   `spec` selection only?
3. GLVND is intentionally **not** part of this report/PR discussion
   until you say so.

No code from this report has been pushed anywhere beyond the
already-open PRs; it is prepared locally pending your direction.

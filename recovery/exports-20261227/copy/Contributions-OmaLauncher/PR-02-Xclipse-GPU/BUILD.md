# Building the Xclipse graphics components

No prebuilt binaries are distributed with this contribution. The two
validated components below are built from source; the app verifies
their SHA-256 against the pins in `GpuDrivers.kt`
(`ZINK_ASSET_SHA256`) and `assets/xclipse/SHA256SUMS` before staging.
Rebuilds with a different toolchain will produce different bytes:
update the pins (and this list) when you rebuild — staging refuses
mismatched assets by design.

Validated hashes (the build this PR was tested with):

| File | SHA-256 |
|---|---|
| `libvulkan_radeon.so` (RADV, stripped) | `a38bd5478344b37d352d6bf1fc40f00700f9342805ff42f5f1e1e2e9246ed9df` |
| `libEGL.so.1` (Zink) | `d0915f95e294c45a9e19a956ca34c1bcd417f32caf64453390c527344e70ee23` |
| `libGLESv2.so.2` (Zink) | `c75075cae8ed8b90e28707c1ca3440d75aeac51b5e5e44ea8c2f91878295196b` |
| `libgallium-27.0.0-devel.so` (Zink) | `0904513eff49c217b15fa1c0506995fa1deb62bd4ea1bcb788b7686b64f61f34` |
| `libgbm.so.1` (Zink) | `83fe1f08073eb13dece884dac97c93758dbdbd0fe7173e09bde055ffec1d7060` |
| `gbm/dri_gbm.so` (Zink) | `41c81b48f9afdfe5b1e7554700b66205212e0029a48e728c93d9b581906cd3ba` |

## 1. Mesa Zink runtime (EGL/GLES/GBM, no Vulkan driver rebuild)

Source: Mesa **27.0.0-devel**, commit
`f390577db1be8de4f694254f558a8ec6a48ab38e`.

Patches (in `mesa-patches/`):

- `0001-egl-wayland-wl-shm-render-node-fallback.patch` — EGL/Wayland
  wl_shm render-node fallback used when presenting through the guest.
- `0005-wlshmfix-plus-config-fix-functional.patch` — the functional
  wl_shm/config fix on top of the diagnosis series. (The intermediate
  `0002`–`0004` log-only instrumentation patches are not needed to
  reproduce the validated libraries and are not included here.)

Build (aarch64-capable toolchain; the validated build used GCC 16.1.1
on an Arch Linux ARM glibc host, `-march=armv8.2-a`):

```sh
git clone <mesa-mirror> mesa && cd mesa
git checkout f390577db1be8de4f694254f558a8ec6a48ab38e
git apply ../mesa-patches/0001-egl-wayland-wl-shm-render-node-fallback.patch \
          ../mesa-patches/0005-wlshmfix-plus-config-fix-functional.patch
MESA_SRC=$PWD ../build-scripts/build-mesa-zink.sh
```

`build-scripts/build-mesa-zink.sh` is the validated configuration
(`-Dplatforms=wayland -Dgallium-drivers=zink -Dvulkan-drivers=
-Degl=enabled -Dgbm=enabled -Dglx=disabled -Dopengl=true
-Dgles1=disabled -Dgles2=enabled -Dglvnd=disabled -Dllvm=disabled`,
static fallback subprojects for libdrm/expat/zlib/wayland-protocols).
Note `-Dglvnd=disabled`: the bundle drives EGL-direct consumers only;
see `KNOWN-LIMITATIONS.md`.

Resulting files (under the install prefix `lib/` and `lib/gbm/`):
`libEGL.so.1`, `libGLESv2.so.2`, `libgallium-27.0.0-devel.so`,
`libgbm.so.1`, `gbm/dri_gbm.so`. Keep the soname symlinks'
targets; the app copies the files named in `ZINK_ASSETS`.

Important: the Zink bundle requires `GLIBC_2.43`
(`ZINK_GLIBC_MIN` in `GpuDrivers.kt`, matching the validated guest
rootfs). The staging code refuses older glibc.

## 2. RADV driver for Xclipse 940

Source: the radv-xclipse tree (Mesa 27.0.0-devel subset,
branch `radv-glibc`, commit
`cc87fdf71267dd0acc3b470920a6566a1a46f0be`; Xclipse changes by
JimVulkan — see `THIRD_PARTY_NOTICES.md`).

Patch: `mesa-patches/0001-wsi-drm-no-implicit-sync-for-cpu-shm.recount-fixed.patch`
(also shipped in `assets/xclipse/` by the app patch). It disables the
implicit DRM sync assumption for CPU wl_shm buffers on the Wayland
WSI path, which is how the guest compositor presents.

Build (aarch64, Mesa's standard AMD Vulkan driver build):

```sh
git clone <radv-xclipse-mirror> radv && cd radv
git checkout cc87fdf71267dd0acc3b470920a6566a1a46f0be
git apply ../mesa-patches/0001-wsi-drm-no-implicit-sync-for-cpu-shm.recount-fixed.patch
RADV_SRC=$PWD ../build-scripts/build-radv-xclipse.sh
```

The script drives `meson setup -Dvulkan-drivers=amd
-Dplatforms=wayland`, builds with ninja, copies out the single
`libvulkan_radeon.so`, strips it (`llvm-strip` by default) and prints
its SHA-256. The validated stripped binary hashes to
`a38bd547…` (table above).

## 3. Placing the built libraries

```
app/src/main/assets/xclipse/libvulkan_radeon.so
app/src/main/assets/xclipse-zink/libEGL.so.1
app/src/main/assets/xclipse-zink/libGLESv2.so.2
app/src/main/assets/xclipse-zink/libgallium-27.0.0-devel.so
app/src/main/assets/xclipse-zink/libgbm.so.1
app/src/main/assets/xclipse-zink/gbm/dri_gbm.so
```

Verify each hash against the table above (or update
`GpuDrivers.kt` pins + `assets/xclipse/SHA256SUMS` together with any
rebuild). Then build the app as usual; at runtime the toggle stages
the bundle into the guest and any hash mismatch aborts staging
without touching a previously staged bundle.

## Co-display (`drirc`)

The validated bundle ships `drirc.d/00-mesa-defaults.conf` and
`00-zink-defaults.conf`; their paths are frozen to the Mesa build
prefix (a documented limitation — see `KNOWN-LIMITATIONS.md`).

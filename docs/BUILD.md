# Build

Reproducing the validated v0.2.4-zink graphics stack on ARM64.
Everything builds into isolated prefixes; nothing writes to `/usr` of the
host system or to the Android installation.

## Pinned upstreams

| Component | Repository | Commit | Notes |
|---|---|---|---|
| RADV for Xclipse | `https://github.com/JimVulkan/radv-xclipse` | `cc87fdf71267dd0acc3b470920a6566a1a46f0be` (tree `ad21588d652d3c6a7962bc7b7097f7f5d6eda9fe`) | glibc variant (`build-glibc.sh`); apply `patches/wsi/` on top |
| Mesa (Zink/Kopper) | `https://gitlab.freedesktop.org/mesa/mesa` | `f390577db1be8de4f694254f558a8ec6a48ab38e` (27.0.0-devel) | apply `patches/zink/0002-…functional` (alone) on top |
| OmaLauncher (integration base) | `https://github.com/SimonSchubert/omalauncher` | `f63c53227095b58a3174246a8a152aa3c92a61ed` (current `main` when PR #525 was prepared) | only for `integration/omalauncher/`; not built by these scripts |

Validated artefact hashes (historical v0.2 material references — your build
may legitimately differ in build-id/timestamps, and must not be rejected
just because it differs):

- RADV stripped with WSI fix: `a38bd5478344b37d352d6bf1fc40f00700f9342805ff42f5f1e1e2e9246ed9df`
  (unpatched upstream reference: `55b582fcd07f60deb8406f02f388cb276f270a0de91fa506685ea3d9e9c71bf5`)
- Zink runtime: `libEGL.so.1.0.0 d0915f95…`, `libGLESv2.so.2.0.0 c75075ca…`,
  `libgallium-27.0.0-devel.so 0904513e…`, `libgbm.so.1.0.0 83fe1f08…`
  (full list in `runtime/validated-artifacts.sha256`)

## Reproducibility

These scripts reconstruct the validated configuration from pinned sources
and exact Meson options. They are **not** a bit-for-bit reproducible build:
there is no pinned sysroot/toolchain, no `SOURCE_DATE_EPOCH`, and
`build-id`/timestamps legitimately differ between builders. Functional
equivalence is the goal; the historical hashes above are references, not
acceptance gates. Each build writes its own integrity manifest so a
rebuilt artifact can still be verified and installed.

## Prerequisites (Arch Linux ARM64 / any aarch64 glibc distro)

```sh
# Arch ARM (inside the PRoot guest or a native aarch64 install):
pacman -S --needed base-devel meson ninja python python-mako \
    glslang spirv-tools pkgconf wayland libdrm expat zlib
# Meson subproject fallbacks are forced for libdrm/expat/zlib/
# wayland-protocols (static), matching the validated build: the first
# configure needs network access.
```

glibc **≥ 2.43** is required by the resulting `libgallium` (validated
rootfs). The scripts do not bundle a libc.

## 1. RADV-for-Xclipse (glibc)

```sh
scripts/build/build-radv-xclipse-glibc.sh            # clones pin, applies WSI patch, runs ./build-glibc.sh
# overrides: WORKDIR=… RADV_SRC=… (existing checkout at the pin)
# writes:   <build-dir>/SHA256SUMS (or MANIFEST_OUT=…)
```

This wraps upstream's own `build-glibc.sh` (JimVulkan): building against
the *target rootfs* sysroot is recommended so `wayland-scanner`/glibc match
the runtime. See `patches/radv/README.md`.

## 2. Mesa Zink/EGL/GLES (isolated, no GLVND, no Vulkan drivers rebuilt)

```sh
scripts/build/build-mesa-zink.sh                      # clones pin, applies functional patch, meson+ninja into ./work/mesa-zink-install
# overrides: WORKDIR=… MESA_SRC=… PREFIX=… JOBS=…
# writes:   <PREFIX>/SHA256SUMS after install
```

Exact validated Meson configuration (from
`mesa-zink`/`toolchain/zink-build/build-zink-configfix.sh`):

```
-Dbuildtype=release -Db_ndebug=true
-Dplatforms=wayland
-Dgallium-drivers=zink -Dvulkan-drivers=
-Degl=enabled -Dgbm=enabled -Dglx=disabled
-Dopengl=true -Dgles1=disabled -Dgles2=enabled -Dglvnd=disabled
-Dllvm=disabled -Dzstd=disabled -Dlmsensors=disabled
-Dperfetto=false -Dvalgrind=disabled -Dlibunwind=disabled
-Dtools= -Dvulkan-layers= -Dxmlconfig=enabled
--force-fallback-for=libdrm,expat,zlib,wayland-protocols
-Dlibdrm:default_library=static -Dexpat:default_library=static
-Dzlib:default_library=static -Dwayland-protocols:tests=false
-Dc_args=-march=armv8.2-a -Dcpp_args=-march=armv8.2-a
```

Historical private-build quirks (bison/m4 shims caused by the isolated
toolchain extraction used for v0.2) are **not** reproduced in the public
script: on a normal dev system the tools above suffice. If your `flex`/
`bison` cannot find their data files, fix the toolchain paths rather than
adding preload shims.

## 3. Probes

```sh
scripts/build/build-probes.sh    # tests/{vulkan,gles,opengl} -> ./work/probes/
```

Vulkan shaders are compiled from the checked-in `.vert`/`.frag` sources
with `glslangValidator` into `shaders.inc` arrays (the validated
`shaders.inc` files are also kept in-tree so probes build without
recompiling shaders, byte-identical outputs expected — see
`tests/README.md`).

## 4. Stage the runtime (never into /usr/lib)

```sh
scripts/install/stage-runtime.sh <zink-prefix> [<radv.so>] [<rootfs-prefix>]
# lays out: <rootfs>/usr/local/share/omalauncher/ruraam-zink/lib/… (soname-named copies)
#          <rootfs>/usr/local/lib64/libvulkan_radeon_xclipse.so (if given)
#          <rootfs>/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json
# --remove <rootfs-prefix> reverses the staging, including the old /usr/local/ruraam-zink path.
# A rebuild must pass its manifest: RADV_MANIFEST=… ZINK_MANIFEST=…
# (Zink defaults to <zink-prefix>/SHA256SUMS; the historical v0.2 hashes are the fallback).
```

The staging script also refuses a rootfs that lacks the runtime dependencies
linked directly by `libgallium`/`libEGL` (`libSPIRV-Tools.so`, `libdrm.so.2`,
`libwayland-client.so.0`), and, when a RADV `.so` is given, its own direct ELF
dependencies (`libelf`, `libxcb-*`, `libdisplay-info`, `libudev`, …).

Then activate per process with `runtime/env.sh` (see
`docs/ARCHITECTURE.md`). Check `scripts/install/detect-xclipse.sh` first.

## 4a. GLVND vendor variant (v0.3)

The GLVND runtime is a second build of the same Mesa 27.0.0-devel
lineage, staged beside the direct bundle (pinned hashes in
`runtime/validated-artifacts.sha256`, `runtime/glvnd-METADATA.txt`):

```sh
RURAAM_STAGE_MODE=glvnd scripts/install/stage-runtime.sh <glvnd-prefix> [<radv.so>] [<rootfs-prefix>]
# lays out: <rootfs>/usr/local/share/omalauncher/ruraam-glvnd/lib/libEGL_mesa.so.0 (+ gallium/gbm/gbm)
#          <rootfs>/usr/local/share/omalauncher/ruraam-glvnd/share/glvnd/egl_vendor.d/50_ruraam.json
# Activate per process with RURAAM_XCLIPSE_MODE=glvnd (see runtime/env.sh).
# --remove deletes both bundle trees.
```

The launcher's native identity probe (`app/src/main/cpp/xclipseprobe.c`
in the integration files) is an Android NDK component: it is built by
the app's CMake build (NDK 30, aarch64), not by `scripts/build/`.

#### Native probe (xclipseprobe) — dependencies and JNI/CMake wiring

- Source: `integration/omalauncher/files/app/src/main/cpp/xclipseprobe.c`
  (single file, no other build inputs); Kotlin side:
  `…/linux/XclipseVulkanProbe.kt`.
- Headers/libraries (Android NDK sysroot only): `<jni.h>`,
  `<drm/drm.h>`, `<drm/amdgpu_drm.h>`, `<dlfcn.h>`, `<sys/ioctl.h>`;
  links `log` and `dl`. `Vulkan` is loaded at runtime with
  `dlopen("libvulkan.so")` and resolved with `dlsym` (no link-time
  Vulkan dependency); the kernel UAPI structs are pinned by
  `_Static_assert`s in the source. It cannot be built with a plain
  glibc toolchain — an NDK (or a sysroot carrying the Android kernel
  headers) is required.
- JNI exports (all `@JvmStatic external` in `XclipseVulkanProbe`):
  `probe` (native Vulkan enumeration), `probeDrm`
  (`DRM_IOCTL_VERSION` + `AMDGPU_INFO_DEV_INFO` on
  `/dev/dri/renderD128`), `probeStageInfo`, `drmStageInfo`
  (independent stage/canary diagnostics).
- App CMake integration (app's `CMakeLists.txt`, not mirrored here —
  only the probe target is relevant):

  ```cmake
  add_library(xclipseprobe SHARED xclipseprobe.c)
  target_compile_options(xclipseprobe PRIVATE -O2 -Wall)
  target_link_libraries(xclipseprobe log dl)
  ```

- Standalone reconstruction check (aarch64, NDK clang):
  `aarch64-linux-android29-clang -shared -fPIC -O2 -Wall
  -o libxclipseprobe.so xclipseprobe.c -llog -ldl` must succeed and
  export the four `Java_dev_omalauncher_linux_XclipseVulkanProbe_*`
  symbols (`nm -D`). Runtime dependencies on device: Android's
  `/system/lib64/libvulkan.so` (dlopen) and access to
  `/dev/dri/renderD128`; no other libraries.

Reconstruction of the full app additionally needs the fetch scripts in
the source tree (`fetch-proot.sh`, `fetch-ghostty-vt.sh`,
`fetch-sherpa.sh` with JDK 17) and Temurin 25 for Gradle; the keystore
is never part of a rebuild here (unsigned builds only, signing happens
in the maintainer's environment — see the v0.3 freeze inventory).

## CI

`.github/workflows/ci.yml` runs, on ARM64 runners: shell/python static
checks, the secret scan (working tree and reachable history), the CPU
self-tests of the pixel reference generators (including negative cases),
patch-apply verification against both graphics pins (blobless sparse
extraction in `scripts/verify-patches.sh`), apply/reverse of the OmaLauncher
integration patch, and a probes compile job. It does **not** compile the
Android app or run Gradle, and GPU execution is **not** part of CI — both
need separate environments (see `docs/VALIDATION.md`).


## P0 native probe reconstruction (vc66 / experimental v0.3)

The Android JNI probe is compiled from
`integration/omalauncher/files/app/src/main/cpp/xclipseprobe.c`.
The Vulkan output allocation uses the complete NDK
`VkPhysicalDeviceProperties` ABI type; no hand-truncated substitute is
permitted. The shared allocation helper is regression-tested by an
AddressSanitizer host test that writes the entire structure.

Pinned build inputs:
- Android NDK r27c, revision `27.2.12479018`; official Linux archive size
  `663987688` bytes and SHA-1
  `090e8083a715fdb1a3e402d0763c388abb03fb4e`.
- DRM UAPI headers from Linux v6.12, peeled commit
  `adc218676eef25575469234709c2d87185ca223a`; exact SHA-256 values
  are recorded in `integration/omalauncher/files/app/src/main/cpp/include/drm/SHA256SUMS`.

From a clean checkout on an x86_64 Linux host:

```sh
curl -fsSL -o android-ndk-r27c-linux.zip https://dl.google.com/android/repository/android-ndk-r27c-linux.zip
echo "090e8083a715fdb1a3e402d0763c388abb03fb4e  android-ndk-r27c-linux.zip" | sha1sum -c -
test "$(stat -c '%s' android-ndk-r27c-linux.zip)" = 663987688
unzip -q android-ndk-r27c-linux.zip
export NDK_ROOT="$PWD/android-ndk-r27c"
sudo apt-get update && sudo apt-get install -y clang
export VULKAN_INCLUDE="$NDK_ROOT/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include"
tests/native/xclipseprobe-properties-test.sh
scripts/build/build-xclipseprobe-ndk.sh
scripts/verify-generations.sh
tests/runtime/stage-xclipse-assets-test.sh
scripts/stage-xclipse-assets.sh integration/omalauncher/files/app/src/main/assets/xclipse "$PWD/work/xclipse-assets-current"
(cd work/xclipse-assets-current && sha256sum -c SHA256SUMS)
```

The build script verifies the exact NDK revision, compiles for
`aarch64-linux-android29`, checks ELF machine and all four JNI exports,
and writes a local SHA-256 for the shared object. CI runs the same sequence.
The NDK archive is verified against Google's published SHA-1 and byte size;
DRM headers are verified by SHA-256.

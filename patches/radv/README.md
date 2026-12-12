# RADV for Xclipse — upstream pin (no patch of ours here)

The Xclipse Vulkan driver itself is **upstream work by JimVulkan**, not a
Ruraam-Xclipse contribution. This directory records the exact upstream
reference used for v0.2.3-zink so the build is reconstructible; our only
change on top of it lives in `patches/wsi/`.

| Item | Value |
|---|---|
| Repository | https://github.com/JimVulkan/radv-xclipse |
| Commit | `cc87fdf71267dd0acc3b470920a6566a1a46f0be` |
| Tree | `ad21588d652d3c6a7962bc7b7097f7f5d6eda9fe` |
| Base | Mesa 27.0.0-devel RADV, with Xclipse support (920, 530, 940, 540, 550, 950, 960 per upstream README) |
| Variant used | Linux glibc (`build-glibc.sh`) — for Arch Linux ARM64 under PRoot |
| Unpatched stripped `.so` SHA-256 | `55b582fcd07f60deb8406f02f388cb276f270a0de91fa506685ea3d9e9c71bf5` |
| With our WSI patch, stripped SHA-256 | `a38bd5478344b37d352d6bf1fc40f00700f9342805ff42f5f1e1e2e9246ed9df` |

Build it with the wrapper in `scripts/build/build-radv-xclipse-glibc.sh`
(clones the pin, applies `patches/wsi/`, runs upstream `./build-glibc.sh`,
then writes `SHA256SUMS`). The `a38bd547…` value is the historical v0.2
reference; a rebuild gets its own hash in the manifest and is accepted by
`stage-runtime.sh` via `RADV_MANIFEST` and by the app via
`assets/xclipse/SHA256SUMS` (no fingerprint is compiled into Kotlin).

Licence: MIT — Copyright (c) 2026 JimVulkan and the Mesa 3D Graphics
Library authors (`LICENSES/Mesa-JimVulkan-MIT.txt`); compiled-in third-party
notices for the exact package variant are in
`LICENSES/RADV-XCLIPSE-NOTICE.txt` and must accompany any redistributed
binary. Upstream's own README (compatibility table, ray-tracing warnings
for 950/960, DroidDeck/Termux notes) is at the pinned commit — read it
before enabling rt features on unvalidated GPUs.

Hardware validation of *this* project used only the Xclipse 940
(SM-S926B); other models are upstream-supported, not validated here.

# Comparative benchmarks — CPU (llvmpipe) vs GPU (RADV + Zink)

Measured on the validated device (Galaxy S24+, Exynos 2400,
Xclipse 940) during the v0.2.4 validation. **These numbers are
scene- and machine-specific; do not generalize them to other
applications.** FPS alone is never treated as proof of correct
presentation — Wayland wire logs and on-screen visual confirmation
were used for that (see `docs/VALIDATION.md`).

## Protocol

- glmark2 2023.01 (`glmark2-es2-wayland`, `glmark2-wayland`),
  480×600, 3 s per scene.
- Scenes: terrain, build (geometry-heavy), shading (lighting),
  refract, shadow, texture.
- Hardware config: launcher environment as-is (staged Mesa
  27.0.0-devel bundle with EGL/GLES aliases, Zink over RADV),
  no extra variables.
- Software config: empty environment (`env -i`) → system Mesa
  26.3.1 llvmpipe, same binary/size/scenes.
- Three identical repetitions per configuration (Wayland);
  medians reported. Desktop/off-screen: single repetitions.
- Conditions: device charging on AC; battery temperature
  37.4 °C stable during the v0.2.4 series (30.1→32.5 °C during the
  investigation series). SoC thermal zones are not exposed inside
  the guest, so battery temperature is a proxy only.

## Results (FPS, medians of 3)

| Scene | GPU Wayland | CPU Wayland | GPU Desktop (×1) | GPU off-screen (×1) | CPU off-screen (×1) |
|---|---:|---:|---:|---:|---:|
| terrain | **90** | 10 | 104 | 122 | 9 |
| build | 225 | **253** | 231 | 410 | 493 |
| shading | **224** | 155 | 214 | 392 | 263 |
| refract | **98** | 17 | 92 | 126 | 19 |
| shadow | **204** | 121 | 219 | 321 | 205 |
| texture | 211 | **341** | 253 | 425 | 884 |

The hardware path is up to ~9× llvmpipe on the terrain scene and
~6× on refract in this protocol; llvmpipe remains faster on the
trivial build/texture scenes at 480×600. Raw extracted results:
`benchmarks/raw/`.

## vkmark

See `docs/VKMARK-DEFECT.md` (mailbox+SRGB stride defect and the
validated FIFO/UNORM workarounds). vkmark cube (FIFO +
B8G8R8A8_UNORM) was visually confirmed on device.

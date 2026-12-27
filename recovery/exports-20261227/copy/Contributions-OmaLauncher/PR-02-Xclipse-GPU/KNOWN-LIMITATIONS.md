# Known limitations

These are explicit and were verified as such during validation; none
of them is hidden by the integration code.

1. **GLVND / `libGL` is not driven by the custom bundle.** The Zink
   build uses `-Dglvnd=disabled`; consumers of `libGL.so.1` keep using
   the system vendor Mesa. Only EGL-direct consumers (the validated
   path) use the staged runtime. No custom GLVND dispatch is claimed.
2. **GLX is not supported** (`-Dglx=disabled` in the validated build;
   there is no X server in the Wayland guest).
3. **DMA-BUF zero-copy is not exercised.** Presentation was validated
   over wl_shm at the wire level; DMA-BUF import paths in the build
   were not tested with real buffers.
4. **Effective resize is not validated.** In the lifecycle probe the
   compositor kept the surface at 480×997 when 360×640 was requested;
   rendering continued correctly after destroy/recreate cycles, but
   honoring a client-requested size change is unconfirmed.
5. **No exhaustive conformance is claimed.** No Vulkan/OpenGL CTS was
   run. Passing the pixel-exact probes below is not CTS compliance at
   the advertised API versions.
6. **`drirc` paths are frozen to the Mesa build prefix.** Config
   files resolve against compiled/system defaults if the staged
   `drirc.d` is not at the expected prefix; the validated libraries
   are required bit-identical, so this is a packaging note, not a
   runtime failure observed on device.
7. **Isolated frame-callback anomaly (B1).** One historical probe run
   missed a frame callback delivery once; it was not reproduced in
   any later run (including 120/120-frame runs). No definitive
   conclusion either way; recorded here for completeness.
8. **P7 multiframe probe exits 1.** The probe's internal assertion
   (2/4 lifetime checks) fails by its own instrumentation while all
   120 produced frames are bit-identical (`mismatch=0`). This is a
   probe artifact present before integration, retained unchanged.
9. **`GLIBC_2.43` required.** `libgallium-27.0.0-devel.so` needs
   GLIBC_2.43; the validated rootfs provides exactly that (zero
   margin). Staging checks the floor and refuses older guests.
10. **Hardware scope.** Validation covers only the Xclipse 940 in the
    Galaxy S24+ (SM-S926B). Other Xclipse parts are not claimed
    compatible; Mali/Adreno paths are preserved but were not
    hardware-revalidated for this PR.
11. **Binaries are not part of this contribution.** Libraries must be
    built per `BUILD.md`; staging pins exact SHA-256 hashes, so a
    differently-built binary will be refused until the pins are
    updated deliberately.

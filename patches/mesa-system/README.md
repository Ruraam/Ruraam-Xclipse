# System Mesa Zink bundle patches (separate pin)

These two patches apply to the **system Mesa 26.2.4** build that the
launcher stages under `/usr/local/omalauncher-mesa` for its built-in
Zink path (Mali/Turnip and the Xclipse Vulkan-only mode). They are
**not** part of the pinned Mesa 27.0.0-devel Xclipse runtime under
`patches/zink/`. Pin: tag `mesa-26.2.4`, peeled commit
`96cb43121031992b85767f9c1be8f3f48e22b1d2`; both patches are verified
apply/reverse against it by `scripts/verify-patches.sh` (CI
patch-apply job, `MESA26_GIT_DIR` override for offline use):

- `0001-egl-wayland-keep-zink-on-shm.patch` — keep the swrast loader
  while Zink remains selected on a wl_shm-only compositor, so Kopper
  presents through Vulkan WSI instead of EGL DRM init failing and
  dropping to swrast rendering.
- `0002-zink-acquire-swapchain-resolve-before-use.patch` — acquire the
  swapchain image before resolving into it in `begin_rendering()`
  (multisampled GL apps crash on an unacquired image otherwise).

Validated bundle hashes (launcher constants): archive
`2f9a58343997e972bd2c82bb78c6a30fbbda342ac3e0df4ad148732ced541f93`,
extracted `libEGL_mesa.so`
`bf9ea007f4babd55c86cfe87e8fd7b0cfa47e78fc34aa89b72fa60c7b84837e9`;
patch files SHA-256 `c78149e9…` (0001) and `b8d6d801…` (0002) as
committed in this directory.

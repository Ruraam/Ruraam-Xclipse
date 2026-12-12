# Vulkan WSI patch — wl_shm swapchains must not import dma-buf sync

**Applies to:** JimVulkan/radv-xclipse @ `cc87fdf…`
(`src/vulkan/wsi/wsi_common_drm.c`).
**File:** `0001-wsi-drm-no-implicit-sync-for-cpu-shm.recount-fixed.patch`
(SHA-256 `561da398e7c4039c8a72385eef4dd78a0bc86c09800773cd17381f5d4196b7d0`).

## Problem

When the Wayland compositor advertises neither `zwp_linux_dmabuf_v1` nor
`wl_drm`, WSI falls back to CPU/`wl_shm` images (`WSI_IMAGE_TYPE_CPU`,
`dma_buf_fd == -1`). Swapchain initialisation still called
`wsi_drm_init_swapchain_implicit_sync()`, creating a dma-buf
implicit-sync semaphore; `wsi_common_queue_present()` then tried to import
a sync_file into fd `-1` → `VK_ERROR_FEATURE_NOT_PRESENT`, aborting the
present before `wl_surface.attach/commit` ever happened. Acquire was
unaffected (it already fell back for `dma_buf_fd < 0`).

## Fix

Do not create the implicit-sync semaphore for non-DRM image types —
mirroring the existing `image_type == WSI_IMAGE_TYPE_DRM` guard in
`wsi_common.c` allocation. Eight inserted lines, reversible with
`git apply -R`.

## Notes

- An earlier version of this patch circulated with a corrupt hunk header
  (line counts); the `recount-fixed` file is the corrected, validated one
  and is the only version published here.
- Verified with `scripts/verify-patches.sh` (apply + reverse on the
  pristine pinned file) and hardware-validated through the P7 Wayland
  presentation/multiframe/lifecycle probes (`tests/vulkan/`).

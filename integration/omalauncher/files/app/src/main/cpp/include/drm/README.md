# Pinned Linux DRM UAPI headers

Vendored only to compile the Xclipse diagnostic probe against Android NDK.
Source: torvalds/linux, signed upstream tag v6.12, peeled commit
adc218676eef25575469234709c2d87185ca223a.

Unmodified copies of include/uapi/drm/amdgpu_drm.h, drm.h and drm_mode.h.
License: GPL-2.0 WITH Linux-syscall-note (UAPI exception); see SPDX identifiers
in each file. The Android NDK supplies linux/types.h and asm/ioctl.h.
The CI verifies the pinned NDK revision and compiles with these headers.

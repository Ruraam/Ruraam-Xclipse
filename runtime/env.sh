# Per-process activation snippet for the Ruraam-Xclipse Zink runtime.
# shellcheck shell=sh
# Source this in the guest shell/process that should use Zink over RADV:
#     . /path/to/runtime/env.sh
# It only sets environment variables for the current process tree.
# The ICD is selected by absolute path, exactly as the launcher does; an
# explicit VK_DRIVER_FILES in the caller's environment wins.
RURAAM_XCLIPSE_ICD=${RURAAM_XCLIPSE_ICD:-/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json}
export VK_ICD_FILENAMES="${VK_ICD_FILENAMES:-$RURAAM_XCLIPSE_ICD}"
export VK_DRIVER_FILES="${VK_DRIVER_FILES:-$RURAAM_XCLIPSE_ICD}"

export LD_LIBRARY_PATH="/usr/local/share/omalauncher/ruraam-zink/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export MESA_LOADER_DRIVER_OVERRIDE=zink
export RURAAM_EGL_WAYLAND_SHM_FIX=1
export RURAAM_EGL_RENDER_NODE=/dev/dri/renderD128

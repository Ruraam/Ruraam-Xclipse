# Per-process activation snippet for the Ruraam-Xclipse runtimes.
# shellcheck shell=sh
# Source this in the guest shell/process that should use Vulkan RADV
# (and optionally Zink) on Xclipse:
#     . /path/to/runtime/env.sh
# It only sets environment variables for the current process tree.
# The ICD is selected by absolute path, exactly as the launcher does; an
# explicit VK_DRIVER_FILES in the caller's environment wins.
#
# Mode selection (RURAAM_XCLIPSE_MODE, default direct):
#   direct  Mesa EGL direct bundle (/usr/local/share/omalauncher/ruraam-zink)
#   glvnd   GLVND vendor bundle (/usr/local/share/omalauncher/ruraam-glvnd,
#           system libEGL dispatcher + Mesa vendor from the bundle)
#   off     Vulkan RADV only; GL falls back to the system Mesa
RURAAM_XCLIPSE_ICD=${RURAAM_XCLIPSE_ICD:-/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json}
export VK_ICD_FILENAMES="${VK_ICD_FILENAMES:-$RURAAM_XCLIPSE_ICD}"
export VK_DRIVER_FILES="${VK_DRIVER_FILES:-$RURAAM_XCLIPSE_ICD}"

_ruraam_mode=${RURAAM_XCLIPSE_MODE:-direct}
case "$_ruraam_mode" in
    direct)
        export LD_LIBRARY_PATH="/usr/local/share/omalauncher/ruraam-zink/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
        export GBM_BACKENDS_PATH=/usr/local/share/omalauncher/ruraam-zink/lib/gbm
        export MESA_LOADER_DRIVER_OVERRIDE=zink
        export RURAAM_EGL_WAYLAND_SHM_FIX=1
        export RURAAM_EGL_RENDER_NODE=/dev/dri/renderD128
        ;;
    glvnd)
        export LD_LIBRARY_PATH="/usr/local/share/omalauncher/ruraam-glvnd/lib:/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
        export GBM_BACKENDS_PATH=/usr/local/share/omalauncher/ruraam-glvnd/lib/gbm
        export __EGL_VENDOR_LIBRARY_FILENAMES=/usr/local/share/omalauncher/ruraam-glvnd/share/glvnd/egl_vendor.d/50_ruraam.json
        export MESA_LOADER_DRIVER_OVERRIDE=zink
        export RURAAM_EGL_WAYLAND_SHM_FIX=1
        export RURAAM_EGL_RENDER_NODE=/dev/dri/renderD128
        ;;
    off)
        ;;
    *)
        echo "runtime/env.sh: unknown RURAAM_XCLIPSE_MODE '$_ruraam_mode' (direct|glvnd|off)" >&2
        ;;
esac
unset _ruraam_mode

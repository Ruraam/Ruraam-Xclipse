#!/bin/bash
set -u
D=/root/Ruraam-Xclipse-dev/validation-vc66-20261214/logs/vc69-compare/safety
mkdir -p "$D"
STYLE=/root/.config/omalauncher/style
unset LD_LIBRARY_PATH GBM_BACKENDS_PATH MESA_LOADER_DRIVER_OVERRIDE RURAAM_EGL_WAYLAND_SHM_FIX RURAAM_EGL_RENDER_NODE __EGL_VENDOR_LIBRARY_FILENAMES
export VK_ICD_FILENAMES=/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json
export VK_DRIVER_FILES=/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json
for cfg in both pb; do
  for variant in fault control; do
    rm -f "$STYLE/wayland-opt-pb.enable" "$STYLE/wayland-opt-pa.enable" "$STYLE/wayland-opt-pb.disable" "$STYLE/wayland-trace.enable"
    case $cfg in
        both) touch "$STYLE/wayland-opt-pa.enable" ;;
        pb) ;;
    esac
    touch "$STYLE/wayland-trace.enable"
    timeout 60 /tmp/opencode/wl-multi-client 600 > "$D/$cfg-$variant-activate.out" 2>&1
    echo "$cfg $variant activate exit=$? $(cat $D/$cfg-$variant-activate.out)"
    if [ "$variant" = fault ]; then
        timeout 60 /tmp/opencode/wl-fault-client 60 > "$D/$cfg-$variant-run.out" 2>&1
    else
        timeout 60 /tmp/opencode/wl-multi-client 60 > "$D/$cfg-$variant-run.out" 2>&1
    fi
    echo "$cfg $variant run exit=$? $(cat $D/$cfg-$variant-run.out)"
    rm -f "$STYLE/wayland-trace.enable"
    timeout 60 /tmp/opencode/wl-multi-client 600 > "$D/$cfg-$variant-flush.out" 2>&1
    echo "$cfg $variant flush exit=$? $(cat $D/$cfg-$variant-flush.out)"
    sleep 2
    tail -n 1 "$STYLE/wayland-trace.log" > "$D/$cfg-$variant-trace-snapshot.txt"
    echo "$cfg $variant snapshot: $(cat $D/$cfg-$variant-trace-snapshot.txt)"
  done
done
rm -f "$STYLE/wayland-opt-pa.enable" "$STYLE/wayland-opt-pb.disable" "$STYLE/wayland-trace.enable"
ls "$STYLE"
ps aux 2>/dev/null | grep 'dev.omalauncher.xclipseexp$' | head -n 1
omalauncher battery

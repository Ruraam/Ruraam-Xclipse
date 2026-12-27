#!/bin/bash
set -u
D=/root/Ruraam-Xclipse-dev/validation-vc66-20261214/logs/vc69-compare/safety
mkdir -p "$D"
STYLE=/root/.config/omalauncher/style
unset LD_LIBRARY_PATH GBM_BACKENDS_PATH MESA_LOADER_DRIVER_OVERRIDE RURAAM_EGL_WAYLAND_SHM_FIX RURAAM_EGL_RENDER_NODE __EGL_VENDOR_LIBRARY_FILENAMES
export VK_ICD_FILENAMES=/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json
export VK_DRIVER_FILES=/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json
for cfg in both pb off; do
    rm -f "$STYLE/wayland-opt-pb.enable" "$STYLE/wayland-opt-pa.enable" "$STYLE/wayland-opt-pb.disable" "$STYLE/wayland-trace.enable"
    case $cfg in
        both) touch "$STYLE/wayland-opt-pa.enable" ;;
        pb) ;;
        off) touch "$STYLE/wayland-opt-pb.disable" ;;
    esac
    touch "$STYLE/wayland-trace.enable"
    timeout 60 glmark2-es2-wayland -s 480x600 -b terrain:duration=3 > "$D/$cfg-dummy1.out" 2>&1
    echo "$cfg dummy1 exit=$?"
    WAYLAND_DEBUG=client timeout 60 /tmp/opencode/wl-fault-client 60 > "$D/$cfg-fault.out" 2> "$D/$cfg-fault.waylanddebug"
    echo "$cfg fault exit=$? $(cat $D/$cfg-fault.out)"
    timeout 90 /tmp/opencode/wl-multi-client 1200 > "$D/$cfg-multi.out" 2>&1
    echo "$cfg multi exit=$? $(cat $D/$cfg-multi.out)"
    rm -f "$STYLE/wayland-trace.enable"
    timeout 60 glmark2-es2-wayland -s 480x600 -b terrain:duration=3 > "$D/$cfg-dummy2.out" 2>&1
    echo "$cfg dummy2 exit=$?"
    sleep 2
    tail -n 1 "$STYLE/wayland-trace.log" > "$D/$cfg-trace-snapshot.txt"
    echo "$cfg snapshot: $(cat $D/$cfg-trace-snapshot.txt)"
    ps aux 2>/dev/null | grep 'dev.omalauncher.xclipseexp$' | head -n 1
done
rm -f "$STYLE/wayland-opt-pa.enable" "$STYLE/wayland-opt-pb.disable" "$STYLE/wayland-trace.enable"
ls "$STYLE"
omalauncher battery

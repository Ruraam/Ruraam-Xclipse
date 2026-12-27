#!/bin/bash
set -u
D=/root/Ruraam-Xclipse-dev/validation-vc66-20261214/logs/vc69-compare/glmark
mkdir -p "$D"
STYLE=/root/.config/omalauncher/style
export VK_ICD_FILENAMES=/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json
export VK_DRIVER_FILES=/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json
for cfg in off pb pa both; do
    rm -f "$STYLE/wayland-opt-pb.enable" "$STYLE/wayland-opt-pa.enable" "$STYLE/wayland-opt-pb.disable"
    case $cfg in
        off) touch "$STYLE/wayland-opt-pb.disable" ;;
        pb) ;;
        pa) touch "$STYLE/wayland-opt-pa.enable" "$STYLE/wayland-opt-pb.disable" ;;
        both) touch "$STYLE/wayland-opt-pa.enable" ;;
    esac
    for mode in direct glvnd llvmpipe; do
        case $mode in
            direct)
                export LD_LIBRARY_PATH=/usr/local/share/omalauncher/ruraam-zink/lib GBM_BACKENDS_PATH=/usr/local/share/omalauncher/ruraam-zink/lib/gbm MESA_LOADER_DRIVER_OVERRIDE=zink RURAAM_EGL_WAYLAND_SHM_FIX=1 RURAAM_EGL_RENDER_NODE=/dev/dri/renderD128
                unset __EGL_VENDOR_LIBRARY_FILENAMES
                ;;
            glvnd)
                export LD_LIBRARY_PATH=/usr/local/share/omalauncher/ruraam-glvnd/lib:/usr/lib GBM_BACKENDS_PATH=/usr/local/share/omalauncher/ruraam-glvnd/lib/gbm __EGL_VENDOR_LIBRARY_FILENAMES=/usr/local/share/omalauncher/ruraam-glvnd/share/glvnd/egl_vendor.d/50_ruraam.json MESA_LOADER_DRIVER_OVERRIDE=zink RURAAM_EGL_WAYLAND_SHM_FIX=1 RURAAM_EGL_RENDER_NODE=/dev/dri/renderD128
                ;;
            llvmpipe)
                unset LD_LIBRARY_PATH GBM_BACKENDS_PATH MESA_LOADER_DRIVER_OVERRIDE RURAAM_EGL_WAYLAND_SHM_FIX RURAAM_EGL_RENDER_NODE __EGL_VENDOR_LIBRARY_FILENAMES
                ;;
        esac
        for rep in 1 2 3; do
            S=$(date +%s%N)
            timeout 90 glmark2-es2-wayland -s 480x600 -b terrain:duration=2 -b build:duration=2 > "$D/$cfg-$mode-es-rep$rep.out" 2>&1
            ES=$?
            timeout 90 glmark2-wayland -s 480x600 -b shading:duration=2 > "$D/$cfg-$mode-desktop-rep$rep.out" 2>&1
            DESK=$?
            echo "$cfg $mode rep$rep ESexit=$ES score=$(grep -o 'Score: [0-9]*' $D/$cfg-$mode-es-rep$rep.out) terrain=$(grep -o 'terrain.*FPS: [0-9]*' $D/$cfg-$mode-es-rep$rep.out) build=$(grep -o 'build.*FPS: [0-9]*' $D/$cfg-$mode-es-rep$rep.out) | DESKexit=$DESK score=$(grep -o 'Score: [0-9]*' $D/$cfg-$mode-desktop-rep$rep.out) shading=$(grep -o 'shading.*FPS: [0-9]*' $D/$cfg-$mode-desktop-rep$rep.out) wall_ms=$(( ($(date +%s%N)-S)/1000000 ))"
            sleep 1
        done
    done
done
rm -f "$STYLE/wayland-opt-pb.disable" "$STYLE/wayland-opt-pa.enable"
omalauncher battery

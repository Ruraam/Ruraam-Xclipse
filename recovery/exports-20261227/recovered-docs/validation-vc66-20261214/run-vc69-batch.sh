#!/bin/bash
# Usage: run-vc69-batch.sh <config: off|pb|pa|both> <backend: vulkan|llvmpipe|direct|glvnd> <content: nestopia300|beetle600>
# vc69 semantics: P-B on by default (wayland-opt-pb.disable opts out), P-A2 behind wayland-opt-pa.enable
set -u
CFG=$1; BACKEND=$2; CONTENT=$3
BASE=/root/Ruraam-Xclipse-dev/validation-vc66-20261214/logs/vc69-compare
OUT=$BASE/$CFG-$BACKEND-$CONTENT
mkdir -p "$OUT"
RA=/root/Ruraam-Xclipse-dev/validation-phase4a-retroarch-20261213
APP=/root/Ruraam-Xclipse-dev/validation-phase4e-public-prep-20261213/notes/append-glcore-scale1.cfg
SCALE1=/tmp/opencode/append-scale1-only.cfg
printf 'video_scale = "1"\n' > "$SCALE1"
BIN=/root/Ruraam-Xclipse-dev/validation-phase4d-upstream-20261213/build/retroarch-master-unpatched-bin
STYLE=/root/.config/omalauncher/style
export VK_ICD_FILENAMES=/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json
export VK_DRIVER_FILES=/usr/local/share/vulkan/icd.d/radeon_xclipse_icd.aarch64.json

setup_env() {
    case $BACKEND in
        vulkan) ;;
        llvmpipe)
            unset LD_LIBRARY_PATH GBM_BACKENDS_PATH MESA_LOADER_DRIVER_OVERRIDE RURAAM_EGL_WAYLAND_SHM_FIX RURAAM_EGL_RENDER_NODE __EGL_VENDOR_LIBRARY_FILENAMES
            ;;
        direct)
            export LD_LIBRARY_PATH=/usr/local/share/omalauncher/ruraam-zink/lib
            export GBM_BACKENDS_PATH=/usr/local/share/omalauncher/ruraam-zink/lib/gbm
            export MESA_LOADER_DRIVER_OVERRIDE=zink
            export RURAAM_EGL_WAYLAND_SHM_FIX=1
            export RURAAM_EGL_RENDER_NODE=/dev/dri/renderD128
            unset __EGL_VENDOR_LIBRARY_FILENAMES
            ;;
        glvnd)
            export LD_LIBRARY_PATH=/usr/local/share/omalauncher/ruraam-glvnd/lib:/usr/lib
            export GBM_BACKENDS_PATH=/usr/local/share/omalauncher/ruraam-glvnd/lib/gbm
            export __EGL_VENDOR_LIBRARY_FILENAMES=/usr/local/share/omalauncher/ruraam-glvnd/share/glvnd/egl_vendor.d/50_ruraam.json
            export MESA_LOADER_DRIVER_OVERRIDE=zink
            export RURAAM_EGL_WAYLAND_SHM_FIX=1
            export RURAAM_EGL_RENDER_NODE=/dev/dri/renderD128
            ;;
    esac
}

cmd_for() { # frames tag
    case $BACKEND in
        vulkan)
            if [ "$CONTENT" = beetle600 ]; then
                echo "$BIN -c $RA/config/retroarch-vulkan.cfg -L mednafen_psx_hw $RA/roms/game.iso --max-frames $1"
            else
                echo "retroarch -c $RA/config/retroarch-vulkan.cfg -L nestopia $RA/roms/240pee.nes --max-frames $1"
            fi
            ;;
        llvmpipe|glvnd)
            if [ "$CONTENT" = beetle600 ]; then
                echo "$BIN -c $RA/config/retroarch-gl.cfg --appendconfig=$APP -L mednafen_psx_hw $RA/roms/game.iso --max-frames $1"
            else
                echo "$BIN -c $RA/config/retroarch-gl.cfg --appendconfig=$APP -L nestopia $RA/roms/240pee.nes --max-frames $1"
            fi
            ;;
        direct)
            echo "retroarch -c $RA/config/retroarch-gl.cfg --appendconfig=$SCALE1 -L nestopia $RA/roms/240pee.nes --max-frames $1"
            ;;
    esac
}

setup_env
rm -f "$STYLE/wayland-opt-pb.enable" "$STYLE/wayland-opt-pa.enable" "$STYLE/wayland-opt-pb.disable"
case $CFG in
    off) touch "$STYLE/wayland-opt-pb.disable" ;;
    pb) ;;
    pa) touch "$STYLE/wayland-opt-pa.enable" "$STYLE/wayland-opt-pb.disable" ;;
    both) touch "$STYLE/wayland-opt-pa.enable" ;;
esac
touch "$STYLE/wayland-trace.enable"
echo "=== $CFG $BACKEND $CONTENT battery=$(omalauncher battery) ==="
FRAMES=900; SLEEP_OFF=11
if [ "$CONTENT" = beetle600 ]; then FRAMES=600; SLEEP_OFF=7; fi
echo "-- warmup 300 --"
WAYLAND_DEBUG=client timeout 180 $(cmd_for 300) --verbose > "$OUT/warmup.out" 2> "$OUT/warmup.waylanddebug"
echo "warmup exit:$?"
for i in 1 2; do
    S=$(date +%s%N)
    EXTRA=""
    if [ "$i" = 1 ] && [ "$CONTENT" = nestopia300 ]; then EXTRA="--max-frames-ss --max-frames-ss-path=$OUT/rep1-ss.png"; fi
    WAYLAND_DEBUG=client timeout 300 $(cmd_for $FRAMES) $EXTRA --verbose > "$OUT/run$i.out" 2> "$OUT/run$i.waylanddebug"
    echo "run$i exit=$? wall_ms=$(( ($(date +%s%N)-S)/1000000 ))"
done
S=$(date +%s%N)
WAYLAND_DEBUG=client timeout 300 $(cmd_for $FRAMES) --verbose > "$OUT/run3.out" 2> "$OUT/run3.waylanddebug" &
RPID=$!
sleep $SLEEP_OFF
rm -f "$STYLE/wayland-trace.enable"
wait $RPID; echo "run3 exit=$? wall_ms=$(( ($(date +%s%N)-S)/1000000 ))"
sleep 2
tail -n 1 "$STYLE/wayland-trace.log" > "$OUT/trace-snapshot.txt" 2>/dev/null || echo "NO-SNAPSHOT" > "$OUT/trace-snapshot.txt"
cat "$OUT/trace-snapshot.txt"
omalauncher battery

#!/usr/bin/env python3
"""Reference independante Z4-B1: 120 frames, decalage texture +1 texel/frame.
texel_x = floor(fract((x+0.5)/W + frame/37) * 37), texel_y = floor((y+0.5)/H*35)
(y depuis le bas = ordre du readback). Generation optimisee par segments.
Usage: verify_multiframe.py <W> <H> <frame_dir>
"""
import sys, pathlib

TW, TH = 37, 35


def pattern(x, y):
    return bytes([
        (29 * x + 11 * y + 0x21) & 0xFF,
        (7 * x + 43 * y + 0x6A) & 0xFF,
        ((17 * x) ^ (31 * y) ^ 0xA5) & 0xFF,
        0x80 + ((5 * x + 3 * y) & 0x7F),
    ])


def expected_frame(W, H, frame):
    pat_rows = [[pattern(tx, ty) for tx in range(TW)] for ty in range(TH)]
    out = bytearray()
    for y in range(H):
        ty = min(TH - 1, int(((y + 0.5) / H) * TH))
        row = pat_rows[ty]
        # segments: texel boundaries where floor(fract((x+.5)/W + f/37)*37) changes
        prev_tx = None
        run = 0
        for x in range(W):
            tx = int((((x + 0.5) / W + frame / 37.0) % 1.0) * TW) % TW
            if tx == prev_tx:
                run += 1
            else:
                if prev_tx is not None:
                    out += row[prev_tx] * run
                prev_tx, run = tx, 1
        out += row[prev_tx] * run
    return bytes(out)


if __name__ == "__main__":
    W, H = int(sys.argv[1]), int(sys.argv[2])
    d = pathlib.Path(sys.argv[3])
    total_mism = 0
    nframes = int(sys.argv[4]) if len(sys.argv) > 4 else 120
    for f in range(nframes):
        raw = (d / f"frame-{f:03d}.rgba").read_bytes()
        exp = expected_frame(W, H, f)
        assert len(raw) == len(exp), f"frame {f} size {len(raw)} != {len(exp)}"
        mism = sum(1 for i in range(0, len(raw), 4) if raw[i:i + 4] != exp[i:i + 4])
        print(f"FRAME {f} pixels={W * H} mismatch={mism}")
        total_mism += mism
        if mism:
            first = next(i // 4 for i in range(0, len(raw), 4) if raw[i:i + 4] != exp[i:i + 4])
            print(f"FIRST_MISMATCH frame={f} index={first} x={first % W} y={first // W} got={raw[first*4:first*4+4].hex()} expected={exp[first*4:first*4+4].hex()}")
            break
    print(f"VERIFY frames={nframes} total_mismatch={total_mism}")
    sys.exit(0 if total_mism == 0 else 1)

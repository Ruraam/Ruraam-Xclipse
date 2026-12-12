#!/usr/bin/env python3
"""Reference independante Z4-A: triangle plein ecran texture (motif baseline
37x35 nearest) rendu a la taille reelle W x H de la fenetre.
Convention GL: readback ligne 0 = bas; uv au centre du pixel =
((x+0.5)/W, (y+0.5)/H); texel nearest = floor(uv*37), floor(uv*35) bornes.
Usage: verify_wayland.py <W> <H> <render.rgba>
"""
import sys

TW, TH = 37, 35


def pattern(x, y):
    return bytes([
        (29 * x + 11 * y + 0x21) & 0xFF,
        (7 * x + 43 * y + 0x6A) & 0xFF,
        ((17 * x) ^ (31 * y) ^ 0xA5) & 0xFF,
        0x80 + ((5 * x + 3 * y) & 0x7F),
    ])


def expected(W, H):
    out = bytearray()
    for y in range(H):
        ty = min(TH - 1, int(((y + 0.5) / H) * TH))
        for x in range(W):
            tx = min(TW - 1, int(((x + 0.5) / W) * TW))
            out += pattern(tx, ty)
    return bytes(out)


if __name__ == "__main__":
    W, H = int(sys.argv[1]), int(sys.argv[2])
    raw = open(sys.argv[3], "rb").read()
    exp = expected(W, H)
    assert len(raw) == len(exp), f"size {len(raw)} != {len(exp)} ({W}x{H}x4)"
    mism = sum(1 for i in range(W * H) if raw[i * 4:(i + 1) * 4] != exp[i * 4:(i + 1) * 4])
    first = next((i for i in range(W * H) if raw[i * 4:(i + 1) * 4] != exp[i * 4:(i + 1) * 4]), None)
    print(f"VERIFY size={W}x{H} pixels={W * H} match={W * H - mism} mismatch={mism}")
    if first is not None:
        print(f"FIRST_MISMATCH index={first} x={first % W} y={first // W} got={raw[first*4:first*4+4].hex()} expected={exp[first*4:first*4+4].hex()}")
    sys.exit(0 if mism == 0 else 1)

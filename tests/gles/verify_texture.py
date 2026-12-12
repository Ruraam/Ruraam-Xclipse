#!/usr/bin/env python3
"""Reference independante Z3-B (texture GL): motif baseline
pattern(x,y) = (29x+11y+0x21, 7x+43y+0x6a, (17x)^(31y)^0xa5, 0x80+((5x+3y)&0x7f))
texture 37x35 RGBA8, rendu nearest x4 -> 148x140.
Convention GL: ligne 0 du readback = bas; ligne 0 des donnees texture = v=0 (bas).
Attendu: render(x,y) = pattern(x//4, y//4), y compte depuis le bas (ordre readback).
Usage: verify_texture.py <render.rgba>
       verify_texture.py --selftest-baseline <texture.baseline.rgba> <render.baseline.rgba>
"""
import sys

TW, TH, S = 37, 35, 4
W, H = TW * S, TH * S


def pattern(x, y):
    return bytes([
        (29 * x + 11 * y + 0x21) & 0xFF,
        (7 * x + 43 * y + 0x6A) & 0xFF,
        ((17 * x) ^ (31 * y) ^ 0xA5) & 0xFF,
        0x80 + ((5 * x + 3 * y) & 0x7F),
    ])


def texture_bytes():
    out = bytearray()
    for y in range(TH):
        for x in range(TW):
            out += pattern(x, y)
    return bytes(out)


def render_bytes_gl():
    out = bytearray()
    for y in range(H):
        for x in range(W):
            out += pattern(x // S, y // S)
    return bytes(out)


if __name__ == "__main__":
    if len(sys.argv) == 4 and sys.argv[1] == "--selftest-baseline":
        tex = texture_bytes()
        base_tex = open(sys.argv[2], "rb").read()
        assert tex == base_tex, "pattern != baseline texture.rgba"
        print("SELFTEST texture 37x35 == baseline texture.rgba: OK")
        gl = render_bytes_gl()
        base_render = open(sys.argv[3], "rb").read()
        flipped = b"".join(gl[y * W * 4:(y + 1) * W * 4] for y in reversed(range(H)))
        if flipped == base_render:
            print("SELFTEST render GL (retourne verticalement) == baseline Vulkan render.rgba: OK (coherence orientations)")
        elif gl == base_render:
            print("SELFTEST render GL == baseline Vulkan render.rgba sans retournement: OK")
        else:
            print("SELFTEST render: NE CORRESPOND NI A L'IDENTIQUE NI AU RETOURNE (verifier avant run)")
            sys.exit(2)
        sys.exit(0)
    raw = open(sys.argv[1], "rb").read()
    exp = render_bytes_gl()
    assert len(raw) == len(exp), f"size {len(raw)} != {len(exp)}"
    mism = sum(1 for i in range(W * H) if raw[i * 4:(i + 1) * 4] != exp[i * 4:(i + 1) * 4])
    first = next((i for i in range(W * H) if raw[i * 4:(i + 1) * 4] != exp[i * 4:(i + 1) * 4]), None)
    print(f"VERIFY pixels={W * H} match={W * H - mism} mismatch={mism} bytes={len(raw)}")
    if first is not None:
        print(f"FIRST_MISMATCH index={first} x={first % W} y={first // W} got={raw[first*4:first*4+4].hex()} expected={exp[first*4:first*4+4].hex()}")
    sys.exit(0 if mism == 0 else 1)

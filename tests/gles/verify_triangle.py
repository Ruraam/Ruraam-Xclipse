#!/usr/bin/env python3
"""Reference independante Z3-A (triangle GL): couverture aux centres de pixels,
coordonnees framebuffer GL (origine bas-gauche = ordre du readback glReadPixels).
Sommets framebuffer GL deduits des sommets NDC de la sonde baseline:
(-0.75,-0.75),(0.75,-0.75),(0,0.75) -> (16,16),(112,16),(64,112) sur 128x128.
Usage: verify_triangle.py <triangle.rgba>
"""
import sys

W = H = 128
VERTS = [(16.0, 16.0), (112.0, 16.0), (64.0, 112.0)]
TRI = bytes([0xE0, 0x68, 0x2F, 0xFF])
BG = bytes([0x10, 0x24, 0x38, 0xFF])


def inside(x, y):
    # signes des trois demi-plans (barycentrique), aucun centre sur une arete attendu
    signs = []
    for i in range(3):
        x1, y1 = VERTS[i]
        x2, y2 = VERTS[(i + 1) % 3]
        signs.append((x2 - x1) * (y - y1) - (y2 - y1) * (x - x1))
    if any(s == 0 for s in signs):
        raise SystemExit(f"edge tie at pixel ({x},{y}): {signs}")
    return all(s > 0 for s in signs) or all(s < 0 for s in signs)


def expected_bytes():
    out = bytearray()
    tri = bg = 0
    for y in range(H):
        for x in range(W):
            if inside(x + 0.5, y + 0.5):
                out += TRI
                tri += 1
            else:
                out += BG
                bg += 1
    return bytes(out), tri, bg


if __name__ == "__main__":
    exp, ntri, nbg = expected_bytes()
    print(f"REFERENCE triangle={ntri} background={nbg} total={W * H}")
    if len(sys.argv) == 2 and sys.argv[1] == "--selftest-counts":
        assert (ntri, nbg) == (4608, 11776), "counts differ from Vulkan baseline"
        print("SELFTEST COUNTS OK (= baseline Vulkan 4608/11776)")
        sys.exit(0)
    raw = open(sys.argv[1], "rb").read()
    assert len(raw) == len(exp), f"size {len(raw)} != {len(exp)}"
    mism = sum(1 for i in range(W * H) if raw[i * 4:(i + 1) * 4] != exp[i * 4:(i + 1) * 4])
    first = next((i for i in range(W * H) if raw[i * 4:(i + 1) * 4] != exp[i * 4:(i + 1) * 4]), None)
    print(f"VERIFY pixels={W * H} match={W * H - mism} mismatch={mism}")
    if first is not None:
        print(f"FIRST_MISMATCH index={first} got={raw[first*4:first*4+4].hex()} expected={exp[first*4:first*4+4].hex()}")
    sys.exit(0 if mism == 0 else 1)

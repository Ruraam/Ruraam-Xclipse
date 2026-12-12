#!/usr/bin/env python3
"""CPU self-test for the independent pixel reference generators.

This is what CI runs. It checks that the generators still produce the exact
buffers that were validated on hardware (SHA-256 from expected-sha256.txt),
then feeds a deliberately corrupted buffer to each verifier and requires it
to fail. Hardware probes are never executed here.
"""
import hashlib
import pathlib
import subprocess
import sys
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))

import verify_multiframe  # noqa: E402
import verify_texture  # noqa: E402
import verify_triangle  # noqa: E402
import verify_wayland  # noqa: E402


def sha(data):
    return hashlib.sha256(data).hexdigest()


def expect(label, data, digest):
    got = sha(data)
    if got != digest:
        raise SystemExit(f"FAIL {label}: {got} != {digest}")
    print(f"OK {label}: {got}")


def run_verifier(args):
    return subprocess.run(
        [sys.executable, *args],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        check=False,
    ).returncode


def corrupt(data):
    bad = bytearray(data)
    bad[len(bad) // 2] ^= 0xFF
    return bytes(bad)


def require_failure(label, args, data):
    with tempfile.TemporaryDirectory() as tmp:
        target = pathlib.Path(tmp) / "render.rgba"
        target.write_bytes(corrupt(data))
        rc = run_verifier([*args, str(target)] if "%s" not in args else [a.replace("%s", str(target)) for a in args])
    if rc == 0:
        raise SystemExit(f"FAIL {label}: verifier accepted a corrupted buffer")
    print(f"OK {label}: corrupted buffer rejected (exit {rc})")


def main():
    expect("texture source", verify_texture.texture_bytes(),
           "a4f8042f240406f3e6cfdb8ca7079b6cd137e06c14e67038ce05d73449576176")
    expect("texture render", verify_texture.render_bytes_gl(),
           "5a5657569ab24761d4bffa5112ce50f8d7155fd7c1c20cedfbee4bc03fb1779a")

    triangle, ntri, nbg = verify_triangle.expected_bytes()
    if (ntri, nbg) != (4608, 11776):
        raise SystemExit(f"FAIL triangle counts: {ntri}/{nbg}")
    expect("triangle", triangle,
           "fe9c0b09d806cb0bc598142ddb50b89d24d8188a265e77f85bf82c8fb84190f8")

    expect("multiframe 480x997 frame 0", verify_multiframe.expected_frame(480, 997, 0),
           "b10817834ccd9f9830f0cf982fd11e4daa8a2abf1e8a3ab6abf44091f1e4d06a")
    expect("wayland 64x48", verify_wayland.expected(64, 48),
           "49e26f3ee0ea1f877c4fa2d61b92276b0164bb63a45399aa881074e88d64f4c9")

    require_failure("texture", [str(HERE / "verify_texture.py"), "%s"],
                    verify_texture.render_bytes_gl())
    require_failure("triangle", [str(HERE / "verify_triangle.py"), "%s"], triangle)
    require_failure("wayland", [str(HERE / "verify_wayland.py"), "64", "48", "%s"],
                    verify_wayland.expected(64, 48))

    with tempfile.TemporaryDirectory() as tmp:
        frame = pathlib.Path(tmp) / "frame-000.rgba"
        frame.write_bytes(corrupt(verify_multiframe.expected_frame(64, 48, 0)))
        rc = run_verifier([str(HERE / "verify_multiframe.py"), "64", "48", tmp, "1"])
        if rc == 0:
            raise SystemExit("FAIL multiframe: verifier accepted a corrupted frame")
        print(f"OK multiframe: corrupted frame rejected (exit {rc})")

    print("SELFTEST: all CPU reference generators and negative checks passed")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""
THE GREEN AFTER — landscape heightmap generator (no external deps).

Generates 16-bit grayscale PNG heightmaps for the slice arenas, ready for
UE Landscape mode -> Import from file (settings in PLAY-QUICKSTART.md):

  HM_Ch1_Valley.png  — Ashfall Vale: rolling valley, north rim mountains, river carve
  HM_Ch2_Highway.png — I-9 corridor: gentle terrain with a flat highway band

Height units are CENTIMETERS — import with Z Scale = 1.0.
Run:  python3 setup/MakeLandscapeHeightmaps.py
"""
import math
import os
import struct
import zlib

SIZE = 505                     # 8*63+1 — valid UE landscape resolution
OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "Content", "Heightmaps")


# ---------------------------------------------------------------- noise -----
def _hash(ix: int, iy: int, seed: int) -> float:
    n = ix * 374761393 + iy * 668265263 + seed * 2147483647
    n = (n ^ (n >> 13)) * 1274126177
    n = (n ^ (n >> 16)) & 0x7FFFFFFF
    return (n & 0xFFFF) / float(0xFFFF)


def _smooth(t: float) -> float:
    return t * t * (3.0 - 2.0 * t)


def value_noise(x: float, y: float, seed: int) -> float:
    ix, iy = math.floor(x), math.floor(y)
    fx, fy = _smooth(x - ix), _smooth(y - iy)
    a = _hash(ix, iy, seed)
    b = _hash(ix + 1, iy, seed)
    c = _hash(ix, iy + 1, seed)
    d = _hash(ix + 1, iy + 1, seed)
    return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy


def fbm(x: float, y: float, seed: int, octaves: int = 4) -> float:
    total, amp, freq, norm = 0.0, 1.0, 1.0, 0.0
    for o in range(octaves):
        total += value_noise(x * freq, y * freq, seed + o * 101) * amp
        norm += amp
        amp *= 0.5
        freq *= 2.0
    return total / norm


# ---------------------------------------------------------------- png -------
def write_png16(path: str, width: int, height: int, pixels: list[list[int]]) -> None:
    raw = bytearray()
    for y in range(height):
        raw.append(0)  # filter: none
        row = pixels[y]
        for x in range(width):
            v = max(0, min(65535, row[x]))
            raw += struct.pack(">H", v)
    compressed = zlib.compress(bytes(raw), 6)

    def chunk(tag: bytes, data: bytes) -> bytes:
        c = struct.pack(">I", len(data)) + tag + data
        return c + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", width, height, 16, 0, 0, 0, 0)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", ihdr))
        f.write(chunk(b"IDAT", compressed))
        f.write(chunk(b"IEND", b""))


# ------------------------------------------------------------ terrain -------
def generate_valley() -> list[list[int]]:
    """Ashfall Vale: rolling grass valley, rim mountains N/E, river carve, flat SW home site."""
    px = [[0] * SIZE for _ in range(SIZE)]
    for y in range(SIZE):
        for x in range(SIZE):
            u, v = x / SIZE * 24.0, y / SIZE * 24.0
            h = 1200.0 + fbm(u, v, seed=11) * 1600.0            # base rolling 12-28 m

            # Rim mountains on north + east edges (peak ~110 m)
            edge = max((SIZE - y) / SIZE, x / SIZE)
            rim = _smooth(min(1.0, max(0.0, (edge - 0.72) / 0.28)))
            h += rim * rim * 9000.0 * (0.55 + fbm(u * 2.2, v * 2.2, seed=31))

            # Flatten the settlement bowl around (0.30, 0.72) (SW home site)
            dx, dy = (x - 0.30 * SIZE) / (0.16 * SIZE), (y - 0.72 * SIZE) / (0.16 * SIZE)
            bowl = 1.0 - min(1.0, math.sqrt(dx * dx + dy * dy))
            h -= bowl * bowl * (h - 1400.0) * 0.85

            # Sinuous river: x center follows a sine, carve depth ~9 m
            river_x = 0.55 * SIZE + math.sin(y / SIZE * math.pi * 2.2) * 0.18 * SIZE
            dist = abs(x - river_x)
            carve = _smooth(min(1.0, max(0.0, 1.0 - dist / 45.0)))
            h -= carve * 900.0

            px[y][x] = int(max(100.0, h))
    return px


def generate_highway() -> list[list[int]]:
    """I-9 corridor: gentle plains with a flat band across the middle for the interstate."""
    px = [[0] * SIZE for _ in range(SIZE)]
    for y in range(SIZE):
        for x in range(SIZE):
            u, v = x / SIZE * 18.0, y / SIZE * 18.0
            h = 2200.0 + fbm(u, v, seed=77) * 900.0             # 22-31 m plains

            # Flat highway band at v = 0.5 (blend width ~90 px)
            band = _smooth(min(1.0, abs(y - 0.5 * SIZE) / 90.0))
            h = (2600.0 * (1.0 - band)) + h * band              # corridor fixed at 26 m

            # Wreckage mound (Ch.2 wreckage field dressing) around (0.72, 0.5)
            dx, dy = (x - 0.72 * SIZE) / 60.0, (y - 0.50 * SIZE) / 60.0
            mound = 1.0 - min(1.0, math.sqrt(dx * dx + dy * dy))
            h += max(0.0, mound) * mound * 600.0

            px[y][x] = int(max(100.0, h))
    return px


def main() -> None:
    os.makedirs(OUT_DIR, exist_ok=True)
    jobs = [
        ("HM_Ch1_Valley.png", generate_valley),
        ("HM_Ch2_Highway.png", generate_highway),
    ]
    for name, fn in jobs:
        path = os.path.join(OUT_DIR, name)
        write_png16(path, SIZE, SIZE, fn())
        print(f"wrote {os.path.normpath(path)} ({SIZE}x{SIZE}, 16-bit gray)")


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Generate the 1024x1024 app icon using only Python's standard library.

The PNG is generated in CI so the repository snapshot can remain text-only.
The artwork is original: a neon skyline and a Metal-style triangle.
"""

from __future__ import annotations

import struct
import sys
import zlib
from pathlib import Path

SIZE = 1024
DEFAULT_OUTPUT = (
    Path(__file__).resolve().parents[1]
    / "apps/ipad/Assets.xcassets/AppIcon.appiconset/AppIcon-1024.png"
)


def chunk(kind: bytes, data: bytes) -> bytes:
    return (
        struct.pack(">I", len(data))
        + kind
        + data
        + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
    )


def blend(base: tuple[int, int, int], overlay: tuple[int, int, int], alpha: float) -> tuple[int, int, int]:
    return tuple(round(base[i] * (1.0 - alpha) + overlay[i] * alpha) for i in range(3))


def inside_triangle(x: float, y: float) -> bool:
    # Barycentric sign test for the central triangle.
    ax, ay = 512.0, 190.0
    bx, by = 235.0, 690.0
    cx, cy = 789.0, 690.0
    d1 = (x - bx) * (ay - by) - (ax - bx) * (y - by)
    d2 = (x - cx) * (by - cy) - (bx - cx) * (y - cy)
    d3 = (x - ax) * (cy - ay) - (cx - ax) * (y - ay)
    has_negative = d1 < 0 or d2 < 0 or d3 < 0
    has_positive = d1 > 0 or d2 > 0 or d3 > 0
    return not (has_negative and has_positive)


def pixel(x: int, y: int) -> tuple[int, int, int]:
    vertical = y / (SIZE - 1)
    horizontal = x / (SIZE - 1)

    # Deep blue to violet night gradient.
    color = (
        round(8 + 38 * vertical + 12 * horizontal),
        round(18 + 18 * (1.0 - vertical)),
        round(52 + 76 * vertical),
    )

    # Soft neon glow behind the triangle.
    dx = (x - 512) / 430.0
    dy = (y - 500) / 430.0
    glow = max(0.0, 1.0 - (dx * dx + dy * dy))
    color = blend(color, (0, 190, 255), glow * 0.28)

    # Simple skyline silhouettes.
    buildings = (
        (0, 650, 105, 1024),
        (92, 590, 205, 1024),
        (190, 700, 300, 1024),
        (724, 690, 835, 1024),
        (820, 575, 930, 1024),
        (918, 660, 1024, 1024),
    )
    for left, top, right, bottom in buildings:
        if left <= x < right and top <= y < bottom:
            color = blend(color, (5, 8, 24), 0.82)
            # Deterministic lit windows.
            if (x // 34 + y // 46) % 3 == 0 and x % 34 in range(10, 22) and y % 46 in range(14, 28):
                color = (255, 190, 72)
            break

    # Central triangle with a left-to-right cyan/magenta gradient.
    if inside_triangle(float(x), float(y)):
        color = (
            round(30 + 205 * horizontal),
            round(225 - 105 * vertical),
            round(255 - 35 * horizontal),
        )

    # Bright horizon line.
    if 742 <= y <= 752 and 120 <= x <= 904:
        color = (255, 72, 160)

    return color


def write_png(output: Path) -> None:
    rows = bytearray()
    for y in range(SIZE):
        rows.append(0)  # PNG filter type: none
        for x in range(SIZE):
            rows.extend(pixel(x, y))

    png = b"".join(
        (
            b"\x89PNG\r\n\x1a\n",
            chunk(b"IHDR", struct.pack(">IIBBBBB", SIZE, SIZE, 8, 2, 0, 0, 0)),
            chunk(b"IDAT", zlib.compress(bytes(rows), level=9)),
            chunk(b"IEND", b""),
        )
    )
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(png)


def main() -> int:
    output = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else DEFAULT_OUTPUT
    write_png(output)
    print(f"Generated {output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Derive the embedded LaTete pedalboard skin from the supplied photograph.

The supplied photograph (Assets/source/pedalboard-photo.jpg) is a 1344 x 756
studio shot of four coloured effects pedals on a black board.  LaTete draws its
own live 3D knobs, LEDs and footswitches on top, so this script removes the
photographed controls (including their soft contact shadows) by smoothly
diffusing the surrounding pedal paint across each masked region.  The board,
rails, patch cables and jack sockets are left untouched.

The script needs Python 3 (standard library only) and ffmpeg on PATH.  It is
a one-off asset pipeline tool: the generated JPEG is committed to the
repository as Assets/PedalboardSkin.jpg and embedded at build time, so neither
Python nor ffmpeg is required to build or run the plug-in.

Usage:
    python3 Tools/prepare-pedalboard-skin.py [source.jpg] [output.jpg]
"""

from __future__ import annotations

import math
import subprocess
import sys
from pathlib import Path

WIDTH, HEIGHT = 1344, 756

# Control geometry in image pixels.  The live controls in
# Source/ui/PedalboardPanel.cpp use these exact centres.
KNOB_CENTRES = (
    # Compressor (red)
    (166.5, 255.5), (277.5, 255.5), (222.0, 319.5),
    # Tube drive (orange)
    (466.5, 255.5), (578.5, 257.0), (522.5, 319.5),
    # Modulation (blue)
    (765.5, 259.0), (876.5, 257.5), (821.5, 321.0),
    # Delay + reverb (green)
    (1065.0, 255.5), (1176.0, 255.0), (1120.0, 317.0),
)
LED_CENTRES = (
    (223.5, 419.5), (522.0, 419.5), (820.5, 419.0), (1120.5, 419.0),
)
FOOTSWITCH_CENTRES = (
    (223.5, 470.0), (522.5, 469.5), (821.5, 470.0), (1120.0, 470.0),
)


def read_rgb(ffmpeg: str, path: Path) -> bytearray:
    raw = subprocess.check_output(
        [
            ffmpeg, "-v", "error", "-i", str(path),
            "-frames:v", "1", "-f", "rawvideo", "-pix_fmt", "rgb24", "-",
        ]
    )
    if len(raw) != WIDTH * HEIGHT * 3:
        raise SystemExit(
            f"{path}: expected a {WIDTH}x{HEIGHT} image, got {len(raw)} bytes"
        )
    return bytearray(raw)


def write_jpeg(ffmpeg: str, path: Path, raw: bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    encoder = subprocess.Popen(
        [
            ffmpeg, "-v", "error", "-y",
            "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{WIDTH}x{HEIGHT}", "-i", "-",
            "-frames:v", "1", "-q:v", "2", str(path),
        ],
        stdin=subprocess.PIPE,
    )
    encoder.communicate(raw)
    if encoder.returncode != 0:
        raise SystemExit(f"ffmpeg failed to encode {path}")


def add_ellipse(mask: bytearray, cx: float, cy: float, rx: float, ry: float) -> None:
    x0 = max(0, int(math.floor(cx - rx)))
    x1 = min(WIDTH - 1, int(math.ceil(cx + rx)))
    y0 = max(0, int(math.floor(cy - ry)))
    y1 = min(HEIGHT - 1, int(math.ceil(cy + ry)))
    inv_rx = 1.0 / rx
    inv_ry = 1.0 / ry
    for y in range(y0, y1 + 1):
        dy = (y - cy) * inv_ry
        dy2 = dy * dy
        row = y * WIDTH
        for x in range(x0, x1 + 1):
            dx = (x - cx) * inv_rx
            if dx * dx + dy2 <= 1.0:
                mask[row + x] = 1


def solve_component(raw: bytearray,
                    original: bytes,
                    component: list[int],
                    omega: float = 1.88,
                    max_iterations: int = 320) -> None:
    """Diffuse surrounding paint over one connected masked region (SOR)."""
    member = set(component)

    # Boundary pixels outside the component keep the original photographic
    # paint; pixels on image edges are clamped.
    neighbour_offsets: list[list[int]] = []
    average = [0.0, 0.0, 0.0]
    boundary_count = 0

    for index in component:
        derived: list[int] = []
        x = index % WIDTH
        y = index // WIDTH
        for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
            if nx < 0 or nx >= WIDTH or ny < 0 or ny >= HEIGHT:
                continue
            neighbour = ny * WIDTH + nx
            if neighbour in member:
                derived.append(neighbour * 3)
            else:
                derived.append(neighbour * 3)
                offset = neighbour * 3
                average[0] += original[offset]
                average[1] += original[offset + 1]
                average[2] += original[offset + 2]
                boundary_count += 1
        neighbour_offsets.append(derived)

    if boundary_count == 0:
        return

    for channel in range(3):
        average[channel] /= boundary_count

    # Seed the masked region with the average boundary paint, then relax it
    # until the diffusion converges.
    for index in component:
        offset = index * 3
        raw[offset] = int(round(average[0]))
        raw[offset + 1] = int(round(average[1]))
        raw[offset + 2] = int(round(average[2]))

    component_offsets = [index * 3 for index in component]

    for _ in range(max_iterations):
        max_change = 0.0
        for i, offset in enumerate(component_offsets):
            derived = neighbour_offsets[i]
            if not derived:
                continue
            count = float(len(derived))
            r = float(raw[offset])
            g = float(raw[offset + 1])
            b = float(raw[offset + 2])
            sr = sg = sb = 0.0
            for neighbour_offset in derived:
                sr += raw[neighbour_offset]
                sg += raw[neighbour_offset + 1]
                sb += raw[neighbour_offset + 2]
            target_r = sr / count
            target_g = sg / count
            target_b = sb / count
            nr = r + omega * (target_r - r)
            ng = g + omega * (target_g - g)
            nb = b + omega * (target_b - b)
            change = max(abs(nr - r), abs(ng - g), abs(nb - b))
            if change > max_change:
                max_change = change
            raw[offset] = max(0, min(255, int(round(nr))))
            raw[offset + 1] = max(0, min(255, int(round(ng))))
            raw[offset + 2] = max(0, min(255, int(round(nb))))
        if max_change < 0.05:
            break


def prepare(source: Path, output: Path) -> None:
    ffmpeg = "ffmpeg"
    original = bytes(read_rgb(ffmpeg, source))
    raw = bytearray(original)

    mask = bytearray(WIDTH * HEIGHT)

    # Knobs plus their rim glints and downward contact shadows.
    for cx, cy in KNOB_CENTRES:
        add_ellipse(mask, cx + 0.5, cy + 9.0, 40.0, 49.0)

    # Status LEDs plus dark bezels and glow falloff.
    for cx, cy in LED_CENTRES:
        add_ellipse(mask, cx, cy + 2.0, 22.0, 23.0)

    # Chrome footswitches and their seated shadows.
    for cx, cy in FOOTSWITCH_CENTRES:
        add_ellipse(mask, cx + 1.0, cy + 4.0, 39.0, 41.0)

    # Collect connected components of the mask.
    visited = bytearray(WIDTH * HEIGHT)
    components: list[list[int]] = []
    for start in range(WIDTH * HEIGHT):
        if not mask[start] or visited[start]:
            continue
        stack = [start]
        visited[start] = 1
        component: list[int] = []
        while stack:
            index = stack.pop()
            component.append(index)
            x = index % WIDTH
            y = index // WIDTH
            if x > 0:
                n = index - 1
                if mask[n] and not visited[n]:
                    visited[n] = 1
                    stack.append(n)
            if x < WIDTH - 1:
                n = index + 1
                if mask[n] and not visited[n]:
                    visited[n] = 1
                    stack.append(n)
            if y > 0:
                n = index - WIDTH
                if mask[n] and not visited[n]:
                    visited[n] = 1
                    stack.append(n)
            if y < HEIGHT - 1:
                n = index + WIDTH
                if mask[n] and not visited[n]:
                    visited[n] = 1
                    stack.append(n)
        components.append(component)

    for component in components:
        solve_component(raw, original, component)

    write_jpeg(ffmpeg, output, bytes(raw))
    print(f"Wrote {output} ({WIDTH}x{HEIGHT})")


def main() -> None:
    root = Path(__file__).resolve().parent.parent
    source = (
        Path(sys.argv[1])
        if len(sys.argv) > 1
        else root / "Assets" / "source" / "pedalboard-photo.jpg"
    )
    output = (
        Path(sys.argv[2])
        if len(sys.argv) > 2
        else root / "Assets" / "PedalboardSkin.jpg"
    )

    if not source.is_file():
        raise SystemExit(f"Source photograph not found: {source}")

    prepare(source, output)


if __name__ == "__main__":
    main()

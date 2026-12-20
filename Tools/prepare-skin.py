#!/usr/bin/env python3
"""Derive the embedded LaTete panel skin from the supplied amp photograph.

The supplied photograph (Assets/source/LaTete-source.jpg) shows the complete
amplifier with its original knobs, switches and pilot lamp.  The plug-in draws
its own live, 3D controls on top of the artwork, so this script paints out the
whole control strip (x 232..1198, y 488..583) with brushed dark metal sampled
from the clean areas of the same panel.  Everything else in the photograph --
cabinet, grille, piping, corners, the input jack and the background -- is left
untouched.

The script needs Python 3 (standard library only) and ffmpeg on PATH.  It is a
one-off asset pipeline tool: the generated JPEG is committed to the repository
as Assets/LaTeteSkin.jpg and embedded at build time, so neither Python nor
ffmpeg is required to build or run the plug-in.

Usage:
    python3 Tools/prepare-skin.py [source.jpg] [output.jpg]
"""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path

WIDTH, HEIGHT = 1344, 756

# Control strip to repaint (inclusive pixel coordinates).
STRIP_X0, STRIP_X1, STRIP_Y0, STRIP_Y1 = 232, 1198, 488, 583

# Control-free rows used to sample the horizontal panel gradient and the
# fine brushed-metal texture.
REFERENCE_ROWS = range(468, 485)
TEXTURE_ROWS = range(460, 485)
VERTICAL_REFERENCE_TOP, VERTICAL_REFERENCE_BOTTOM = 480, 568
CLEAN_COLUMNS = (*range(150, 235), *range(948, 974), *range(1184, 1200))


def read_rgb(ffmpeg: str, path: Path) -> bytearray:
    raw = subprocess.check_output(
        [ffmpeg, "-v", "error", "-i", str(path), "-f", "rawvideo", "-pix_fmt", "rgb24", "-"]
    )
    if len(raw) != WIDTH * HEIGHT * 3:
        raise SystemExit(f"{path}: expected a {WIDTH}x{HEIGHT} image, got {len(raw)} bytes")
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


def prepare(source: Path, output: Path) -> None:
    ffmpeg = "ffmpeg"
    raw = read_rgb(ffmpeg, source)
    original = bytes(raw)

    def pixel(x: int, y: int) -> tuple[int, int, int]:
        index = (y * WIDTH + x) * 3
        return original[index], original[index + 1], original[index + 2]

    def put_pixel(x: int, y: int, rgb: tuple[float, float, float]) -> None:
        index = (y * WIDTH + x) * 3
        for channel in range(3):
            raw[index + channel] = max(0, min(255, int(round(rgb[channel]))))

    # 1. High-pass detail of the clean strip above the controls: the fine
    #    horizontal brushing of the brushed-metal panel.
    texture: list[list[tuple[float, float, float]]] = []
    for y in TEXTURE_ROWS:
        row = []
        for x in range(WIDTH):
            centre = pixel(x, y)
            average = [0.0, 0.0, 0.0]
            for dy in range(-2, 3):
                sample = pixel(x, y + dy)
                for channel in range(3):
                    average[channel] += sample[channel] / 5.0
            row.append(tuple(centre[c] - average[c] for c in range(3)))
        texture.append(row)
    texture_rows = len(texture)

    # 2. Horizontal lighting gradient of the panel, lightly smoothed so the
    #    repainted strip has no vertical seams.
    top_profile = []
    for x in range(WIDTH):
        total = [0.0, 0.0, 0.0]
        for y in REFERENCE_ROWS:
            sample = pixel(x, y)
            for channel in range(3):
                total[channel] += sample[channel]
        top_profile.append(tuple(v / len(REFERENCE_ROWS) for v in total))

    smoothed_profile = []
    for x in range(WIDTH):
        total = [0.0, 0.0, 0.0]
        count = 0
        for xx in range(max(0, x - 8), min(WIDTH, x + 9)):
            for channel in range(3):
                total[channel] += top_profile[xx][channel]
            count += 1
        smoothed_profile.append(tuple(v / count for v in total))

    # 3. Gentle top-to-bottom brightness falloff, measured on control-free
    #    columns of the original panel.
    def column_mean(y: int) -> float:
        return sum(sum(pixel(x, y)) for x in CLEAN_COLUMNS) / (3.0 * len(CLEAN_COLUMNS))

    falloff = (column_mean(VERTICAL_REFERENCE_BOTTOM) - column_mean(VERTICAL_REFERENCE_TOP)) / (
        VERTICAL_REFERENCE_BOTTOM - VERTICAL_REFERENCE_TOP
    )

    reference_y = 487.0  # top of the control strip area in the original geometry
    texture_scale = 0.85

    # 4. Repaint the control strip and feather it into the untouched panel at
    #    the top and at both ends.
    for y in range(STRIP_Y0, STRIP_Y1 + 1):
        for x in range(STRIP_X0, STRIP_X1 + 1):
            base = [
                smoothed_profile[x][channel] + falloff * (y - reference_y)
                for channel in range(3)
            ]
            # Offset the texture lookup per column group so neighbouring areas
            # do not share an identical grain pattern.
            grain = texture[(y - STRIP_Y0 + (x // 67) * 5) % texture_rows][x]
            fill = [base[channel] + grain[channel] * texture_scale for channel in range(3)]

            edge = min(
                1.0,
                (x - STRIP_X0 + 1) / 14.0,
                (STRIP_X1 - x + 1) / 14.0,
                (y - STRIP_Y0 + 1) / 3.0,
            )
            current = pixel(x, y)
            put_pixel(x, y, tuple(current[c] * (1.0 - edge) + fill[c] * edge for c in range(3)))

    write_jpeg(ffmpeg, output, bytes(raw))
    print(f"Wrote {output} ({WIDTH}x{HEIGHT})")


def main() -> None:
    root = Path(__file__).resolve().parent.parent
    source = Path(sys.argv[1]) if len(sys.argv) > 1 else root / "Assets" / "source" / "LaTete-source.jpg"
    output = Path(sys.argv[2]) if len(sys.argv) > 2 else root / "Assets" / "LaTeteSkin.jpg"

    if not source.is_file():
        raise SystemExit(f"Source photograph not found: {source}")

    prepare(source, output)


if __name__ == "__main__":
    main()

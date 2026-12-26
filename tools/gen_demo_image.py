#!/usr/bin/env python3
"""Convert the demo image to a 1-bit 460x618 C header for the image page."""
from __future__ import annotations

import argparse
from pathlib import Path

from PIL import Image, ImageOps

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_SRC = ROOT / "tools" / "demo_image.jpg"
OUT = ROOT / "CH32V307VCT" / "User" / "epd_demo_image.h"


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--src", default=str(DEFAULT_SRC))
    parser.add_argument("--width", type=int, default=460)
    parser.add_argument("--height", type=int, default=618)
    args = parser.parse_args()

    im = Image.open(args.src).convert("RGB")
    g = ImageOps.grayscale(im).resize((args.width, args.height), Image.Resampling.LANCZOS)
    g = ImageOps.autocontrast(g)
    bw = g.point(lambda v: 0 if v < 128 else 255).convert("1")
    pix = bw.load()
    row_bytes = (args.width + 7) // 8
    data = []
    for y in range(args.height):
        for bx in range(row_bytes):
            value = 0
            for bit in range(8):
                x = bx * 8 + bit
                if x < args.width and pix[x, y] == 0:
                    value |= 0x80 >> bit
            data.append(value)

    lines = [
        "#ifndef EPD_DEMO_IMAGE_HEADER_H",
        "#define EPD_DEMO_IMAGE_HEADER_H",
        "",
        "#include <stdint.h>",
        "",
        f"#define EPD_DEMO_IMAGE_W {args.width}u",
        f"#define EPD_DEMO_IMAGE_H {args.height}u",
        f"#define EPD_DEMO_IMAGE_ROW_BYTES {row_bytes}u",
        "",
        f"static const uint8_t s_demo_image[{len(data)}] = {{",
    ]
    for i in range(0, len(data), 12):
        lines.append("    " + ", ".join(f"0x{v:02X}u" for v in data[i:i + 12]) + ",")
    lines += ["};", "", "#endif /* EPD_DEMO_IMAGE_HEADER_H */", ""]
    OUT.write_text("\n".join(lines), encoding="utf-8")
    print(f"Wrote {OUT} with {len(data)} bytes")


if __name__ == "__main__":
    main()
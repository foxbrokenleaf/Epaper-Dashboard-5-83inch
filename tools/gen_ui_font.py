#!/usr/bin/env python3
"""Generate epd_ui_font.c from the locally installed SimSun (Songti) font.

The UI uses a 16px Chinese set, full ASCII tables at 10/20/30/40 px, selected
large ASCII tables for the time/date/weather values, and the full-width
Celsius sign at 56/64 px.

Usage:
    python tools/gen_ui_font.py --font C:/Windows/Fonts/simsun.ttc
"""
from __future__ import annotations

import argparse
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
USER = ROOT / "CH32V307VCT" / "User"
OUT = USER / "epd_ui_font.c"
TEMPLATE = ROOT / "tools" / "epd_font_template.c"

# scale -> (pixel size, cell width, advance, height, row bytes)
FULL_ASCII = {
    1: (10, 7, 5, 10, 1),
    2: (20, 12, 10, 20, 2),
    3: (30, 17, 15, 30, 3),
    4: (40, 22, 20, 40, 3),
}

# scale -> (pixel size, cell width, advance, height, row bytes, characters)
LARGE_ASCII = {
    7: (56, 30, 28, 56, 4, "0123456789.C%"),
    8: (64, 34, 32, 64, 5, "0123456789.C%"),
    14: (112, 58, 56, 112, 8, "0123456789:"),
    30: (200, 102, 100, 200, 13, "26"),
}

# Full-width degree-Celsius symbol.  The character is 56/64 px wide, so it is
# not stored in the half-width ASCII tables.
CELSIUS = {
    7: 56,
    8: 64,
}

CN16 = (16, 16, 16, 16, 2)


def utf8_chars() -> set[str]:
    found: set[str] = set()
    files = sorted(USER.glob("*.c")) + sorted(USER.glob("*.h"))
    for p in files:
        try:
            text = p.read_text(encoding="utf-8")
        except UnicodeDecodeError:
            continue
        for ch in text:
            if ord(ch) >= 0x80:
                found.add(ch)
    return found


def render_cell(font: ImageFont.FreeTypeFont, ch: str, cell_w: int,
                cell_h: int) -> bytes:
    image = Image.new("L", (cell_w, cell_h), 255)
    draw = ImageDraw.Draw(image)
    draw.text((0, 0), ch, font=font, fill=0)
    pix = image.load()
    row_bytes = (cell_w + 7) // 8
    out = bytearray()
    for y in range(cell_h):
        for bx in range(row_bytes):
            value = 0
            for bit in range(8):
                x = bx * 8 + bit
                if x < cell_w and pix[x, y] < 128:
                    value |= 0x80 >> bit
            out.append(value)
    return bytes(out)


def emit_bytes(lines: list[str], data: bytes, indent: str = "    ") -> None:
    for i in range(0, len(data), 12):
        chunk = data[i:i + 12]
        lines.append(indent + ", ".join(f"0x{v:02X}u" for v in chunk) + ",")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--font", default=r"C:\Windows\Fonts\simsun.ttc")
    args = parser.parse_args()

    font_path = Path(args.font)
    if not font_path.exists():
        raise SystemExit(f"font not found: {font_path}")

    chinese = sorted(utf8_chars())
    lines: list[str] = []

    for scale, (px, cell_w, adv, height, row_bytes) in FULL_ASCII.items():
        font = ImageFont.truetype(str(font_path), px)
        cell_size = row_bytes * height
        lines.append(f"/* {px}px ASCII, cell {cell_w}x{height}, advance {adv}. */")
        lines.append(f"static const uint8_t s_ascii{px}[95][{cell_size}] = {{")
        for code in range(0x20, 0x7F):
            chunk = render_cell(font, chr(code), cell_w, height)
            lines.append("    {")
            emit_bytes(lines, chunk, "        ")
            lines.append("    },")
        lines.append("};")
        lines.append("")

    for scale, (px, cell_w, adv, height, row_bytes, chars) in LARGE_ASCII.items():
        font = ImageFont.truetype(str(font_path), px)
        cell_size = row_bytes * height
        lines.append(f"/* {px}px ASCII (selected), cell {cell_w}x{height}, advance {adv}. */")
        lines.append(f'static const char s_ascii{px}_chars[] = "{chars}";')
        lines.append(f"static const uint8_t s_ascii{px}[{len(chars)}][{cell_size}] = {{")
        for ch in chars:
            chunk = render_cell(font, ch, cell_w, height)
            lines.append("    {")
            emit_bytes(lines, chunk, "        ")
            lines.append("    },")
        lines.append("};")
        lines.append("")

    for scale, px in CELSIUS.items():
        font = ImageFont.truetype(str(font_path), px)
        chunk = render_cell(font, "\u2103", px, px)
        lines.append(f"/* {px}px Celsius sign, full-width cell. */")
        lines.append(f"static const uint8_t s_celsius{px}[{len(chunk)}] = {{")
        emit_bytes(lines, chunk)
        lines.append("};")
        lines.append("")

    font16 = ImageFont.truetype(str(font_path), CN16[0])
    cn_cell = CN16[4] * CN16[3]
    lines.append(f"/* 16px Chinese, cell {CN16[1]}x{CN16[3]}, advance {CN16[2]}. */")
    lines.append(f"static const uint32_t s_cn16_cp[{len(chinese)}] = {{")
    for i in range(0, len(chinese), 10):
        lines.append("    " + ", ".join(f"0x{ord(c):04X}u" for c in chinese[i:i + 10]) + ",")
    lines.append("};")
    lines.append(f"static const uint8_t s_cn16[{len(chinese)}][{cn_cell}] = {{")
    for ch in chinese:
        chunk = render_cell(font16, ch, CN16[1], CN16[3])
        lines.append("    {")
        emit_bytes(lines, chunk, "        ")
        lines.append("    },")
    lines.append("};")
    lines.append("")

    template = TEMPLATE.read_text(encoding="utf-8")
    data = "\n".join(lines)
    if "/*__FONT_DATA__*/" not in template:
        raise SystemExit("template marker missing")
    output = (
        "/*******************************************************************************\n"
        " * epd_ui_font.c - SimSun (Songti) bitmap glyphs\n"
        " *\n"
        " * Generated by tools/gen_ui_font.py from the locally installed SimSun\n"
        " * font.  Do not edit this file by hand.\n"
        " ******************************************************************************/\n"
        '#include "epd_ui_font.h"\n'
        + template.replace("/*__FONT_DATA__*/", data)
    )
    OUT.write_text(output, encoding="utf-8")
    print(f"Wrote {OUT} with {len(chinese)} Chinese glyphs from {font_path.name}")


if __name__ == "__main__":
    main()
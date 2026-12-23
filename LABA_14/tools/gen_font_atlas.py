"""Bakes a monospaced glyph atlas (PNG + metrics) for the OpenGL HUD.

Usage:
    python tools/gen_font_atlas.py [--font C:/Windows/Fonts/consola.ttf]
                                   [--size 40] [--columns 20]
                                   [--png assets/fonts/hud.png]
                                   [--meta assets/fonts/hud.atlas]
"""

import argparse
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

# Printable ASCII, Cyrillic and a few symbols used by the HUD.
CHARSET = "".join(chr(code) for code in range(32, 127))
CHARSET += "АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ"
CHARSET += "абвгдеёжзийклмнопрстуфхцчшщъыьэюя"
CHARSET += "·—…→↑↓№°±≈"


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--font", default=r"C:\Windows\Fonts\consola.ttf")
    parser.add_argument("--size", type=int, default=40)
    parser.add_argument("--columns", type=int, default=20)
    parser.add_argument("--png", default="assets/fonts/hud.png")
    parser.add_argument("--meta", default="assets/fonts/hud.atlas")
    args = parser.parse_args()

    font_path = Path(args.font)
    if not font_path.exists():
        raise SystemExit(f"font not found: {font_path}")

    font = ImageFont.truetype(str(font_path), args.size)
    ascent, descent = font.getmetrics()

    advances = [font.getlength(char) for char in CHARSET]
    cell_w = max(1, int(max(advances) + 0.999))
    cell_h = ascent + descent + 4

    columns = args.columns
    rows = (len(CHARSET) + columns - 1) // columns
    atlas_w = columns * cell_w
    atlas_h = rows * cell_h

    image = Image.new("RGBA", (atlas_w, atlas_h), (255, 255, 255, 0))
    draw = ImageDraw.Draw(image)

    for index, char in enumerate(CHARSET):
        column = index % columns
        row = index // columns
        x = column * cell_w
        y = row * cell_h + ascent + 2
        draw.text((x, y), char, font=font, fill=(255, 255, 255, 255), anchor="ls")

    png_path = Path(args.png)
    meta_path = Path(args.meta)
    png_path.parent.mkdir(parents=True, exist_ok=True)
    meta_path.parent.mkdir(parents=True, exist_ok=True)

    image.save(png_path, optimize=True)

    meta_path.write_text(
        "\n".join(
            [
                f"font_px={args.size}",
                f"cell_w={cell_w}",
                f"cell_h={cell_h}",
                f"ascent={ascent}",
                f"descent={descent}",
                f"columns={columns}",
                f"chars={CHARSET}",
                "",
            ]
        ),
        encoding="utf-8",
    )

    print(f"atlas {atlas_w}x{atlas_h}, cell {cell_w}x{cell_h}, glyphs {len(CHARSET)}")
    print(f"png  {png_path}")
    print(f"meta {meta_path}")


if __name__ == "__main__":
    main()

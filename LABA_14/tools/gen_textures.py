"""Procedural textures for the desk scene.

Everything is generated locally, so the repository carries only the PNGs.
Usage: python tools/gen_textures.py
"""

from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[1]
TEX = ROOT / "assets" / "textures"

RNG = np.random.default_rng(20241214)
FONT_PATH = r"C:\Windows\Fonts\consola.ttf"


def save(name: str, image: Image.Image) -> None:
    TEX.mkdir(parents=True, exist_ok=True)
    image.save(TEX / name, optimize=True)
    print(f"  {name:24s} {image.width}x{image.height}")


def to_image(array: np.ndarray) -> Image.Image:
    return Image.fromarray(np.clip(array, 0, 255).astype(np.uint8))


def noise(h: int, w: int, octaves: int = 4) -> np.ndarray:
    total = np.zeros((h, w), np.float32)
    amplitude = 1.0
    weight = 0.0
    for octave in range(octaves):
        step = 8 * (2**octave)
        small = RNG.random((max(2, h // step), max(2, w // step))).astype(np.float32)
        layer = Image.fromarray((small * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC)
        total += np.asarray(layer, np.float32) / 255.0 * amplitude
        weight += amplitude
        amplitude *= 0.5
    return total / weight


def font(size: int) -> ImageFont.FreeTypeFont:
    return ImageFont.truetype(FONT_PATH, size)


# --------------------------------------------------------------------------
# Large surfaces
# --------------------------------------------------------------------------

def wood() -> None:
    h = w = 1024
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    n = noise(h, w)

    grain = np.sin(x * 0.030 + 2.6 * n + 1.1 * np.sin(y * 0.012 + 3.0 * n))
    grain = 0.5 + 0.5 * grain
    base = np.array([98, 66, 43], np.float32)
    color = base * (0.60 + 0.48 * grain[..., None])
    color += (n[..., None] - 0.5) * 22.0

    pores = np.sin(y * 1.9 + n * 55.0) * 0.035
    color *= 1.0 + pores[..., None]

    # A few darker knots.
    for _ in range(3):
        cx, cy = RNG.uniform(0, w), RNG.uniform(0, h)
        radius = RNG.uniform(40, 90)
        dist = np.sqrt((x - cx) ** 2 + (y - cy) ** 2)
        knot = np.exp(-(dist / radius) ** 2)
        ring = np.cos(dist * 0.22) * 0.5 + 0.5
        color *= (1.0 - 0.28 * knot * ring)[..., None]

    save("desk_wood.png", to_image(color))


def parquet() -> None:
    h = w = 1024
    image = Image.new("RGB", (w, h), (96, 64, 42))
    draw = ImageDraw.Draw(image)

    plank_w, plank_h = 256, 128
    for row in range(h // plank_h):
        offset = (row % 2) * (plank_w // 2)
        for col in range(-1, w // plank_w + 1):
            x0 = col * plank_w + offset
            tone = 0.78 + 0.34 * RNG.random()
            base = np.array([124, 84, 54], np.float32) * tone
            draw.rectangle([x0, row * plank_h, x0 + plank_w, (row + 1) * plank_h],
                           fill=tuple(int(c) for c in base))

    array = np.asarray(image, np.float32)
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    grain = np.sin(x * 0.05 + noise(h, w) * 8.0) * 0.06
    array *= (0.90 + grain + 0.10 * noise(h, w))[..., None]
    image = to_image(array)
    draw = ImageDraw.Draw(image)

    # Dark seams.
    for row in range(h // plank_h + 1):
        draw.line([(0, row * plank_h), (w, row * plank_h)], fill=(48, 30, 20), width=3)
    for row in range(h // plank_h):
        offset = (row % 2) * (plank_w // 2)
        for col in range(-1, w // plank_w + 1):
            x0 = col * plank_w + offset
            draw.line([(x0, row * plank_h), (x0, (row + 1) * plank_h)],
                      fill=(52, 34, 22), width=3)

    save("floor_parquet.png", image)


def plaster() -> None:
    h = w = 1024
    n = noise(h, w)
    base = np.array([172, 168, 158], np.float32)
    color = base * (0.86 + 0.18 * n[..., None])
    color += (RNG.normal(0, 2.0, (h, w, 1)))

    image = to_image(color)
    draw = ImageDraw.Draw(image)
    for _ in range(9):
        x, y = RNG.uniform(0, w), RNG.uniform(0, h)
        points = [(x, y)]
        for _ in range(RNG.integers(3, 7)):
            x += RNG.uniform(-70, 70)
            y += RNG.uniform(-70, 70)
            points.append((x, y))
        draw.line(points, fill=(138, 134, 126), width=1)

    save("wall_plaster.png", image)


def night_sky() -> None:
    h, w = 512, 512
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    t = y / h
    top = np.array([12, 18, 38], np.float32)
    bottom = np.array([46, 58, 86], np.float32)
    color = top * (1 - t[..., None]) + bottom * t[..., None]

    stars = RNG.random((h, w)) > 0.998
    color[stars] = np.array([220, 225, 255], np.float32)

    moon_y, moon_x = 0.22 * h, 0.30 * w
    dist = np.sqrt((x - moon_x) ** 2 + (y - moon_y) ** 2)
    glow = np.exp(-(dist / 42.0) ** 2) * 0.9
    disk = (dist < 26).astype(np.float32)
    color = color * (1 - disk[..., None]) + np.array([238, 238, 220]) * disk[..., None]
    color += glow[..., None] * np.array([90, 100, 130])

    save("night_sky.png", to_image(color))


# --------------------------------------------------------------------------
# Laptop and screen
# --------------------------------------------------------------------------

def laptop_body() -> None:
    h = w = 512
    x = np.arange(w, dtype=np.float32)[None, :]
    streak = noise(h, w, 3)
    color = np.array([38, 40, 44], np.float32)
    color = color[None, None, :] * (0.92 + 0.16 * streak[..., None])
    color += np.sin(x * 0.7 + streak * 12.0)[..., None] * 3.0
    color[0:4, :, :] *= 0.7
    save("laptop_body.png", to_image(color))


def laptop_keys() -> None:
    w, h = 512, 256
    image = Image.new("RGB", (w, h), (22, 23, 26))
    draw = ImageDraw.Draw(image)

    rows, cols = 5, 14
    margin_x, margin_y = 10, 10
    cell_w = (w - 2 * margin_x) / cols
    cell_h = (h - 2 * margin_y) / rows

    for row in range(rows):
        for col in range(cols):
            x0 = margin_x + col * cell_w + 2
            y0 = margin_y + row * cell_h + 2
            x1 = x0 + cell_w - 4
            y1 = y0 + cell_h - 4
            shade = 58 + int(12 * RNG.random())
            draw.rounded_rectangle([x0, y0, x1, y1], radius=4,
                                   fill=(shade, shade, shade + 4),
                                   outline=(18, 18, 20), width=1)
            draw.line([(x0 + 2, y1 - 2), (x1 - 2, y1 - 2)], fill=(36, 36, 40), width=1)

    # Trackpad area is a separate mesh, but a hint on the texture helps.
    save("laptop_keys.png", image)


def laptop_screen() -> None:
    w, h = 1024, 640
    code_bg = (13, 15, 20)
    image = Image.new("RGB", (w, h), code_bg)
    draw = ImageDraw.Draw(image)

    draw.rectangle([0, 0, w, 34], fill=(27, 30, 40))
    for i, color in enumerate([(235, 95, 85), (235, 190, 80), (110, 200, 120)]):
        draw.ellipse([14 + i * 22, 11, 28 + i * 22, 25], fill=color)

    draw.rectangle([0, 34, 216, h], fill=(20, 23, 32))
    draw.text((18, 52), "EXPLORER", font=font(16), fill=(150, 158, 175))
    files = ["main.cpp", "lighting.glsl", "scene.cpp", "obj_loader.cpp", "README.md"]
    for i, name in enumerate(files):
        y = 86 + i * 26
        if i == 0:
            draw.rectangle([8, y - 3, 208, y + 19], fill=(32, 38, 52))
        draw.text((18, y), ("* " if i == 0 else "  ") + name, font=font(16),
                  fill=(210, 215, 225) if i == 0 else (150, 156, 168))

    small = font(19)
    lines = [
        ("#include <glm/glm.hpp>", (120, 180, 230)),
        ("#include \"lighting.glsl\"", (120, 180, 230)),
        ("", None),
        ("struct Light {", (220, 190, 120)),
        ("    vec3  position;", (210, 215, 225)),
        ("    vec3  direction;", (210, 215, 225)),
        ("    float intensity;", (210, 215, 225)),
        ("    float innerCos;", (210, 215, 225)),
        ("};", (220, 190, 120)),
        ("", None),
        ("vec3 sampleLight(Light l, vec3 p, out vec3 L) {", (220, 190, 120)),
        ("    vec3 toLight = l.position - p;", (210, 215, 225)),
        ("    float d = length(toLight);", (210, 215, 225)),
        ("    L = toLight / d;", (210, 215, 225)),
        ("    return l.color * l.intensity / (d * d);", (210, 215, 225)),
        ("}", (220, 190, 120)),
        ("", None),
        ("// Toon: 3 steps, Rim: fresnel", (110, 170, 120)),
    ]

    x0, y0 = 240, 60
    for index, (text, color) in enumerate(lines):
        y = y0 + index * 26
        draw.text((x0 - 18, y), f"{index + 1:2d}", font=font(15), fill=(80, 86, 100))
        if color and text:
            draw.text((x0 + 14, y), text, font=small, fill=color)

    draw.rectangle([0, h - 26, w, h], fill=(24, 30, 48))
    draw.text((14, h - 23), "line 18, col 42    UTF-8    C++20", font=font(14),
              fill=(150, 170, 210))

    image = image.filter(ImageFilter.GaussianBlur(0.4))
    save("laptop_screen.png", image)


# --------------------------------------------------------------------------
# Tableware and paper
# --------------------------------------------------------------------------

def mug_ceramic() -> None:
    h = w = 512
    n = noise(h, w)
    base = np.array([226, 221, 210], np.float32)
    color = base * (0.94 + 0.08 * n[..., None])
    color += RNG.normal(0, 1.8, (h, w, 1))

    image = to_image(color)
    draw = ImageDraw.Draw(image)
    for y in (96, 108):
        draw.line([(0, y), (w, y)], fill=(122, 150, 190), width=5)
    for _ in range(22):
        cx = RNG.uniform(0, w)
        cy = RNG.choice([102, 410])
        r = RNG.uniform(10, 26)
        draw.arc([cx - r, cy - r, cx + r, cy + r], 200, 340,
                 fill=(122, 150, 190), width=3)

    save("mug_ceramic.png", image)


def coffee() -> None:
    size = 256
    y, x = np.mgrid[0:size, 0:size].astype(np.float32)
    c = (size - 1) / 2
    dist = np.sqrt((x - c) ** 2 + (y - c) ** 2) / (size * 0.5)
    base = np.array([44, 26, 16], np.float32)
    crema = np.array([126, 86, 52], np.float32)
    color = base * (1 - dist[..., None] * 0.4) + crema * (dist[..., None] ** 3) * 0.7
    color += noise(size, size, 3)[..., None] * 10.0
    save("coffee.png", to_image(color))


def paper(grid: bool, seed_offset: int) -> Image.Image:
    w, h = 512, 724
    image = Image.new("RGB", (w, h), (247, 244, 234))
    draw = ImageDraw.Draw(image)
    rng = np.random.default_rng(100 + seed_offset)

    if grid:
        for x in range(0, w, 32):
            draw.line([(x, 0), (x, h)], fill=(202, 218, 228), width=1)
        for y in range(0, h, 32):
            draw.line([(0, y), (w, y)], fill=(202, 218, 228), width=1)
        draw.line([(48, 0), (48, h)], fill=(214, 170, 170), width=2)
    else:
        for y in range(28, h, 36):
            draw.line([(0, y), (w, y)], fill=(190, 205, 220), width=1)

    # Handwritten notes: short wavy strokes plus a few formula-looking lines.
    for _ in range(46):
        x = rng.uniform(60, w - 30)
        y = rng.uniform(40, h - 40)
        points = [(x, y)]
        for _ in range(rng.integers(4, 12)):
            x += rng.uniform(2, 9)
            y += rng.uniform(-4, 4)
            points.append((x, y))
        draw.line(points, fill=(40, 60, 120) if rng.random() < 0.7 else (40, 40, 46),
                  width=1)

    formulas = ["N . L", "R = 2(N.L)N - L", "I = ka + kd(N.L)", "cone: cos(a) > cosA"]
    for i, text in enumerate(formulas):
        draw.text((70, 120 + i * 120 + seed_offset * 8), text, font=font(22),
                  fill=(32, 48, 96))

    return image


def paper_grid() -> None:
    save("paper_grid.png", paper(True, 0))


def paper_lined() -> None:
    save("paper_lined.png", paper(False, 1))


def cover(name: str, rgb: tuple[int, int, int], label: str) -> None:
    w, h = 512, 724
    base = np.array(rgb, np.float32)
    color = base[None, None, :] * (0.92 + 0.12 * noise(h, w)[..., None])
    image = to_image(color)
    draw = ImageDraw.Draw(image)
    draw.rectangle([36, 70, w - 36, 110], outline=(230, 226, 210), width=2)
    draw.text((52, 78), label, font=font(22), fill=(235, 232, 220))
    draw.rectangle([36, h - 130, w - 36, h - 90], outline=(230, 226, 210), width=2)
    draw.text((52, h - 122), "COMPUTER GRAPHICS", font=font(18), fill=(230, 226, 210))
    save(name, image)


# --------------------------------------------------------------------------
# Small props and metals
# --------------------------------------------------------------------------

def brushed_metal(name: str, base_rgb: tuple[int, int, int], vertical: bool = True) -> None:
    h = w = 512
    axis_noise = noise(h, w, 3)
    if vertical:
        axis_noise = np.repeat(axis_noise[:1, :], h, axis=0)
    else:
        axis_noise = np.repeat(axis_noise[:, :1], w, axis=1)
    streak = noise(h, w, 5) * 0.12
    color = np.array(base_rgb, np.float32)[None, None, :] * (0.90 + 0.18 * axis_noise[..., None])
    color += streak[..., None] * 22.0
    color = np.clip(color, 0, 255)
    save(name, to_image(color))


def lamp_metal() -> None:
    brushed_metal("lamp_metal.png", (128, 130, 134), vertical=True)


def lamp_inner() -> None:
    h = w = 256
    color = np.array([236, 230, 214], np.float32)[None, None, :] * (0.92 + 0.1 * noise(h, w)[..., None])
    save("lamp_inner.png", to_image(color))


def bulb() -> None:
    size = 128
    y, x = np.mgrid[0:size, 0:size].astype(np.float32)
    c = (size - 1) / 2
    dist = np.clip(np.sqrt((x - c) ** 2 + (y - c) ** 2) / c, 0, 1)
    color = np.array([255, 228, 160], np.float32) * (1.0 - 0.55 * dist[..., None])
    save("bulb.png", to_image(color))


def plastic(name: str, rgb: tuple[int, int, int]) -> None:
    h = w = 256
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    color = np.array(rgb, np.float32)[None, None, :] * (0.9 + 0.12 * noise(h, w)[..., None])
    highlight = np.exp(-((x - w * 0.24) / (w * 0.05)) ** 2) * 40.0
    color += highlight[..., None]
    save(name, to_image(color))


def main() -> None:
    TEX.mkdir(parents=True, exist_ok=True)
    print("textures:")
    wood()
    parquet()
    plaster()
    night_sky()
    laptop_body()
    laptop_keys()
    laptop_screen()
    mug_ceramic()
    coffee()
    paper_grid()
    paper_lined()
    cover("cover_blue.png", (40, 56, 92), "КОНСПЕКТ")
    cover("cover_red.png", (112, 44, 46), "ФОРМУЛЫ")
    brushed_metal("metal_dark.png", (92, 94, 100), vertical=False)
    lamp_metal()
    lamp_inner()
    bulb()
    plastic("pen_blue.png", (38, 62, 132))
    plastic("marker_orange.png", (222, 132, 40))


if __name__ == "__main__":
    main()

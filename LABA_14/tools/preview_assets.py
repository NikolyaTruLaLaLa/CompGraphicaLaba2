"""Renders simple flat-shaded previews of the generated models and textures.

The previewer is intentionally small: orthographic camera, z-buffer, average
texture colour per material. It is only a sanity check for geometry and
material assignment before the real OBJ loader exists.

Usage: python tools/preview_assets.py
"""

import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
MODELS = ROOT / "assets" / "models"
TEX = ROOT / "assets" / "textures"
DOCS = ROOT / "docs"
FONT = ImageFont.truetype(r"C:\Windows\Fonts\consola.ttf", 15)


def load_mtl(path: Path):
    materials = {}
    current = None
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        parts = line.split()
        if not parts:
            continue
        if parts[0] == "newmtl":
            current = parts[1]
            materials[current] = {"kd": (1, 1, 1), "ke": (0, 0, 0), "tex": None}
        elif current and parts[0] == "Kd":
            materials[current]["kd"] = tuple(float(x) for x in parts[1:4])
        elif current and parts[0] == "Ke":
            materials[current]["ke"] = tuple(float(x) for x in parts[1:4])
        elif current and parts[0] == "map_Kd":
            materials[current]["tex"] = parts[1]
    return materials


def average_color(path: Path):
    if path is None or not path.exists():
        return None
    image = Image.open(path).convert("RGB")
    return np.asarray(image.resize((1, 1), Image.BILINEAR), np.float32)[0, 0]


def load_obj(path: Path):
    positions, normals, uvs = [], [], []
    faces, face_materials = [], []
    current = None
    mtllib = None
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        parts = line.split()
        if not parts:
            continue
        if parts[0] == "v":
            positions.append(tuple(float(x) for x in parts[1:4]))
        elif parts[0] == "vn":
            normals.append(tuple(float(x) for x in parts[1:4]))
        elif parts[0] == "vt":
            uvs.append(tuple(float(x) for x in parts[1:3]))
        elif parts[0] == "mtllib":
            mtllib = parts[1]
        elif parts[0] == "usemtl":
            current = parts[1]
        elif parts[0] == "f":
            idx = []
            for token in parts[1:]:
                chunks = token.split("/")
                vi = int(chunks[0]) - 1
                ti = int(chunks[1]) - 1 if len(chunks) > 1 and chunks[1] else vi
                ni = int(chunks[2]) - 1 if len(chunks) > 2 and chunks[2] else vi
                idx.append((vi, ti, ni))
            for i in range(1, len(idx) - 1):
                faces.append((idx[0], idx[i], idx[i + 1]))
                face_materials.append(current)
    materials = load_mtl(path.with_name(mtllib)) if mtllib else {}
    return positions, normals, uvs, faces, face_materials, materials


def render(name: str, size: int):
    positions, normals, uvs, faces, face_materials, materials = load_obj(
        MODELS / f"{name}.obj")
    if not faces:
        raise SystemExit(f"empty model {name}")

    points = np.asarray(positions, np.float64)
    center = (points.min(axis=0) + points.max(axis=0)) * 0.5
    radius = float(np.max(points.max(axis=0) - points.min(axis=0))) * 0.5

    direction = np.array([1.0, 0.62, 1.15])
    direction /= np.linalg.norm(direction)
    eye = center + direction * (radius * 4.0)
    forward = -direction
    right = np.cross(forward, np.array([0.0, 1.0, 0.0]))
    right /= np.linalg.norm(right)
    up = np.cross(right, forward)

    local = points - center
    sx = local @ right
    sy = local @ up
    depth = (points - eye) @ forward

    extent = max(np.max(np.abs(sx)), np.max(np.abs(sy)), 1e-6)
    scale = size * 0.42 / extent

    px = size * 0.5 + sx * scale
    py = size * 0.5 - sy * scale

    background = np.array([30, 34, 42], np.uint8)
    image = np.zeros((size, size, 3), np.uint8)
    image[:, :] = background
    zbuf = np.full((size, size), np.inf, np.float32)

    light = np.array([-0.35, 0.85, 0.55])
    light /= np.linalg.norm(light)

    textures = {}
    for material_name, material in materials.items():
        if material["tex"]:
            path = (MODELS / material["tex"]).resolve()
            if path.exists():
                textures[material_name] = np.asarray(Image.open(path).convert("RGB"), np.float32)

    for face, material_name in zip(faces, face_materials):
        (a, ta, na), (b, tb, nb), (c, tc, nc) = face
        if a == b or b == c or a == c:
            continue

        tri = [(px[a], py[a], depth[a]), (px[b], py[b], depth[b]), (px[c], py[c], depth[c])]
        min_x = max(int(math.floor(min(v[0] for v in tri))), 0)
        max_x = min(int(math.ceil(max(v[0] for v in tri))), size - 1)
        min_y = max(int(math.floor(min(v[1] for v in tri))), 0)
        max_y = min(int(math.ceil(max(v[1] for v in tri))), size - 1)
        if min_x > max_x or min_y > max_y:
            continue

        x0, y0, z0 = tri[0]
        x1, y1, z1 = tri[1]
        x2, y2, z2 = tri[2]
        denominator = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2)
        if abs(denominator) < 1e-9:
            continue

        xs = np.arange(min_x, max_x + 1, dtype=np.float32)
        ys = np.arange(min_y, max_y + 1, dtype=np.float32)
        gx, gy = np.meshgrid(xs, ys)

        w0 = ((y1 - y2) * (gx - x2) + (x2 - x1) * (gy - y2)) / denominator
        w1 = ((y2 - y0) * (gx - x2) + (x0 - x2) * (gy - y2)) / denominator
        w2 = 1.0 - w0 - w1
        mask = (w0 >= -1e-4) & (w1 >= -1e-4) & (w2 >= -1e-4)
        if not np.any(mask):
            continue

        z = w0 * z0 + w1 * z1 + w2 * z2
        region = (slice(min_y, max_y + 1), slice(min_x, max_x + 1))
        target = zbuf[region]
        better = mask & (z < target)
        if not np.any(better):
            continue

        target[better] = z[better]
        zbuf[region] = target

        normal = np.asarray(normals[na], np.float32) + np.asarray(normals[nb], np.float32) + \
            np.asarray(normals[nc], np.float32)
        length = np.linalg.norm(normal)
        normal = normal / length if length > 1e-9 else np.array([0, 1, 0], np.float32)
        lambert = 0.22 + 0.78 * max(float(normal @ light), 0.0)

        u = w0 * uvs[ta][0] + w1 * uvs[tb][0] + w2 * uvs[tc][0]
        v = w0 * uvs[ta][1] + w1 * uvs[tb][1] + w2 * uvs[tc][1]

        material = materials[material_name]
        texture = textures.get(material_name)
        if texture is not None:
            height, width = texture.shape[:2]
            iu = np.clip(((u % 1.0) * (width - 1)).astype(np.int32), 0, width - 1)
            iv = np.clip(((1.0 - (v % 1.0)) * (height - 1)).astype(np.int32), 0, height - 1)
            base = texture[iv, iu]
        else:
            base = np.broadcast_to(np.array(material["kd"], np.float32) * 220.0,
                                   (u.shape[0], u.shape[1], 3))

        color = np.clip(base * lambert, 0, 255)
        emissive = np.array(material["ke"], np.float32)
        if np.max(emissive) > 0.05:
            color = np.clip(base * 0.55 + emissive * 160.0, 0, 255)

        region_pixels = image[region]
        region_pixels[better] = color[better].astype(np.uint8)
        image[region] = region_pixels

    return Image.fromarray(image, "RGB")


def model_sheet() -> None:
    names = ["desk", "floor", "wall", "laptop", "mug",
             "notebook_a", "notebook_b", "pen", "marker", "lamp"]
    cell = 340
    label_h = 28
    columns = 4
    rows = (len(names) + columns - 1) // columns

    sheet = Image.new("RGB", (columns * cell, rows * (cell + label_h)), (18, 20, 26))
    draw = ImageDraw.Draw(sheet)

    for index, name in enumerate(names):
        image = render(name, cell)
        column = index % columns
        row = index // columns
        x = column * cell
        y = row * (cell + label_h)
        sheet.paste(image, (x, y))
        draw.text((x + 10, y + cell + 5), name, font=FONT, fill=(220, 226, 235))

    DOCS.mkdir(parents=True, exist_ok=True)
    sheet.save(DOCS / "models_sheet.png", optimize=True)
    print("docs/models_sheet.png")


def texture_sheet() -> None:
    files = sorted(TEX.glob("*.png"))
    cell = 190
    label_h = 24
    columns = 5
    rows = (len(files) + columns - 1) // columns
    sheet = Image.new("RGB", (columns * cell, rows * (cell + label_h)), (24, 26, 32))
    draw = ImageDraw.Draw(sheet)

    for index, path in enumerate(files):
        image = Image.open(path).convert("RGB")
        image.thumbnail((cell - 12, cell - 12), Image.LANCZOS)
        column = index % columns
        row = index // columns
        x = column * cell
        y = row * (cell + label_h)
        sheet.paste(image, (x + (cell - image.width) // 2, y + 6))
        draw.text((x + 6, y + cell + 2), path.stem, font=FONT, fill=(210, 216, 225))

    DOCS.mkdir(parents=True, exist_ok=True)
    sheet.save(DOCS / "textures_sheet.png", optimize=True)
    print("docs/textures_sheet.png")


if __name__ == "__main__":
    model_sheet()
    texture_sheet()

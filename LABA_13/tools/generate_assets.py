#!/usr/bin/env python3
"""Генератор ассетов для «Пончиковой солнечной системы» (ЛАБА 13).

Скрипт создаёт:
  models/donut.obj        — центральный объект (тор с глазурью), > 1000 полигонов
  models/star_cookie.obj  — орбитальные «печеньки-звёздочки», > 1000 полигонов
  textures/donut.png      — бесшовная по горизонтали текстура глазури с посыпкой
  textures/cookie.png     — текстура печенья с розовой глазурью и посыпкой

Запуск из каталога LABA_13:
    python tools/generate_assets.py
"""

from __future__ import annotations

import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
MODELS = ROOT / "models"
TEXTURES = ROOT / "textures"
MODELS.mkdir(exist_ok=True)
TEXTURES.mkdir(exist_ok=True)

SPRINKLE_COLORS = [
    (255, 228, 94),   # лимонный
    (77, 232, 255),   # голубой
    (255, 248, 240),  # белый
    (255, 179, 71),   # оранжевый
    (103, 255, 179),  # мятный
    (177, 140, 255),  # сиреневый
    (255, 90, 90),    # красный
]


# ---------------------------------------------------------------------------
# Вспомогательные функции
# ---------------------------------------------------------------------------

def smoothstep(edge0, edge1, x):
    t = np.clip((x - edge0) / (edge1 - edge0 + 1e-9), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def blurred_noise(width: int, height: int, radius: float, seed: int) -> np.ndarray:
    rng = np.random.default_rng(seed)
    noise = rng.integers(0, 256, size=(height, width), dtype=np.uint8)
    image = Image.fromarray(noise, mode="L").filter(ImageFilter.GaussianBlur(radius))
    arr = np.asarray(image, dtype=np.float32) / 255.0
    arr = (arr - arr.min()) / (arr.max() - arr.min() + 1e-6)
    return arr


def draw_capsule(draw: ImageDraw.ImageDraw, x: float, y: float, length: float, width: float,
                 angle: float, color, shadow: bool = False) -> None:
    dx = math.cos(angle) * length * 0.5
    dy = math.sin(angle) * length * 0.5
    x0, y0 = x - dx, y - dy
    x1, y1 = x + dx, y + dy
    if shadow:
        offset = 2.0
        fill = (40, 16, 30, 80)
        draw.line([(x0 + offset, y0 + offset), (x1 + offset, y1 + offset)], fill=fill,
                  width=int(round(width)))
        r = width * 0.5
        for px, py in ((x0 + offset, y0 + offset), (x1 + offset, y1 + offset)):
            draw.ellipse((px - r, py - r, px + r, py + r), fill=fill)
    else:
        draw.line([(x0, y0), (x1, y1)], fill=color, width=int(round(width)))
        r = width * 0.5
        for px, py in ((x0, y0), (x1, y1)):
            draw.ellipse((px - r, py - r, px + r, py + r), fill=color)


# ---------------------------------------------------------------------------
# Текстура пончика
# ---------------------------------------------------------------------------

def make_donut_texture() -> None:
    width, height = 1024, 512
    ys, xs = np.mgrid[0:height, 0:width].astype(np.float32)
    u = (xs + 0.5) / width                       # горизонталь (0..1), повторяется 4 раза
    t = 1.0 - (ys + 0.5) / height                # вертикаль в OpenGL-координатах
    v = t                                        # 0..1 вдоль трубки тора

    noise_large = blurred_noise(width, height, 28.0, 11)
    noise_small = blurred_noise(width, height, 5.0, 12)
    noise_fine = blurred_noise(width, height, 1.2, 13)

    # Тесто: тёплый золотисто-коричневый цвет с неоднородной прожаркой.
    dough_light = np.array([228, 166, 94], dtype=np.float32)
    dough_dark = np.array([168, 103, 48], dtype=np.float32)
    mix = np.clip(0.45 + 0.45 * (noise_large - 0.5) + 0.25 * (noise_small - 0.5), 0.0, 1.0)
    dough = dough_dark[None, None, :] * (1.0 - mix[..., None]) + dough_light[None, None, :] * mix[..., None]
    dough *= (0.90 + 0.18 * noise_fine[..., None])

    # Глазурь занимает верхнюю половину трубки тора (вокруг t = 0.25).
    # Край глазури волнообразный и бесшовный по горизонтали.
    edge = (0.262
            + 0.026 * np.sin(2.0 * np.pi * (u * 5.0) + 0.3)
            + 0.016 * np.sin(2.0 * np.pi * (u * 9.0) + 1.4)
            + 0.010 * np.sin(2.0 * np.pi * (u * 14.0) + 2.2))
    d = np.abs(((v - 0.25 + 0.5) % 1.0) - 0.5)
    glaze_mask = smoothstep(edge + 0.005, edge - 0.005, d)
    shadow_mask = smoothstep(edge + 0.024, edge + 0.002, d) * (1.0 - glaze_mask)

    # Тень от края глазури на тесте.
    dough = dough * (1.0 - 0.34 * shadow_mask[..., None])
    # Лёгкое подрумянивание у нижней части (снизу пончик темнее).
    under = np.abs(((v - 0.75 + 0.5) % 1.0) - 0.5)
    dough *= (0.86 + 0.16 * smoothstep(0.36, 0.08, under))[..., None]

    # Розовая глазурь: градиент от насыщенного малинового к нежному розовому.
    grad = np.clip(d / 0.31, 0.0, 1.0)
    glaze_center = np.array([255, 70, 150], dtype=np.float32)
    glaze_edge = np.array([255, 148, 202], dtype=np.float32)
    glaze = glaze_center[None, None, :] * (1.0 - grad[..., None]) + glaze_edge[None, None, :] * grad[..., None]
    glaze *= (0.94 + 0.10 * noise_large[..., None] + 0.05 * noise_small[..., None])

    # Мягкие блики на глазури.
    sheen = np.exp(-(((v - 0.25 + 0.035) / 0.035) ** 2)) * (0.55 + 0.45 * np.sin(2.0 * np.pi * u * 3.0 + 0.7) ** 2)
    glaze += (sheen * 24.0)[..., None] * np.array([1.0, 0.95, 0.98], dtype=np.float32)
    # Тонкая более тёмная кромка глазури.
    rim = smoothstep(edge - 0.014, edge, d) * glaze_mask
    glaze *= (1.0 - 0.16 * rim[..., None])

    img = dough * (1.0 - glaze_mask[..., None]) + glaze * glaze_mask[..., None]
    base = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8), mode="RGB").convert("RGBA")

    # Посыпка поверх глазури.
    rng = np.random.default_rng(2026)
    overlay = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    draw = ImageDraw.Draw(overlay)

    # Маска глазури в пикселях для обрезки посыпки.
    mask_arr = np.clip(glaze_mask * 255.0, 0, 255).astype(np.uint8)
    glaze_pixels = Image.fromarray(mask_arr, mode="L").filter(ImageFilter.MinFilter(9))

    placed = 0
    attempts = 0
    while placed < 190 and attempts < 6000:
        attempts += 1
        sx = rng.uniform(0.0, width)
        sy_px = int(rng.uniform(0.0, height))
        iy = min(height - 1, max(0, height - 1 - sy_px))  # координата строки изображения
        # В numpy строка 0 — верх изображения; переведём v в строку.
        row = int(np.clip((1.0 - rng.uniform(0.0, 1.0)) * height, 0, height - 1))
        col = int(sx) % width
        if glaze_pixels.getpixel((col, row)) == 0:
            continue
        angle = rng.uniform(0.0, math.pi)
        length = rng.uniform(16.0, 34.0)
        thick = rng.uniform(6.5, 9.5)
        color = (*SPRINKLE_COLORS[rng.integers(len(SPRINKLE_COLORS))], 255)
        cx = (col + 0.5)
        cy = row + 0.5
        for shift in (-width, 0, width):
            draw_capsule(draw, cx + shift, cy, length, thick, angle, color, shadow=True)
        for shift in (-width, 0, width):
            draw_capsule(draw, cx + shift, cy, length, thick, angle, color, shadow=False)
        # Блик на посыпке.
        if length > 18:
            hx = cx - math.cos(angle) * length * 0.18
            hy = cy - math.sin(angle) * length * 0.18
            for shift in (-width, 0, width):
                draw.ellipse((hx + shift - 1.4, hy - 3.2, hx + shift + 1.4, hy - 0.8),
                             fill=(255, 255, 255, 115))
        placed += 1

    # Мелкие сахарные крупинки.
    for _ in range(420):
        col = int(rng.integers(width))
        row = int(rng.integers(height))
        if glaze_pixels.getpixel((col, row)) == 0:
            continue
        r = float(rng.uniform(0.7, 1.9))
        a = int(rng.integers(80, 180))
        draw.ellipse((col - r, row - r, col + r, row + r), fill=(255, 255, 255, a))

    # Обрезаем посыпку маской глазури, чтобы ничего не свисало на тесто.
    overlay_arr = np.asarray(overlay, dtype=np.uint16)
    mask = glaze_pixels_to_array(glaze_mask, width, height)
    overlay_arr[..., 3] = overlay_arr[..., 3] * mask // 255
    overlay = Image.fromarray(overlay_arr.astype(np.uint8), mode="RGBA")
    base.alpha_composite(overlay)

    base.convert("RGB").save(TEXTURES / "donut.png", optimize=True)
    print("textures/donut.png:", base.size, "sprinkles:", placed)


def glaze_pixels_to_array(glaze_mask: np.ndarray, width: int, height: int) -> np.ndarray:
    mask = np.clip(glaze_mask * 255.0, 0, 255).astype(np.uint8)
    img = Image.fromarray(mask, mode="L").filter(ImageFilter.MinFilter(9))
    return np.asarray(img, dtype=np.float32)


# ---------------------------------------------------------------------------
# Текстура печенья-звёздочки
# ---------------------------------------------------------------------------

def star_points(cx: float, cy: float, outer_r: float, inner_r: float, count: int = 5) -> list[tuple[float, float]]:
    points: list[tuple[float, float]] = []
    for k in range(count):
        tip_a = -math.pi / 2.0 + k * 2.0 * math.pi / count
        val_a = tip_a + math.pi / count
        points.append((cx + outer_r * math.cos(tip_a), cy + outer_r * math.sin(tip_a)))
        points.append((cx + inner_r * math.cos(val_a), cy + inner_r * math.sin(val_a)))
    return points


def make_cookie_texture() -> None:
    width = height = 1024
    ys, xs = np.mgrid[0:height, 0:width].astype(np.float32)
    px = (xs + 0.5) / width
    py = (ys + 0.5) / height
    # Координаты модели: x справа, z вниз по экрану.
    nx = (px - 0.5) * 2.3
    nz = (py - 0.5) * 2.3
    radius = np.sqrt(nx * nx + nz * nz)

    noise_large = blurred_noise(width, height, 26.0, 31)
    noise_small = blurred_noise(width, height, 5.0, 32)
    noise_fine = blurred_noise(width, height, 1.0, 33)

    # Золотистое печенье.
    cookie_light = np.array([235, 181, 111], dtype=np.float32)
    cookie_dark = np.array([177, 108, 52], dtype=np.float32)
    mix = np.clip(0.55 + 0.35 * (noise_large - 0.5) + 0.25 * (noise_small - 0.5), 0.0, 1.0)
    cookie = cookie_dark[None, None, :] * (1.0 - mix[..., None]) + cookie_light[None, None, :] * mix[..., None]
    cookie *= (0.90 + 0.18 * noise_fine[..., None])
    # Подрумяненный край.
    cookie *= (1.06 - 0.20 * np.clip(radius / 1.15, 0.0, 1.0))[..., None]
    base = Image.fromarray(np.clip(cookie, 0, 255).astype(np.uint8), mode="RGB").convert("RGBA")

    # Маска глазури в форме звезды (скруглённые лучи через blur + threshold).
    cx = cy = width / 2.0
    scale_px = width / 2.3
    icing_pts = star_points(cx, cy, 0.95 * scale_px, 0.43 * scale_px)
    mask_img = Image.new("L", (width, height), 0)
    ImageDraw.Draw(mask_img).polygon(icing_pts, fill=255)
    mask_img = mask_img.filter(ImageFilter.GaussianBlur(13.0))
    mask_arr = np.asarray(mask_img, dtype=np.float32) / 255.0
    # Мягкое скругление острых углов: порог + лёгкое размытие.
    mask_arr = smoothstep(0.42, 0.58, mask_arr)
    mask_img = Image.fromarray(np.clip(mask_arr * 255.0, 0, 255).astype(np.uint8), mode="L")

    # Тень от глазури на печенье.
    shadow_img = mask_img.filter(ImageFilter.GaussianBlur(9.0))
    shadow_arr = np.asarray(shadow_img, dtype=np.float32) / 255.0
    base_arr = np.asarray(base.convert("RGB"), dtype=np.float32)
    base_arr *= (1.0 - 0.30 * np.clip(shadow_arr - mask_arr, 0.0, 1.0))[..., None]

    # Градиент глазури: от светлого центра к насыщенному малиновому краю.
    center = np.array([255, 156, 210], dtype=np.float32)
    edge = np.array([255, 58, 150], dtype=np.float32)
    grad = np.clip(radius / 0.95, 0.0, 1.0)
    icing = center[None, None, :] * (1.0 - grad[..., None]) + edge[None, None, :] * grad[..., None]
    icing *= (0.94 + 0.10 * noise_large[..., None] + 0.05 * noise_small[..., None])

    # Блик в верхней левой части глазури.
    sheen = np.exp(-(((nx + 0.18) / 0.34) ** 2 + ((nz + 0.32) / 0.15) ** 2))
    icing += (sheen * 34.0)[..., None]
    # Более тёмный ободок по краю глазури.
    inner = np.asarray(mask_img.filter(ImageFilter.MinFilter(15)), dtype=np.float32) / 255.0
    rim = np.clip(mask_arr - inner, 0.0, 1.0)
    icing *= (1.0 - 0.22 * rim[..., None])

    img = base_arr * (1.0 - mask_arr[..., None]) + icing * mask_arr[..., None]
    base = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8), mode="RGB").convert("RGBA")

    # Посыпка внутри глазури.
    rng = np.random.default_rng(777)
    overlay = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    draw = ImageDraw.Draw(overlay)
    safe_mask = np.asarray(mask_img.filter(ImageFilter.MinFilter(21)), dtype=np.uint8)

    placed = 0
    attempts = 0
    while placed < 200 and attempts < 8000:
        attempts += 1
        x = float(rng.uniform(0, width))
        y = float(rng.uniform(0, height))
        if safe_mask[int(y), int(x)] < 128:
            continue
        angle = rng.uniform(0.0, math.pi)
        length = rng.uniform(15.0, 32.0)
        thick = rng.uniform(6.5, 9.5)
        color = (*SPRINKLE_COLORS[rng.integers(len(SPRINKLE_COLORS))], 255)
        draw_capsule(draw, x, y, length, thick, angle, color, shadow=True)
        draw_capsule(draw, x, y, length, thick, angle, color, shadow=False)
        if length > 18:
            hx = x - math.cos(angle) * length * 0.18
            hy = y - math.sin(angle) * length * 0.18
            draw.ellipse((hx - 1.4, hy - 3.2, hx + 1.4, hy - 0.8), fill=(255, 255, 255, 115))
        placed += 1

    for _ in range(380):
        x = float(rng.uniform(0, width))
        y = float(rng.uniform(0, height))
        if safe_mask[int(y), int(x)] < 128:
            continue
        r = float(rng.uniform(0.8, 2.0))
        a = int(rng.integers(80, 175))
        draw.ellipse((x - r, y - r, x + r, y + r), fill=(255, 255, 255, a))

    overlay_arr = np.asarray(overlay, dtype=np.float32)
    soften = np.asarray(mask_img.filter(ImageFilter.GaussianBlur(1.5)), dtype=np.float32) / 255.0
    overlay_arr[..., 3] *= soften
    overlay = Image.fromarray(np.clip(overlay_arr, 0, 255).astype(np.uint8), mode="RGBA")
    base.alpha_composite(overlay)

    base.convert("RGB").save(TEXTURES / "cookie.png", optimize=True)
    print("textures/cookie.png:", base.size, "sprinkles:", placed)


# ---------------------------------------------------------------------------
# OBJ: пончик (тор)
# ---------------------------------------------------------------------------

def make_donut_obj() -> None:
    major_segments = 48
    minor_segments = 24
    R = 1.0
    r = 0.46
    uv_repeat_u = 4.0

    vertices: list[tuple[float, float, float, float, float, float, float, float]] = []
    # вершина: x y z, затем u v, затем nx ny nz
    def vid(i: int, j: int) -> int:
        return i * (minor_segments + 1) + j

    for i in range(major_segments + 1):
        u = 2.0 * math.pi * i / major_segments
        for j in range(minor_segments + 1):
            v = 2.0 * math.pi * j / minor_segments
            cv, sv = math.cos(v), math.sin(v)
            cu, su = math.cos(u), math.sin(u)
            x = (R + r * cv) * cu
            y = r * sv
            z = (R + r * cv) * su
            nx, ny, nz = cv * cu, sv, cv * su
            tu = uv_repeat_u * i / major_segments
            tv = j / minor_segments
            vertices.append((x, y, z, tu, tv, nx, ny, nz))

    faces: list[tuple[int, int, int, int]] = []
    for i in range(major_segments):
        for j in range(minor_segments):
            a = vid(i, j)
            b = vid(i + 1, j)
            c = vid(i + 1, j + 1)
            d = vid(i, j + 1)
            # Проверяем ориентацию по аналитической нормали в вершине a.
            pa = vertices[a]
            pb = vertices[b]
            pd = vertices[d]
            e1 = (pb[0] - pa[0], pb[1] - pa[1], pb[2] - pa[2])
            e2 = (pd[0] - pa[0], pd[1] - pa[1], pd[2] - pa[2])
            cross = (e1[1] * e2[2] - e1[2] * e2[1],
                     e1[2] * e2[0] - e1[0] * e2[2],
                     e1[0] * e2[1] - e1[1] * e2[0])
            dot = cross[0] * pa[5] + cross[1] * pa[6] + cross[2] * pa[7]
            if dot >= 0:
                faces.append((a, b, c, d))
            else:
                faces.append((a, d, c, b))

    write_obj(MODELS / "donut.obj",
              "Glazed donut (torus) for the central object of the Donut Solar System",
              vertices, faces)


# ---------------------------------------------------------------------------
# OBJ: печенье-звёздочка (пухлая 3D-звезда)
# ---------------------------------------------------------------------------

def make_star_cookie_obj() -> None:
    tips = 5
    subdivisions = 6
    outer_r = 1.0
    inner_r = 0.45

    # Граница звезды в плоскости XZ, против часовой стрелки в координатах (x, z).
    coarse: list[tuple[float, float]] = []
    for k in range(tips):
        tip_a = -math.pi / 2.0 + k * 2.0 * math.pi / tips
        val_a = tip_a + math.pi / tips
        coarse.append((outer_r * math.cos(tip_a), outer_r * math.sin(tip_a)))
        coarse.append((inner_r * math.cos(val_a), inner_r * math.sin(val_a)))

    boundary: list[tuple[float, float]] = []
    for k in range(len(coarse)):
        p0 = coarse[k]
        p1 = coarse[(k + 1) % len(coarse)]
        for s in range(subdivisions):
            t = s / subdivisions
            # Лёгкое скругление углов: сглаживаем полилинию.
            x = p0[0] * (1.0 - t) + p1[0] * t
            z = p0[1] * (1.0 - t) + p1[1] * t
            boundary.append((x, z))

    # Слегка сглаживаем углы границы (3 итерации усреднения соседей).
    for _ in range(4):
        smoothed: list[tuple[float, float]] = []
        n = len(boundary)
        for i in range(n):
            xm, zm = boundary[(i - 1) % n]
            x0, z0 = boundary[i]
            xp, zp = boundary[(i + 1) % n]
            smoothed.append((0.25 * xm + 0.5 * x0 + 0.25 * xp, 0.25 * zm + 0.5 * z0 + 0.25 * zp))
        boundary = smoothed

    # После сглаживания возвращаем внешним лучам исходный радиус.
    max_r = max(math.hypot(x, z) for x, z in boundary)
    boundary = [(x * outer_r / max_r, z * outer_r / max_r) for x, z in boundary]

    B = len(boundary)
    ring_t = [0.16, 0.34, 0.52, 0.70, 0.85, 0.95, 1.0]
    R_rings = len(ring_t)
    edge_half = 0.035
    puff = 0.145
    uv_scale = 2.3

    # Единый список вершин: pos + uv + normal (нормали посчитаем ниже).
    pos: list[tuple[float, float, float]] = []
    uv: list[tuple[float, float]] = []
    faces: list[tuple[int, ...]] = []

    def puffy_height(t: float) -> float:
        return edge_half + puff * math.cos(t * math.pi * 0.5)

    def add_vertex(x: float, y: float, z: float) -> int:
        idx = len(pos)
        pos.append((x, y, z))
        uv.append((0.5 + x / uv_scale, 0.5 - z / uv_scale))
        return idx

    # Верхняя поверхность.
    top_center = add_vertex(0.0, puffy_height(0.0), 0.0)
    top_rings: list[list[int]] = []
    for t in ring_t:
        ring: list[int] = []
        for bx, bz in boundary:
            ring.append(add_vertex(bx * t, puffy_height(t), bz * t))
        top_rings.append(ring)

    def orient_face(face: tuple[int, ...], expected: tuple[float, float, float]) -> tuple[int, ...]:
        p0, p1, p2 = pos[face[0]], pos[face[1]], pos[face[2]]
        e1 = (p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2])
        e2 = (p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2])
        n = (e1[1] * e2[2] - e1[2] * e2[1],
             e1[2] * e2[0] - e1[0] * e2[2],
             e1[0] * e2[1] - e1[1] * e2[0])
        if n[0] * expected[0] + n[1] * expected[1] + n[2] * expected[2] >= 0:
            return face
        return (face[0],) + tuple(reversed(face[1:]))

    up = (0.0, 1.0, 0.0)
    down = (0.0, -1.0, 0.0)
    # Веер от центра к первому кольцу.
    for b in range(B):
        f = (top_center, top_rings[0][b], top_rings[0][(b + 1) % B])
        faces.append(orient_face(f, up))
    # Кольца сверху.
    for r_i in range(R_rings - 1):
        for b in range(B):
            f = (top_rings[r_i][b], top_rings[r_i + 1][b],
                 top_rings[r_i + 1][(b + 1) % B], top_rings[r_i][(b + 1) % B])
            faces.append(orient_face(f, up))

    # Нижняя поверхность (зеркально).
    bot_center = add_vertex(0.0, -puffy_height(0.0), 0.0)
    bot_rings: list[list[int]] = []
    for t in ring_t:
        ring = []
        for bx, bz in boundary:
            ring.append(add_vertex(bx * t, -puffy_height(t), bz * t))
        bot_rings.append(ring)

    for b in range(B):
        f = (bot_center, bot_rings[0][b], bot_rings[0][(b + 1) % B])
        faces.append(orient_face(f, down))
    for r_i in range(R_rings - 1):
        for b in range(B):
            f = (bot_rings[r_i][b], bot_rings[r_i + 1][b],
                 bot_rings[r_i + 1][(b + 1) % B], bot_rings[r_i][(b + 1) % B])
            faces.append(orient_face(f, down))

    # Боковая поверхность (отдельные вершины с UV границы).
    side_top: list[int] = []
    side_bottom: list[int] = []
    for b in range(B):
        bx, bz = boundary[b]
        side_top.append(add_vertex(bx, edge_half, bz))
        # UV боковины уводим на золотистый край текстуры (вне глазури).
        side_bottom.append(add_vertex(bx, -edge_half, bz))
        uv[side_top[-1]] = (0.03, 0.5 + 0.45 * math.sin(2.0 * math.pi * b / B))
        uv[side_bottom[-1]] = (0.03, 0.5 + 0.45 * math.sin(2.0 * math.pi * b / B))

    def boundary_outward(b: int) -> tuple[float, float]:
        p0 = boundary[b]
        p1 = boundary[(b + 1) % B]
        # Для полигона с обходом против часовой стрелки в (x,z) внешняя нормаль -> (dz, -dx)? Проверим по центру.
        ex, ez = p1[0] - p0[0], p1[1] - p0[1]
        nx, nz = ez, -ex
        mx, mz = 0.5 * (p0[0] + p1[0]), 0.5 * (p0[1] + p1[1])
        # У звезды невыпуклый контур, поэтому выбираем знак по удалению от центра.
        if nx * mx + nz * mz < 0:
            nx, nz = -nx, -nz
        return nx, nz

    for b in range(B):
        nb = (b + 1) % B
        nx, nz = boundary_outward(b)
        f = (side_top[b], side_bottom[b], side_bottom[nb], side_top[nb])
        faces.append(orient_face(f, (nx, 0.0, nz)))

    # Нормали: суммируем по площади (без нормировки) нормали треугольников.
    accum = [[0.0, 0.0, 0.0] for _ in pos]
    for face in faces:
        for k in range(1, len(face) - 1):
            ia, ib, ic = face[0], face[k], face[k + 1]
            p0, p1, p2 = pos[ia], pos[ib], pos[ic]
            e1 = (p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2])
            e2 = (p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2])
            n = (e1[1] * e2[2] - e1[2] * e2[1],
                 e1[2] * e2[0] - e1[0] * e2[2],
                 e1[0] * e2[1] - e1[1] * e2[0])
            for idx in (ia, ib, ic):
                accum[idx][0] += n[0]
                accum[idx][1] += n[1]
                accum[idx][2] += n[2]

    vertices = []
    for i, (p, t) in enumerate(zip(pos, uv)):
        nx, ny, nz = accum[i]
        length = math.sqrt(nx * nx + ny * ny + nz * nz)
        if length < 1e-9:
            nx, ny, nz = 0.0, 1.0, 0.0
        else:
            nx, ny, nz = nx / length, ny / length, nz / length
        vertices.append((p[0], p[1], p[2], t[0], t[1], nx, ny, nz))

    write_obj(MODELS / "star_cookie.obj",
              "Puffy star cookie for orbiting bodies of the Donut Solar System",
              vertices, faces)


# ---------------------------------------------------------------------------
# Запись OBJ
# ---------------------------------------------------------------------------

def write_obj(path: Path, title: str,
              vertices: list[tuple[float, float, float, float, float, float, float, float]],
              faces: list[tuple[int, ...]]) -> None:
    triangles = sum(len(f) - 2 for f in faces)
    lines = [
        f"# {title}",
        f"# vertices: {len(vertices)}, polygons: {len(faces)}, triangles after triangulation: {triangles}",
        "# format: v x y z, vt u v, vn nx ny nz, f v/vt/vn",
        "o " + path.stem,
    ]
    for x, y, z, _, _, _, _, _ in vertices:
        lines.append(f"v {x:.6f} {y:.6f} {z:.6f}")
    for _, _, _, u, v, _, _, _ in vertices:
        lines.append(f"vt {u:.6f} {v:.6f}")
    for _, _, _, _, _, nx, ny, nz in vertices:
        lines.append(f"vn {nx:.6f} {ny:.6f} {nz:.6f}")
    for face in faces:
        refs = " ".join(f"{idx + 1}/{idx + 1}/{idx + 1}" for idx in face)
        lines.append("f " + refs)
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    xs = [v[0] for v in vertices]
    ys = [v[1] for v in vertices]
    zs = [v[2] for v in vertices]
    print(f"{path.relative_to(ROOT)}: vertices={len(vertices)}, polygons={len(faces)}, "
          f"triangles={triangles}, bbox=({min(xs):.2f}..{max(xs):.2f}, "
          f"{min(ys):.2f}..{max(ys):.2f}, {min(zs):.2f}..{max(zs):.2f})")


def main() -> None:
    make_donut_texture()
    make_cookie_texture()
    make_donut_obj()
    make_star_cookie_obj()


if __name__ == "__main__":
    main()

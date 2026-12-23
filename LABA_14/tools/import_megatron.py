"""Imports the supplied Megatron model into assets/models and rewrites paths.

The source archive lives in assets/import/megatron. The OBJ is streamed
(28 MB) with only the mtllib/usemtl lines changed; the texture is brightened
slightly because the baked albedo is quite dark (max channel 172).

Usage: python tools/import_megatron.py
"""

from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
IMPORT = ROOT / "assets" / "import" / "megatron"
MODELS = ROOT / "assets" / "models"
TEX = ROOT / "assets" / "textures"


def rewrite_obj(source: Path, target: Path) -> None:
    with source.open("r", encoding="utf-8", errors="replace") as src, \
            target.open("w", encoding="utf-8", newline="\n") as dst:
        for line in src:
            stripped = line.lstrip()
            if stripped.startswith("mtllib "):
                dst.write("mtllib megatron.mtl\n")
            elif stripped.startswith("usemtl "):
                dst.write("usemtl megatron\n")
            elif stripped.startswith("o "):
                dst.write("o megatron\n")
            else:
                dst.write(line)


def write_mtl() -> None:
    (MODELS / "megatron.mtl").write_text(
        "\n".join(
            [
                "# megatron.mtl - imported from the supplied model",
                "",
                "newmtl megatron",
                "Ka 0.30 0.30 0.30",
                "Kd 0.95 0.95 0.95",
                "Ks 0.45 0.45 0.50",
                "Ns 72.0",
                "d 1.0",
                "illum 2",
                "map_Kd ../textures/megatron_albedo.png",
                "",
            ]
        ),
        encoding="utf-8",
    )


def brighten(source: Path, target: Path, factor: float = 1.30) -> None:
    image = Image.open(source).convert("RGB")
    array = np.asarray(image, np.float32) * factor
    array = np.clip(array, 0, 255).astype(np.uint8)
    Image.fromarray(array, "RGB").save(target, optimize=True)


def stats(path: Path) -> dict:
    counts = {"v": 0, "vt": 0, "vn": 0, "f": 0}
    lo = [1e9] * 3
    hi = [-1e9] * 3
    with path.open(encoding="utf-8", errors="replace") as handle:
        for line in handle:
            parts = line.split()
            if not parts:
                continue
            tag = parts[0]
            if tag in counts:
                counts[tag] += 1
            if tag == "v":
                for i in range(3):
                    value = float(parts[i + 1])
                    lo[i] = min(lo[i], value)
                    hi[i] = max(hi[i], value)
    return {"counts": counts, "bbox": [round(hi[i] - lo[i], 3) for i in range(3)]}


def main() -> None:
    MODELS.mkdir(parents=True, exist_ok=True)
    TEX.mkdir(parents=True, exist_ok=True)

    objs = sorted(IMPORT.glob("*.obj"))
    if not objs:
        raise SystemExit(f"no OBJ found in {IMPORT}")
    source_obj = objs[0]

    rewrite_obj(source_obj, MODELS / "megatron.obj")
    write_mtl()

    pngs = sorted(IMPORT.glob("*.png"))
    if not pngs:
        raise SystemExit(f"no texture found in {IMPORT}")
    brighten(pngs[0], TEX / "megatron_albedo.png")

    info = stats(MODELS / "megatron.obj")
    print("megatron.obj:", info)
    print("megatron_albedo.png:", (TEX / "megatron_albedo.png").stat().st_size, "bytes")


if __name__ == "__main__":
    main()

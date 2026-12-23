"""Quick OBJ statistics: vertex/normal/UV counts, bbox, polygon sizes."""
import json
import sys
from pathlib import Path

from PIL import Image


def inspect(path: Path):
    vcount = vncount = vtcount = 0
    fcount = 0
    sizes = {}
    lo = [float("inf")] * 3
    hi = [float("-inf")] * 3
    tags = {}
    with path.open("r", encoding="utf-8", errors="replace") as fh:
        for line in fh:
            parts = line.split()
            if not parts:
                continue
            tag = parts[0]
            tags[tag] = tags.get(tag, 0) + 1
            if tag == "v" and len(parts) >= 4:
                vcount += 1
                x, y, z = float(parts[1]), float(parts[2]), float(parts[3])
                for i, c in enumerate((x, y, z)):
                    lo[i] = min(lo[i], c)
                    hi[i] = max(hi[i], c)
            elif tag == "vn":
                vncount += 1
            elif tag == "vt":
                vtcount += 1
            elif tag == "f":
                fcount += 1
                n = len(parts) - 1
                sizes[n] = sizes.get(n, 0) + 1
    return {
        "file": str(path),
        "vertices": vcount,
        "normals": vncount,
        "uvs": vtcount,
        "faces": fcount,
        "face_sizes": sizes,
        "tags": tags,
        "bbox_min": lo,
        "bbox_max": hi,
        "bbox_size": [hi[i] - lo[i] for i in range(3)],
    }


def main():
    path = Path(sys.argv[1])
    info = inspect(path)
    if len(sys.argv) > 2:
        img = Image.open(sys.argv[2])
        info["texture"] = {"path": sys.argv[2], "size": img.size, "mode": img.mode}
    print(json.dumps(info, indent=2, ensure_ascii=False))


if __name__ == "__main__":
    main()

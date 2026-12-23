"""Creates the temporary checker texture used by the skeleton stage."""

from pathlib import Path

import numpy as np
from PIL import Image

SIZE = 512
TILES = 8


def main() -> None:
    rng = np.random.default_rng(14)
    tile = SIZE // TILES

    base_a = np.array([36, 42, 54], dtype=np.float32)
    base_b = np.array([70, 82, 100], dtype=np.float32)

    image = np.zeros((SIZE, SIZE, 3), dtype=np.float32)
    for y in range(SIZE):
        for x in range(SIZE):
            checker = ((x // tile) + (y // tile)) % 2
            image[y, x] = base_a if checker == 0 else base_b

    # Slight per-pixel noise and a soft vignette keep it from looking flat.
    image += rng.normal(0.0, 2.5, image.shape)
    yy, xx = np.mgrid[0:SIZE, 0:SIZE]
    radial = np.sqrt((xx - SIZE / 2) ** 2 + (yy - SIZE / 2) ** 2) / (SIZE * 0.75)
    image *= (1.0 - 0.18 * radial)[..., None]
    image = np.clip(image, 0, 255).astype(np.uint8)

    out = Path("assets/textures/checker.png")
    out.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(image, "RGB").save(out, optimize=True)
    print(f"wrote {out} ({SIZE}x{SIZE})")


if __name__ == "__main__":
    main()

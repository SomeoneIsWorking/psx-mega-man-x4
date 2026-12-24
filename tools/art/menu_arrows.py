"""Draws the overlay menu's value arrows into assets/menu/. They are our own drawings in the menu's orange.

Run: uv run --with pillow python tools/art/menu_arrows.py
"""
from pathlib import Path

from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parents[2] / "assets/menu"
SIZE = 64
SS = 4  # supersampling
INK = (0, 0, 0, 255)
FILL = (255, 176, 48, 255)
POINTS = [(14, 32), (44, 12), (38, 32), (44, 52)]


def main() -> None:
    image = Image.new("RGBA", (SIZE * SS, SIZE * SS), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    points = [(x * SS, y * SS) for x, y in POINTS]
    draw.line([*points, *points[:2]], fill=INK, width=9 * SS, joint="curve")
    draw.polygon(points, fill=FILL)
    left = image.resize((SIZE, SIZE), Image.LANCZOS)
    left.save(OUT / "arrow_left.png")
    left.transpose(Image.FLIP_LEFT_RIGHT).save(OUT / "arrow_right.png")


if __name__ == "__main__":
    main()

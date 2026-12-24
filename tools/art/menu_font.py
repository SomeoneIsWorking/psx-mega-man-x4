"""Cuts the menu's font, Saira at its widest, extra bold and italic, out of the variable Saira-Italic of Google Fonts.

Run: uv run --with fonttools python tools/art/menu_font.py <Saira-Italic[wdth,wght].ttf>
"""
import sys
from pathlib import Path

from fontTools.subset import Options, Subsetter
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont

OUT = Path(__file__).resolve().parents[2] / "assets/menu/SairaExpanded.ttf"
FAMILY = "Saira Expanded"
REGULAR = 0x40  # OS/2 fsSelection; the one face there is, so the menu's styles ask for no weight or slant


def main() -> None:
    font = instantiateVariableFont(TTFont(sys.argv[1]), {"wdth": 125, "wght": 800})
    subsetter = Subsetter(Options(layout_features=["kern"], name_IDs=[0, 1, 2, 4, 13, 14]))
    subsetter.populate(unicodes=range(0x20, 0x180))
    subsetter.subset(font)
    for record in font["name"].names:
        if record.nameID in (1, 4):
            record.string = FAMILY
        elif record.nameID == 2:
            record.string = "Regular"
    font["OS/2"].fsSelection = REGULAR
    font["OS/2"].usWeightClass = 400
    font["head"].macStyle = 0
    font.save(OUT)


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Prepare and verify the native ForMe Lucide icon atlas."""
from __future__ import annotations

import argparse
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]



def load_pillow():
    try:
        from PIL import Image, ImageDraw
    except ImportError as error:
        raise SystemExit(
            "Pillow is required to prepare ForMe artwork. "
            "Install project requirements with: python -m pip install -r requirements.txt"
        ) from error
    return Image, ImageDraw


def render_secondary_icon(Image, ImageDraw, name: str):
    """Render clean 64px outline glyphs for the second row of the native atlas."""
    scale = 4
    size = 64 * scale
    image = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    ink = (241, 238, 243, 255)
    width = 3 * scale
    p = lambda x, y: (round(x * scale), round(y * scale))
    box = lambda x0, y0, x1, y1: (round(x0 * scale), round(y0 * scale),
                                   round(x1 * scale), round(y1 * scale))
    line = lambda points: draw.line([p(x, y) for x, y in points], fill=ink, width=width, joint="curve")

    if name == "MessageCircle":
        draw.rounded_rectangle(box(9, 10, 55, 43), radius=12 * scale, outline=ink, width=width)
        line([(22, 43), (17, 53), (32, 43)])
        for x in (22, 32, 42):
            draw.ellipse(box(x - 1.8, 25, x + 1.8, 28.6), fill=ink)
    elif name == "Smile":
        draw.ellipse(box(9, 9, 55, 55), outline=ink, width=width)
        for x in (23, 41):
            draw.ellipse(box(x - 1.8, 22, x + 1.8, 26), fill=ink)
        draw.arc(box(20, 20, 44, 44), start=25, end=155, fill=ink, width=width)
    elif name == "PersonStanding":
        draw.ellipse(box(26, 7, 38, 19), outline=ink, width=width)
        line([(32, 20), (32, 38), (21, 55)])
        line([(32, 38), (44, 55)])
        line([(18, 27), (32, 23), (46, 28)])
    elif name == "Camera":
        draw.rounded_rectangle(box(7, 17, 57, 50), radius=6 * scale, outline=ink, width=width)
        line([(17, 17), (21, 11), (36, 11), (40, 17)])
        draw.ellipse(box(23, 23, 41, 41), outline=ink, width=width)
        draw.ellipse(box(46, 22, 50, 26), fill=ink)
    elif name == "Music":
        line([(38, 12), (38, 43), (22, 47)])
        line([(38, 12), (53, 8), (53, 39)])
        line([(38, 20), (53, 16)])
        draw.ellipse(box(13, 43, 27, 55), outline=ink, width=width)
        draw.ellipse(box(43, 39, 57, 51), outline=ink, width=width)
    elif name == "Maximize":
        line([(25, 10), (10, 10), (10, 25)])
        line([(39, 10), (54, 10), (54, 25)])
        line([(10, 39), (10, 54), (25, 54)])
        line([(39, 54), (54, 54), (54, 39)])
    elif name == "Eye":
        line([(7, 32), (18, 20), (32, 15), (46, 20), (57, 32),
              (46, 44), (32, 49), (18, 44), (7, 32)])
        draw.ellipse(box(24, 24, 40, 40), outline=ink, width=width)
        draw.ellipse(box(29, 29, 35, 35), fill=ink)
    elif name == "Map":
        line([(8, 15), (24, 9), (40, 15), (56, 9), (56, 49),
              (40, 55), (24, 49), (8, 55), (8, 15)])
        line([(24, 9), (24, 49)])
        line([(40, 15), (40, 55)])
    return image.resize((64, 64), Image.Resampling.LANCZOS)


def prepare_icon_atlas(Image, ImageDraw, check: bool = False) -> None:
    """Normalize the existing Lucide atlas to RGBA and repair its secondary row."""
    atlas = ROOT / "indra/newview/skins/default/textures/forme_ui/ForMe_Lucide_Icons.png"
    if not atlas.is_file():
        raise SystemExit(f"Missing native ForMe icon atlas: {atlas}")
    with Image.open(atlas) as source:
        source.load()
        expected = source.convert("RGBA")
    if expected.size != (512, 128):
        raise SystemExit(f"Invalid ForMe Lucide atlas dimensions: {expected.size}; expected 512×128")
    secondary = ("MessageCircle", "Smile", "PersonStanding", "Camera",
                 "Music", "Maximize", "Eye", "Map")
    for index, name in enumerate(secondary):
        glyph = render_secondary_icon(Image, ImageDraw, name)
        expected.paste(glyph, (index * 64, 64))
    if check:
        with Image.open(atlas) as generated:
            generated.load()
            if generated.format != "PNG" or generated.mode != "RGBA" or generated.size != (512, 128):
                raise SystemExit(f"ForMe Lucide atlas must be a 512×128 RGBA PNG: {atlas}")
            if generated.tobytes() != expected.tobytes():
                raise SystemExit(f"ForMe Lucide atlas pixels differ from expected icons: {atlas}")
        return
    expected.save(atlas, format="PNG", optimize=False, compress_level=9)
    with Image.open(atlas) as generated:
        generated.load()
        if generated.mode != "RGBA" or generated.size != (512, 128):
            raise SystemExit(f"ForMe Lucide atlas RGBA conversion failed: {atlas}")
    print("Prepared ForMe Lucide icon atlas (512×128; RGBA; 16 clean glyphs)")


def prepare(check: bool = False) -> None:
    Image, ImageDraw = load_pillow()
    prepare_icon_atlas(Image, ImageDraw, check)



def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="verify generated PNGs without rewriting them")
    args = parser.parse_args()
    prepare(check=args.check)
    return 0


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""Generate verified viewer PNGs and HTML-matched image crops from WebP masters."""
from __future__ import annotations

import argparse
from pathlib import Path
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ASSET_DIR = ROOT / "indra/newview/skins/default/textures/forme_home"
OUTPUT_DIR = ASSET_DIR / "generated"
SOURCES = (
    "source_city.webp",
    "source_portrait.webp",
    "source_event.webp",
    "source_explore.webp",
    "source_social.webp",
    "source_create.webp",
    "source_progress.webp",
    "source_earn.webp",
    "source_news_city.webp",
    "source_news_home.webp",
    "source_login_backdrop.webp",
    "source_login_portrait.webp",
)

# The reference CSS uses a mixture of stretched backgrounds, object-fit:cover,
# and alpha masks. Prepare those exact viewports here because XUI image controls
# stretch textures rather than implementing CSS background-position/object-fit.
DERIVATIVES = {
    "reference_city.png": ("source_city.webp", 807, 322, "stretch-mask-left"),
    "reference_portrait.png": ("source_portrait.webp", 359, 937, "cover-mask-right-60"),
    "reference_event.png": ("source_event.webp", 566, 216, "cover-center"),
    "reference_explore.png": ("source_explore.webp", 280, 181, "cover-center"),
    "reference_social.png": ("source_social.webp", 277, 181, "cover-center"),
    "reference_create.png": ("source_create.webp", 280, 181, "cover-center"),
    "reference_progress.png": ("source_progress.webp", 282, 181, "cover-center"),
    "reference_earn.png": ("source_earn.webp", 292, 181, "cover-center"),
    "reference_news_city.png": ("source_news_city.webp", 136, 101, "cover-center"),
    "reference_news_home.png": ("source_news_home.webp", 136, 101, "cover-center"),
    "reference_login_backdrop.png": ("source_login_backdrop.webp", 1672, 941, "cover-center-auth-gradient"),
    "reference_login_portrait.png": ("source_login_portrait.webp", 900, 941, "cover-left-mask-login"),
}


def load_pillow():
    try:
        from PIL import Image, ImageDraw
    except ImportError as error:
        raise SystemExit(
            "Pillow is required to prepare ForMe artwork. "
            "Install project requirements with: python -m pip install -r requirements.txt"
        ) from error
    return Image, ImageDraw


def save_verified(image, target, check):
    if check:
        if not target.is_file():
            raise SystemExit(f"Missing generated artwork: {target}; run scripts/forme_prepare_artwork.py")
        Image, ImageDraw = load_pillow()
        with Image.open(target) as generated:
            generated.load()
            if generated.format != "PNG" or generated.size != image.size:
                raise SystemExit(f"Invalid generated PNG dimensions/format: {target}")
            if generated.convert("RGBA").tobytes() != image.convert("RGBA").tobytes():
                raise SystemExit(f"Generated PNG pixels differ from expected reference transform: {target}")
        return
    target.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(
        prefix=target.stem + ".", suffix=".png", dir=target.parent, delete=False
    ) as temporary:
        temporary_path = Path(temporary.name)
    try:
        image.save(temporary_path, format="PNG", optimize=False, compress_level=9)
        temporary_path.replace(target)
    finally:
        temporary_path.unlink(missing_ok=True)
    Image, _ = load_pillow()
    with Image.open(target) as generated:
        generated.load()
        if generated.size != image.size or generated.convert("RGBA").tobytes() != image.convert("RGBA").tobytes():
            raise SystemExit(f"Generated PNG verification failed: {target}")


def render_derivative(Image, source, width, height, mode):
    source = source.convert("RGBA")
    if mode == "stretch-mask-left":
        result = source.resize((width, height), Image.Resampling.LANCZOS)
        alpha = Image.new("L", (width, height), 255)
        pixels = alpha.load()
        fade_end = round(130 * width / 988)
        for x in range(width):
            value = 0 if x == 0 else (255 if x >= fade_end else round(255 * x / fade_end))
            for y in range(height):
                pixels[x, y] = value
        result.putalpha(alpha)
        return result

    scale = max(width / source.width, height / source.height)
    resized = source.resize(
        (round(source.width * scale), round(source.height * scale)),
        Image.Resampling.LANCZOS,
    )
    extra_x = resized.width - width
    extra_y = resized.height - height
    if mode == "cover-center":
        anchor_x, anchor_y = 0.5, 0.5
    elif mode == "cover-mask-right-60":
        anchor_x, anchor_y = 0.6, 0.0
    elif mode == "cover-center-auth-gradient":
        anchor_x, anchor_y = 0.5, 0.5
    elif mode == "cover-left-mask-login":
        anchor_x, anchor_y = 0.0, 0.5
    else:
        raise ValueError(f"Unknown artwork transform: {mode}")
    left = round(extra_x * anchor_x)
    top = round(extra_y * anchor_y)
    result = resized.crop((left, top, left + width, top + height))

    if mode == "cover-mask-right-60":
        alpha = Image.new("L", (width, height), 255)
        pixels = alpha.load()
        fade_start = round(width * 360 / 440)
        for x in range(fade_start, width):
            value = round(255 * (width - x) / max(1, width - fade_start))
            for y in range(height):
                pixels[x, y] = value
        result.putalpha(alpha)
    elif mode == "cover-center-auth-gradient":
        pixels = result.load()
        stops = ((0.0, 0.04), (0.38, 0.06), (0.58, 0.46), (1.0, 0.68))
        for x in range(width):
            progress = x / max(1, width - 1)
            opacity = stops[-1][1]
            for (x0, a0), (x1, a1) in zip(stops, stops[1:]):
                if x0 <= progress <= x1:
                    opacity = a0 + (a1 - a0) * (progress - x0) / (x1 - x0)
                    break
            for y in range(height):
                red, green, blue, alpha = pixels[x, y]
                pixels[x, y] = (
                    round(red * (1 - opacity) + 13 * opacity),
                    round(green * (1 - opacity) + 8 * opacity),
                    round(blue * (1 - opacity) + 24 * opacity),
                    alpha,
                )
    elif mode == "cover-left-mask-login":
        alpha = Image.new("L", (width, height), 255)
        pixels = alpha.load()
        fade_start = round(1672 * 0.38)
        fade_end = round(1672 * 0.61)
        for x in range(width):
            if x <= fade_start:
                value = 255
            elif x >= fade_end:
                value = 0
            else:
                value = round(255 * (fade_end - x) / (fade_end - fade_start))
            for y in range(height):
                pixels[x, y] = value
        result.putalpha(alpha)
    return result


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
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    prepare_icon_atlas(Image, ImageDraw, check)

    for filename in SOURCES:
        source_path = ASSET_DIR / filename
        target = OUTPUT_DIR / (source_path.stem + ".png")
        if not source_path.is_file():
            raise SystemExit(f"Missing immutable ForMe artwork master: {source_path}")
        with Image.open(source_path) as source:
            source.load()
            mode = "RGBA" if "A" in source.getbands() or "transparency" in source.info else "RGB"
            original = source.convert(mode)
            save_verified(original, target, check)
            print(f"Prepared {target.relative_to(ROOT)} ({original.width}×{original.height})")

    for filename, (source_name, width, height, mode) in DERIVATIVES.items():
        source_path = ASSET_DIR / source_name
        target = OUTPUT_DIR / filename
        with Image.open(source_path) as source:
            source.load()
            derivative = render_derivative(Image, source, width, height, mode)
            save_verified(derivative, target, check)
        print(f"Prepared {target.relative_to(ROOT)} ({width}×{height}; {mode})")

    print(
        f"ForMe artwork: {len(SOURCES)} immutable source PNGs and "
        f"{len(DERIVATIVES)} HTML-matched derivatives verified."
    )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="verify generated PNGs without rewriting them")
    args = parser.parse_args()
    prepare(check=args.check)
    return 0


if __name__ == "__main__":
    sys.exit(main())

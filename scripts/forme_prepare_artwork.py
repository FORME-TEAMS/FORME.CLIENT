#!/usr/bin/env python3
"""Generate lossless, viewer-readable PNGs from immutable ForMe WebP masters."""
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


def load_pillow():
    try:
        from PIL import Image
    except ImportError as error:
        raise SystemExit(
            "Pillow is required to prepare ForMe artwork. "
            "Install project requirements with: python -m pip install -r requirements.txt"
        ) from error
    return Image


def prepare(check: bool = False) -> None:
    Image = load_pillow()
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    for filename in SOURCES:
        source = ASSET_DIR / filename
        target = OUTPUT_DIR / (source.stem + ".png")
        if not source.is_file():
            raise SystemExit(f"Missing immutable ForMe artwork master: {source}")
        with Image.open(source) as image:
            image.load()
            expected_size = image.size
            expected_pixels = image.convert("RGBA")
            if check:
                if not target.is_file():
                    raise SystemExit(f"Missing generated artwork: {target}; run scripts/forme_prepare_artwork.py")
                with Image.open(target) as generated:
                    generated.load()
                    if generated.format != "PNG" or generated.size != expected_size:
                        raise SystemExit(f"Invalid generated PNG dimensions/format: {target}")
                    if generated.convert("RGBA").tobytes() != expected_pixels.tobytes():
                        raise SystemExit(f"Generated PNG pixels differ from WebP master: {target}")
                continue

            mode = "RGBA" if "A" in image.getbands() or "transparency" in image.info else "RGB"
            converted = image.convert(mode)
            with tempfile.NamedTemporaryFile(
                prefix=target.stem + ".", suffix=".png", dir=OUTPUT_DIR, delete=False
            ) as temporary:
                temporary_path = Path(temporary.name)
            try:
                converted.save(
                    temporary_path,
                    format="PNG",
                    optimize=False,
                    compress_level=9,
                    icc_profile=image.info.get("icc_profile"),
                )
                temporary_path.replace(target)
            finally:
                temporary_path.unlink(missing_ok=True)
            with Image.open(target) as generated:
                generated.load()
                if generated.size != expected_size or generated.convert("RGBA").tobytes() != expected_pixels.tobytes():
                    raise SystemExit(f"Lossless PNG verification failed: {target}")
        print(f"Prepared {target.relative_to(ROOT)} ({expected_size[0]}×{expected_size[1]})")
    print(f"ForMe artwork: {len(SOURCES)} lossless PNG assets verified.")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="verify generated PNGs without rewriting them")
    args = parser.parse_args()
    prepare(check=args.check)
    return 0


if __name__ == "__main__":
    sys.exit(main())

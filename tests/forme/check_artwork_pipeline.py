#!/usr/bin/env python3
"""Static contract for the lossless ForMe reference-artwork pipeline."""
from pathlib import Path
import re
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
TEXTURES = ROOT / "indra/newview/skins/default/textures/textures.xml"
PIPELINE = ROOT / "scripts/forme_prepare_artwork.py"
CLIENT = ROOT / "scripts/forme_client.py"
ASSETS = ROOT / "indra/newview/skins/default/textures/forme_home"
EXPECTED = (
    "source_city", "source_portrait", "source_event", "source_explore",
    "source_social", "source_create", "source_progress", "source_earn",
    "source_news_city", "source_news_home", "source_login_backdrop",
    "source_login_portrait",
)


def main():
    root = ET.parse(TEXTURES).getroot()
    aliases = {node.get("name"): node.get("file_name") for node in root.findall("texture")}
    pipeline = PIPELINE.read_text()
    client = CLIENT.read_text()
    for stem in EXPECTED:
        source = ASSETS / (stem + ".webp")
        target = "forme_home/generated/" + stem + ".png"
        assert source.is_file(), f"missing immutable source artwork {source}"
        assert f'"{stem}.webp"' in pipeline, f"converter does not include {stem}"
    assert "generated/reference_city.png" in aliases["ForMe_Reference_City"]
    manifest = (ROOT / "indra/newview/viewer_manifest.py").read_text()
    assert 'self.path("*/*/*.png")' in manifest, "nested generated ForMe PNGs must be packaged"
    assert "def verify_forme_artwork_bundle(app):" in client
    assert "verify_forme_artwork_bundle(stage)" in client
    assert "Contents/Resources/skins/default/textures" in client
    for filename in (
        "source_city.png", "source_portrait.png", "source_event.png",
        "source_explore.png", "source_social.png", "source_create.png",
        "source_progress.png", "source_earn.png", "source_news_city.png",
        "source_news_home.png", "source_login_backdrop.png",
        "source_login_portrait.png", "reference_city.png",
        "reference_portrait.png", "reference_event.png",
        "reference_explore.png", "reference_social.png",
        "reference_create.png", "reference_progress.png",
        "reference_earn.png", "reference_news_city.png",
        "reference_news_home.png", "reference_login_backdrop.png",
        "reference_login_portrait.png",
    ):
        assert f"'{filename}'" in client, f"bundle verification omits {filename}"
    assert "generated/reference_login_backdrop.png" in aliases["ForMe_Reference_Login_Backdrop"]
    assert aliases["ForMe_Reference_Login_Portrait"] == "forme_home/generated/reference_login_portrait.png"
    icon_atlas = ROOT / "indra/newview/skins/default/textures/forme_ui/ForMe_Lucide_Icons.png"
    assert icon_atlas.is_file(), "missing native ForMe Lucide icon atlas"
    assert "prepare_icon_atlas(Image, ImageDraw, check)" in pipeline, "icon atlas must be normalized and verified as RGBA"
    assert "render_secondary_icon" in pipeline, "secondary Lucide glyphs must be rendered from clean vector primitives"
    import struct
    header = icon_atlas.read_bytes()[:26]
    assert header[1:4] == b"PNG"
    width, height = struct.unpack(">II", header[16:24])
    assert (width, height, header[24], header[25]) == (512, 128, 8, 6), "ForMe icon atlas must be RGBA PNG"

    derivative_aliases = {
        "ForMe_Reference_Portrait": "reference_portrait.png",
        "ForMe_Reference_Event": "reference_event.png",
        "ForMe_Reference_Explore": "reference_explore.png",
        "ForMe_Reference_Social": "reference_social.png",
        "ForMe_Reference_Create": "reference_create.png",
        "ForMe_Reference_Progress": "reference_progress.png",
        "ForMe_Reference_Earn": "reference_earn.png",
        "ForMe_Reference_News_City": "reference_news_city.png",
        "ForMe_Reference_News_Home": "reference_news_home.png",
        "ForMe_Reference_Login_Portrait": "reference_login_portrait.png",
    }
    for texture, filename in derivative_aliases.items():
        assert f'"{filename}"' in pipeline, f"missing CSS crop transform: {filename}"
        assert aliases[texture] == "forme_home/generated/" + filename, texture
    assert "cover-mask-right-60" in pipeline
    assert "cover-center-auth-gradient" in pipeline
    assert "cover-left-mask-login" in pipeline
    assert "stretch-mask-left" in pipeline
    assert "run([sys.executable, ROOT / 'scripts/forme_prepare_artwork.py'])" in client
    assert "run([sys.executable, ROOT / 'scripts/forme_prepare_artwork.py', '--check'])" in client
    assert "Pillow>=10,<13" in (ROOT / "requirements.txt").read_text()
    assert "RGBA" in pipeline and "transparency" in pipeline
    assert "generated/" in (ROOT / ".gitignore").read_text()
    # Legacy dashboard aliases remain untouched; the launcher consumes the
    # separate reference textures until the embedded dashboard is migrated.
    assert "forme_home/home_hero.jpg" in aliases["ForMe_Home_Hero"]
    assert "forme_azure_coast.jpg" in aliases["ForMe_Azure_Coast"]
    print(f"PASS lossless artwork pipeline contract: {len(EXPECTED)} source assets")


if __name__ == "__main__":
    main()

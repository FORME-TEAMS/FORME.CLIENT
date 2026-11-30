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
        assert target in aliases.values(), f"PNG output is not registered: {target}"
        assert f'"{stem}.webp"' in pipeline, f"converter does not include {stem}"
    assert "generated/source_city.png" in aliases["ForMe_Reference_City"]
    assert "generated/source_login_backdrop.png" in aliases["ForMe_Reference_Login_Backdrop"]
    assert "generated/source_login_portrait.png" in aliases["ForMe_Reference_Login_Portrait"]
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

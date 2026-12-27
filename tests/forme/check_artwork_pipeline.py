#!/usr/bin/env python3
"""Verify the small runtime artwork pipeline: login artwork plus the native icon atlas."""
from pathlib import Path
import struct
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
TEXTURES = ROOT / "indra/newview/skins/default/textures"
ALIASES = TEXTURES / "textures.xml"
PIPELINE = ROOT / "scripts/forme_prepare_artwork.py"
CLIENT = ROOT / "scripts/forme_client.py"


def main():
    root = ET.parse(ALIASES).getroot()
    aliases = {node.get("name"): node.get("file_name") for node in root.findall("texture")}
    pipeline = PIPELINE.read_text()
    client = CLIENT.read_text()

    atlas = TEXTURES / "forme_ui/ForMe_Lucide_Icons.png"
    assert atlas.is_file(), "missing native ForMe Lucide icon atlas"
    header = atlas.read_bytes()[:26]
    assert header[:8] == b"\x89PNG\r\n\x1a\n"
    width, height = struct.unpack(">II", header[16:24])
    assert (width, height, header[24], header[25]) == (512, 128, 8, 6)

    assert "prepare_icon_atlas(Image, ImageDraw, check)" in pipeline
    assert "render_secondary_icon" in pipeline
    assert "source_city.webp" not in pipeline
    assert "reference_city.png" not in pipeline
    assert "forme_home/generated" not in client

    required = {
        "Forme_Approved_Login_Backdrop": "forme_login/approved_login_backdrop.png",
        "Forme_Approved_Login_Portrait": "forme_login/approved_login_portrait.png",
        "Forme_Approved_Logo": "forme_login/approved_logo.png",
    }
    for name, filename in required.items():
        assert aliases.get(name) == filename, name
        assert (TEXTURES / filename).is_file(), filename

    for name in aliases:
        assert not name.startswith(("ForMe_Home_", "Forme_Home_", "ForMe_Reference_"))
    print("PASS runtime artwork: 3 login assets + 1 native icon atlas; no Home/reference texture aliases")


if __name__ == "__main__":
    main()

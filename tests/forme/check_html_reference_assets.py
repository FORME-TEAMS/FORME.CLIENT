#!/usr/bin/env python3
"""Guard the exact original inline WebP assets extracted from the HTML references.

This checks the Git blob hash (not a decoded/re-encoded pixel hash), so even a
lossy recompression or a one-byte modification is detected.
"""
from __future__ import annotations

import hashlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ASSET_DIR = ROOT / "indra/newview/skins/default/textures/forme_home"

EXPECTED = {
    "source_city.webp": "94bbe7620b32eeeb7f7d85d63129dc1e68d0631b",
    "source_portrait.webp": "af9a50150611a7a9b10e48e26ffeaa24c238d7c0",
    "source_event.webp": "8bbcdb12ee71d770261cd1aa3f021bc45baaba77",
    "source_explore.webp": "07469673c7530a3757ef0d7ca1aeee3a8431085f",
    "source_social.webp": "e33f7787f28892f5fefff059f1b23c45769bb174",
    "source_create.webp": "b92bedcf09ae5014fdd747fd4b14541c9450c75e",
    "source_progress.webp": "f446caf0fdf4301b5bfe257380b1305ea5df6a8e",
    "source_earn.webp": "a72982239aa7fcd4e1e715990b1aafc3ad7b8bdc",
    "source_news_city.webp": "17fb19318600c0c7c7384b58537b26c5fc674878",
    "source_news_home.webp": "07021c046a3e6c2e9375f3afb684d2de725d70cd",
    "source_login_backdrop.webp": "b7b3ef31ce364d0d08cabf15e1c12fd06897884d",
    "source_login_portrait.webp": "6e022bb0d5221cbd51d60510ad6621468aefb357",
}


def git_blob_sha1(data: bytes) -> str:
    header = b"blob " + str(len(data)).encode("ascii") + b"\\0"
    return hashlib.sha1(header + data).hexdigest()


def main() -> None:
    failures = []
    for name, expected in EXPECTED.items():
        path = ASSET_DIR / name
        if not path.is_file():
            failures.append(f"Missing original reference asset: {path}")
            continue
        actual = git_blob_sha1(path.read_bytes())
        if actual != expected:
            failures.append(f"{name}: expected exact source blob {expected}, got {actual}")
    if failures:
        raise SystemExit("\\n".join(failures))
    print(f"PASS exact HTML reference artwork: {len(EXPECTED)} original WebP files")


if __name__ == "__main__":
    main()

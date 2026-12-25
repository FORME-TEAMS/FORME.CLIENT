#!/usr/bin/env python3
"""Guard the exact original inline WebP assets extracted from the HTML references.

This checks the Git blob hash (not a decoded/re-encoded pixel hash), so even a
lossy recompression or a one-byte modification is detected.
"""
from __future__ import annotations

import hashlib
import subprocess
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
    header = b"blob " + str(len(data)).encode("ascii") + b"\0"
    return hashlib.sha1(header + data).hexdigest()



def check_webp_attributes() -> None:
    # A source archive has no Git index/config to inspect. Its raw artwork
    # hashes are still checked exactly as before.
    if not (ROOT / ".git").exists():
        print("SKIP effective WebP Git attributes: source archive without .git metadata")
        return

    tracked = subprocess.check_output(["git", "ls-files", "-z"], cwd=ROOT)
    webps = [path for path in tracked.split(b"\0") if path.lower().endswith(b".webp")]
    if not webps:
        raise SystemExit("No tracked WebP files in Git index")

    attributes = {b"binary": b"set", b"text": b"unset",
                  b"diff": b"unset", b"merge": b"unset"}
    result = subprocess.check_output(
        ["git", "check-attr", "-z", "--stdin", "binary", "text", "diff", "merge"],
        input=b"\0".join(webps) + b"\0", cwd=ROOT,
    ).split(b"\0")
    if not result or result[-1] != b"" or (len(result) - 1) % 3:
        raise SystemExit("Invalid NUL-delimited git check-attr response")
    result = result[:-1]
    actual = {(path, attr): value for path, attr, value
              in zip(result[0::3], result[1::3], result[2::3])}
    failures = []
    for path in webps:
        for attr, expected in attributes.items():
            value = actual.get((path, attr))
            if value != expected:
                failures.append(
                    f"{path.decode(errors='replace')}: Git {attr.decode()} "
                    f"expected {expected.decode()}, got {value!r}"
                )
    if failures:
        raise SystemExit("\n".join(failures))
    print(f"PASS binary Git attributes: {len(webps)} tracked WebP files")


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
        raise SystemExit("\n".join(failures))
    print(f"PASS exact HTML reference artwork: {len(EXPECTED)} original WebP files")
    check_webp_attributes()


if __name__ == "__main__":
    main()

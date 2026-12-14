# Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later.
"""Build and run the standalone RWS-007 client regressions."""

import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile


TESTS = ("world_physics_test", "furniture_preview_test", "furniture_snapshot_test")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--expected-commit", help="Verify this full Git SHA and the tracked regression sources")
    parser.add_argument("--compiler", help="C++ compiler executable (defaults to CXX, cl on Windows, or c++)")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]

    revision = subprocess.check_output(
        ["git", "rev-parse", "--verify", "HEAD"], cwd=root, text=True
    ).strip()
    if args.expected_commit:
        if not re.fullmatch(r"[a-fA-F0-9]{40}", args.expected_commit):
            parser.error("--expected-commit requires a full 40-character Git SHA")
        if revision != args.expected_commit.lower():
            parser.error(f"client HEAD is {revision}, expected {args.expected_commit}")
        changes = subprocess.check_output(
            ["git", "status", "--porcelain", "--untracked-files=no", "--", "indra/llcommon", "tests/forme"],
            cwd=root, text=True,
        )
        if changes:
            parser.error(f"client regression sources differ from the expected checkout:\n{changes.rstrip()}")

    compiler = shutil.which(args.compiler or os.environ.get("CXX") or ("cl" if os.name == "nt" else "c++"))
    if not compiler:
        parser.error("no C++ compiler found; use --compiler or open a Visual Studio Developer Shell")
    msvc = Path(compiler).stem.casefold() in {"cl", "clang-cl"}
    include = root / "indra" / "llcommon"
    print(f"Client commit: {revision}", flush=True)

    passed = 0
    with tempfile.TemporaryDirectory(prefix="rws007-furniture-") as directory:
        for name in TESTS:
            source = root / "tests" / "forme" / f"{name}.cpp"
            executable = Path(directory) / (name + (".exe" if os.name == "nt" else ""))
            flags = (["/nologo", "/std:c++20", "/EHsc", "/W4", f"/I{include}", str(source), f"/Fe{executable}"]
                     if msvc else
                     ["-std=c++20", "-Wall", "-Wextra", "-Werror", "-pedantic", f"-I{include}",
                      str(source), "-o", str(executable)])
            try:
                subprocess.run([compiler, *flags], cwd=directory, check=True)
                subprocess.run([str(executable)], cwd=directory, check=True)
            except subprocess.CalledProcessError as error:
                print(f"FAIL {name} (exit {error.returncode})", flush=True)
                continue
            print(f"PASS {name}", flush=True)
            passed += 1

    print(f"RWS-007 client regressions: {passed}/{len(TESTS)} PASS.")
    return 0 if passed == len(TESTS) else 1


if __name__ == "__main__":
    sys.exit(main())

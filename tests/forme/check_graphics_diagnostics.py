#!/usr/bin/env python3
"""Guard the renderer's machine-readable OpenGL/GLSL capability diagnostics."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "indra/llrender/llgl.cpp"
source = SOURCE.read_text(encoding="utf-8")

required = {
    "GLSL version in structured GLInfo": 'info["GLInfo"]["GLSLVersion"]',
    "GLSL version in system diagnostics": 'info["glsl_version"]',
    "varying-vector limit": 'info["max_varying_vectors"] = mMaxVaryingVectors',
    "uniform-block limit": 'info["max_uniform_block_size"] = mMaxUniformBlockSize',
    "GLSL version in readable diagnostic output": 'GLSL_VERSION',
    "headless GLSL diagnostic fallback": "unavailable (headless)",
}
missing = [label for label, token in required.items() if token not in source]
if missing:
    raise SystemExit("Missing renderer diagnostics: " + ", ".join(missing))

print(f"PASS: {len(required)} renderer capability diagnostics are exposed.")

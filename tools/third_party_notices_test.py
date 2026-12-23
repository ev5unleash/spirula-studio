#!/usr/bin/env python3
"""Check coverage of the release's third-party notices."""
import pathlib

notices = pathlib.Path(__file__).resolve().parents[1] / "THIRD_PARTY_NOTICES.txt"
sections = {}
if notices.exists():
    for section in notices.read_text(encoding="utf-8").split("\n----\n"):
        heading, _, body = section.strip().partition("\n\n")
        if body.strip():
            sections[heading] = body

required = {
    "AprilTag", "ArUco (OpenCV)", "Zstandard", "GP-Log2 LUT generator (GoPro Labs)",
    "RoMa v2", "FlexGlue", "libnpy (npy.hpp)", "Dear ImGui",
    "Source Sans 3 (interface font)", "Source Code Pro (log font)", "Noto Sans CJK (CJK fonts)",
    "PoseLib", "geogram", "OpenEXR", "sam3.cpp", "splat-transform", "miniz",
    "gsplat", "PPISP", "MoltenVK (macOS)", "libomp (macOS)",
    "fused-ssim", "fused-bilagrid", "Rounded cone intersection (Inigo Quilez)",
    "Hash without Sine (Dave Hoskins)", "COLMAP", "ALIKED", "GLFW", "Wayland protocols (Linux)",
    "ProggyClean (Dear ImGui default font)", "ProggyForever (Dear ImGui default font)",
    "cereal (macOS)", "SPIRV-Cross (macOS)", "SPIRV-Tools (macOS)",
}
missing = sorted(required - sections.keys())
if missing:
    raise SystemExit("Missing third-party notices: " + ", ".join(missing))
print(f"All {len(required)} required third-party notices are present.")

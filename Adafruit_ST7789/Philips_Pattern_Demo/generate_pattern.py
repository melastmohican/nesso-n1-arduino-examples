#!/usr/bin/env python3
"""Regenerate pattern.h for the Nesso N1 (180x135 RGB565, 4:3 so the circles stay round).

Needs ImageMagick (`magick`) and original_pm5544.png in this folder. No Pillow required.
    python3 generate_pattern.py
"""
import subprocess

W, H = 180, 135  # 4:3 picture, shown centred on the 240x135 screen with black side bars
SRC = "original_pm5544.png"

raw = subprocess.run(
    ["magick", SRC, "-filter", "Lanczos", "-resize", f"{W}x{H}!", "-depth", "8", "rgb:-"],
    check=True, capture_output=True).stdout
assert len(raw) == W * H * 3

vals = [((raw[i] & 0xF8) << 8) | ((raw[i + 1] & 0xFC) << 3) | (raw[i + 2] >> 3) for i in range(0, len(raw), 3)]

with open("pattern.h", "w") as f:
    f.write("// Generated Philips PM5544 test pattern\n")
    f.write("// Source: https://en.wikipedia.org/wiki/Philips_circle_pattern (Recreation_of_PM5544_PAL_test_pattern_(EPROM_circle_memory).png)\n")
    f.write(f"// Size: {W}x{H} RGB565\n")
    f.write("#ifndef _PATTERN_H\n#define _PATTERN_H\n\n#include <stdint.h>\n\n")
    f.write("#ifdef __cplusplus\nextern \"C\" {\n#endif\n\n")
    f.write(f"const uint16_t pattern_bitmap[{W * H}] = {{\n")
    for i in range(0, len(vals), 16):
        f.write(",".join("0x%04X" % v for v in vals[i:i + 16]) + ",\n")
    f.write("};\n\n#ifdef __cplusplus\n}\n#endif\n\n#endif\n")
print("wrote pattern.h", W, "x", H)

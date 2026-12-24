#!/usr/bin/env python3
"""Static consistency checks for the CyberSheep repository."""
from pathlib import Path
import json
import re

root = Path(__file__).resolve().parents[1]
cfg = (root / "sheep" / "config.h").read_text(encoding="utf-8")
ino = (root / "sheep" / "sheep.ino").read_text(encoding="utf-8")
gfx = (root / "sheep" / "graphics.h").read_text(encoding="utf-8")
web = (root / "sheep" / "web.h").read_text(encoding="utf-8")
readme = (root / "README.md").read_text(encoding="utf-8")
flashing = (root / "FLASHING.md").read_text(encoding="utf-8")
manifest = json.loads((root / "docs" / "manifest.json").read_text(encoding="utf-8"))

errors = []


def check(cond, msg):
    if not cond:
        errors.append(msg)


check((root / "sheep" / "sheep.ino").exists(), "Arduino sketch main file must match folder name (sheep/sheep.ino)")
PIN_MAP = {
    "TFT_SCLK": 12, "TFT_MOSI": 11, "TFT_RST": 8,
    "TFT_DC": 9, "TFT_CS": 10,
}
for name, value in PIN_MAP.items():
    check(re.search(r"#define\s+" + name + r"\s+" + str(value) + r"\b", cfg), f"config.h pin mismatch: {name}")
for pin in (12, 11, 8, 9, 10):
    check(f"GPIO{pin}" in readme, f"README missing GPIO{pin}")
for token in ("FrameCanvas", "drawRGBBitmap", "triggerBleat", "spawnCarrots", "setWeather", "drawBleat"):
    check(token in ino + gfx, f"Missing implementation token: {token}")
for endpoint in ('"/a"', '"/t"', '"/s"'):
    check(endpoint in ino, f"Missing web endpoint: {endpoint}")
check('AP_SSID "CyberSheep"' in cfg, "Wrong AP SSID")
check("192.168.4.1" in web and "192.168.4.1" in flashing, "Missing AP URL")
check(manifest["builds"][0]["chipFamily"] == "ESP32-S3", "Wrong chipFamily")
check([p["offset"] for p in manifest["builds"][0]["parts"]] == [0, 32768, 57344, 65536], "Wrong flash offsets")
sums = root / "docs" / "firmware" / "SHA256SUMS"
if sums.exists():
    names = [line.split()[1] for line in sums.read_text(encoding="utf-8").splitlines() if line.strip()]
    check(set(names) == {"bootloader.bin", "partitions.bin", "boot_app0.bin", "sheep.bin"}, "SHA256SUMS entries mismatch")

if errors:
    for e in errors:
        print("FAIL:", e)
    raise SystemExit(1)
print("OK: pin map, endpoints, features, manifest and docs are consistent")

#!/usr/bin/env python3
"""Guard against fake/invented HUD elements creeping back.

Screenshot audit (24.12.2026): HK$ 0 counter, "Willkommen in
Hongkong" as objective, 512 m distance to a placeholder
marker, Stadt/Ziel/Story/Combo touch buttons, invented
"Kampfhaltung" toast, generic SF-Symbol circles. Objective/
marker positions and cash/XP progression are not runtime-
capable yet, so none of these may be displayed; touch buttons
may only trigger actions that really exist.

Run: python3 tools/fake_ui_check.py
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
CONTENT = (ROOT / "apps/ipad/ContentView.swift").read_text()
HUD = (ROOT / "apps/ipad/AdaptiveTouchHUD.swift").read_text()
PLAYABLE = (ROOT / "apps/ipad/PlayableGameView.swift").read_text()

failures = []


def check(cond, message):
    if not cond:
        failures.append(message)


def code_only(src):
    """Strip // comments so explanatory notes don't trip checks."""
    return "\n".join(
        line for line in src.splitlines()
        if not line.lstrip().startswith("//"))


content = code_only(CONTENT)
hud = code_only(HUD)

# No money/XP display anywhere in the UI layer.
check("HK$" not in content, "HK$ counter displayed in ContentView")
check("input.money" not in content, "input.money displayed in ContentView")
check("faceProgress" not in content, "dead face meter displayed")

# No objective title/distance/marker from placeholder data.
check("Willkommen in Hongkong" not in content,
      "mission title shown as objective")
check("objectiveDistanceText" not in content, "objective distance shown")
check("storyMarker" not in content, "placeholder story marker shown")
check(not re.search(r"Text\(.*\\\(metres\) m", content),
      "metre distance text in HUD")

# No invented toast display.
check("input.infoText" not in content, "info toast displayed")
check("Kampfhaltung" not in PLAYABLE, "Kampfhaltung toast text present")
check('@Published var infoText = ""' in PLAYABLE,
      "infoText default must stay empty")

# Touch buttons only for real actions.
for banned in ('"story"', '"district"', '"aim"', '"fire"', "aiming"):
    check(banned not in hud, f"fake touch control {banned} in HUD")
for banned in ("districtRequest +=", "isAiming.toggle",
               "storyPressed = true", "firePressed = down"):
    check(banned not in hud, f"fake touch action {banned} in HUD")
for real in ('"move"', '"punch"', '"block"', '"dodge"', '"jump"',
             '"run"', '"interact"', '"steer"', '"exit"',
             '"accelerate"', '"brake"', '"handbrake"', '"turbo"'):
    check(real in hud, f"real touch control {real} missing")

# No generic SF-Symbol icon chrome on touch buttons / minimap.
check("Image(systemName: icon)" not in hud,
      "SF-Symbol icons on touch buttons")
check("location.north.fill" not in content,
      "SF-Symbol player arrow fallback")

# Minimap only from real decoded tiles.
check("hasTile" in content, "minimap not gated on real tiles")

if failures:
    for failure in failures:
        print(f"FAILED: {failure}")
    sys.exit(1)
print("fake_ui_check: all checks passed")

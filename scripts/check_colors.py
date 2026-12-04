#!/usr/bin/env python3
"""Checks that the QML carries no colour of its own (see docs/project/COLORS_HOWTO.md).

* every `Theme.<role>` used in src/views exists as a `color_*` key of src/config.json;
* no `Config.get("color_...")` is left (colours come from `Theme`);
* no hexadecimal colour literal is left in the QML, except in the files that are
  allowed to have them (flags and developer-only screens).

Exit status 0 when everything is fine, 1 otherwise. Usage: check_colors.py [repo root]
"""
import glob
import json
import os
import re
import sys

ROOT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..")
ALLOWED = ("FlagIcon.qml", "ScanConceptPreviewScreen.qml", "StatusBarPreviewScreen.qml", "DevOverlay.qml")


def role_name(key):
    parts = [p for p in key[len("color_"):].split("_") if p]
    return parts[0] + "".join(p.capitalize() for p in parts[1:])


config = json.load(open(os.path.join(ROOT, "src", "config.json"), encoding="utf-8"))
roles = {role_name(k) for k in config if k.startswith("color_")}
problems = []

# Methods of ThemeController (not colors)
METHODS = {"setColor", "themeIds", "currentTheme", "applyTheme", "themeColors"}

for path in sorted(glob.glob(os.path.join(ROOT, "src", "views", "**", "*.qml"), recursive=True)):
    name = os.path.basename(path)
    rel = os.path.relpath(path, ROOT)
    text = open(path, encoding="utf-8").read()
    for number, line in enumerate(text.split("\n"), 1):
        code = line.split("//")[0] if "://" not in line else line
        for m in re.finditer(r"\bTheme\.([A-Za-z0-9_]+)", code):
            if m.group(1) not in roles and m.group(1) not in METHODS:
                problems.append(f"{rel}:{number}: Theme.{m.group(1)} is not a color_* key of config.json")
        if name in ALLOWED:
            continue
        if re.search(r'Config\.get\(\s*["\']color_', code):
            problems.append(f'{rel}:{number}: Config.get("color_...") (use Theme)')
        if re.search(r'["\']#[0-9a-fA-F]{3,8}["\']', code):
            problems.append(f"{rel}:{number}: hexadecimal colour literal (add a color_* key and use Theme)")

if problems:
    print("\n".join(problems))
    print(f"{len(problems)} problem(s)")
    sys.exit(1)
print(f"colors OK ({len(roles)} roles)")

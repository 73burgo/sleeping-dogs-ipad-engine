#!/usr/bin/env python3
"""Inject Burhan's Sleeping Dogs cover as the app icon into an
unsigned IPA, privately and locally.

The cover artwork is proprietary, so it never goes into the
public repository as a loose asset. GitHub Actions builds the
IPA with the placeholder icon; this script then crops the
cover square, renders every iOS icon size, writes them into
the .app bundle, patches Info.plist (CFBundleIcons /
CFBundleIconFiles) and rezips. Feather signs the result as
usual, so the icon survives installation.

Usage:
    inject_app_icon.py COVER_IMAGE INPUT.ipa OUTPUT.ipa
"""
import io
import plistlib
import sys
import zipfile

from PIL import Image

# (point size, scales) for iPhone + iPad, plus the 1024
# marketing icon. File names follow Apple's AppIcon naming.
ICON_SET = [
    (20, [1, 2, 3]),
    (29, [1, 2, 3]),
    (40, [1, 2, 3]),
    (60, [2, 3]),
    (76, [1, 2]),
    (83.5, [2]),
]


def square_cover(path: str) -> Image.Image:
    image = Image.open(path).convert("RGB")
    width, height = image.size
    side = min(width, height)
    left = (width - side) // 2
    top = (height - side) // 2
    return image.crop((left, top, left + side, top + side))


def icon_files(cover: Image.Image) -> dict[str, bytes]:
    files: dict[str, bytes] = {}
    for points, scales in ICON_SET:
        for scale in scales:
            pixels = round(points * scale)
            label = f"{points:g}x{points:g}"
            name = f"AppIcon{label}@{scale}x.png"
            buffer = io.BytesIO()
            cover.resize((pixels, pixels), Image.LANCZOS).save(
                buffer, format="PNG")
            files[name] = buffer.getvalue()
    buffer = io.BytesIO()
    cover.resize((1024, 1024), Image.LANCZOS).save(buffer, format="PNG")
    files["AppIcon1024x1024@1x.png"] = buffer.getvalue()
    return files


def main() -> int:
    if len(sys.argv) != 4:
        print(__doc__)
        return 2
    cover_path, input_ipa, output_ipa = sys.argv[1:4]
    icons = icon_files(square_cover(cover_path))

    with zipfile.ZipFile(input_ipa) as source:
        names = source.namelist()
        app_prefix = next(
            name.split(".app/")[0] + ".app/"
            for name in names if ".app/Info.plist" in name)
        plist = plistlib.loads(source.read(app_prefix + "Info.plist"))
        icon_names = sorted(icons)
        plist["CFBundleIconFiles"] = icon_names
        plist["CFBundleIcons"] = {
            "CFBundlePrimaryIcon": {
                "CFBundleIconFiles": icon_names,
                "CFBundleIconName": "AppIcon",
            }
        }
        plist["CFBundleIcons~ipad"] = plist["CFBundleIcons"]
        patched_plist = plistlib.dumps(plist, fmt=plistlib.FMT_BINARY)

        with zipfile.ZipFile(output_ipa, "w",
                             zipfile.ZIP_DEFLATED) as target:
            for name in names:
                base = name[len(app_prefix):] if name.startswith(
                    app_prefix) else ""
                if base in icons:
                    continue  # replaced below
                data = patched_plist if name == app_prefix + "Info.plist" \
                    else source.read(name)
                target.writestr(name, data)
            for name, data in icons.items():
                target.writestr(app_prefix + name, data)
    print(f"icon injected: {len(icons)} sizes -> {output_ipa}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

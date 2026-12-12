#!/usr/bin/env python3
"""Writes AppIcon.icns. Usage: make_app_icon.py <out.icns> [game-image.png]

With a game image (one of the frames extracted from your own copy of the game,
for example Images/502.png) the icon is that picture cropped square around the
face. Without one it draws a plain placeholder. The icon is built on your
machine and is never committed."""
import os, subprocess, sys, tempfile
from PIL import Image, ImageDraw, ImageFilter, ImageFont

def from_game_image(path, size):
    src = Image.open(path).convert("RGBA")
    w, h = src.size
    side = min(w, h)
    cx = int(w * 0.40) if w > h else w // 2
    left = max(0, min(w - side, cx - side // 2))
    top = 0
    crop = src.crop((left, top, left + side, top + side)).resize((size * 4, size * 4), Image.LANCZOS)
    s = size * 4
    mask = Image.new("L", (s, s), 0)
    inset = int(s * 0.04)
    ImageDraw.Draw(mask).rounded_rectangle((inset, inset, s - inset, s - inset), int(s * 0.2237), fill=255)
    out = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    out.paste(crop, (0, 0), mask)
    return out.resize((size, size), Image.LANCZOS)


def draw(size):
    if SOURCE:
        return from_game_image(SOURCE, size)
    s = size * 4
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    r = int(s * 0.2237)
    inset = int(s * 0.04)
    d.rounded_rectangle((inset, inset, s - inset, s - inset), r, fill=(10, 10, 16, 255))
    glow = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    g = ImageDraw.Draw(glow)
    g.ellipse((s * 0.22, s * 0.04, s * 0.78, s * 0.56), fill=(255, 150, 40, 200))
    glow = glow.filter(ImageFilter.GaussianBlur(s * 0.08))
    mask = Image.new("L", (s, s), 0)
    ImageDraw.Draw(mask).rounded_rectangle((inset, inset, s - inset, s - inset), r, fill=255)
    img = Image.composite(Image.alpha_composite(img, glow), img, mask)
    d = ImageDraw.Draw(img)
    d.polygon([(s * 0.5, s * 0.13), (s * 0.38, s * 0.30), (s * 0.62, s * 0.30)], fill=(30, 22, 18, 255))
    d.ellipse((s * 0.43, s * 0.26, s * 0.57, s * 0.36), fill=(255, 226, 150, 255))
    d.rectangle((inset, s * 0.72, s - inset, s - inset), fill=(24, 18, 22, 255))
    d.rounded_rectangle((inset, s * 0.72, s - inset, s * 0.74), 0, fill=(70, 40, 40, 255))
    font = None
    for path in ("/System/Library/Fonts/Menlo.ttc", "/System/Library/Fonts/Helvetica.ttc"):
        if os.path.exists(path):
            font = ImageFont.truetype(path, int(s * 0.34)); break
    if font:
        d.text((s * 0.5, s * 0.55), "1", font=font, fill=(230, 60, 40, 255), anchor="mm")
    clipped = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    clipped.paste(img, (0, 0), mask)
    return clipped.resize((size, size), Image.LANCZOS)

out = sys.argv[1]
SOURCE = sys.argv[2] if len(sys.argv) > 2 and os.path.exists(sys.argv[2]) else None
with tempfile.TemporaryDirectory() as tmp:
    iconset = os.path.join(tmp, "AppIcon.iconset"); os.mkdir(iconset)
    for base in (16, 32, 128, 256, 512):
        draw(base).save(os.path.join(iconset, "icon_%dx%d.png" % (base, base)))
        draw(base * 2).save(os.path.join(iconset, "icon_%dx%d@2x.png" % (base, base)))
    subprocess.check_call(["iconutil", "-c", "icns", iconset, "-o", out])

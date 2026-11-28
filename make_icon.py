#!/usr/bin/env python3
"""Generate Code/resources/icon.png and icon.ico for RetroMovies (film reel + film strip)."""

from __future__ import annotations

import math
from pathlib import Path

from PIL import Image, ImageDraw

SIZE = 1024
BG_TOP = (58, 20, 24, 255)
BG_BOT = (22, 10, 14, 255)
REEL = (206, 210, 218, 255)
REEL_DARK = (120, 126, 138, 255)
HUB = (60, 64, 74, 255)
FILM = (28, 24, 22, 255)
FRAME = (240, 176, 64, 255)
HOLE = (250, 240, 220, 255)


def gradient_bg(size: int) -> Image.Image:
    bg = Image.new("RGBA", (size, size))
    d = ImageDraw.Draw(bg)
    for y in range(size):
        t = y / (size - 1)
        d.line([(0, y), (size, y)], fill=tuple(int(BG_TOP[i] + (BG_BOT[i] - BG_TOP[i]) * t) for i in range(4)))
    mask = Image.new("L", (size, size), 0)
    pad = int(size * 0.06)
    ImageDraw.Draw(mask).rounded_rectangle([pad, pad, size - pad, size - pad], radius=int(size * 0.19), fill=255)
    out = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    out.paste(bg, (0, 0), mask)
    return out


def draw_icon(size: int = SIZE) -> Image.Image:
    img = gradient_bg(size)
    d = ImageDraw.Draw(img)
    s = size / 1024

    # Film strip running off the reel toward the bottom-right
    strip = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    sd = ImageDraw.Draw(strip)
    sw, sh = int(620 * s), int(190 * s)
    x0, y0 = int(380 * s), int(650 * s)
    sd.rectangle([x0, y0, x0 + sw, y0 + sh], fill=FILM)
    for i in range(9):  # sprocket holes
        hx = x0 + int((20 + i * 68) * s)
        for hy in (y0 + int(14 * s), y0 + sh - int(38 * s)):
            sd.rounded_rectangle([hx, hy, hx + int(36 * s), hy + int(24 * s)], radius=int(5 * s), fill=HOLE)
    for i in range(4):  # frames
        fx = x0 + int((24 + i * 150) * s)
        sd.rounded_rectangle([fx, y0 + int(52 * s), fx + int(126 * s), y0 + sh - int(52 * s)], radius=int(8 * s), fill=FRAME)
    strip = strip.rotate(-14, resample=Image.BICUBIC, center=(x0, y0 + sh // 2))
    mask = Image.new("L", (size, size), 0)
    pad = int(size * 0.06)
    ImageDraw.Draw(mask).rounded_rectangle([pad, pad, size - pad, size - pad], radius=int(size * 0.19), fill=255)
    clipped = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    clipped.paste(strip, (0, 0), Image.composite(strip.getchannel("A"), Image.new("L", (size, size), 0), mask))
    img.alpha_composite(clipped)

    # Reel
    cx, cy, r = int(430 * s), int(430 * s), int(300 * s)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=REEL)
    ri = int(r * 0.9)
    d.ellipse([cx - ri, cy - ri, cx + ri, cy + ri], outline=REEL_DARK, width=int(10 * s))
    hr = int(r * 0.30)
    for k in range(5):
        a = math.radians(-90 + k * 72)
        hx, hy = cx + math.cos(a) * r * 0.56, cy + math.sin(a) * r * 0.56
        d.ellipse([hx - hr, hy - hr, hx + hr, hy + hr], fill=HUB)
    cr = int(r * 0.17)
    d.ellipse([cx - cr, cy - cr, cx + cr, cy + cr], fill=HUB)
    pr = int(r * 0.07)
    d.ellipse([cx - pr, cy - pr, cx + pr, cy + pr], fill=REEL)
    return img


def main() -> None:
    here = Path(__file__).resolve().parent / "Code" / "resources"
    big = draw_icon()
    big.resize((256, 256), Image.LANCZOS).save(here / "icon.png")
    big.save(here / "icon.ico", sizes=[(s, s) for s in (16, 24, 32, 48, 64, 128, 256)])
    print("wrote icon.png, icon.ico")


if __name__ == "__main__":
    main()

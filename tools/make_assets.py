#!/usr/bin/env python3
"""Tillfälliga placeholder-PNG:er i exakt rätt format. Ersätt filerna i assets/ med riktiga bilder
(samma namn och mått) när de finns – koden behöver inte ändras.

  panel_bg.png             1000×560
  wear_overlay.png         1000×560, RGBA (valfri)
  knob_large_strip.png     96×96 per ruta, 128 rutor vertikalt
  knob_small_strip.png     64×64 per ruta, 128 rutor vertikalt
  switch_toggle_strip.png  48×48 per ruta, 2 rutor vertikalt (av, på)
  pad_rubber_sheet.png     120×120 per ruta, 2 rutor vertikalt (uppe, nedtryckt)

Kör:  python3 tools/make_assets.py
"""
import math
import os
import random
from PIL import Image, ImageDraw, ImageFilter

OUT = os.path.join(os.path.dirname(__file__), "..", "assets")
PLATE = (59, 52, 45)
PLATE_DARK = (44, 39, 34)
PLATE_EDGE = (74, 66, 57)
SCREW = (107, 99, 87)
SILK = (230, 223, 204)
SILK_DIM = (167, 158, 138)
BODY = (31, 28, 25)
SKIRT = (43, 39, 35)
LED_ON = (217, 130, 43)
LED_OFF = (74, 53, 36)
SS = 4  # översampling
A0, A1 = math.radians(-135), math.radians(135)


def panel():
    w, h = 1000, 560
    rnd = random.Random(7)
    img = Image.new("RGB", (w, h), PLATE)
    # matt korn
    noise = Image.effect_noise((w, h), 10).convert("L")
    img = Image.blend(img, Image.merge("RGB", (noise, noise, noise)), 0.05)
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, w - 1, h - 1], outline=PLATE_DARK)
    d.rectangle([1, 1, w - 2, h - 2], outline=PLATE_EDGE, width=2)
    for (x, y) in [(10, 10), (w - 10, 10), (10, h - 10), (w - 10, h - 10)]:
        d.ellipse([x - 5, y - 5, x + 5, y + 5], fill=SCREW)
        a = rnd.uniform(0, math.pi)
        d.line([x - 3.5 * math.cos(a), y - 3.5 * math.sin(a), x + 3.5 * math.cos(a), y + 3.5 * math.sin(a)], fill=PLATE_DARK, width=2)
    img.save(os.path.join(OUT, "panel_bg.png"))


def wear():
    w, h = 1000, 560
    rnd = random.Random(11)
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    # tunna repor
    for _ in range(70):
        x, y = rnd.uniform(0, w), rnd.uniform(0, h)
        a, l = rnd.uniform(-0.4, 0.4), rnd.uniform(8, 60)
        d.line([x, y, x + l * math.cos(a), y + l * math.sin(a)], fill=(255, 245, 225, rnd.randint(6, 16)), width=1)
    # nötta kanter och fläckar
    for _ in range(14):
        x, y, r = rnd.uniform(0, w), rnd.uniform(0, h), rnd.uniform(20, 90)
        d.ellipse([x - r, y - r, x + r, y + r], fill=(20, 15, 10, rnd.randint(8, 18)))
    img = img.filter(ImageFilter.GaussianBlur(0.6))
    edge = Image.new("L", (w, h), 0)
    ImageDraw.Draw(edge).rectangle([0, 0, w - 1, h - 1], outline=40, width=14)
    edge = edge.filter(ImageFilter.GaussianBlur(10))
    img.alpha_composite(Image.merge("RGBA", (Image.new("L", (w, h), 15),) * 3 + (edge,)))
    img.save(os.path.join(OUT, "wear_overlay.png"))


def knob_frame(size, pos):
    S = size * SS
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    c = S / 2
    R = S / 2
    # skalstreck (tryck på plåten, roterar inte)
    for i in range(11):
        a = A0 + (A1 - A0) * i / 10
        r0, r1 = R * 0.86, R * 0.98
        d.line([c + r0 * math.sin(a), c - r0 * math.cos(a), c + r1 * math.sin(a), c - r1 * math.cos(a)],
               fill=SILK_DIM, width=max(1, int(S * (0.025 if i in (0, 10) else 0.016))))
    skirt, body = R * 0.78, R * 0.6
    d.ellipse([c - skirt, c - skirt, c + skirt, c + skirt], fill=SKIRT, outline=(22, 20, 18), width=SS)
    # räfflor på kjolen
    for i in range(36):
        a = 2 * math.pi * i / 36 + (A0 + (A1 - A0) * pos)
        d.line([c + body * math.sin(a), c - body * math.cos(a), c + skirt * 0.97 * math.sin(a), c - skirt * 0.97 * math.cos(a)],
               fill=(34, 31, 28), width=SS)
    d.ellipse([c - body, c - body, c + body, c + body], fill=BODY, outline=(46, 42, 38), width=SS // 2)
    a = A0 + (A1 - A0) * pos
    w = max(SS * 2, int(S * 0.06))
    d.line([c + skirt * 0.25 * math.sin(a), c - skirt * 0.25 * math.cos(a), c + skirt * 0.92 * math.sin(a), c - skirt * 0.92 * math.cos(a)],
           fill=SILK, width=w)
    return img.resize((size, size), Image.LANCZOS)


def strip(name, size, frames):
    out = Image.new("RGBA", (size, size * frames), (0, 0, 0, 0))
    for i in range(frames):
        out.paste(knob_frame(size, i / (frames - 1)), (0, i * size))
    out.save(os.path.join(OUT, name))


def led(d, box, on):
    x0, y0, x1, y1 = box
    d.ellipse([x0 - SS, y0 - SS, x1 + SS, y1 + SS], fill=(0, 0, 0, 140))
    d.ellipse(box, fill=LED_ON if on else LED_OFF)
    if on:
        w = (x1 - x0)
        d.ellipse([x0 + w * 0.22, y0 + w * 0.18, x0 + w * 0.55, y0 + w * 0.5], fill=(236, 168, 90))


def toggle():
    size = 48
    out = Image.new("RGBA", (size, size * 2), (0, 0, 0, 0))
    for f, on in enumerate((False, True)):
        S = size * SS
        img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
        d = ImageDraw.Draw(img)
        l = S * 0.18
        led(d, [S / 2 - l / 2, S * 0.06, S / 2 + l / 2, S * 0.06 + l], on)
        k = [S * 0.14, S * 0.06 + l + S * 0.12, S * 0.86, S * 0.96]
        d.rounded_rectangle(k, radius=SS * 2, fill=(10, 9, 8, 200))
        inset = SS * (3 if on else 1.5)
        d.rounded_rectangle([k[0] + inset, k[1] + inset, k[2] - inset, k[3] - inset], radius=SS * 2,
                            fill=SKIRT if on else (38, 35, 31))
        out.paste(img.resize((size, size), Image.LANCZOS), (0, f * size))
    out.save(os.path.join(OUT, "switch_toggle_strip.png"))


def pad():
    size = 120
    out = Image.new("RGBA", (size, size * 2), (0, 0, 0, 0))
    for f, down in enumerate((False, True)):
        S = size * SS
        img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
        d = ImageDraw.Draw(img)
        d.rounded_rectangle([S * 0.04, S * 0.04, S * 0.96, S * 0.96], radius=S * 0.08, fill=(12, 11, 10, 220))
        inset = S * (0.1 if down else 0.07)
        d.rounded_rectangle([inset, inset, S - inset, S - inset], radius=S * 0.07, fill=(52, 48, 43) if not down else (44, 40, 36))
        out.paste(img.resize((size, size), Image.LANCZOS), (0, f * size))
    out.save(os.path.join(OUT, "pad_rubber_sheet.png"))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    panel(); wear()
    strip("knob_large_strip.png", 96, 128)
    strip("knob_small_strip.png", 64, 128)
    toggle(); pad()
    for f in sorted(os.listdir(OUT)):
        if f.endswith(".png"):
            im = Image.open(os.path.join(OUT, f))
            print(f"{f:26s} {im.size[0]}×{im.size[1]}")

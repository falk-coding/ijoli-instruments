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


def mottle(w, h, seed):
    """Fläckig, ojämn struktur: flera lager mjukt brus i olika skalor (0..1)."""
    rnd = random.Random(seed)
    acc = Image.new("F", (w, h), 0.0)
    for scale, weight in ((6, 0.45), (22, 0.3), (70, 0.15), (220, 0.1)):
        small = Image.new("L", (max(2, w // scale), max(2, h // scale)))
        small.putdata([rnd.randint(0, 255) for _ in range(small.width * small.height)])
        layer = small.resize((w, h), Image.BICUBIC).convert("F")
        acc = ImageMath_add(acc, layer, weight)
    return acc


def ImageMath_add(a, b, wgt):
    from PIL import ImageMath
    return ImageMath.lambda_eval(lambda e: e["a"] + e["b"] * wgt, a=a, b=b)


def panel():
    w, h = 1000, 560
    base = Image.new("RGB", (w, h), PLATE)
    # fläckig ton: ±10 % ljushet, lite varmare/kallare partier
    mt = mottle(w, h, 21)
    lum = mt.point(lambda v: v / 255.0 * 0 + v).convert("L")
    lum = Image.eval(lum, lambda v: max(0, min(255, int((v - 128) * 1.6 + 128))))
    dark = Image.new("RGB", (w, h), (46, 40, 34))
    light = Image.new("RGB", (w, h), (72, 64, 54))
    img = Image.composite(light, dark, lum)
    img = Image.blend(base, img, 0.75)
    # fint korn och svag borstning
    noise = Image.effect_noise((w, h), 16).convert("L")
    img = Image.blend(img, Image.merge("RGB", (noise,) * 3), 0.045)
    streak = Image.effect_noise((w, 1), 30).convert("L").resize((w, h))
    img = Image.blend(img, Image.merge("RGB", (streak,) * 3), 0.025)
    # smuts i hörn och kanter, nötta ljusare fläckar
    rnd = random.Random(9)
    grime = Image.new("L", (w, h), 0)
    gd = ImageDraw.Draw(grime)
    for _ in range(26):
        x = rnd.choice([rnd.uniform(0, 120), rnd.uniform(w - 120, w), rnd.uniform(0, w)])
        y = rnd.choice([rnd.uniform(0, 80), rnd.uniform(h - 160, h), rnd.uniform(0, h)])
        r = rnd.uniform(20, 110)
        gd.ellipse([x - r, y - r * rnd.uniform(0.5, 1.0), x + r, y + r * rnd.uniform(0.5, 1.0)], fill=rnd.randint(30, 80))
    grime = grime.filter(ImageFilter.GaussianBlur(28))
    img = Image.composite(Image.new("RGB", (w, h), (24, 21, 18)), img, grime)
    rub = Image.new("L", (w, h), 0)
    rd = ImageDraw.Draw(rub)
    for _ in range(10):
        x, y, r = rnd.uniform(60, w - 60), rnd.uniform(60, 440), rnd.uniform(30, 90)
        rd.ellipse([x - r, y - r * 0.6, x + r, y + r * 0.6], fill=rnd.randint(20, 45))
    rub = rub.filter(ImageFilter.GaussianBlur(30))
    img = Image.composite(Image.new("RGB", (w, h), (86, 77, 65)), img, rub)
    # mjuk vinjett (matt, ingen glans)
    vig = Image.new("L", (w, h), 0)
    ImageDraw.Draw(vig).rectangle([0, 0, w - 1, h - 1], outline=255, width=40)
    vig = vig.filter(ImageFilter.GaussianBlur(40))
    img = Image.composite(Image.new("RGB", (w, h), PLATE_DARK), img, vig.point(lambda v: v * 0.5))
    d = ImageDraw.Draw(img)
    # nedre däck för klaviaturen (klaviaturen ligger på y 456, däcket börjar 8 px ovanför)
    deck = 448
    deck_img = Image.composite(Image.new("RGB", (w, h), (34, 30, 26)), Image.new("RGB", (w, h), (24, 21, 18)), lum.point(lambda v: v // 3))
    img.paste(deck_img.crop((0, deck, w, h)), (0, deck))
    d = ImageDraw.Draw(img)
    d.line([0, deck, w, deck], fill=(84, 75, 64), width=1)
    d.line([0, deck + 1, w, deck + 1], fill=(16, 14, 12), width=2)
    d.rectangle([0, 0, w - 1, h - 1], outline=(30, 27, 24))
    d.line([1, 1, w - 2, 1], fill=PLATE_EDGE, width=2)
    d.line([1, 1, 1, h - 2], fill=PLATE_EDGE, width=2)
    img = img.convert("RGBA")
    for (x, y, rot) in [(12, 12, 0.3), (w - 12, 12, 1.1), (12, h - 12, 2.0), (w - 12, h - 12, 0.7)]:
        img.alpha_composite(screw(rot), (x - 12, y - 12))
    img.convert("RGB").save(os.path.join(OUT, "panel_bg.png"))


def screw(rot):
    S = 24 * SS
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    sh = Image.new("L", (S, S), 0)
    ImageDraw.Draw(sh).ellipse([S * 0.22, S * 0.26, S * 0.82, S * 0.86], fill=170)
    sh = sh.filter(ImageFilter.GaussianBlur(S * 0.04))
    im.alpha_composite(Image.merge("RGBA", (Image.new("L", (S, S), 0),) * 3 + (sh,)))
    d = ImageDraw.Draw(im)
    r0 = S * 0.29
    c = S / 2
    for i in range(int(r0), 0, -1):
        t = i / r0
        col = tuple(int(lo + (hi - lo) * (1 - t) * 0.9) for lo, hi in zip((78, 72, 63), (150, 142, 128)))
        d.ellipse([c - i - S * 0.04 * (1 - t), c - i - S * 0.04 * (1 - t), c + i - S * 0.04 * (1 - t), c + i - S * 0.04 * (1 - t)], fill=col + (255,))
    d.ellipse([c - r0, c - r0, c + r0, c + r0], outline=(35, 32, 28, 255), width=SS)
    for ang in (rot, rot + math.pi / 2):
        dx, dy = math.cos(ang) * r0 * 0.7, math.sin(ang) * r0 * 0.7
        d.line([c - dx, c - dy, c + dx, c + dy], fill=(38, 35, 31, 255), width=int(SS * 1.6))
    return im.resize((24, 24), Image.LANCZOS)


def wear():
    w, h = 1000, 560
    rnd = random.Random(11)
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    # tunna repor
    for _ in range(140):
        x, y = rnd.uniform(0, w), rnd.uniform(0, h)
        a, l = rnd.uniform(-0.4, 0.4), rnd.uniform(8, 60)
        d.line([x, y, x + l * math.cos(a), y + l * math.sin(a)], fill=(255, 245, 225, rnd.randint(6, 16)), width=1)
    # nötta kanter och fläckar
    for _ in range(30):
        x, y, r = rnd.uniform(0, w), rnd.uniform(0, h), rnd.uniform(15, 90)
        d.ellipse([x - r, y - r * rnd.uniform(0.4, 1), x + r, y + r * rnd.uniform(0.4, 1)], fill=(20, 15, 10, rnd.randint(10, 26)))
    img = img.filter(ImageFilter.GaussianBlur(0.6))
    edge = Image.new("L", (w, h), 0)
    ImageDraw.Draw(edge).rectangle([0, 0, w - 1, h - 1], outline=40, width=14)
    edge = edge.filter(ImageFilter.GaussianBlur(10))
    img.alpha_composite(Image.merge("RGBA", (Image.new("L", (w, h), 15),) * 3 + (edge,)))
    img.save(os.path.join(OUT, "wear_overlay.png"))


def shadow_layer(S, box, blur, alpha):
    sh = Image.new("L", (S, S), 0)
    ImageDraw.Draw(sh).ellipse(box, fill=alpha)
    sh = sh.filter(ImageFilter.GaussianBlur(blur))
    return Image.merge("RGBA", (Image.new("L", (S, S), 0),) * 3 + (sh,))


def radial(d, c, r, inner, outer, off=(0, 0)):
    for i in range(int(r), 0, -1):
        t = i / r
        col = tuple(int(o + (n - o) * (1 - t)) for n, o in zip(inner, outer))
        d.ellipse([c[0] - i + off[0] * (1 - t), c[1] - i + off[1] * (1 - t), c[0] + i + off[0] * (1 - t), c[1] + i + off[1] * (1 - t)], fill=col + (255,))


def knob_frame(size, pos, large):
    S = size * SS
    c = S / 2
    R = S / 2
    a = A0 + (A1 - A0) * pos
    sin, cos = math.sin(a), math.cos(a)
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    # skalstreck (tryck på plåten, roterar inte)
    marks = 21 if large else 11
    for i in range(marks):
        m = A0 + (A1 - A0) * i / (marks - 1)
        major = (not large) or i % 2 == 0
        r0, r1 = R * (0.88 if major else 0.92), R * 0.995
        d.line([c + r0 * math.sin(m), c - r0 * math.cos(m), c + r1 * math.sin(m), c - r1 * math.cos(m)],
               fill=SILK_DIM + (220,), width=max(1, int(S * (0.02 if major else 0.012))))
    flange = R * 0.8
    skirt = R * (0.66 if large else 0.64)
    wall = R * (0.1 if large else 0.08)
    # skugga (förskjuten nedåt = höjd)
    img.alpha_composite(shadow_layer(S, [c - flange * 0.97, c - flange + S * 0.045, c + flange * 0.97, c + flange + S * 0.045], S * 0.028, 215))
    d = ImageDraw.Draw(img)
    # krage / fläns vid basen
    if large:
        radial(d, (c, c), flange, (150, 141, 126), (88, 82, 72), (-S * 0.05, -S * 0.05))
        for rr in range(int(skirt), int(flange), SS):
            d.ellipse([c - rr, c - rr, c + rr, c + rr], outline=(0, 0, 0, 28), width=1)
    else:
        radial(d, (c, c), flange, (40, 36, 32), (18, 16, 14), (-S * 0.04, -S * 0.04))
    d.ellipse([c - flange, c - flange, c + flange, c + flange], outline=(10, 9, 8, 200), width=SS)
    d.arc([c - flange + SS, c - flange + SS, c + flange - SS, c + flange - SS], 190, 315,
          fill=(255, 248, 232, 70 if large else 26), width=SS)
    # sidovägg (kjolen sedd lite uppifrån)
    d.ellipse([c - skirt, c - skirt + wall, c + skirt, c + skirt + wall], fill=(8, 7, 6, 255))
    d.rectangle([c - skirt, c, c + skirt, c + wall], fill=(8, 7, 6, 255))
    # kjol med räfflor
    d.ellipse([c - skirt, c - skirt, c + skirt, c + skirt], fill=SKIRT, outline=(14, 12, 11), width=SS)
    inner = skirt * (0.78 if large else 0.74)
    ribs = 48 if large else 32
    for i in range(ribs):
        ra = a + 2 * math.pi * i / ribs
        d.line([c + inner * math.sin(ra), c - inner * math.cos(ra), c + skirt * 0.96 * math.sin(ra), c - skirt * 0.96 * math.cos(ra)],
               fill=(24, 21, 19), width=SS)
    d.arc([c - skirt + SS, c - skirt + SS, c + skirt - SS, c + skirt - SS], 195, 300, fill=(255, 245, 225, 46), width=SS)
    top = skirt * (0.66 if large else 0.72)
    if large:
        radial(d, (c, c), top, (168, 159, 144), (96, 89, 78), (-S * 0.04, -S * 0.04))
        rnd = random.Random(3)
        for rr in range(0, int(top), SS):
            d.ellipse([c - rr, c - rr, c + rr, c + rr], outline=(0, 0, 0, rnd.randint(8, 24)), width=1)
        d.arc([c - top, c - top, c + top, c + top], 200, 290, fill=(255, 250, 235, 80), width=SS)
        d.ellipse([c - top, c - top, c + top, c + top], outline=(20, 18, 16, 210), width=SS)
        d.line([c + top * 0.15 * sin, c - top * 0.15 * cos, c + top * 0.9 * sin, c - top * 0.9 * cos], fill=(22, 20, 18), width=int(S * 0.035))
    else:
        radial(d, (c, c), top, (44, 40, 36), (22, 20, 18), (-S * 0.05, -S * 0.07))
        d.arc([c - top + SS, c - top + SS, c + top - SS, c + top - SS], 205, 290, fill=(255, 245, 225, 36), width=SS)
        d.line([c + top * 0.18 * sin, c - top * 0.18 * cos, c + top * 0.92 * sin, c - top * 0.92 * cos], fill=SILK, width=max(SS * 2, int(S * 0.06)))
    # markeringsprick på kjolens kant
    pr = S * (0.026 if large else 0.032)
    px, py = c + skirt * 0.87 * sin, c - skirt * 0.87 * cos
    d.ellipse([px - pr, py - pr, px + pr, py + pr], fill=SILK)
    if large:
        # visarstreck på flänsen
        d.line([c + skirt * 1.02 * sin, c - skirt * 1.02 * cos, c + flange * 0.96 * sin, c - flange * 0.96 * cos], fill=(30, 27, 24), width=int(S * 0.03))
    return img.resize((size, size), Image.LANCZOS)


def strip(name, size, frames):
    out = Image.new("RGBA", (size, size * frames), (0, 0, 0, 0))
    for i in range(frames):
        out.paste(knob_frame(size, i / (frames - 1), size >= 90), (0, i * size))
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
        k = [S * 0.14, S * 0.06 + l + S * 0.12, S * 0.86, S * 0.94]
        sh = Image.new("L", (S, S), 0)
        ImageDraw.Draw(sh).rounded_rectangle([k[0], k[1] + S * 0.03, k[2], k[3] + S * 0.03], radius=SS * 2, fill=180)
        sh = sh.filter(ImageFilter.GaussianBlur(S * 0.03))
        img.alpha_composite(Image.merge("RGBA", (Image.new("L", (S, S), 0),) * 3 + (sh,)))
        d = ImageDraw.Draw(img)
        d.rounded_rectangle(k, radius=SS * 2, fill=(10, 9, 8, 230))
        inset = SS * (3 if on else 1.5)
        kk = [k[0] + inset, k[1] + inset, k[2] - inset, k[3] - inset]
        d.rounded_rectangle(kk, radius=SS * 2, fill=SKIRT if on else (40, 37, 33))
        if not on:
            d.line([kk[0] + SS * 2, kk[1] + SS, kk[2] - SS * 2, kk[1] + SS], fill=(255, 245, 225, 30), width=SS)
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

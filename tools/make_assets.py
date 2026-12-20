#!/usr/bin/env python3
"""LS-40: tillfälliga placeholder-PNG:er (gulnad elfenbensplåt) i exakt rätt format. Ersätt filerna i assets/ med riktiga bilder
(samma namn och mått) när de finns – koden behöver inte ändras.

  panel_bg.png             1000×580
  wear_overlay.png         1000×580, RGBA (valfri)
  knob_large_strip.png     112×112 per ruta, 128 rutor vertikalt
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
PLATE = (214, 198, 158)   # gulnad elfenben
PLATE_DARK = (176, 152, 108)
PLATE_EDGE = (232, 220, 190)
SCREW = (107, 99, 87)
SILK = (230, 223, 204)
SILK_DIM = (167, 158, 138)
INK = (62, 50, 36)        # mörkt tryck för skalstreck på elfenbensplåten
BODY = (31, 28, 25)
SKIRT = (43, 39, 35)
LED_ON = (214, 124, 38)
LED_OFF = (40, 29, 21)
SS = 4  # översampling

class Blend:
    """ImageDraw som verkligen blandar halvgenomskinliga färger på RGBA-bilder
    (PIL:s egen ImageDraw ersätter annars pixlarna, inklusive alfa)."""
    def __init__(self, img):
        self.img = img
        self.d = ImageDraw.Draw(img)

    def _translucent(self, k):
        for key in ("fill", "outline"):
            col = k.get(key)
            if isinstance(col, tuple) and len(col) == 4 and col[3] < 255:
                return True
        return False

    def __getattr__(self, name):
        def call(*a, **k):
            if not self._translucent(k):
                return getattr(self.d, name)(*a, **k)
            layer = Image.new("RGBA", self.img.size, (0, 0, 0, 0))
            getattr(ImageDraw.Draw(layer), name)(*a, **k)
            self.img.alpha_composite(layer)
        return call

    def textbbox(self, *a, **k):
        return self.d.textbbox(*a, **k)

    def textlength(self, *a, **k):
        return self.d.textlength(*a, **k)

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
    w, h = 1000, 580
    base = Image.new("RGB", (w, h), PLATE)
    # fläckig ton: ±10 % ljushet, lite varmare/kallare partier
    mt = mottle(w, h, 21)
    lum = mt.point(lambda v: v / 255.0 * 0 + v).convert("L")
    lum = Image.eval(lum, lambda v: max(0, min(255, int((v - 128) * 1.6 + 128))))
    dark = Image.new("RGB", (w, h), (200, 180, 136))
    light = Image.new("RGB", (w, h), (228, 216, 182))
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
    img = Image.composite(Image.new("RGB", (w, h), (150, 112, 58)), img, grime)   # gulnade fläckar
    rub = Image.new("L", (w, h), 0)
    rd = ImageDraw.Draw(rub)
    for _ in range(10):
        x, y, r = rnd.uniform(60, w - 60), rnd.uniform(60, 440), rnd.uniform(30, 90)
        rd.ellipse([x - r, y - r * 0.6, x + r, y + r * 0.6], fill=rnd.randint(20, 45))
    rub = rub.filter(ImageFilter.GaussianBlur(30))
    img = Image.composite(Image.new("RGB", (w, h), (236, 226, 200)), img, rub)
    # mjuk vinjett (matt, ingen glans)
    vig = Image.new("L", (w, h), 0)
    ImageDraw.Draw(vig).rectangle([0, 0, w - 1, h - 1], outline=255, width=40)
    vig = vig.filter(ImageFilter.GaussianBlur(40))
    img = Image.composite(Image.new("RGB", (w, h), (168, 128, 70)), img, vig.point(lambda v: v * 0.55))   # bärnstensbrun ålder i kanterna
    d = Blend(img)
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, w - 1, h - 1], outline=(120, 98, 64))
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


def logo_dark():
    """Falk-monogrammet i mörkt tryck (för den ljusa plåten): behåll formen, byt färg."""
    p = os.path.join(OUT, "logo_mark.png")
    if not os.path.exists(p):
        return
    im = Image.open(p).convert("RGBA")
    a = im.getchannel("A")
    ink = Image.new("RGBA", im.size, (36, 29, 22, 255))
    ink.putalpha(a)
    ink.save(p)


def wear():
    w, h = 1000, 580
    rnd = random.Random(11)
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = Blend(img)
    # tunna repor
    for _ in range(140):
        x, y = rnd.uniform(0, w), rnd.uniform(0, h)
        a, l = rnd.uniform(-0.4, 0.4), rnd.uniform(8, 60)
        d.line([x, y, x + l * math.cos(a), y + l * math.sin(a)], fill=(255, 250, 235, rnd.randint(10, 26)), width=1)
    # nötta kanter och fläckar
    for _ in range(30):
        x, y, r = rnd.uniform(0, w), rnd.uniform(0, h), rnd.uniform(15, 90)
        d.ellipse([x - r, y - r * rnd.uniform(0.4, 1), x + r, y + r * rnd.uniform(0.4, 1)], fill=(120, 85, 35, rnd.randint(8, 22)))
    img = img.filter(ImageFilter.GaussianBlur(0.6))
    edge = Image.new("L", (w, h), 0)
    ImageDraw.Draw(edge).rectangle([0, 0, w - 1, h - 1], outline=40, width=14)
    edge = edge.filter(ImageFilter.GaussianBlur(10))
    img.alpha_composite(Image.merge("RGBA", (Image.new("L", (w, h), 90), Image.new("L", (w, h), 62), Image.new("L", (w, h), 25), edge)))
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


# Vingvred ("pointer knob"): rund bas med upphöjd, avsmalnande vinge och vit visarlinje.
KNOB_COLS = {
    "black": dict(base=(24, 22, 19), top=(34, 31, 28), wall=(8, 7, 6), fin=(56, 51, 45), finWall=(17, 15, 13)),
    "red":   dict(base=(112, 34, 26), top=(128, 42, 32), wall=(50, 14, 10), fin=(156, 58, 44), finWall=(92, 27, 20)),
}


def fluted_frame(size, pos):
    """Makroratt i stil med 5210E: räfflad svart bakelit, fläns vid basen, aluminiumtopp med
    konisk borstning (reflexen roterar inte) och vit linje nerför sidan."""
    S = size * SS
    c = S / 2
    R = S / 2
    a = A0 + (A1 - A0) * pos
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = Blend(img)
    for i in range(21):
        m_ = A0 + (A1 - A0) * i / 20
        major = i % 2 == 0
        r0, r1 = R * (0.88 if major else 0.92), R * 0.995
        d.line([c + r0 * math.sin(m_), c - r0 * math.cos(m_), c + r1 * math.sin(m_), c - r1 * math.cos(m_)],
               fill=INK + (235,), width=max(1, int(S * (0.016 if major else 0.01))))
    rf = R * 0.8            # fläns
    rb = R * 0.68           # räfflad kropp (ytterradie)
    wall = R * 0.12
    img.alpha_composite(shadow_layer(S, [c - rf, c - rf + S * 0.04, c + rf, c + rf + S * 0.04], S * 0.025, 225))
    d = Blend(img)
    # fläns: vägg + ovansida
    d.ellipse([c - rf, c - rf + wall * 0.5, c + rf, c + rf + wall * 0.5], fill=(6, 6, 5, 255))
    radial(d, (c, c), rf, (26, 24, 21), (10, 9, 8), (-S * 0.05, -S * 0.07))
    d.arc([c - rf + SS, c - rf + SS, c + rf - SS, c + rf - SS], 200, 300, fill=(255, 248, 235, 45), width=SS)

    def scallop(r, n=10, depth=0.15, rot=0.0, dy=0.0):
        pts = []
        for k in range(360):
            t = 2 * math.pi * k / 360
            rr = r * (1 - depth * abs(math.cos(n * (t - rot) / 2)) ** 6)
            pts.append((c + rr * math.sin(t), c - rr * math.cos(t) + dy))
        return pts
    # kroppens sidovägg (räfflad), sedd lite uppifrån
    for dy in range(int(wall), 0, -SS):
        shade = int(10 + 14 * (1 - dy / wall))
        d.polygon(scallop(rb, rot=a, dy=dy), fill=(shade, shade - 1, shade - 2, 255))
    # kroppens ovansida
    d.polygon(scallop(rb, rot=a), fill=(42, 39, 35, 255))
    d.polygon(scallop(rb * 0.93, rot=a), fill=(36, 33, 30, 255))
    # mjuk ljusare kant på räfflornas ovansida (ljus uppifrån vänster)
    d.line(scallop(rb * 0.985, rot=a)[200:330], fill=(255, 245, 230, 34), width=SS)
    # aluminiumtopp med konisk borstning (per pixel)
    import numpy as np
    rc = rb * 0.78
    yy, xx = np.mgrid[0:S, 0:S].astype(np.float32)
    th = np.arctan2(xx - c, -(yy - c))
    rr = np.hypot(xx - c, yy - c)
    rnd = np.random.default_rng(4)
    fine = np.interp((th + np.pi) / (2 * np.pi) * 2048, np.arange(2049), rnd.normal(0, 1, 2049)).astype(np.float32)
    v = 0.6 + 0.24 * np.cos(2 * (th - 0.6)) + 0.07 * np.cos(6 * th) + 0.025 * fine
    v *= 1.0 - 0.06 * (rr / rc)
    g = np.clip(118 + 112 * v, 0, 255)
    alpha = np.clip((rc - rr) * 1.0, 0, 1) * 255
    capa = np.stack([g, g - 3, g - 8, alpha], axis=-1).clip(0, 255).astype(np.uint8)
    img.alpha_composite(Image.fromarray(capa, "RGBA"))
    d = Blend(img)
    d.ellipse([c - rc, c - rc, c + rc, c + rc], outline=(14, 13, 12, 230), width=SS)
    d.arc([c - rc + SS, c - rc + SS, c + rc - SS, c + rc - SS], 30, 150, fill=(0, 0, 0, 60), width=SS)
    # vit linje nerför sidan: från topphörnet över kroppen och flänsen
    sin, cos = math.sin(a), math.cos(a)
    lw = int(S * 0.03)
    d.line([c + rc * 1.04 * sin, c - rc * 1.04 * cos, c + rf * 0.97 * sin, c - rf * 0.97 * cos], fill=SILK, width=lw)
    return img.resize((size, size), Image.LANCZOS)


def knob_frame(size, pos, large):
    S = size * SS
    c = S / 2
    R = S / 2
    a = A0 + (A1 - A0) * pos
    col = KNOB_COLS["red" if large else "black"]
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = Blend(img)
    # skalstreck (tryck på plåten, roterar inte)
    marks = 21 if large else 11
    for i in range(marks):
        m = A0 + (A1 - A0) * i / (marks - 1)
        major = (not large) or i % 2 == 0
        r0, r1 = R * (0.86 if major else 0.91), R * 0.995
        d.line([c + r0 * math.sin(m), c - r0 * math.cos(m), c + r1 * math.sin(m), c - r1 * math.cos(m)],
               fill=INK + (235,), width=max(1, int(S * (0.02 if major else 0.012))))
    rb = R * 0.7            # basens radie
    wall = R * 0.09         # basens synliga sidovägg
    fwall = R * 0.08        # vingens höjd
    # skugga
    img.alpha_composite(shadow_layer(S, [c - rb, c - rb + S * 0.05, c + rb, c + rb + S * 0.05], S * 0.03, 220))
    d = Blend(img)
    # bas: sidovägg + ovansida
    d.ellipse([c - rb, c - rb + wall, c + rb, c + rb + wall], fill=col["wall"] + (255,))
    d.rectangle([c - rb, c, c + rb, c + wall], fill=col["wall"] + (255,))
    radial(d, (c, c), rb, col["top"], col["base"], (-S * 0.06, -S * 0.08))
    d.arc([c - rb + SS, c - rb + SS, c + rb - SS, c + rb - SS], 200, 300, fill=(255, 245, 230, 40), width=SS)

    # vingen: avsmalnande ås tvärs över, spetsen pekar åt visarens håll
    def rot(px, py):  # lokala koordinater (spets uppåt = -y) → bild
        return (c + px * math.cos(a) - py * math.sin(a), c + px * math.sin(a) + py * math.cos(a))
    L0, L1 = rb * 0.96, rb * 0.82      # spets, bakkant
    wf, wb = rb * 0.12, rb * 0.27      # halva bredden fram / bak
    pts = [(-wf, -L0), (wf, -L0), (wb, L1 * 0.7), (wb * 0.75, L1), (-wb * 0.75, L1), (-wb, L1 * 0.7)]
    poly = [rot(x, y) for x, y in pts]
    d.polygon([(x, y + fwall) for x, y in poly], fill=col["finWall"] + (255,))
    for (x0, y0), (x1, y1) in zip(poly, poly[1:] + poly[:1]):
        d.polygon([(x0, y0), (x1, y1), (x1, y1 + fwall), (x0, y0 + fwall)], fill=col["finWall"] + (255,))
    d.polygon(poly, fill=col["fin"] + (255,))
    # ljusare kant på ena sidan av åsen och mörkare på den andra (rundad ovansida)
    hl = [rot(x, y) for x, y in [(-wf, -L0), (-wf * 0.35, -L0), (-wb * 0.35, L1 * 0.7), (-wb, L1 * 0.7)]]
    d.polygon(hl, fill=(255, 245, 230, 22))
    sh = [rot(x, y) for x, y in [(wf * 0.35, -L0), (wf, -L0), (wb, L1 * 0.7), (wb * 0.35, L1 * 0.7)]]
    d.polygon(sh, fill=(0, 0, 0, 22))
    # vit visarlinje längs åsen, från mitten till spetsen
    lw = max(SS * 2, int(S * (0.035 if large else 0.045)))
    d.line([rot(0, -rb * 0.15), rot(0, -L0 * 0.98)], fill=SILK, width=lw)
    # och ner längs basens kant vid spetsen
    tx, ty = rot(0, -L0 * 0.98)
    d.line([tx, ty, tx, ty + fwall], fill=SILK, width=lw)
    return img.resize((size, size), Image.LANCZOS)


def strip(name, size, frames):
    out = Image.new("RGBA", (size, size * frames), (0, 0, 0, 0))
    for i in range(frames):
        fr = fluted_frame(size, i / (frames - 1)) if size >= 90 else knob_frame(size, i / (frames - 1), False)
        out.paste(fr, (0, i * size))
    out.save(os.path.join(OUT, name))


def led(d, box, on):
    # LED i svart infattning. Släckt = nästan svart, mattbrun lins. Tänd = tydlig bärnsten med ljus lins (ingen glow).
    x0, y0, x1, y1 = box
    w = x1 - x0
    d.ellipse([x0 - SS * 1.5, y0 - SS * 1.5, x1 + SS * 1.5, y1 + SS * 1.5], fill=(0, 0, 0, 170))
    d.ellipse(box, fill=LED_ON if on else LED_OFF)
    if on:
        d.ellipse([x0 + w * 0.15, y0 + w * 0.15, x1 - w * 0.15, y1 - w * 0.15], fill=(238, 156, 64))
        d.ellipse([x0 + w * 0.24, y0 + w * 0.18, x0 + w * 0.55, y0 + w * 0.48], fill=(252, 214, 150))
    else:
        d.ellipse([x0 + w * 0.26, y0 + w * 0.2, x0 + w * 0.5, y0 + w * 0.42], fill=(255, 235, 210, 22))


def toggle():
    # Fyrkantig tryckknapp med LED ovanför.
    # AV: knappen står uppe – ljusare yta, ljus överkant, tydlig skugga under.
    # PÅ: knappen är nedtryckt – djupt försänkt, mörk yta med skugga i överkant, LED tänd.
    size = 48
    out = Image.new("RGBA", (size, size * 2), (0, 0, 0, 0))
    for f, on in enumerate((False, True)):
        S = size * SS
        img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
        d = Blend(img)
        l = S * 0.18
        led(d, [S / 2 - l / 2, S * 0.06, S / 2 + l / 2, S * 0.06 + l], on)
        k = [S * 0.14, S * 0.06 + l + S * 0.12, S * 0.86, S * 0.94]
        if not on:
            sh = Image.new("L", (S, S), 0)
            ImageDraw.Draw(sh).rounded_rectangle([k[0], k[1] + S * 0.04, k[2], k[3] + S * 0.04], radius=SS * 2, fill=200)
            sh = sh.filter(ImageFilter.GaussianBlur(S * 0.03))
            img.alpha_composite(Image.merge("RGBA", (Image.new("L", (S, S), 0),) * 3 + (sh,)))
            d = Blend(img)
        d.rounded_rectangle(k, radius=SS * 2, fill=(8, 7, 6, 240))                     # hål i plåten
        if on:
            kk = [k[0] + SS * 3.5, k[1] + SS * 4, k[2] - SS * 3.5, k[3] - SS * 2.5]
            d.rounded_rectangle(kk, radius=SS * 2, fill=(22, 20, 18))
            d.rectangle([kk[0] + SS, kk[1], kk[2] - SS, kk[1] + SS * 2.5], fill=(0, 0, 0, 150))   # skugga från kanten
        else:
            kk = [k[0] + SS * 1.2, k[1] + SS * 0.8, k[2] - SS * 1.2, k[3] - SS * 2.2]
            d.rounded_rectangle([kk[0], kk[1], kk[2], kk[3] + SS * 1.6], radius=SS * 2, fill=(20, 18, 16))  # sidan
            d.rounded_rectangle(kk, radius=SS * 2, fill=(64, 59, 52))
            d.line([kk[0] + SS * 2, kk[1] + SS, kk[2] - SS * 2, kk[1] + SS], fill=(255, 245, 225, 70), width=SS)
            d.line([kk[0] + SS, kk[1] + SS * 2, kk[0] + SS, kk[3] - SS * 2], fill=(255, 245, 225, 25), width=SS)
        out.paste(img.resize((size, size), Image.LANCZOS), (0, f * size))
    out.save(os.path.join(OUT, "switch_toggle_strip.png"))


def pad():
    size = 120
    out = Image.new("RGBA", (size, size * 2), (0, 0, 0, 0))
    for f, down in enumerate((False, True)):
        S = size * SS
        img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
        d = Blend(img)
        d.rounded_rectangle([S * 0.04, S * 0.04, S * 0.96, S * 0.96], radius=S * 0.08, fill=(12, 11, 10, 220))
        inset = S * (0.1 if down else 0.07)
        d.rounded_rectangle([inset, inset, S - inset, S - inset], radius=S * 0.07, fill=(52, 48, 43) if not down else (44, 40, 36))
        out.paste(img.resize((size, size), Image.LANCZOS), (0, f * size))
    out.save(os.path.join(OUT, "pad_rubber_sheet.png"))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    panel(); wear()
    strip("knob_large_strip.png", 112, 128)
    strip("knob_small_strip.png", 64, 128)
    toggle(); pad(); logo_dark()
    for f in sorted(os.listdir(OUT)):
        if f.endswith(".png"):
            im = Image.open(os.path.join(OUT, f))
            print(f"{f:26s} {im.size[0]}×{im.size[1]}")

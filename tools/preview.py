#!/usr/bin/env python3
"""Förhandsvisning av blatims panel utan JUCE: läser Source/ui/Layout.h och assets/*.png och ritar
samma sak som editorn (bakgrund, slitage, rattar, knappar, silkscreen, klaviatur).
Displayen visar exempeltext (seed 001, glid, fri, latch, 5 toner).

Kör:  python3 tools/preview.py [utfil.png] [--skala 2]
"""
import math
import os
import re
import sys
from PIL import Image, ImageDraw, ImageFont
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_assets import Blend

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
SILK = (221, 211, 187)
SILK_LABEL = (196, 184, 156)
SILK_DIM = (161, 151, 127)
PLATE_DARK = (44, 39, 34)
KEY_WHITE = (216, 208, 188)
KEY_BLACK = (31, 28, 25)
KEY_MAT = (201, 167, 122)
LED_ON = (217, 130, 43)
LED_OFF = (74, 53, 36)
A0, A1 = math.radians(-135), math.radians(135)

# Standardvärden normaliserade 0..1 (som i Parameters.cpp).
DEFAULTS = dict(droneLvl=.55, droneTone=.35, sub=.5, width=.4, padLvl=.5, padTone=.4, glide=.55, change=.435,
                pulseLvl=.3, steps=1.0, hits=.267, rot=0, dens=.7, klang=.4, rain=0, wind=.15, crick=0, sea=0,
                rum=.7, size=.7, dark=.5, eko=.3, ekoTid=.25, fb=.5, warm=.3, ljus=.5, rorelse=.4, vol=.8, seed=0, byte=0)
TOGGLES_ON = {"fxOn": True, "latch": True, "oktav": False}
TICKS = {"byte": ["GLID", "DIREKT", "TAKT"]}
EXAMPLE_MAT = {45, 57, 60, 64, 71}
EXAMPLE_SOUND = {45, 57, 64, 71, 76}


def parse_layout():
    src = open(os.path.join(ROOT, "Source/ui/Layout.h"), encoding="utf-8").read()
    num = r"(-?[\d.]+)f?"
    knobs = [(m[0], m[1], float(m[2]), float(m[3]), m[4]) for m in
             re.findall(r'\{\s*"(\w+)",\s*"([^"]+)",\s*' + num + r",\s*" + num + r",\s*Kind::(\w+)\s*\}", src)]
    sections = [(m[0], *map(float, m[1:])) for m in
                re.findall(r'\{\s*"([^"]+)",\s*' + num + r",\s*" + num + r",\s*" + num + r",\s*" + num + r",\s*" + num + r"\s*\}", src)]
    toggles = [(m[0], m[1], float(m[2]), float(m[3])) for m in
               re.findall(r'\{\s*"(\w+)",\s*"([^"]+)",\s*' + num + r",\s*" + num + r"\s*\}", src)]
    head = src[src.index("constexpr PanelLayout kLayout"):]
    head = re.sub(r"//[^\n]*", "", head)
    head = head[:head.index("{{")]
    v = [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", head)]
    disp = v[12:16]
    return dict(refW=v[0], refH=v[1], small=v[2], large=v[3], stepped=v[4], toggle=v[5], pad=v[6], gap=v[7],
                logo=(v[8], v[9]), led=(v[10], v[11]), knobs=knobs, sections=sections, toggles=toggles, disp=disp)


def font(px, bold=True):
    f = "DejaVuSansMono-Bold.ttf" if bold else "DejaVuSansMono.ttf"
    return ImageFont.truetype(os.path.join(ROOT, "fonts", f), max(6, int(round(px / 1.17))))


def asset(name):
    p = os.path.join(ROOT, "assets", name)
    return Image.open(p).convert("RGBA") if os.path.exists(p) else None


def frame(strip, pos):
    w = strip.width
    n = strip.height // w
    i = max(0, min(n - 1, round(pos * (n - 1))))
    return strip.crop((0, i * w, w, (i + 1) * w))


def main():
    args = [a for a in sys.argv[1:]]
    S = 2.0
    if "--skala" in args:
        i = args.index("--skala"); S = float(args[i + 1]); del args[i:i + 2]
    out = args[0] if args else os.path.join(ROOT, "preview.png")
    L = parse_layout()
    W, H = int(L["refW"] * S), int(L["refH"] * S)

    bg = asset("panel_bg.png")
    img = bg.resize((W, H), Image.LANCZOS) if bg else Image.new("RGBA", (W, H), (59, 52, 45, 255))
    wear = asset("wear_overlay.png")
    if wear: img.alpha_composite(wear.resize((W, H), Image.LANCZOS))
    base = img
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))   # tryck-lager (får ojämnhet)
    d = Blend(img)
    s = lambda v: v * S

    def text(x, y, w, h, t, f, col, align="c"):
        bb = d.textbbox((0, 0), t, font=f)
        tw, th = bb[2] - bb[0], bb[3] - bb[1]
        tx = s(x) + (s(w) - tw) / 2 if align == "c" else s(x)
        d.text((tx - bb[0], s(y) + (s(h) - th) / 2 - bb[1]), t, font=f, fill=col)

    def led(cx, cy, dia, on):
        r = s(dia) / 2
        d.ellipse([s(cx) - r - S, s(cy) - r - S, s(cx) + r + S, s(cy) + r + S], fill=(0, 0, 0, 128))
        d.ellipse([s(cx) - r, s(cy) - r, s(cx) + r, s(cy) + r], fill=LED_ON if on else LED_OFF)

    # logomärke: sol över horisont + text
    lx, ly, ms = L["logo"][0], L["logo"][1], 36
    base_y = ly + ms * 0.62
    d.pieslice([s(lx), s(ly + ms * 0.12), s(lx + ms), s(ly + ms * 1.12)], 180, 360, fill=SILK)
    for i in range(3):
        by = base_y - i * ms * 0.12 - ms * 0.05
        ImageDraw.Draw(img).rectangle([s(lx - 1), s(by), s(lx + ms + 1), s(by + ms * 0.045 + i * 0.4)], fill=(0, 0, 0, 0))
    ImageDraw.Draw(img).rectangle([s(lx - 1), s(base_y), s(lx + ms + 1), s(ly + ms * 1.2)], fill=(0, 0, 0, 0))
    d.rectangle([s(lx), s(base_y + 2), s(lx + ms), s(base_y + 4)], fill=SILK)
    d.rectangle([s(lx + ms * 0.2), s(base_y + 6), s(lx + ms * 0.8), s(base_y + 7.5)], fill=SILK)
    d.rectangle([s(lx + ms * 0.35), s(base_y + 9.5), s(lx + ms * 0.65), s(base_y + 11)], fill=SILK)
    text(lx + 46, ly + 4, 200, 16, "falk elektro  /  MOD. 04", font(12 * S), SILK, "l")
    text(lx + 46, ly + 21, 200, 12, "generativ ambient", font(9 * S, False), SILK_DIM, "l")
    text(L["led"][0] + 9, L["led"][1] - 7, 40, 14, "MIDI", font(10 * S), SILK_DIM, "l")
    # sektioner: sliten ram med rubrik i överkanten; DRONE/MAKRO tydligare + infälld platta
    for (lab, x, y, w, h, fr) in L["sections"]:
        f = font(13 * S)
        tw = d.textlength(lab, font=f) / S + 16
        cx = x + w / 2
        x0, x1, y0, y1 = x + 4, x + w - 4, y, y + h
        if fr >= 2:
            ins = Image.new("RGBA", (W, H), (0, 0, 0, 0))
            idr = ImageDraw.Draw(ins)
            idr.rounded_rectangle([s(x0), s(y0), s(x1), s(y1)], radius=s(5), fill=(0, 0, 0, 26))
            idr.line([s(x0 + 5), s(y0 + 1), s(x1 - 5), s(y0 + 1)], fill=(0, 0, 0, 64), width=int(S))
            idr.line([s(x0 + 5), s(y1 - 1), s(x1 - 5), s(y1 - 1)], fill=(255, 255, 255, 13), width=int(S))
            base.alpha_composite(ins)
        col = SILK_DIM + (int(255 * (0.9 if fr >= 2 else 0.6)),)
        lw = max(1, int(S * (1.4 if fr >= 2 else 1.0)))
        r = 5
        d.line([s(cx + tw / 2), s(y0), s(x1 - r), s(y0)], fill=col, width=lw)
        d.line([s(x0 + r), s(y0), s(cx - tw / 2), s(y0)], fill=col, width=lw)
        d.line([s(x1), s(y0 + r), s(x1), s(y1 - r)], fill=col, width=lw)
        d.line([s(x0), s(y0 + r), s(x0), s(y1 - r)], fill=col, width=lw)
        d.line([s(x0 + r), s(y1), s(x1 - r), s(y1)], fill=col, width=lw)
        for (ax, ay, st) in ((x1 - 2 * r, y0, 270), (x1 - 2 * r, y1 - 2 * r, 0), (x0, y1 - 2 * r, 90), (x0, y0, 180)):
            d.arc([s(ax), s(ay), s(ax + 2 * r), s(ay + 2 * r)], st, st + 90, fill=col, width=lw)
        if fr >= 2:
            d.rounded_rectangle([s(x0 + 4), s(y0 + 4), s(x1 - 4), s(y1 - 4)], radius=s(3), outline=SILK_DIM + (90,), width=max(1, int(0.8 * S)))
        text(cx - tw / 2, y0 - 9, tw, 18, lab, f, SILK)

    # ojämnt tryck: korn + slitna fläckar på tryck-lagret
    import random
    from PIL import ImageFilter, ImageChops
    rnd = random.Random(5)
    grain = Image.effect_noise((W, H), 60).convert("L").point(lambda v: int(200 + 55 * (v / 255)))
    blot = Image.effect_noise((W // 60 + 2, H // 60 + 2), 90).convert("L").resize((W, H), Image.BICUBIC)
    blot = blot.point(lambda v: 255 if v < 170 else int(255 - (v - 170) * 1.4))
    alpha = ImageChops.multiply(ImageChops.multiply(img.getchannel("A"), grain), blot)
    img.putalpha(alpha)
    base.alpha_composite(img)
    img = base
    d = Blend(img)
    led(L["led"][0], L["led"][1], 9, True)
    # försänkt bärnstensdisplay
    dx, dy, dw, dh = L["disp"]
    d.rounded_rectangle([s(dx - 3), s(dy - 3), s(dx + dw + 3), s(dy + dh + 3)], radius=s(3), fill=(0, 0, 0, 140))
    d.line([s(dx - 2), s(dy + dh + 3), s(dx + dw + 2), s(dy + dh + 3)], fill=(255, 255, 255, 15), width=max(1, int(S)))
    d.rectangle([s(dx), s(dy), s(dx + dw), s(dy + dh)], fill=(22, 15, 10))
    d.rectangle([s(dx), s(dy), s(dx + dw), s(dy + 3)], fill=(0, 0, 0, 115))
    fd = font(14 * S)
    text(dx + 10, dy, dw - 20, dh, "8" * 34, fd, (32, 22, 14), "l")
    text(dx + 10, dy, dw - 20, dh, "SEED 001  GLID  FRI  LATCH", fd, (224, 148, 60), "l")
    bb = d.textbbox((0, 0), "5 TON", font=fd)
    d.text((s(dx + dw - 10) - (bb[2] - bb[0]) - bb[0], s(dy) + (s(dh) - (bb[3] - bb[1])) / 2 - bb[1]), "5 TON", font=fd, fill=(224, 148, 60))


    small, large = asset("knob_small_strip.png"), asset("knob_large_strip.png")
    for (pid, lab, cx, cy, kind) in L["knobs"]:
        dia = L["large"] if kind == "Large" else (L["stepped"] if kind == "Stepped" else L["small"])
        strip = large if kind == "Large" else small
        pos = DEFAULTS.get(pid, 0.5)
        if strip:
            fr = frame(strip, pos).resize((int(s(dia)), int(s(dia))), Image.LANCZOS)
            img.alpha_composite(fr, (int(s(cx - dia / 2)), int(s(cy - dia / 2))))
        big = kind == "Large"
        text(cx - 50, cy + dia / 2 + L["gap"] - 6, 100, 13, lab, font((11 if big else 9.5) * S), SILK if big else SILK_LABEL)
        if pid in TICKS:
            names = TICKS[pid]
            R = dia / 2 + 11
            for i, nm in enumerate(names):
                a = A0 + (A1 - A0) * i / max(1, len(names) - 1)
                px, py = cx + R * math.sin(a), cy - R * math.cos(a)
                text(px - 22, py - 6, 44, 12, nm, font(8.5 * S, False), SILK_DIM)

    tg = asset("switch_toggle_strip.png")
    for (pid, lab, x, y) in L["toggles"]:
        t = L["toggle"]
        if tg:
            fr = frame(tg, 1.0 if TOGGLES_ON.get(pid) else 0.0).resize((int(s(t)), int(s(t))), Image.LANCZOS)
            img.alpha_composite(fr, (int(s(x)), int(s(y))))
        f = font(9.5 * S)
        tw = d.textlength(lab, font=f) / S + 8
        bx = x + t / 2 - tw / 2
        d.rectangle([s(bx), s(y + t + 3), s(bx + tw), s(y + t + 15)], fill=SILK_LABEL)
        text(bx, y + t + 3, tw, 12, lab, f, (59, 52, 45))

    img.convert("RGB").save(out)
    print(out)


if __name__ == "__main__":
    main()

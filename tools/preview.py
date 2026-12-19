#!/usr/bin/env python3
"""Förhandsvisning av blatims panel utan JUCE: läser Source/ui/Layout.h och assets/*.png och ritar
samma sak som editorn (bakgrund, slitage, rattar, knappar, silkscreen, klaviatur).
Klaviaturen visar ett exempelackord (Am add9) med några tända LED-lampor.

Kör:  python3 tools/preview.py [utfil.png] [--skala 2]
"""
import math
import os
import re
import sys
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
SILK = (230, 223, 204)
SILK_DIM = (167, 158, 138)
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
                re.findall(r'\{\s*"([^"]+)",\s*' + num + r",\s*" + num + r",\s*" + num + r",\s*" + num + r"\s*\}", src)]
    toggles = [(m[0], m[1], float(m[2]), float(m[3])) for m in
               re.findall(r'\{\s*"(\w+)",\s*"([^"]+)",\s*' + num + r",\s*" + num + r"\s*\}", src)]
    head = src[src.index("constexpr PanelLayout kLayout"):]
    head = re.sub(r"//[^\n]*", "", head)
    head = head[:head.index("{{")]
    v = [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", head)]
    kb, lo, hi = v[12:16], int(v[16]), int(v[17])
    return dict(refW=v[0], refH=v[1], small=v[2], large=v[3], stepped=v[4], toggle=v[5], pad=v[6], gap=v[7],
                logo=(v[8], v[9]), led=(v[10], v[11]), knobs=knobs, sections=sections, toggles=toggles, kb=kb, lo=lo, hi=hi)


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
    d = ImageDraw.Draw(img)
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

    # logo
    text(L["logo"][0], L["logo"][1], 160, 34, "blatim", font(30 * S), SILK, "l")
    text(L["logo"][0] + 2, L["logo"][1] + 34, 300, 14, "falk elektro  /  generativ ambient", font(11 * S, False), SILK_DIM, "l")
    led(L["led"][0], L["led"][1], 9, True)
    text(L["led"][0] + 9, L["led"][1] - 7, 40, 14, "MIDI", font(10 * S), SILK_DIM, "l")

    # sektioner
    for (lab, x, y, w, h) in L["sections"]:
        f = font(12 * S)
        tw = d.textlength(lab, font=f) / S + 10
        col = tuple(int(c * 0.55 + p * 0.45) for c, p in zip(SILK_DIM, (59, 52, 45)))
        d.line([s(x + 12 + tw), s(y), s(x + w), s(y), s(x + w), s(y + h), s(x), s(y + h), s(x), s(y), s(x + 8), s(y)], fill=col, width=max(1, int(0.9 * S)))
        text(x + 12, y - 8, tw, 16, lab, f, SILK, "l")

    small, large = asset("knob_small_strip.png"), asset("knob_large_strip.png")
    for (pid, lab, cx, cy, kind) in L["knobs"]:
        dia = L["large"] if kind == "Large" else (L["stepped"] if kind == "Stepped" else L["small"])
        strip = large if kind == "Large" else small
        pos = DEFAULTS.get(pid, 0.5)
        if strip:
            fr = frame(strip, pos).resize((int(s(dia)), int(s(dia))), Image.LANCZOS)
            img.alpha_composite(fr, (int(s(cx - dia / 2)), int(s(cy - dia / 2))))
        text(cx - 50, cy + dia / 2 + L["gap"] - 6, 100, 13, lab, font(10.5 * S), SILK)
        if pid in TICKS:
            names = TICKS[pid]
            R = dia / 2 + 11
            for i, nm in enumerate(names):
                a = A0 + (A1 - A0) * i / max(1, len(names) - 1)
                px, py = cx + R * math.sin(a), cy - R * math.cos(a)
                text(px - 22, py - 6, 44, 12, nm, font(9 * S, False), SILK_DIM)

    tg = asset("switch_toggle_strip.png")
    for (pid, lab, x, y) in L["toggles"]:
        t = L["toggle"]
        if tg:
            fr = frame(tg, 1.0 if TOGGLES_ON.get(pid) else 0.0).resize((int(s(t)), int(s(t))), Image.LANCZOS)
            img.alpha_composite(fr, (int(s(x)), int(s(y))))
        text(x - 26, y + t + 3, t + 52, 13, lab, font(10.5 * S), SILK)

    # klaviatur
    kx, ky, kw, kh = L["kb"]
    ledRow = kh * 0.18
    keys = (kx, ky + ledRow + 4, kw, kh - ledRow - 4)
    d.rectangle([s(keys[0] - 3), s(keys[1] - 3), s(keys[0] + keys[2] + 3), s(keys[1] + keys[3] + 3)], fill=PLATE_DARK)
    black = lambda n: n % 12 in (1, 3, 6, 8, 10)
    whites = [n for n in range(L["lo"], L["hi"] + 1) if not black(n)]
    ww = keys[2] / len(whites)
    xc = {}
    for i, n in enumerate(whites):
        x0 = keys[0] + i * ww
        d.rectangle([s(x0 + 0.6), s(keys[1]), s(x0 + ww - 0.6), s(keys[1] + keys[3])], fill=KEY_MAT if n in EXAMPLE_MAT else KEY_WHITE, outline=PLATE_DARK)
        xc[n] = x0 + ww / 2
        if n % 12 == 0:
            text(x0, keys[1] + keys[3] * 0.72, ww, keys[3] * 0.28, f"C{n // 12 - 1}", font(max(9, ww * 0.55) * S, False), (90, 84, 72))
    wi = 0
    for n in range(L["lo"], L["hi"] + 1):
        if not black(n): wi += 1; continue
        bw = ww * 0.62
        x0 = keys[0] + wi * ww - bw / 2
        d.rectangle([s(x0), s(keys[1]), s(x0 + bw), s(keys[1] + keys[3] * 0.6)], fill=(110, 92, 67) if n in EXAMPLE_MAT else KEY_BLACK)
        xc[n] = x0 + bw / 2
    dia = min(ledRow * 0.42, ww * 0.26)
    for n in range(L["lo"], L["hi"] + 1):
        led(xc[n], ky + (ledRow * 0.28 if black(n) else ledRow * 0.72), dia, n in EXAMPLE_SOUND)

    img.convert("RGB").save(out)
    print(out)


if __name__ == "__main__":
    main()

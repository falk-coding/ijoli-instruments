#!/usr/bin/env python3
"""Förhandsvisning av LS-40:s panel utan JUCE: läser Source/ui/Layout.h och assets/*.png och ritar
samma sak som editorn (plåt, slitage, rattar, knappar, tryck, display, lagerluckor och fältkarta).
Displayen och luckorna visar exempeltext.

Kör:  python3 tools/preview.py [utfil.png] [--skala 2]
"""
import math
import os
import re
import sys
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_assets import Blend

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
SILK = (36, 29, 22)          # mörkt tryck (som Theme.h)
SILK_LABEL = (51, 41, 31)
SILK_DIM = (95, 81, 63)
PLATE = (214, 198, 158)
GLASS = (22, 15, 10)
AMBER = (224, 148, 60)
LED_ON = (214, 124, 38)
LED_OFF = (40, 29, 21)
A0, A1 = math.radians(-135), math.radians(135)

# Standardvärden normaliserade 0..1 (som i Parameters.cpp).
DEFAULTS = {"l1lvl": .7, "l1dist": .45, "l1pitch": .5, "l1str": .25,
            "l2lvl": .75, "l2dist": .7, "l2pitch": .25, "l2str": .75,
            "l3lvl": .55, "l3dist": .88, "l3pitch": .5, "l3str": .35,
            "l4lvl": .6, "l4dist": .62, "l4pitch": .5, "l4str": .5,
            "far": .5, "time": .5, "vol": .8, "size": .62, "dark": .55, "mix": .65,
            "breath": .5, "coexist": .5, "mystery": .4, "weather": .35, "drone": .35, "droneTone": .35, "seed": 16 / 998, "attack": .38, "release": .45,
            "l1tone": .5, "l2tone": .35, "l3tone": .65, "l4tone": .5, "l1fine": .5, "l2fine": .5, "l3fine": .45, "l4fine": .5}
PAN = [-.55, .2, .7, -.15]
DIST = [.45, .7, .88, .62]
SLOT_NAMES = ["ICE FIELD", "CHOIR", "FOREST-RAIN.WAV", "HARBOUR"]
SLOT_USER = [False, False, True, False]
TOGGLES_ON = {"hold": False}
LAYER_ON = [True, True, True, False]
SIGNAL = [True, True, True, False]


def parse_layout():
    src = open(os.path.join(ROOT, "Source/ui/Layout.h"), encoding="utf-8").read()
    num = r"(-?[\d.]+)f?"
    knobs = [(m[0], m[1], float(m[2]), float(m[3]), m[4]) for m in
             re.findall(r'\{\s*"(\w+)",\s*"([^"]+)",\s*' + num + r",\s*" + num + r",\s*Kind::(\w+)\s*\}", src)]
    sections = [(m[0], *map(float, m[1:])) for m in
                re.findall(r'\{\s*"([^"]+)",\s*' + num + r",\s*" + num + r",\s*" + num + r",\s*" + num + r",\s*" + num + r"\s*\}", src)]
    toggles = [(m[0], m[1], float(m[2]), float(m[3])) for m in
               re.findall(r'\{\s*"(\w+)",\s*"([^"]+)",\s*' + num + r",\s*" + num + r"\s*\}", src)]
    head = re.sub(r"//[^\n]*", "", src[src.index("constexpr PanelLayout kLayout"):])
    head = head[:head.index("{{")]
    v = [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", head)]

    def block(name, count):
        t = re.sub(r"//[^\n]*", "", src[src.index(name):])
        return [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", t)][:count]
    slots = block("constexpr SlotLayout kSlots", 19)
    leds = block("kSignalLeds", 16)
    mp = block("constexpr Rect kMap", 4)
    cols = block("kDisplayCols", 4)
    return dict(refW=v[0], refH=v[1], small=v[2], large=v[3], stepped=v[4], toggle=v[5], gap=v[6], mini=v[7],
                logo=(v[8], v[9]), mark=(v[10], v[11]), led=(v[12], v[13]), disp=v[14:18],
                knobs=knobs, sections=sections, toggles=toggles,
                slots=[slots[i * 4:i * 4 + 4] for i in range(4)], lcdH=slots[16], loadW=slots[17], arrowW=slots[18],
                leds=[leds[i * 4:i * 4 + 4] for i in range(4)], map=mp, cols=cols)


def _f(name, px):
    return ImageFont.truetype(os.path.join(ROOT, "fonts", name), max(6, int(round(px / 1.17))))


def label(px, bold=True):   # Helvetica Condensed-typ
    return _f("texgyreheroscn-bold.otf" if bold else "texgyreheroscn-regular.otf", px)


def head(px):               # Helvetica Bold-typ
    return _f("texgyreheros-bold.otf", px)


def brand(px):              # Eurostile/Microgramma-typ
    return _f("Michroma-Regular.ttf", px)


def mono(px):               # bara displayen
    return _f("DejaVuSansMono-Bold.ttf", px)


TRACK = {}  # font -> extra spärrning (andel av storlek), som withExtraKerningFactor i JUCE


def font(px, bold=True):
    return label(px, bold)


def asset(name):
    p = os.path.join(ROOT, "assets", name)
    return Image.open(p).convert("RGBA") if os.path.exists(p) else None


def frame(strip, pos):
    w = strip.width
    n = strip.height // w
    i = max(0, min(n - 1, round(pos * (n - 1))))
    return strip.crop((0, i * w, w, (i + 1) * w))



def main():
    args = sys.argv[1:]
    S = 2.0
    if "--skala" in args:
        i = args.index("--skala"); S = float(args[i + 1]); del args[i:i + 2]
    out = args[0] if args else os.path.join(ROOT, "preview.png")
    L = parse_layout()
    W, H = int(L["refW"] * S), int(L["refH"] * S)
    s = lambda v: v * S

    bg = asset("panel_bg.png")
    base = bg.resize((W, H), Image.LANCZOS) if bg else Image.new("RGBA", (W, H), PLATE + (255,))
    wear = asset("wear_overlay.png")
    if wear: base.alpha_composite(wear.resize((W, H), Image.LANCZOS))
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))   # tryck-lager (får ojämnhet)
    d = Blend(img)

    def text(dr, x, y, w, h, t, f, col, align="c", track=None):
        if track is None:
            track = 0.14 if "heros-bold" in f.path else (0.06 if "heroscn" in f.path else 0.0)
        extra = track * f.size * 1.17
        widths = [dr.textlength(ch, font=f) for ch in t]
        tw = sum(widths) + extra * max(0, len(t) - 1)
        bb = dr.textbbox((0, 0), t, font=f)
        tx = s(x) + (s(w) - tw) / 2 if align == "c" else (s(x + w) - tw if align == "r" else s(x))
        ty = s(y) + (s(h) - (bb[3] - bb[1])) / 2 - bb[1]
        for ch, cw in zip(t, widths):
            dr.text((tx, ty), ch, font=f, fill=col)
            tx += cw + extra

    # monogram och produktnamn
    mark = asset("logo_mark.png")
    if mark:
        mw = 36 * mark.width / mark.height
        img.alpha_composite(mark.resize((int(s(mw)), int(s(36))), Image.LANCZOS), (int(s(L["mark"][0])), int(s(L["mark"][1]))))
    lx, ly = L["logo"]
    nf, sf = brand(26 * S), label(10 * S, False)
    name, sub = "LS-40", "DISTANT SAMPLE LANDSCAPES"
    nw, sw = d.textlength(name, font=nf) / S, d.textlength(sub, font=sf) / S
    target = max(nw, sw)
    text(d, lx, ly - 1, target + 40, 28, name, nf, SILK, "l", track=(target - nw) / (len(name) - 1) / (nf.size * 1.17 / S))
    text(d, lx, ly + 27, target + 20, 12, sub, sf, SILK_DIM, "l", track=(target - sw) / (len(sub) - 1) / (sf.size * 1.17 / S))
    text(d, L["led"][0] + 9, L["led"][1] - 7, 40, 14, "PLAY", label(10 * S), SILK_DIM, "l")

    # sektioner
    for (lab, x, y, w, h, fr) in L["sections"]:
        f = head(12 * S)
        tw = (d.textlength(lab, font=f) + 0.14 * f.size * 1.17 * (len(lab) - 1)) / S + 16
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
        text(d, cx - tw / 2, y0 - 9, tw, 18, lab, f, SILK)

    # rattetiketter och knappetiketter
    for (pid, lab, cx, cy, kind) in L["knobs"]:
        dia = L["large"] if kind == "Large" else (L["mini"] if kind == "Mini" else L["small"])
        big = kind == "Large"
        text(d, cx - 50, cy + dia / 2 + L["gap"] - 6, 100, 13, lab, head(11 * S) if big else label((9.5 if kind == "Mini" else 10.5) * S), SILK if big else SILK_LABEL)
    for (pid, lab, x, y) in L["toggles"]:
        t = L["toggle"]; f = label(10 * S)
        tw = (d.textlength(lab, font=f) + 0.06 * f.size * 1.17 * (len(lab) - 1)) / S + 8
        bx = x + t / 2 - tw / 2
        d.rectangle([s(bx), s(y + t + 3), s(bx + tw), s(y + t + 15)], fill=SILK_LABEL)
        text(d, bx, y + t + 3, tw, 12, lab, f, PLATE)

    # ojämnt tryck
    grain = Image.effect_noise((W, H), 60).convert("L").point(lambda v: int(200 + 55 * (v / 255)))
    blot = Image.effect_noise((W // 60 + 2, H // 60 + 2), 90).convert("L").resize((W, H), Image.BICUBIC)
    blot = blot.point(lambda v: 255 if v < 170 else int(255 - (v - 170) * 1.4))
    img.putalpha(ImageChops.multiply(ImageChops.multiply(img.getchannel("A"), grain), blot))
    base.alpha_composite(img)
    img = base
    d = Blend(img)

    def led(cx, cy, dia, on):
        r = s(dia) / 2
        d.ellipse([s(cx) - r - S, s(cy) - r - S, s(cx) + r + S, s(cy) + r + S], fill=(0, 0, 0, 170))
        d.ellipse([s(cx) - r, s(cy) - r, s(cx) + r, s(cy) + r], fill=LED_ON if on else LED_OFF)
        if on:
            d.ellipse([s(cx) - r * 0.7, s(cy) - r * 0.7, s(cx) + r * 0.7, s(cy) + r * 0.7], fill=(238, 156, 64))
            d.ellipse([s(cx) - r * 0.52, s(cy) - r * 0.64, s(cx) + r * 0.1, s(cy) - r * 0.04], fill=(252, 214, 150))

    def key(x, y, w, h, down):
        d.rounded_rectangle([s(x), s(y), s(x + w), s(y + h)], radius=s(2), fill=(0, 0, 0, 180))
        if down:
            d.rounded_rectangle([s(x + 2.5), s(y + 3.5), s(x + w - 2.5), s(y + h - 2.5)], radius=s(1.5), fill=(31, 28, 25))
            d.rectangle([s(x + 4), s(y + 3.5), s(x + w - 4), s(y + 5)], fill=(0, 0, 0, 130))
        else:
            d.rounded_rectangle([s(x + 1.5), s(y + 1.5), s(x + w - 1.5), s(y + h - 1.5)], radius=s(1.5), fill=(43, 39, 35))
            d.line([s(x + 3), s(y + 2.5), s(x + w - 3), s(y + 2.5)], fill=(255, 245, 225, 26), width=max(1, int(S)))

    led(L["led"][0], L["led"][1], 9, True)
    for i, (x, y, w, h) in enumerate(L["leds"]):
        led(x, y, w, SIGNAL[i])

    # display
    dx, dy, dw, dh = L["disp"]
    d.rounded_rectangle([s(dx - 3), s(dy - 3), s(dx + dw + 3), s(dy + dh + 3)], radius=s(3), fill=(0, 0, 0, 150))
    d.line([s(dx - 2), s(dy + dh + 3), s(dx + dw + 2), s(dy + dh + 3)], fill=(255, 255, 255, 40), width=max(1, int(S)))
    d.rectangle([s(dx), s(dy), s(dx + dw), s(dy + dh)], fill=GLASS)
    d.rectangle([s(dx), s(dy), s(dx + dw), s(dy + 3)], fill=(0, 0, 0, 115))
    fd = mono(14 * S)
    for fx, t in zip(L["cols"], ("SEED 017", "NOTE A3", "FREE", "")):
        text(d, dx + fx, dy, 80, dh, t, fd, AMBER, "l")
    text(d, dx, dy, dw - 10, dh, "3 NOTES", fd, AMBER, "r")

    # rattar och knappar
    small, large = asset("knob_small_strip.png"), asset("knob_large_strip.png")
    for (pid, lab, cx, cy, kind) in L["knobs"]:
        dia = L["large"] if kind == "Large" else (L["mini"] if kind == "Mini" else L["small"])
        strip = large if kind == "Large" else small
        if strip:
            fr = frame(strip, DEFAULTS.get(pid, 0.5)).resize((int(s(dia)), int(s(dia))), Image.LANCZOS)
            img.alpha_composite(fr, (int(s(cx - dia / 2)), int(s(cy - dia / 2))))
    tg = asset("switch_toggle_strip.png")
    for (pid, lab, x, y) in L["toggles"]:
        if tg:
            t = L["toggle"]
            img.alpha_composite(frame(tg, 1.0 if TOGGLES_ON.get(pid) else 0.0).resize((int(s(t)), int(s(t))), Image.LANCZOS), (int(s(x)), int(s(y))))

    # lagerluckor: pilar + display, LOAD + ON
    aw, lh, lw = L["arrowW"], L["lcdH"], L["loadW"]
    for i, (x, y, w, h) in enumerate(L["slots"]):
        for k, ax in enumerate((x, x + w - aw)):
            key(ax, y, aw, lh, False)
            cxa, cya = ax + aw / 2, y + lh / 2
            pts = [(cxa + 3, cya - 4.5), (cxa + 3, cya + 4.5), (cxa - 4, cya)] if k == 0 else [(cxa - 3, cya - 4.5), (cxa - 3, cya + 4.5), (cxa + 4, cya)]
            d.polygon([(s(px), s(py)) for px, py in pts], fill=PLATE)
        lx0, lx1 = x + aw + 4, x + w - aw - 4
        d.rounded_rectangle([s(lx0 - 2.5), s(y - 2.5), s(lx1 + 2.5), s(y + lh + 2.5)], radius=s(3), fill=(0, 0, 0, 150))
        d.rectangle([s(lx0), s(y), s(lx1), s(y + lh)], fill=GLASS)
        d.rectangle([s(lx0), s(y), s(lx1), s(y + 2)], fill=(0, 0, 0, 115))
        text(d, lx0 + 6, y, lx1 - lx0 - 20, lh, SLOT_NAMES[i], mono(10.5 * S), AMBER, "l")
        if SLOT_USER[i]:
            text(d, lx1 - 16, y, 16, lh, "×", mono(10.5 * S), AMBER)
        by, bh = y + lh + 8, h - lh - 8
        key(x, by, lw, bh, False)
        d.rectangle([s(x + 6), s(by + 7), s(x + lw - 6), s(by + bh - 7)], fill=PLATE)
        text(d, x + 6, by + 7, lw - 12, bh - 14, "LOAD", label(9.5 * S), SILK)
        ox = x + lw + 6
        on = LAYER_ON[i]
        key(ox, by, x + w - ox, bh, on)
        led(ox + 12.5, by + bh / 2 + (0.5 if on else 0), 7, on)
        text(d, ox + 18, by + (0.5 if on else 0), x + w - ox - 18, bh, "ON", label(9.5 * S), PLATE if on else (150, 140, 118))

    # fältkarta
    mx, my, mw_, mh = L["map"]
    cx, cy, R = mx + mw_ / 2, my + mh / 2, min(mw_, mh) / 2 * 0.9
    d.ellipse([s(mx + 1), s(my + 1), s(mx + mw_ - 1), s(my + mh - 1)], fill=(0, 0, 0, 20), outline=(0, 0, 0, 70), width=max(1, int(1.2 * S)))
    for k in range(1, 5):
        r = (0.15 + 0.85 * k / 4) * R
        d.ellipse([s(cx - r), s(cy - r), s(cx + r), s(cy + r)], outline=SILK_DIM + (180,), width=max(1, int(0.9 * S)))
    for t in range(0, int(2 * R), 6):
        d.line([s(cx), s(cy - R + t), s(cx), s(cy - R + t + 2)], fill=SILK_DIM + (180,), width=max(1, int(0.8 * S)))
        d.line([s(cx - R + t), s(cy), s(cx - R + t + 2), s(cy)], fill=SILK_DIM + (180,), width=max(1, int(0.8 * S)))
    text(d, cx - 20, cy - 0.15 * R - 13, 40, 10, "NEAR", label(8.5 * S), SILK_DIM)
    text(d, cx - 20, cy - R + 3, 40, 10, "FAR", label(8.5 * S), SILK_DIM)
    d.rectangle([s(cx - 2), s(cy - 2), s(cx + 2), s(cy + 2)], fill=SILK)
    fa = 0.8 * 0.75 * math.pi
    d.ellipse([s(cx + R * .97 * math.sin(fa) - 9), s(cy - R * .97 * math.cos(fa) - 9), s(cx + R * .97 * math.sin(fa) + 9), s(cy - R * .97 * math.cos(fa) + 9)], outline=LED_ON + (140,), width=max(1, int(S)))
    for i in range(4):
        a = PAN[i] * 0.75 * math.pi
        r = (0.15 + 0.85 * DIST[i]) * R
        px, py = cx + r * math.sin(a), cy - r * math.cos(a)
        lit = 0.8 if SIGNAL[i] else 0.0
        colr = tuple(int(LED_OFF[c] + (LED_ON[c] - LED_OFF[c]) * lit) for c in range(3))
        d.ellipse([s(px - 8), s(py - 6.5), s(px + 8), s(py + 9.5)], fill=(0, 0, 0, 128))
        d.ellipse([s(px - 7.5), s(py - 7.5), s(px + 7.5), s(py + 7.5)], fill=colr)
        text(d, px - 7.5, py - 7, 15, 15, str(i + 1), label(10 * S), SILK if lit > 0.45 else PLATE)

    img.convert("RGB").save(out)
    print(out)


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""
Ressources de l'extension (boutique, menus, mini-jeux) : fonds, accessoires, icônes.
Appelé par make_assets.py (ne pas lancer seul). Tout est déterministe.

Sorties :
  backgrounds/night|beach|snow|candy|space.png   (meadow.png est dans make_assets.py)
  accessories/<objet>_<baby|teen|adult>.png      + accessories/pivots.txt
  ui/coin.png, shop.png, menu.png, boost_*.png, game_*.png, catch_*.png
"""
import math
import os
import random

import numpy as np
from PIL import Image, ImageDraw

import make_assets as base
from make_assets import ROOT, disc, ellipse, mix, outline, poly, px

W, H = 192, 120
DK = (40, 36, 60)


# ----------------------------------------------------------------------------
# Outils communs
# ----------------------------------------------------------------------------

def new_scene():
    img = Image.new("RGBA", (W, H), (0, 0, 0, 255))
    return img, ImageDraw.Draw(img)


def save_bg(img, name):
    out = os.path.join(ROOT, "backgrounds")
    os.makedirs(out, exist_ok=True)
    img.convert("RGB").save(os.path.join(out, name + ".png"))
    print("  décor", name + ".png")


def band_sky(d, top, bot, y0, y1, bands=9):
    for y in range(y0, y1):
        step = int(((y - y0) / (y1 - y0)) * bands) / bands
        d.line([(0, y), (W, y)], fill=mix(top, bot, step) + (255,))


def hills(d, specs, bottom):
    for layer, (baseline, amp, col) in enumerate(specs):
        for x in range(W):
            y = baseline + amp * math.sin(x / 17 + layer * 2) + 2.5 * math.sin(x / 6.3 + layer)
            d.line([(x, round(y)), (x, bottom)], fill=col + (255,))


def ground(d, y0, c1, c2, stripe=None, every=7):
    for y in range(y0, H):
        t = (y - y0) / (H - y0)
        col = mix(c1, c2, t)
        if stripe and y % every in (0, 1):
            col = mix(col, stripe, 0.3)
        d.line([(0, y), (W, y)], fill=col + (255,))


def blend_disc(img, cx, cy, r, color, alpha):
    layer = Image.new("RGBA", img.size, (0, 0, 0, 0))
    ImageDraw.Draw(layer).ellipse([cx - r, cy - r, cx + r, cy + r], fill=tuple(color) + (alpha,))
    img.alpha_composite(layer)


def cloud(img, cx, cy, s, body=(255, 255, 255), shade=(205, 225, 245)):
    parts = ((0, 0, 5 * s), (6 * s, 1 * s, 6 * s), (-6 * s, 2 * s, 4 * s), (12 * s, 3 * s, 4 * s))
    for ox, oy, r in parts:
        ellipse(img, cx + ox, cy + oy + 1, r, r * 0.7, shade)
    for ox, oy, r in parts:
        ellipse(img, cx + ox, cy + oy, r, r * 0.7, body)


# ----------------------------------------------------------------------------
# Fonds
# ----------------------------------------------------------------------------

def bg_night():
    rng = random.Random(11)
    img, d = new_scene()
    band_sky(d, (8, 10, 36), (58, 44, 112), 0, 74)
    for _ in range(80):
        x, y = rng.randrange(W), rng.randrange(0, 66)
        px(img, x, y, rng.choice([(255, 255, 255), (255, 244, 190), (190, 210, 255)]))
    for _ in range(7):
        x, y = rng.randrange(8, W - 8), rng.randrange(4, 40)
        base.sparkle(img, x, y, 2, (255, 250, 210))
    # lune
    disc(img, 150, 22, 11, (255, 250, 214))
    disc(img, 146, 19, 9, (255, 252, 230))
    for cx, cy, r in ((154, 26, 2), (146, 24, 1), (152, 17, 1)):
        disc(img, cx, cy, r, (232, 226, 190))
    blend_disc(img, 150, 22, 18, (255, 250, 214), 38)
    hills(d, ((60, 4, (26, 36, 88)), (65, 3, (32, 58, 98))), 76)
    ground(d, 72, (34, 82, 90), (22, 56, 72), (60, 120, 120))
    for _ in range(150):
        x, y = rng.randrange(W), rng.randrange(75, H)
        px(img, x, y, (18, 48, 60))
        px(img, x - 1, y - 1, (18, 48, 60))
        px(img, x + 1, y - 1, (18, 48, 60))
        px(img, x, y - 1, (70, 130, 124))
    # arbre à gauche (feuillage sombre éclairé par la lune)
    d.rectangle([18, 52, 26, 84], fill=(52, 36, 56, 255))
    d.rectangle([24, 52, 26, 84], fill=(34, 24, 42, 255))
    for cx, cy, r, col in ((22, 40, 17, (20, 54, 62)), (9, 49, 11, (20, 54, 62)), (35, 49, 11, (20, 54, 62)),
                           (22, 30, 12, (20, 54, 62)), (19, 36, 13, (30, 76, 82)), (8, 46, 8, (30, 76, 82)),
                           (31, 45, 8, (30, 76, 82)), (24, 29, 6, (60, 120, 120))):
        disc(img, cx, cy, r, col)
    # clôture à droite
    for x in range(142, 192, 11):
        d.rectangle([x, 70, x + 3, 86], fill=(64, 48, 84, 255))
        d.rectangle([x, 70, x, 86], fill=(126, 116, 170, 255))
    for yy in (74, 81):
        d.rectangle([140, yy, 192, yy + 2], fill=(78, 60, 100, 255))
        d.line([(140, yy), (192, yy)], fill=(140, 130, 186, 255))
    for cx, cy, r in ((176, 72, 8), (3, 106, 13), (14, 116, 11), (188, 108, 13), (178, 118, 10)):
        disc(img, cx, cy, r, (14, 44, 54))
        disc(img, cx - 2, cy - 2, r - 3, (22, 66, 72))
        disc(img, cx - 4, cy - 4, max(2, r - 7), (40, 100, 100))
    for rx_, ry_, rw in ((58, 96, 7), (134, 101, 5)):
        ellipse(img, rx_, ry_, rw, rw * 0.6, (50, 54, 84))
        ellipse(img, rx_ - 1, ry_ - 1, rw - 1, rw * 0.5, (92, 98, 134))
    # champignons lumineux + lucioles
    for _ in range(9):
        x, y = rng.randrange(36, 170), rng.randrange(84, 116)
        ellipse(img, x, y, 2, 1.4, (120, 200, 255))
        px(img, x, y + 2, (190, 220, 240))
        blend_disc(img, x, y, 4, (120, 200, 255), 40)
    for _ in range(16):
        x, y = rng.randrange(6, 186), rng.randrange(58, 118)
        blend_disc(img, x, y, 3, (255, 244, 120), 55)
        px(img, x, y, (255, 250, 170))
    save_bg(img, "night")


def bg_beach():
    rng = random.Random(22)
    img, d = new_scene()
    band_sky(d, (66, 168, 242), (176, 232, 252), 0, 60)
    # soleil
    for a in range(0, 360, 30):
        d.line([(34, 18), (34 + 15 * math.cos(math.radians(a)), 18 + 15 * math.sin(math.radians(a)))],
               fill=(255, 226, 120, 255))
    disc(img, 34, 18, 9, (255, 214, 64))
    disc(img, 32, 16, 6, (255, 240, 150))
    cloud(img, 110, 16, 1.3)
    cloud(img, 160, 32, 0.9)
    cloud(img, 70, 36, 0.8)
    # mer
    for y in range(58, 80):
        t = (y - 58) / 22
        d.line([(0, y), (W, y)], fill=mix((48, 150, 214), (84, 196, 232), t) + (255,))
    d.line([(0, 58), (W, 58)], fill=(30, 120, 190, 255))
    for _ in range(46):
        x, y = rng.randrange(W), rng.randrange(61, 78)
        for k in range(rng.choice((3, 4, 5))):
            px(img, x + k, y, (214, 244, 255))
    # voilier
    d.polygon([(128, 56), (128, 44), (137, 56)], fill=(255, 255, 255, 255))
    d.polygon([(126, 56), (126, 48), (121, 56)], fill=(255, 226, 226, 255))
    d.line([(127, 44), (127, 58)], fill=(110, 80, 50, 255))
    d.rectangle([120, 57, 138, 58], fill=(180, 70, 60, 255))
    # sable
    ground(d, 76, (244, 220, 158), (222, 188, 120))
    for y in range(76, 82):
        d.line([(0, y), (W, y)], fill=mix((196, 170, 112), (240, 216, 154), (y - 76) / 6) + (255,))
    for x in range(W):
        y = 77 + round(1.4 * math.sin(x / 5.0))
        px(img, x, y, (255, 255, 255))
        px(img, x, y - 1, (214, 244, 255))
    for _ in range(190):
        x, y = rng.randrange(W), rng.randrange(82, H)
        px(img, x, y, rng.choice([(208, 176, 108), (252, 232, 176), (196, 160, 96)]))
    # palmier à gauche
    pts = [(24, 90), (23, 80), (24, 70), (26, 60), (29, 51)]
    for i in range(len(pts) - 1):
        d.line([pts[i], pts[i + 1]], fill=(122, 82, 44, 255), width=5)
        d.line([(pts[i][0] - 2, pts[i][1]), (pts[i + 1][0] - 2, pts[i + 1][1])], fill=(164, 114, 64, 255), width=1)
    tx, ty = 29, 50
    for ang, ln in ((190, 24), (225, 21), (265, 15), (310, 21), (350, 24), (160, 18), (20, 18)):
        a = math.radians(ang)
        ex_ = tx + ln * math.cos(a)
        ey_ = ty + ln * math.sin(a) * 0.35 + ln * 0.42            # la palme retombe
        mx, my = tx + ln * 0.55 * math.cos(a), ty + ln * 0.5 * math.sin(a) - 5   # elle monte d'abord
        curve = [((1 - t) ** 2 * tx + 2 * (1 - t) * t * mx + t * t * ex_,
                  (1 - t) ** 2 * ty + 2 * (1 - t) * t * my + t * t * ey_) for t in [k / 10 for k in range(11)]]
        d.line(curve, fill=(40, 132, 60, 255), width=4)
        d.line([(x, y - 1) for x, y in curve], fill=(96, 196, 90, 255), width=2)
        for k in range(2, 10, 2):                                   # folioles
            x, y = curve[k]
            d.line([(x, y), (x, y + 4)], fill=(40, 132, 60, 255))
    disc(img, 27, 52, 2, (110, 70, 36))
    disc(img, 31, 53, 2, (110, 70, 36))
    # parasol + serviette à droite
    d.rectangle([160, 62, 161, 96], fill=(210, 210, 220, 255))
    for i, col in enumerate(((230, 60, 70), (255, 255, 255), (230, 60, 70), (255, 255, 255), (230, 60, 70), (255, 255, 255))):
        x0 = 140 + i * 6.6
        d.polygon([(160.5, 52), (x0, 66), (x0 + 6.6, 66)], fill=col + (255,))
    d.arc([140, 60, 181, 72], 0, 180, fill=(150, 30, 40, 255))
    d.rectangle([166, 92, 186, 100], fill=(70, 150, 230, 255))
    for x in range(166, 186, 4):
        d.rectangle([x, 92, x + 1, 100], fill=(250, 250, 250, 255))
    # coquillages, étoile de mer
    for x, y in ((50, 104), (118, 110), (80, 114), (150, 108)):
        ellipse(img, x, y, 3, 2, (255, 220, 214))
        px(img, x, y - 1, (255, 255, 255))
        px(img, x + 1, y, (230, 170, 170))
    for k in range(5):
        a = math.radians(-90 + 72 * k)
        d.line([(100, 106), (100 + 4 * math.cos(a), 106 + 4 * math.sin(a))], fill=(255, 140, 60, 255), width=2)
    disc(img, 100, 106, 1, (255, 190, 110))
    for rx_, ry_, rw in ((58, 98, 5), (140, 112, 4)):
        ellipse(img, rx_, ry_, rw, rw * 0.6, (150, 140, 134))
        ellipse(img, rx_ - 1, ry_ - 1, rw - 1, rw * 0.5, (196, 188, 180))
    save_bg(img, "beach")


def bg_snow():
    rng = random.Random(33)
    img, d = new_scene()
    band_sky(d, (136, 170, 210), (226, 238, 250), 0, 66)
    # montagnes lointaines
    for cx, h_, wd in ((30, 30, 40), (92, 40, 52), (156, 32, 44)):
        d.polygon([(cx - wd, 66), (cx, 66 - h_), (cx + wd, 66)], fill=(120, 150, 192, 255))
        d.polygon([(cx, 66 - h_), (cx + wd, 66), (cx + wd * 0.35, 66)], fill=(96, 126, 172, 255))
        d.polygon([(cx - wd * 0.3, 66 - h_ * 0.72), (cx, 66 - h_), (cx + wd * 0.3, 66 - h_ * 0.72),
                   (cx + wd * 0.1, 66 - h_ * 0.62), (cx - wd * 0.08, 66 - h_ * 0.7)], fill=(250, 252, 255, 255))
    hills(d, ((64, 3, (214, 228, 244)), (68, 3, (232, 242, 252))), 78)
    ground(d, 72, (244, 249, 255), (210, 226, 244), (200, 218, 240), 8)
    for _ in range(140):
        x, y = rng.randrange(W), rng.randrange(76, H)
        px(img, x, y, (190, 210, 236))
        px(img, x + 1, y, (190, 210, 236))
        px(img, x, y - 1, (255, 255, 255))
    # sapins à gauche
    def pine(cx, base, s):
        d.rectangle([cx - 1 * s, base, cx + 1 * s, base + 6 * s], fill=(110, 72, 40, 255))
        for k in range(4):
            wd = (12 - k * 2.6) * s
            top = base - (k + 1) * 8 * s + 4 * s
            d.polygon([(cx - wd, base - k * 8 * s + 2 * s), (cx + wd, base - k * 8 * s + 2 * s), (cx, top)],
                      fill=(30, 100, 78, 255))
            d.polygon([(cx - wd * 0.7, base - k * 8 * s - 1 * s), (cx + wd * 0.7, base - k * 8 * s - 1 * s), (cx, top)],
                      fill=(48, 134, 96, 255))
            d.polygon([(cx - wd * 0.9, base - k * 8 * s + 1 * s), (cx - wd * 0.3, base - k * 8 * s - 1 * s),
                       (cx - wd * 0.2, base - k * 8 * s + 2 * s)], fill=(250, 252, 255, 255))
    pine(22, 84, 1.3)
    pine(46, 78, 0.8)
    pine(8, 90, 1.0)
    # bonhomme de neige à droite
    for cx, cy, r in ((160, 86, 10), (160, 72, 7.5), (160, 61, 5.5)):
        disc(img, cx, cy, r, (226, 236, 250))
        disc(img, cx - 1, cy - 1, r - 2, (252, 254, 255))
    for cx, cy in ((158, 60), (162, 60)):
        px(img, cx, cy, (30, 30, 40))
    d.polygon([(160, 62), (167, 63), (160, 64)], fill=(255, 140, 40, 255))
    for yy in (71, 76, 81):
        px(img, 160, yy, (40, 36, 50))
    d.rectangle([154, 66, 166, 68], fill=(220, 50, 60, 255))
    d.rectangle([166, 66, 168, 74], fill=(220, 50, 60, 255))
    d.rectangle([155, 52, 165, 55], fill=(40, 40, 60, 255))
    d.rectangle([157, 46, 163, 53], fill=(52, 52, 78, 255))
    d.line([(168, 70), (176, 64)], fill=(110, 72, 40, 255), width=1)
    d.line([(152, 70), (146, 64)], fill=(110, 72, 40, 255), width=1)
    # rochers de glace et flocons
    for rx_, ry_, rw in ((60, 100, 7), (132, 104, 5)):
        ellipse(img, rx_, ry_, rw, rw * 0.6, (150, 184, 220))
        ellipse(img, rx_ - 1, ry_ - 1, rw - 1, rw * 0.5, (206, 228, 250))
        px(img, rx_ - 2, ry_ - 2, (255, 255, 255))
    for _ in range(70):
        x, y = rng.randrange(W), rng.randrange(0, H)
        px(img, x, y, (255, 255, 255))
        if rng.random() < 0.3:
            px(img, x + 1, y, (235, 245, 255))
            px(img, x - 1, y, (235, 245, 255))
            px(img, x, y + 1, (235, 245, 255))
            px(img, x, y - 1, (235, 245, 255))
    save_bg(img, "snow")


def bg_candy():
    rng = random.Random(44)
    img, d = new_scene()
    band_sky(d, (255, 190, 226), (255, 236, 206), 0, 74)
    # arc-en-ciel
    cols = [(255, 90, 110), (255, 170, 80), (255, 232, 100), (110, 214, 130), (96, 170, 250), (170, 130, 240)]
    for i, col in enumerate(cols):
        r = 46 - i * 3
        d.arc([100 - r, 78 - r, 100 + r, 78 + r], 180, 360, fill=col + (255,), width=3)
    cloud(img, 52, 18, 1.1, (255, 255, 255), (255, 210, 232))
    cloud(img, 150, 14, 1.2, (255, 255, 255), (200, 224, 255))
    cloud(img, 100, 50, 0.9, (255, 250, 255), (255, 210, 232))
    hills(d, ((62, 4, (176, 160, 238)), (67, 3, (150, 224, 200))), 78)
    ground(d, 72, (186, 244, 204), (140, 216, 176), (210, 252, 220))
    for _ in range(120):
        x, y = rng.randrange(W), rng.randrange(76, H)
        col = rng.choice([(255, 90, 140), (255, 220, 80), (110, 200, 255), (255, 255, 255), (190, 120, 240)])
        px(img, x, y, col)
        px(img, x + 1, y + (1 if rng.random() < .5 else 0), col)
    # sucettes à gauche
    def lolly(cx, cy, r, stick_to):
        d.rectangle([cx - 1, cy, cx + 1, stick_to], fill=(250, 250, 255, 255))
        for k in range(0, stick_to - cy, 4):
            d.rectangle([cx - 1, cy + k, cx + 1, cy + k + 1], fill=(250, 100, 130, 255))
        for i, col in enumerate(((255, 110, 150), (255, 255, 255), (255, 110, 150), (255, 255, 255), (255, 110, 150))):
            rr = r - i * r / 5.5
            if rr > 0.5:
                disc(img, cx, cy, rr, col)
        px(img, cx, cy, (255, 255, 255))
        for k in range(3):
            px(img, cx - r * 0.5 + k, cy - r * 0.5, (255, 220, 236))
    lolly(24, 38, 15, 86)
    lolly(46, 52, 9, 82)
    lolly(8, 56, 8, 92)
    # clôture en sucre d'orge à droite
    for x in range(142, 192, 11):
        for k in range(0, 17, 4):
            d.rectangle([x, 70 + k, x + 3, 71 + k + 1], fill=(255, 255, 255, 255))
            d.rectangle([x, 72 + k, x + 3, 73 + k], fill=(240, 70, 100, 255))
        d.arc([x - 3, 64, x + 6, 74], 180, 360, fill=(240, 70, 100, 255), width=2)
    for yy in (76, 83):
        d.rectangle([140, yy, 192, yy + 2], fill=(255, 190, 210, 255))
        d.line([(140, yy), (192, yy)], fill=(255, 235, 244, 255))
    # gommes et chocolats
    for cx, cy, r, col in ((176, 74, 7, (255, 120, 170)), (4, 106, 11, (96, 190, 255)), (16, 116, 9, (255, 214, 80)),
                           (186, 108, 11, (190, 130, 240)), (176, 118, 8, (110, 220, 140))):
        ellipse(img, cx, cy, r, r * 0.8, mix(col, (0, 0, 0), 0.25))
        ellipse(img, cx - 1, cy - 1, r - 1, r * 0.8 - 1, col)
        px(img, cx - 2, cy - 3, (255, 255, 255))
    for rx_, ry_, rw in ((58, 98, 7), (134, 102, 5)):
        ellipse(img, rx_, ry_, rw, rw * 0.6, (110, 66, 50))
        ellipse(img, rx_ - 1, ry_ - 1, rw - 1, rw * 0.5, (160, 104, 76))
        d.line([(rx_ - 3, ry_), (rx_ + 3, ry_ - 1)], fill=(255, 235, 214, 255))
    save_bg(img, "candy")


def bg_space():
    rng = random.Random(55)
    img, d = new_scene()
    band_sky(d, (4, 4, 22), (44, 18, 80), 0, 76, 12)
    for col, n in (((255, 80, 170), 7), ((60, 190, 230), 6), ((150, 90, 250), 6)):
        cx0, cy0 = rng.randrange(40, 150), rng.randrange(10, 50)
        for _ in range(n):
            blend_disc(img, cx0 + rng.randrange(-30, 30), cy0 + rng.randrange(-14, 14), rng.randrange(10, 20), col, 22)
    for _ in range(130):
        x, y = rng.randrange(W), rng.randrange(0, 74)
        px(img, x, y, rng.choice([(255, 255, 255), (255, 244, 190), (190, 210, 255), (150, 150, 200)]))
    for _ in range(8):
        base.sparkle(img, rng.randrange(6, W - 6), rng.randrange(4, 56), 2, (255, 250, 220))
    # planète à anneaux
    disc(img, 36, 30, 14, (214, 130, 70))
    for k, col in enumerate(((236, 170, 100), (190, 100, 56), (240, 190, 120))):
        d.line([(24, 22 + k * 6), (48, 22 + k * 6)], fill=col + (255,), width=2)
    disc(img, 32, 25, 4, (250, 206, 150))
    d.ellipse([14, 25, 58, 35], outline=(250, 220, 160, 255), width=2)
    d.arc([14, 25, 58, 35], 180, 360, fill=(120, 76, 50, 255), width=1)
    for x in range(26, 46):
        px(img, x, 34, (214, 130, 70)) if False else None
    # petite lune bleue + comète
    disc(img, 150, 20, 7, (96, 150, 240))
    disc(img, 148, 18, 4, (160, 200, 255))
    for k in range(18):
        px(img, 110 - k * 2, 14 + k, mix((255, 255, 255), (60, 40, 120), k / 18))
        px(img, 111 - k * 2, 14 + k, mix((255, 255, 255), (60, 40, 120), k / 18))
    disc(img, 112, 13, 2, (255, 255, 255))
    # sol lunaire
    ground(d, 74, (156, 156, 176), (96, 96, 122), (180, 180, 200), 9)
    for x in range(W):
        y = 74 + round(1.6 * math.sin(x / 9.0))
        d.line([(x, y - 2), (x, y)], fill=(176, 176, 196, 255))
    for _ in range(14):
        cx, cy, r = rng.randrange(10, 185), rng.randrange(84, 116), rng.randrange(3, 9)
        ellipse(img, cx, cy, r, r * 0.45, (86, 86, 110))
        ellipse(img, cx, cy + 0.5, r - 1, r * 0.4, (112, 112, 138))
        d.arc([cx - r, cy - r * 0.45, cx + r, cy + r * 0.45], 200, 340, fill=(190, 190, 212, 255), width=1)
    # fusée posée à droite + drapeau à gauche
    d.polygon([(168, 42), (160, 60), (176, 60)], fill=(236, 70, 70, 255))
    d.rectangle([160, 60, 176, 84], fill=(240, 242, 250, 255))
    d.rectangle([172, 60, 176, 84], fill=(200, 204, 220, 255))
    disc(img, 168, 68, 4, (90, 130, 200))
    disc(img, 167, 67, 2, (170, 210, 255))
    d.polygon([(160, 76), (152, 90), (160, 90)], fill=(236, 70, 70, 255))
    d.polygon([(176, 76), (184, 90), (176, 90)], fill=(236, 70, 70, 255))
    d.rectangle([164, 84, 172, 88], fill=(120, 124, 140, 255))
    d.line([(26, 70), (26, 98)], fill=(230, 230, 240, 255), width=2)
    d.polygon([(27, 70), (42, 74), (27, 79)], fill=(230, 70, 110, 255))
    ellipse(img, 26, 99, 6, 2, (96, 96, 122))
    save_bg(img, "space")


# ----------------------------------------------------------------------------
# Accessoires (un sprite par stade ; rx du corps : bébé 11, ado 14, adulte 17)
# ----------------------------------------------------------------------------

RX = {"baby": 11, "teen": 14, "adult": 17}
OUT = (34, 28, 52)
M = 2  # marge autour du dessin (pour le contour)


def canvas(w, h):
    return Image.new("RGBA", (w + 2 * M, h + 2 * M), (0, 0, 0, 0))


def finish_acc(im, pivot):
    return outline(im, OUT), (pivot[0] + 0, pivot[1] + 0)


def acc_party_hat(stage):
    rx = RX[stage]
    bw, bh = round(rx * 0.95), round(rx * 1.25)
    im = canvas(bw, bh + 4)
    cx = im.width // 2
    base_y = M + 4 + bh
    cols = [(255, 92, 150), (255, 222, 72), (84, 202, 240)]
    for y in range(bh):
        half = (bw / 2) * (y + 1) / bh
        for x in range(int(cx - half), int(cx + half) + 1):
            px(im, x, M + 4 + y, cols[((x + y) // 3) % 3])
    for k in range(-int(bw / 2), int(bw / 2) + 1):
        px(im, cx + k, base_y - 1, (255, 255, 255))
    disc(im, cx, M + 3, 2.2, (255, 255, 255))
    px(im, cx - 1, M + 2, (255, 230, 120))
    im, pv = finish_acc(im, (cx, base_y - 1))
    return im, (pv[0], pv[1])


def acc_crown(stage):
    rx = RX[stage]
    w, bh, ph = round(rx * 1.35), round(rx * 0.38), round(rx * 0.55)
    im = canvas(w, bh + ph + 3)
    ox, oy = M, M + 3
    gold, dark, light = (255, 208, 64), (214, 150, 24), (255, 240, 150)
    top = [(ox, oy), (ox + w * 0.25, oy + ph * 0.6), (ox + w * 0.5, oy - 2), (ox + w * 0.75, oy + ph * 0.6), (ox + w, oy)]
    poly(im, top + [(ox + w, oy + ph + bh), (ox, oy + ph + bh)], gold)
    ImageDraw.Draw(im).rectangle([ox, oy + ph, ox + w, oy + ph + bh], fill=dark + (255,))
    ImageDraw.Draw(im).rectangle([ox, oy + ph, ox + w, oy + ph + 1], fill=light + (255,))
    for tx, ty in ((ox, oy), (ox + w * 0.5, oy - 2), (ox + w, oy)):
        disc(im, tx, ty - 1, 1.6, light)
    cxm = ox + w // 2
    px(im, cxm, oy + ph + bh // 2 + 1, (230, 50, 70))
    px(im, cxm - 1, oy + ph + bh // 2 + 1, (230, 50, 70))
    px(im, cxm - round(w * 0.3), oy + ph + bh // 2 + 1, (70, 140, 250))
    px(im, cxm + round(w * 0.3), oy + ph + bh // 2 + 1, (70, 140, 250))
    im, pv = finish_acc(im, (im.width // 2, oy + ph + bh))
    return im, pv


def acc_cap(stage):
    rx = RX[stage]
    w, dh = round(rx * 1.5), round(rx * 0.72)
    im = canvas(w + 6, dh + 6)
    ox, oy = M + 3, M
    red, dark, light = (222, 62, 62), (156, 30, 44), (255, 130, 120)
    # visière
    ellipse(im, ox + w / 2, oy + dh + 1, w / 2 + 3, 2.6, dark)
    # calotte
    ImageDraw.Draw(im).pieslice([ox, oy, ox + w, oy + dh * 2], 180, 360, fill=red + (255,))
    ImageDraw.Draw(im).rectangle([ox, oy + dh - 2, ox + w, oy + dh], fill=dark + (255,))
    for k in range(3):
        px(im, ox + w * 0.3 + k, oy + dh * 0.35, light)
    px(im, ox + w * 0.3, oy + dh * 0.5, light)
    disc(im, ox + w / 2, oy, 1.4, (255, 220, 70))
    for yy in range(int(dh * 0.2), int(dh) - 2):
        px(im, ox + w / 2, oy + yy, mix(red, dark, 0.5))
    im, pv = finish_acc(im, (im.width // 2, oy + dh - 1))
    return im, pv


def acc_wizard_hat(stage):
    rx = RX[stage]
    bw, bh, brim = round(rx * 1.1), round(rx * 1.6), round(rx * 1.9)
    im = canvas(brim, bh + 6)
    cx = im.width // 2
    by = M + bh + 1
    purple, dark, light = (118, 70, 196), (74, 40, 140), (170, 126, 240)
    pts = [(cx - bw / 2, by), (cx + bw / 2, by), (cx + bw * 0.18, by - bh * 0.62), (cx + bw * 0.55, by - bh),
           (cx - bw * 0.12, by - bh * 0.74)]
    poly(im, pts, purple)
    ImageDraw.Draw(im).polygon([(cx + bw / 2, by), (cx + bw * 0.18, by - bh * 0.62), (cx + bw * 0.1, by - bh * 0.3),
                                (cx + bw * 0.2, by)], fill=dark + (255,))
    for k in range(int(bw)):
        px(im, cx - bw / 2 + k, by - 2, (255, 214, 64))
        px(im, cx - bw / 2 + k, by - 3, (255, 214, 64))
    ellipse(im, cx, by + 1, brim / 2, 2.8, dark)
    ellipse(im, cx, by, brim / 2 - 1, 2.2, purple)
    base.sparkle(im, cx - 2, by - bh * 0.4, 1, (255, 240, 150))
    px(im, cx + 3, by - bh * 0.62, (255, 240, 150))
    px(im, cx - 3, by - bh * 0.18, (255, 240, 150))
    im, pv = finish_acc(im, (cx, by))
    return im, pv


def glasses_dims(stage):
    ex = {"baby": 5, "teen": round(14 * 0.42), "adult": round(17 * 0.42)}[stage]
    lens_w = {"baby": 9, "teen": 10, "adult": 11}[stage]
    lens_h = {"baby": 7, "teen": 8, "adult": 8}[stage]
    return ex, lens_w, lens_h


def acc_sunglasses(stage):
    ex, lw, lh = glasses_dims(stage)
    w = 2 * ex + lw
    im = canvas(w + 4, lh)
    cx, cy = im.width // 2, im.height // 2
    for s in (-1, 1):
        lx = cx + s * ex
        x0, y0 = int(lx - lw / 2), int(cy - lh / 2)
        d = ImageDraw.Draw(im)
        d.rounded_rectangle([x0, y0, x0 + lw - 1, y0 + lh - 1], radius=2, fill=(24, 24, 36, 255))
        px(im, x0 + 1, y0 + 1, (110, 130, 190))
        px(im, x0 + 2, y0 + 1, (110, 130, 190))
        px(im, x0 + 1, y0 + 2, (110, 130, 190))
        px(im, x0 + lw - 3, y0 + lh - 2, (70, 80, 120))
        # branches
        for k in range(3):
            px(im, lx + s * (lw // 2 + 1 + k), y0 + 1, (24, 24, 36))
    for x in range(cx - ex + lw // 2 - 1, cx + ex - lw // 2 + 2):
        px(im, x, cy - 1, (24, 24, 36))
    im, pv = finish_acc(im, (cx, cy))
    return im, pv


def acc_round_glasses(stage):
    ex, lw, lh = glasses_dims(stage)
    r = lw / 2 + 0.2
    w = 2 * ex + lw
    im = canvas(w + 4, lw + 1)
    cx, cy = im.width // 2, im.height // 2
    gold = (244, 196, 70)
    for s in (-1, 1):
        lx = cx + s * ex
        d = ImageDraw.Draw(im)
        d.ellipse([lx - r, cy - r, lx + r, cy + r], fill=(205, 235, 255, 90), outline=gold + (255,), width=1)
        px(im, lx - 2, cy - 2, (255, 255, 255))
        px(im, lx - 1, cy - 3, (255, 255, 255))
        for k in range(3):
            px(im, lx + s * (round(r) + 1 + k), cy - 1, gold)
    for x in range(int(cx - ex + r - 1), int(cx + ex - r + 2)):
        px(im, x, cy - 1, gold)
    im, pv = finish_acc(im, (cx, cy))
    return im, pv


def acc_bowtie(stage):
    rx = RX[stage]
    bw, bh = round(rx * 0.95), round(rx * 0.40)
    im = canvas(bw, bh)
    cx, cy = im.width // 2, im.height // 2
    red, dark = (230, 52, 76), (160, 22, 54)
    for s in (-1, 1):
        poly(im, [(cx + s * 1.5, cy), (cx + s * (bw / 2), cy - bh / 2), (cx + s * (bw / 2), cy + bh / 2)], red)
        poly(im, [(cx + s * 1.5, cy), (cx + s * (bw / 2), cy + bh / 2 - 0.5), (cx + s * (bw / 2 * 0.5), cy + 1)], dark)
        px(im, cx + s * round(bw / 3), cy, (255, 220, 230))
    ImageDraw.Draw(im).rectangle([cx - 1, cy - 1, cx + 1, cy + 1], fill=dark + (255,))
    px(im, cx, cy - 1, (250, 120, 140))
    im, pv = finish_acc(im, (cx, cy))
    return im, pv


def acc_scarf(stage):
    rx = RX[stage]
    sw, sh = round(rx * 1.5), {"baby": 3, "teen": 4, "adult": 5}[stage]
    tail_h = {"baby": 6, "teen": 8, "adult": 9}[stage]
    im = canvas(sw + 2, sh + tail_h)
    ox, oy = M + 1, M
    blue, white = (62, 124, 232), (242, 246, 255)
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([ox, oy, ox + sw - 1, oy + sh - 1], radius=2, fill=blue + (255,))
    for x in range(ox, ox + sw, 4):
        d.rectangle([x, oy, x + 1, oy + sh - 1], fill=white + (255,))
    for x in range(ox, ox + sw):
        px(im, x, oy, mix(im.getpixel((x, oy))[:3], (255, 255, 255), 0.25))
    # bout qui pend à droite
    tw = max(4, sh)
    tx = ox + sw - tw - 2
    for y in range(oy + sh - 1, oy + sh + tail_h):
        for x in range(tx, tx + tw):
            px(im, x, y, white if ((y - oy) // 2) % 2 else blue)
    for x in range(tx, tx + tw, 2):
        px(im, x, oy + sh + tail_h, white)
    im, pv = finish_acc(im, (ox + sw // 2, oy + sh // 2))
    return im, pv


ACCESSORIES = {
    "party_hat": acc_party_hat, "crown": acc_crown, "cap": acc_cap, "wizard_hat": acc_wizard_hat,
    "sunglasses": acc_sunglasses, "round_glasses": acc_round_glasses, "bowtie": acc_bowtie, "scarf": acc_scarf,
}


def make_accessories():
    out = os.path.join(ROOT, "accessories")
    os.makedirs(out, exist_ok=True)
    lines = ["# objet stade largeur hauteur pivotX pivotY"]
    for name, fn in ACCESSORIES.items():
        for stage in RX:
            im, pv = fn(stage)
            im.save(os.path.join(out, f"{name}_{stage}.png"))
            lines.append(f"{name} {stage} {im.width} {im.height} {int(pv[0])} {int(pv[1])}")
    with open(os.path.join(out, "pivots.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    print("  accessoires :", len(ACCESSORIES), "x 3 stades")


# ----------------------------------------------------------------------------
# Icônes
# ----------------------------------------------------------------------------

def icon16():
    return Image.new("RGBA", (16, 16), (0, 0, 0, 0))


def make_extra_icons():
    out = os.path.join(ROOT, "ui")
    P = lambda n: os.path.join(out, n + ".png")

    # pièce
    im = icon16(); d = ImageDraw.Draw(im)
    d.ellipse([1, 1, 14, 14], fill=(255, 196, 40, 255))
    d.ellipse([3, 3, 12, 12], fill=(255, 226, 110, 255))
    d.ellipse([4, 4, 11, 11], outline=(226, 160, 20, 255))
    for p in ((7, 5), (8, 5), (6, 7), (9, 7), (7, 8), (8, 8), (6, 9), (9, 9), (7, 10), (8, 10)):
        px(im, p[0], p[1], (200, 130, 10))
    px(im, 4, 3, (255, 255, 255)); px(im, 5, 3, (255, 255, 255)); px(im, 3, 4, (255, 255, 255))
    outline(im, (110, 70, 10)).save(P("coin"))

    # sac de boutique
    im = icon16(); d = ImageDraw.Draw(im)
    d.polygon([(3, 5), (13, 5), (14, 15), (2, 15)], fill=(236, 120, 150, 255))
    d.polygon([(3, 5), (13, 5), (13, 7), (3, 7)], fill=(255, 170, 190, 255))
    d.arc([5, 1, 11, 9], 180, 360, fill=(120, 50, 70, 255), width=1)
    base.sparkle(im, 8, 11, 1, (255, 250, 200))
    outline(im, (90, 30, 60)).save(P("shop"))

    # menu : engrenage
    im = icon16(); d = ImageDraw.Draw(im)
    for dx, dy in ((7, 0), (7, 12), (0, 7), (12, 7), (2, 2), (11, 2), (2, 11), (11, 11)):
        d.rectangle([dx, dy, dx + 2, dy + 2], fill=(150, 150, 190, 255))
    d.ellipse([3, 3, 12, 12], fill=(176, 176, 214, 255))
    d.ellipse([5, 5, 10, 10], fill=(60, 52, 100, 255))
    d.ellipse([6, 6, 9, 9], fill=(120, 120, 170, 255))
    px(im, 4, 5, (235, 235, 255)); px(im, 5, 4, (235, 235, 255))
    outline(im, (40, 30, 80)).save(P("menu"))

    # boosts
    im = icon16(); d = ImageDraw.Draw(im)       # festin : cuisse de poulet
    d.ellipse([3, 2, 13, 10], fill=(214, 120, 50, 255)); d.ellipse([4, 3, 9, 7], fill=(240, 160, 80, 255))
    d.line([(5, 9), (2, 13)], fill=(250, 244, 230, 255), width=2)
    disc(im, 2, 14, 1.4, (250, 244, 230)); disc(im, 4, 14, 1.2, (250, 244, 230))
    outline(im, (100, 50, 20)).save(P("boost_feast"))
    im = icon16(); d = ImageDraw.Draw(im)       # bain : canard
    d.ellipse([2, 7, 12, 14], fill=(255, 212, 50, 255)); d.ellipse([8, 2, 14, 8], fill=(255, 212, 50, 255))
    d.polygon([(14, 5), (16, 6), (14, 7)], fill=(255, 130, 40, 255))
    px(im, 11, 4, DK); px(im, 4, 9, (255, 240, 150)); px(im, 5, 9, (255, 240, 150))
    base.bubble(im, 3, 3, 2)
    outline(im, (110, 70, 10)).save(P("boost_bath"))
    im = icon16(); d = ImageDraw.Draw(im)       # fête : ballon
    d.ellipse([3, 1, 12, 11], fill=(250, 80, 110, 255)); d.polygon([(7, 11), (9, 11), (8, 13)], fill=(250, 80, 110, 255))
    px(im, 5, 3, (255, 190, 200)); px(im, 5, 4, (255, 190, 200))
    d.line([(8, 13), (6, 15)], fill=(230, 230, 240, 255))
    for p, c in (((13, 12), (80, 200, 250)), ((2, 13), (255, 220, 60)), ((14, 4), (120, 220, 120))):
        px(im, p[0], p[1], c)
    outline(im, (110, 20, 50)).save(P("boost_party"))
    im = icon16(); d = ImageDraw.Draw(im)       # potion de lenteur : sablier
    d.polygon([(3, 2), (13, 2), (8, 8)], fill=(250, 244, 230, 255)); d.polygon([(8, 8), (3, 14), (13, 14)], fill=(250, 244, 230, 255))
    d.polygon([(5, 3), (11, 3), (8, 6)], fill=(255, 210, 90, 255)); d.polygon([(6, 13), (10, 13), (8, 10)], fill=(255, 210, 90, 255))
    d.rectangle([2, 1, 14, 2], fill=(160, 110, 60, 255)); d.rectangle([2, 14, 14, 15], fill=(160, 110, 60, 255))
    outline(im, (80, 50, 30)).save(P("boost_slow"))
    im = icon16(); d = ImageDraw.Draw(im)       # trèfle porte-bonheur
    for cx, cy in ((5, 5), (11, 5), (5, 10), (11, 10)):
        d.ellipse([cx - 3, cy - 3, cx + 3, cy + 3], fill=(60, 190, 90, 255))
        px(im, cx - 1, cy - 1, (150, 240, 150))
    d.line([(8, 8), (10, 15)], fill=(40, 130, 60, 255), width=1)
    disc(im, 8, 8, 1.5, (60, 190, 90))
    outline(im, (20, 80, 40)).save(P("boost_lucky"))

    # icônes de jeux (24x24)
    S = 24
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)   # chifoumi : poing + feuille
    d.polygon([(3, 5), (15, 5), (19, 9), (19, 21), (3, 21)], fill=(250, 250, 252, 255))
    for y in (10, 13, 16):
        d.line([(6, y), (15, y)], fill=(130, 150, 200, 255))
    d.ellipse([9, 12, 22, 23], fill=(160, 164, 180, 255)); d.ellipse([11, 13, 17, 18], fill=(206, 210, 224, 255))
    outline(im, DK).save(P("game_rps"))
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)   # attrape-pommes : panier + pommes
    d.polygon([(2, 12), (22, 12), (19, 21), (5, 21)], fill=(196, 134, 70, 255))
    for x in range(4, 21, 3):
        d.line([(x, 12), (x - 1 if x < 12 else x + 1, 21)], fill=(150, 96, 44, 255))
    d.rectangle([2, 11, 22, 13], fill=(226, 170, 96, 255))
    for cx, cy in ((8, 7), (15, 6), (12, 3)):
        disc(im, cx, cy, 3.3, (226, 54, 54)); px(im, cx - 1, cy - 1, (255, 170, 170)); px(im, cx, cy - 4, (90, 190, 70))
    outline(im, DK).save(P("game_catch"))
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)   # memory : deux cartes
    d.rounded_rectangle([2, 4, 12, 20], radius=2, fill=(150, 110, 230, 255))
    d.rectangle([4, 6, 10, 18], outline=(220, 200, 255, 255))
    base.sparkle(im, 7, 12, 2, (255, 240, 150))
    d.rounded_rectangle([11, 3, 21, 19], radius=2, fill=(252, 246, 226, 255))
    base.heart(im, 16, 11)
    outline(im, DK).save(P("game_memory"))
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)   # écho : 4 pavés
    d.rounded_rectangle([8, 1, 15, 8], radius=2, fill=(90, 200, 90, 255))
    d.rounded_rectangle([15, 8, 22, 15], radius=2, fill=(230, 70, 70, 255))
    d.rounded_rectangle([8, 15, 15, 22], radius=2, fill=(250, 210, 60, 255))
    d.rounded_rectangle([1, 8, 8, 15], radius=2, fill=(80, 150, 240, 255))
    outline(im, DK).save(P("game_simon"))

    # objets de l'attrape-pommes
    def apple_icon(body, shade, leaf, worm=False, gold=False):
        im = icon16(); d = ImageDraw.Draw(im)
        d.ellipse([2, 4, 14, 15], fill=body + (255,)); d.ellipse([3, 3, 8, 8], fill=body + (255,)); d.ellipse([8, 3, 13, 8], fill=body + (255,))
        d.pieslice([2, 4, 14, 15], 10, 120, fill=shade + (255,))
        px(im, 5, 6, mix(body, (255, 255, 255), 0.7)); px(im, 5, 7, mix(body, (255, 255, 255), 0.7))
        px(im, 8, 2, (110, 70, 30)); px(im, 8, 1, (110, 70, 30)); d.polygon([(9, 2), (13, 0), (12, 3)], fill=leaf + (255,))
        if worm:
            for p in ((10, 9), (11, 10), (10, 11), (11, 12)):
                px(im, p[0], p[1], (200, 220, 90))
            px(im, 10, 8, DK)
        if gold:
            base.sparkle(im, 12, 6, 1, (255, 255, 255)); base.sparkle(im, 3, 11, 1, (255, 255, 255))
        return outline(im, DK)
    apple_icon((226, 54, 54), (170, 30, 40), (90, 190, 70)).save(P("catch_apple"))
    apple_icon((255, 206, 50), (230, 150, 20), (255, 240, 130), gold=True).save(P("catch_gold"))
    apple_icon((110, 140, 60), (70, 90, 40), (120, 110, 50), worm=True).save(P("catch_rotten"))
    im = Image.new("RGBA", (32, 16), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    d.polygon([(1, 3), (30, 3), (26, 14), (5, 14)], fill=(196, 134, 70, 255))
    for x in range(4, 30, 4):
        d.line([(x, 3), (x - 1 if x < 16 else x + 1, 14)], fill=(150, 96, 44, 255))
    for y in (7, 11):
        d.line([(3, y), (28, y)], fill=(150, 96, 44, 255))
    d.rectangle([0, 2, 31, 4], fill=(230, 176, 100, 255))
    outline(im, DK).save(P("catch_basket"))
    print("  icônes extension")


def make_all():
    bg_night()
    bg_beach()
    bg_snow()
    bg_candy()
    bg_space()
    make_accessories()
    make_extra_icons()

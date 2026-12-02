#!/usr/bin/env python3
"""
Génère TOUTES les ressources graphiques de Cesichi (pixel-art, 100 % procédural).

    pip install pillow numpy
    python tools/make_assets.py

Sorties (dans assets/) :
  creature/<forme>/<animation>_<n>.png   frames 56x56 de la créature
  creature/anchors.txt                   points d'accroche (tête, yeux, cou) de chaque frame
  backgrounds/<thème>.png                décors 192x120 (affichés x5 -> 960x600)
  accessories/<objet>_<stade>.png        accessoires de la boutique (un par stade)
  accessories/pivots.txt                 point de pose de chaque accessoire
  ui/*.png                               icônes (jauges, boutons, états, mini-jeux, boutique)
  ui/icon.png                            icône de la fenêtre

<forme> vaut : baby, teen_neutral, teen_favorable, teen_unfavorable,
               adult_neutral, adult_favorable, adult_unfavorable
Les images sont à la résolution "logique" : le jeu les agrandit (x5) sans lissage.
Le script est déterministe : le relancer produit exactement les mêmes images.
"""
import math
import os
import random
import sys

import numpy as np
from PIL import Image, ImageDraw

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets")
L = 56            # taille d'une frame (pixels logiques)
GROUND = 52       # ligne de sol dans la frame
CX = 28           # centre horizontal

# ----------------------------------------------------------------------------
# Outils de dessin
# ----------------------------------------------------------------------------


def mix(a, b, t):
    return tuple(int(round(a[i] * (1 - t) + b[i] * t)) for i in range(3))


def px(img, x, y, color):
    x, y = int(round(x)), int(round(y))
    if 0 <= x < img.width and 0 <= y < img.height:
        img.putpixel((x, y), tuple(color) + (255,) if len(color) == 3 else tuple(color))


def stamp(img, pattern, cx, cy, colors):
    """Pose un motif (liste de chaînes) centré en (cx, cy). '.' = transparent."""
    h = len(pattern)
    w = max(len(r) for r in pattern)
    ox, oy = int(round(cx)) - w // 2, int(round(cy)) - h // 2
    for j, row in enumerate(pattern):
        for i, ch in enumerate(row):
            if ch != "." and ch in colors:
                px(img, ox + i, oy + j, colors[ch])


def outline(layer, color):
    """Ajoute un contour 1 px autour de tout ce qui est opaque."""
    a = np.array(layer)
    mask = a[:, :, 3] > 0
    grow = mask.copy()
    for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        grow |= np.roll(np.roll(mask, dy, axis=0), dx, axis=1)
    edge = grow & ~mask
    out = Image.new("RGBA", layer.size, (0, 0, 0, 0))
    o = np.array(out)
    o[edge] = tuple(color) + (255,)
    o[mask] = a[mask]
    return Image.fromarray(o)


def disc(img, cx, cy, r, color):
    d = ImageDraw.Draw(img)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=tuple(color) + (255,))


def ellipse(img, cx, cy, rx, ry, color):
    d = ImageDraw.Draw(img)
    d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=tuple(color) + (255,))


def poly(img, pts, color):
    ImageDraw.Draw(img).polygon([(round(x), round(y)) for x, y in pts], fill=tuple(color) + (255,))


# ----------------------------------------------------------------------------
# Palettes des 7 formes
# ----------------------------------------------------------------------------

# Une petite patate : peau brune, "horn" = couleur de la pousse sur la tête, "spike" = germes (forme défavorable).
PALETTES = {
    "baby": dict(base=(222, 180, 118), dark=(176, 132, 76), light=(242, 214, 158),
                 belly=(234, 198, 140), horn=(120, 196, 80), spike=(236, 226, 180),
                 cheek=(255, 150, 150), out=(78, 50, 26), claw=(176, 132, 76),
                 sclera=(255, 255, 255), pupil=(24, 32, 40)),
    "neutral": dict(base=(200, 152, 92), dark=(154, 108, 58), light=(228, 192, 134),
                    belly=(214, 170, 112), horn=(104, 176, 68), spike=(232, 220, 172),
                    cheek=(255, 150, 150), out=(66, 40, 20), claw=(154, 108, 58),
                    sclera=(255, 255, 255), pupil=(24, 32, 40)),
    "favorable": dict(base=(236, 190, 96), dark=(190, 140, 56), light=(254, 226, 152),
                      belly=(244, 208, 128), horn=(80, 196, 72), spike=(255, 212, 72),
                      cheek=(255, 138, 150), out=(84, 52, 20), claw=(190, 140, 56),
                      sclera=(255, 255, 255), pupil=(24, 32, 40)),
    "unfavorable": dict(base=(146, 102, 112), dark=(100, 66, 82), light=(180, 140, 144),
                        belly=(156, 114, 122), horn=(214, 204, 160), spike=(226, 214, 170),
                        cheek=(120, 60, 100), out=(42, 24, 34), claw=(100, 66, 82),
                        sclera=(255, 236, 140), pupil=(150, 20, 40)),
}

# Taille du corps selon le stade : (rx, ry, hauteur de la pousse). Une patate est plus large que haute.
SIZES = {"baby": (12, 8, 4), "teen": (15, 10, 6), "adult": (18, 12, 8)}


def forme_key(stage, form):
    return "baby" if stage == "baby" else f"{stage}_{form}"


# ----------------------------------------------------------------------------
# Visages : yeux, sourcils, bouches
# ----------------------------------------------------------------------------


def eye(img, cx, cy, kind, pal, side, look=(0, 0), body=None):
    out = pal["out"]
    if kind in ("open", "swirl", "halflid"):
        for dy in range(-3, 4):
            for dx in range(-3, 4):
                d2 = dx * dx + dy * dy
                if d2 <= 6.5:
                    px(img, cx + dx, cy + dy, pal["sclera"])
                elif d2 <= 10.5:
                    px(img, cx + dx, cy + dy, out)
        if kind == "swirl":
            for dx, dy in ((-1, -1), (0, -1), (1, -1), (1, 0), (1, 1), (0, 1), (-1, 1), (0, 0)):
                px(img, cx + dx, cy + dy, pal["pupil"])
        else:
            lx, ly = look
            for dy in range(-1, 2):
                for dx in range(-1, 2):
                    px(img, cx + dx + lx, cy + dy + ly + 1, pal["pupil"])
            px(img, cx + lx - 1, cy + ly, (255, 255, 255))  # reflet
        if kind == "halflid":
            for dx in range(-3, 4):
                for dy in range(-3, 0):
                    px(img, cx + dx, cy + dy, body or pal["base"])
                px(img, cx + dx, cy, out)
    elif kind == "happy":      # ^ ^
        for dx, dy in ((-3, 2), (-2, 1), (-1, 0), (0, 0), (1, 0), (2, 1), (3, 2)):
            px(img, cx + dx, cy + dy, out)
            px(img, cx + dx, cy + dy + 1, out) if abs(dx) < 3 else None
    elif kind == "closed":     # - -
        for dx in range(-3, 4):
            px(img, cx + dx, cy + 1, out)
            px(img, cx + dx, cy + 2, out)
    elif kind == "x":
        for k in range(-2, 3):
            px(img, cx + k, cy + k, out)
            px(img, cx + k, cy - k, out)


def brows(img, cx, cy, kind, pal, side):
    pts = {"angry": [(-3, -5), (-2, -5), (-1, -4), (0, -4), (1, -3), (2, -3), (3, -2)],
           "sad": [(-3, -2), (-2, -3), (-1, -3), (0, -4), (1, -4), (2, -5), (3, -5)]}[kind]
    for dx, dy in pts:
        # side = -1 : oeil gauche (l'intérieur est à droite) ; +1 : oeil droit (miroir)
        x = cx + (dx if side < 0 else -dx)
        px(img, x, cy + dy, pal["out"])
        px(img, x, cy + dy - 1, pal["out"])


MOUTHS = {
    "smile": ["o.......o", ".o.....o.", "..ooooo.."],
    "flat": ["ooooooo"],
    "frown": ["..ooooo..", ".o.....o.", "o.......o"],
    "o": [".ooo.", "orrro", "orrro", ".ooo."],
    "grin": ["ooooooooo", "owwwwwwwo", ".orrrrro.", "..ooooo.."],
    "fangs": ["ooooooooo", "owrrrrrwo", ".wrrrrrw.", "..ooooo.."],
    "chomp": ["ooooooooo", "orrrrrrro", "orrrrrrro", "orrrrrrro", ".ooooooo."],
    "tongue": ["ooooooo", "..rr...", "..rr..."],
    "wavy": ["o.o.o.o.o", ".o.o.o.o."],
}


def mouth(img, cx, cy, kind, pal):
    cols = {"o": pal["out"], "w": (255, 255, 255), "r": (214, 70, 96), "x": pal["out"]}
    stamp(img, MOUTHS[kind], cx, cy, cols)


# ----------------------------------------------------------------------------
# Effets : coeurs, étincelles, bulles, larmes, mouches...
# ----------------------------------------------------------------------------

HEART = [".oo.oo.", "orrorro", "orrrrro", ".orrro.", "..oro..", "...o..."]


def heart(img, x, y):
    stamp(img, HEART, x, y, {"o": (150, 30, 60), "r": (255, 90, 120)})


def sparkle(img, x, y, size=2, color=(255, 240, 150)):
    for k in range(-size, size + 1):
        px(img, x + k, y, color)
        px(img, x, y + k, color)
    px(img, x, y, (255, 255, 255))


def bubble(img, x, y, r):
    d = ImageDraw.Draw(img)
    d.ellipse([x - r, y - r, x + r, y + r], outline=(120, 190, 250, 255), fill=(200, 235, 255, 160))
    px(img, x - r / 2, y - r / 2, (255, 255, 255))


def tear(img, x, y):
    for dy, c in ((0, (150, 210, 255)), (1, (110, 180, 250)), (2, (110, 180, 250))):
        px(img, x, y + dy, c)
    px(img, x + 1, y + 2, (110, 180, 250))
    px(img, x - 1, y + 2, (110, 180, 250))


def fly(img, x, y, t):
    px(img, x, y, (30, 30, 30))
    px(img, x + 1, y, (30, 30, 30))
    px(img, x, y - 1, (230, 230, 240) if t % 2 else (150, 150, 170))
    px(img, x + 1, y - 1, (230, 230, 240) if t % 2 else (150, 150, 170))


def stink(img, x, y, t):
    c = (140, 170, 60)
    for k in range(7):
        px(img, x + (1 if (k + t) % 4 in (1, 2) else 0), y - k, c)


def apple(img, x, y, bites):
    r = (3, 3, 2, 1)[min(bites, 3)]
    if bites >= 4:
        return
    disc(img, x, y, r, (220, 50, 50))
    px(img, x - 1, y - 1, (255, 150, 150))
    px(img, x, y - r - 1, (110, 70, 30))
    px(img, x + 1, y - r - 1, (80, 190, 70))


def ball(img, x, y):
    disc(img, x, y, 4, (250, 250, 250))
    ImageDraw.Draw(img).pieslice([x - 4, y - 4, x + 4, y + 4], 200, 330, fill=(230, 70, 70, 255))
    ImageDraw.Draw(img).pieslice([x - 4, y - 4, x + 4, y + 4], 20, 140, fill=(70, 120, 230, 255))
    px(img, x - 2, y - 2, (255, 255, 255))


def thermometer(img, x, y):
    for k in range(6):
        px(img, x + k, y, (240, 240, 245))
    px(img, x, y, (230, 60, 60))
    px(img, x + 1, y, (230, 60, 60))
    px(img, x + 6, y, (120, 120, 140))


def sweat(img, x, y):
    px(img, x, y, (170, 220, 255))
    px(img, x, y + 1, (120, 190, 250))
    px(img, x + 1, y + 1, (120, 190, 250))
    px(img, x - 1, y + 1, (120, 190, 250))
    px(img, x, y + 2, (120, 190, 250))


def ghost(img, x, y):
    ellipse(img, x, y, 3, 3, (235, 240, 250))
    for k in (-2, 0, 2):
        px(img, x + k, y + 4, (235, 240, 250))
    px(img, x - 1, y - 1, (60, 60, 80))
    px(img, x + 1, y - 1, (60, 60, 80))
    px(img, x, y + 1, (60, 60, 80))


def steam(img, x, y, t):
    """Volutes de vapeur (la créature fume de colère)."""
    k = t % 4
    for j in range(3):
        r = 1 + (1 if j == 1 else 0)
        ellipse(img, x + (1 if (j + t) % 2 else -1), y - j * 3 - k, r, r, (245, 245, 250) if j < 2 else (205, 210, 225))


def anger_mark(img, x, y, t):
    """La petite veine de colère, qui bat."""
    big = t % 2
    red, dark = (232, 40, 40), (120, 10, 24)
    for sx in (-1, 1):
        for sy in (-1, 1):
            for (ox, oy) in ((2 + big, 3 + big), (3 + big, 2 + big), (3 + big, 3 + big)):
                px(img, x + sx * ox, y + sy * oy, red)
            px(img, x + sx * (4 + big), y + sy * (4 + big), dark)


def drool(img, x, y, i):
    px(img, x, y + i % 2, (150, 210, 255))
    px(img, x, y + 1 + i % 2, (110, 180, 250))
    px(img, x, y + 2 + i % 2, (110, 180, 250))


def motion_lines(img, x, y, i):
    c = (255, 255, 255)
    for k in range(3):
        for j in range(3 + (i % 2)):
            px(img, x - j, y + k * 4, c)


# ----------------------------------------------------------------------------
# La créature
# ----------------------------------------------------------------------------


def fuzzy_points(cx, cy, rx, ry, seed, spiky, seg=40):
    rng = random.Random(seed)
    choices = [0, 0, 1.6, 3.0] if spiky else [0, 0, 0.7, 1.4]
    bumps = [rng.choice(choices) for _ in range(seg // 2)]
    pts = []
    for i in range(seg):
        a = 2 * math.pi * i / seg
        b = bumps[i % len(bumps)]
        if i > seg // 2:                       # symétrie gauche/droite
            b = bumps[(seg - i) % len(bumps)]
        pts.append((cx + (rx + b) * math.cos(a), cy + (ry + b * 0.8) * math.sin(a)))
    return pts


def draw_creature(stage, form, p):
    """
    Dessine une frame. p est un dict de paramètres :
      dx, dy      décalage (saut, tremblement)
      sx, sy      écrasement horizontal / vertical (1 = normal)
      arms        0 = bras le long du corps, 1 = bras levés
      eyes        open|happy|closed|x|swirl|halflid
      look        (lx, ly) direction du regard
      brow        None|angry|sad
      mouth       clé de MOUTHS
      tint        (couleur, force) pour teinter le corps (maladie, mort)
      belly       agrandit le ventre (repus)
      cheeks      True/False : joues roses
      fx          fonction(img, cx, cy, rx, ry) dessinant les effets (coeurs, bulles...)
      lying       True si la créature est allongée
    """
    key = forme_key(stage, form)
    pal = dict(PALETTES["baby"] if stage == "baby" else PALETTES[form])
    if p.get("tint"):
        color, k = p["tint"]
        for name in ("base", "dark", "light", "belly"):
            pal[name] = mix(pal[name], color, k)
    rx0, ry0, horn_h = SIZES[stage]
    rx, ry = rx0 * p.get("sx", 1), ry0 * p.get("sy", 1)
    dx, dy = p.get("dx", 0), p.get("dy", 0)
    cx = CX + dx
    cy = GROUND - 2 - ry + dy
    spiky = form == "unfavorable" and stage != "baby"
    seed = {"baby": 11, "teen_neutral": 21, "teen_favorable": 31, "teen_unfavorable": 41,
            "adult_neutral": 51, "adult_favorable": 61, "adult_unfavorable": 71}[key]

    img = Image.new("RGBA", (L, L), (0, 0, 0, 0))
    shadow = Image.new("RGBA", (L, L), (0, 0, 0, 0))
    lift = max(0, -dy)
    ImageDraw.Draw(shadow).ellipse([CX - rx * 0.9 + lift * 0.4, GROUND - 1, CX + rx * 0.9 - lift * 0.4, GROUND + 2],
                                   fill=(20, 40, 20, 90))

    body = Image.new("RGBA", (L, L), (0, 0, 0, 0))
    # --- bras (derrière le corps)
    if stage != "baby":
        arm_rx, arm_ry = (2.5, 4.5) if stage == "teen" else (3, 5.5)
        for s in (-1, 1):
            ax = cx + s * (rx + 0.5)
            ay = cy + ry * 0.15 - (ry * 0.75 if p.get("arms") else 0)
            ellipse(body, ax, ay, arm_rx, arm_ry, pal["dark"])
            if stage == "adult":
                px(body, ax - 1, ay - arm_ry - 1, pal["claw"])
                px(body, ax + 1, ay - arm_ry - 1, pal["claw"])
                px(body, ax, ay - arm_ry - 1, pal["claw"])
    # --- germes pâles (forme défavorable) ou petite pousse verte sur la tête
    if spiky:
        for k, h in ((-1, 4), (0, 6), (1, 3)):
            tx = cx + k * rx * 0.38
            poly(body, [(tx - 1, cy - ry * 0.9), (tx + 1, cy - ry * 0.9), (tx + k, cy - ry - h)], pal["spike"])
    else:
        sx_, top = cx + 1, cy - ry - horn_h * 0.6
        ImageDraw.Draw(body).line([(sx_, cy - ry + 1), (sx_, top)], fill=tuple(pal["horn"]) + (255,), width=1)
        leaf = 2 + horn_h / 4
        ellipse(body, sx_ - leaf, top, leaf, leaf * 0.55, pal["horn"])
        ellipse(body, sx_ + leaf, top - 1, leaf, leaf * 0.55, pal["horn"])
    # --- corps
    poly(body, fuzzy_points(cx, cy, rx, ry, seed, spiky), pal["base"])
    arr = np.array(body)
    yy, xx = np.mgrid[0:L, 0:L]
    tmp = Image.new("L", (L, L), 0)
    ImageDraw.Draw(tmp).polygon([(round(x), round(y)) for x, y in fuzzy_points(cx, cy, rx, ry, seed, spiky)], fill=255)
    inside = np.array(tmp) > 0
    v = ((xx - cx) / rx) * 0.45 + ((yy - cy) / ry) * 0.9
    arr[inside & (v > 0.52)] = tuple(pal["dark"]) + (255,)
    hl = (((xx - (cx - 0.38 * rx)) / (0.40 * rx)) ** 2 + ((yy - (cy - 0.50 * ry)) / (0.26 * ry)) ** 2) < 1
    arr[inside & hl] = tuple(pal["light"]) + (255,)
    # ventre
    bx, by = cx, cy + 0.28 * ry
    brx = rx * (0.78 if p.get("belly") else 0.55)
    bry = ry * (0.68 if p.get("belly") else 0.55)
    belly = (((xx - bx) / brx) ** 2 + ((yy - by) / bry) ** 2) < 1
    arr[inside & belly] = tuple(pal["belly"]) + (255,)
    body = Image.fromarray(arr)
    # "yeux" de la patate : petites taches sombres sur la peau (loin du visage)
    for sxn, syn in ((-0.78, 0.30), (0.74, 0.45), (0.62, -0.55), (-0.45, 0.78)):
        px(body, cx + sxn * rx, cy + syn * ry, pal["dark"])
        px(body, cx + sxn * rx + 1, cy + syn * ry, pal["out"])
    # --- pieds (devant)
    for s in (-1, 1):
        fx_, fy_ = cx + s * rx * 0.5, GROUND + dy - 1
        ellipse(body, fx_, fy_, 3.6, 2.2, pal["dark"])
        for k in (-1, 0, 1):
            px(body, fx_ + k * 2, fy_ + 2, pal["claw"])
    layer = outline(body, pal["out"])

    # --- visage
    ex = rx * 0.42 if stage != "baby" else 5
    ey = cy - ry * 0.12
    look = p.get("look", (0, 0))
    for s in (-1, 1):
        eye(layer, cx + s * ex, ey, p.get("eyes", "open"), pal, s, look, pal["base"])
        if p.get("brow"):
            brows(layer, cx + s * ex, ey, p["brow"], pal, s)
    if p.get("cheeks", form == "favorable" or stage == "baby"):
        for s in (-1, 1):
            px(layer, cx + s * (ex + 3), ey + 5, pal["cheek"])
            px(layer, cx + s * (ex + 4), ey + 5, pal["cheek"])
    mouth(layer, cx, cy + ry * 0.45, p.get("mouth", "flat"), pal)
    # --- effets
    fxf = p.get("fx")
    if fxf:
        fxf(layer, cx, cy, rx, ry)
    final = Image.new("RGBA", (L, L), (0, 0, 0, 0))
    final.alpha_composite(shadow)
    final.alpha_composite(layer)
    return final


# ----------------------------------------------------------------------------
# Animations
# ----------------------------------------------------------------------------


def base_face(form, stage):
    """Visage 'au repos' propre à chaque forme."""
    if form == "unfavorable" and stage != "baby":
        return dict(eyes="open", brow="angry", mouth="fangs")
    if form == "favorable" and stage != "baby":
        return dict(eyes="open", mouth="smile")
    if stage == "baby":
        return dict(eyes="open", mouth="smile")
    return dict(eyes="open", mouth="flat")


def happy_mouth(form, stage):
    return "fangs" if form == "unfavorable" and stage != "baby" else "grin"


BOB = [0, 0.6, 1, 0.6]


def build_anims(stage, form):
    A = {}
    bf = base_face(form, stage)
    # idle : respiration + clignement
    seq = [0, 0.6, 1, 0.6, 0, 0]
    A["idle"] = [dict(bf, sy=1 - 0.05 * s, sx=1 + 0.03 * s, eyes=("closed" if i == 5 else bf["eyes"]))
                 for i, s in enumerate(seq)]
    # happy : petits sauts
    jumps = [0, -4, -6, -3]
    A["happy"] = [dict(dy=j, sy=0.93 if j == 0 else 1.05, sx=1.05 if j == 0 else 0.97, arms=1,
                       eyes="happy", mouth=happy_mouth(form, stage), cheeks=True,
                       fx=(lambda im, cx, cy, rx, ry, i=i: heart(im, cx + (8 if i % 2 else -9), cy - ry - 6 - i)))
                  for i, j in enumerate(jumps)]
    # sad : s'affaisse, larmes qui coulent
    A["sad"] = [dict(sy=0.92 - 0.02 * BOB[i], sx=1.04, eyes="open", look=(0, 1), brow="sad", mouth="frown",
                     cheeks=False,
                     fx=(lambda im, cx, cy, rx, ry, i=i: [tear(im, cx - rx * 0.42 - 2, cy - ry * 0.12 + 4 + i),
                                                          tear(im, cx + rx * 0.42 + 2, cy - ry * 0.12 + 4 + (i + 2) % 4)]))
                for i in range(4)]
    # hungry : AGRESSIF. Il tremble de colère, fume, montre les crocs et grogne (la créature a faim !)
    RED = (255, 96, 96)

    def rage_fx(im, cx, cy, rx, ry, i):
        steam(im, cx - rx * 0.8, cy - ry - 1, i)
        steam(im, cx + rx * 0.8, cy - ry - 1, i + 2)
        anger_mark(im, cx, cy - ry - 8 - (i % 2), i)
        drool(im, cx + 3, cy + ry * 0.45 + 3, i)
    A["hungry"] = [dict(dx=(-1, 1, -1, 1)[i], sy=0.94, sx=1.06, eyes="open", look=(0, 1), brow="angry",
                        mouth=("chomp" if i % 2 else "fangs"), cheeks=False,
                        tint=(RED, 0.30 if i % 2 else 0.0),
                        fx=(lambda im, cx, cy, rx, ry, i=i: rage_fx(im, cx, cy, rx, ry, i)))
                 for i in range(4)]
    # bite : il se jette en avant et mord (quand on le dérange alors qu'il a faim)
    A["bite"] = [dict(dx=dx_, sx=sx_, sy=sy_, eyes="open", look=(1, 0), brow="angry", mouth=m_, cheeks=False,
                      tint=(RED, 0.22), lying=False,
                      fx=(lambda im, cx, cy, rx, ry, i=i: [motion_lines(im, cx - rx - 2, cy - 2, i),
                                                            anger_mark(im, cx + rx * 0.7, cy - ry - 7, i)]))
                 for i, (dx_, sx_, sy_, m_) in enumerate([(-2, 0.90, 0.90, "fangs"), (3, 1.24, 0.98, "chomp"),
                                                          (2, 1.18, 1.0, "fangs"), (0, 1.0, 1.0, "chomp")])]
    # dirty : taches, mouches, odeur
    spots = [(-0.5, -0.2), (0.45, 0.05), (-0.2, 0.55), (0.6, -0.45)]

    def dirt(im, cx, cy, rx, ry, i):
        for sxn, syn in spots:
            ellipse(im, cx + sxn * rx, cy + syn * ry, 1.5, 1.2, (120, 84, 40))
        stink(im, cx - rx * 0.5, cy - ry - 3, i)
        stink(im, cx + rx * 0.4, cy - ry - 4, i + 2)
        ang = 2 * math.pi * i / 4
        fly(im, cx + (rx + 3) * math.cos(ang), cy - ry * 0.7 + 4 * math.sin(ang), i)
        fly(im, cx - (rx + 3) * math.cos(ang), cy - ry * 0.4 - 4 * math.sin(ang), i + 1)
    A["dirty"] = [dict(sy=0.97 - 0.02 * BOB[i], eyes="halflid", mouth="frown", cheeks=False,
                       fx=(lambda im, cx, cy, rx, ry, i=i: dirt(im, cx, cy, rx, ry, i)))
                  for i in range(4)]
    # sick : teinte maladive, yeux tourbillon, thermomètre
    A["sick"] = [dict(dx=(0, 1, 0, -1)[i], sy=0.93, tint=((190, 200, 80), 0.5), eyes="swirl", mouth="wavy",
                      cheeks=False, fx=(lambda im, cx, cy, rx, ry, i=i: [
                          thermometer(im, cx + 1, cy + ry * 0.45 + 3), sweat(im, cx + rx * 0.7, cy - ry * 0.6 + i)]))
                 for i in range(4)]
    # dying : allongée, X dans les yeux, langue
    A["dying"] = [dict(sx=1.18, sy=0.58 + 0.03 * (i % 2), tint=((150, 150, 140), 0.45), eyes="x", mouth="tongue",
                       cheeks=False, lying=True) for i in range(4)]
    # thriving : étincelles dorées, grand sourire
    spk = [(-0.9, -0.9), (0.95, -0.7), (-1.0, 0.1), (0.9, 0.3)]
    A["thriving"] = [dict(dy=(0, -3, -4, -2)[i], sy=1.02, arms=1, eyes="happy", mouth=happy_mouth(form, stage),
                          cheeks=True, fx=(lambda im, cx, cy, rx, ry, i=i: [
                              sparkle(im, cx + sxn * (rx + 4), cy + syn * ry, 2 if (i + k) % 2 else 1)
                              for k, (sxn, syn) in enumerate(spk)]))
                     for i in range(4)]
    # content (repus) : gros ventre, yeux fermés
    A["content"] = [dict(sy=1 - 0.04 * BOB[i], sx=1.06 + 0.02 * BOB[i], belly=True, eyes="closed",
                         mouth="smile", cheeks=True) for i in range(4)]
    # shiny (propre) : étincelles bleutées discrètes
    A["shiny"] = [dict(sy=1 - 0.04 * BOB[i], eyes="open", mouth=bf["mouth"] if form != "neutral" else "smile",
                       brow=None, cheeks=True,
                       fx=(lambda im, cx, cy, rx, ry, i=i: [
                           sparkle(im, cx - rx * 0.6, cy - ry * 0.55, 1 + (i % 2), (210, 240, 255)),
                           sparkle(im, cx + rx * 0.65, cy - ry * 0.2, 1 + ((i + 1) % 2), (210, 240, 255))]))
                  for i in range(4)]
    # --- réactions aux actions du joueur
    A["eat"] = [dict(sy=0.97, eyes="happy", mouth=("chomp" if i % 2 == 0 else "grin"), cheeks=True,
                     fx=(lambda im, cx, cy, rx, ry, i=i: apple(im, cx - rx * 0.2 - 8 + i * 2, cy + ry * 0.5 - 2, i)))
                for i in range(4)]
    A["clean"] = [dict(dx=(-1, 1, -1, 1)[i], eyes="closed", mouth="smile", cheeks=True,
                       fx=(lambda im, cx, cy, rx, ry, i=i: [
                           bubble(im, cx - rx * 0.7, cy - 2 - i * 3 % 9, 3), bubble(im, cx + rx * 0.6, cy - 8 + i * 2, 2),
                           bubble(im, cx + 2, cy - ry - 2 - i, 2), bubble(im, cx - rx * 0.2, cy + 4 - i * 2, 1)]))
                  for i in range(4)]
    A["play"] = [dict(dy=j, sy=0.93 if j == 0 else 1.05, sx=1.05 if j == 0 else 0.97, arms=1,
                      eyes="happy", mouth=happy_mouth(form, stage), cheeks=True,
                      fx=(lambda im, cx, cy, rx, ry, i=i: ball(im, cx + rx + 6, GROUND - 4 - (0, 8, 12, 8)[i])))
                 for i, j in enumerate([0, -3, -6, -3])]
    A["dead"] = [dict(sx=1.2, sy=0.55, tint=((120, 125, 125), 0.8), eyes="x", mouth="flat", cheeks=False, lying=True,
                      fx=(lambda im, cx, cy, rx, ry, i=i: ghost(im, cx + (1 if i % 2 else -1), cy - ry - 6 - i * 2)))
                 for i in range(4)]
    return A


FORMS = [("baby", "neutral"), ("teen", "neutral"), ("teen", "favorable"), ("teen", "unfavorable"),
         ("adult", "neutral"), ("adult", "favorable"), ("adult", "unfavorable")]


def frame_anchor(stage, p):
    """Points d'accroche des accessoires sur une frame (mêmes formules que draw_creature)."""
    rx0, ry0, _ = SIZES[stage]
    rx, ry = rx0 * p.get("sx", 1), ry0 * p.get("sy", 1)
    cx = CX + p.get("dx", 0)
    cy = GROUND - 2 - ry + p.get("dy", 0)
    ex = rx * 0.42 if stage != "baby" else 5
    return dict(cx=cx, top=cy - ry, eye=cy - ry * 0.12, eyedx=ex, neck=cy + ry * 0.90, rx=rx)


def make_creatures(verbose=True):
    root = os.path.join(ROOT, "creature")
    sheet_imgs = {}
    anchors = []
    for stage, form in FORMS:
        key = forme_key(stage, form)
        folder = os.path.join(root, key)
        os.makedirs(folder, exist_ok=True)
        anims = build_anims(stage, form)
        for name, frames in anims.items():
            for i, params in enumerate(frames):
                im = draw_creature(stage, form, params)
                im.save(os.path.join(folder, f"{name}_{i}.png"))
                a = frame_anchor(stage, params)
                anchors.append(f"{key} {name} {i} {a['cx']:.2f} {a['top']:.2f} {a['eye']:.2f} {a['eyedx']:.2f} "
                               f"{a['neck']:.2f} {a['rx']:.2f}")
                if i == 0:
                    sheet_imgs[(key, name)] = im
        if verbose:
            print("  créature", key, ":", sum(len(f) for f in anims.values()), "frames")
    with open(os.path.join(root, "anchors.txt"), "w", encoding="utf-8") as f:
        f.write("# forme animation frame centreX sommetTete yeux ecartYeux cou rayonX\n")
        f.write("\n".join(anchors) + "\n")
    return sheet_imgs


def contact_sheet(sheet_imgs, path, scale=2):
    keys = [forme_key(s, f) for s, f in FORMS]
    anims = list(build_anims("adult", "neutral").keys())
    W = L * scale
    sheet = Image.new("RGBA", (W * len(anims), W * len(keys)), (150, 205, 130, 255))
    for r, k in enumerate(keys):
        for c, a in enumerate(anims):
            im = sheet_imgs[(k, a)].resize((W, W), Image.NEAREST)
            sheet.alpha_composite(im, (c * W, r * W))
    sheet.save(path)



# ----------------------------------------------------------------------------
# Décor : la prairie (192x120 logiques -> 960x600 à l'écran)
# ----------------------------------------------------------------------------


def make_background():
    W, H = 192, 120
    rng = random.Random(2024)
    img = Image.new("RGBA", (W, H), (0, 0, 0, 255))
    d = ImageDraw.Draw(img)
    # ciel en bandes (aspect pixel-art)
    top, bot = (82, 160, 238), (176, 226, 250)
    for y in range(0, 74):
        step = int((y / 74) * 9) / 9
        d.line([(0, y), (W, y)], fill=mix(top, bot, step) + (255,))

    def cloud(cx, cy, s):
        for ox, oy, r in ((0, 0, 5 * s), (6 * s, 1 * s, 6 * s), (-6 * s, 2 * s, 4 * s), (12 * s, 3 * s, 4 * s)):
            ellipse(img, cx + ox, cy + oy + 1, r, r * 0.7, (205, 225, 245))
        for ox, oy, r in ((0, 0, 5 * s), (6 * s, 1 * s, 6 * s), (-6 * s, 2 * s, 4 * s), (12 * s, 3 * s, 4 * s)):
            ellipse(img, cx + ox, cy + oy, r, r * 0.7, (255, 255, 255))
    cloud(120, 14, 1.4)
    cloud(60, 24, 1.0)
    cloud(168, 30, 0.9)
    # collines lointaines
    for layer, (base, amp, col) in enumerate(((60, 4, (70, 150, 124)), (65, 3, (86, 176, 100)))):
        for x in range(W):
            y = base + amp * math.sin(x / 17 + layer * 2) + 2.5 * math.sin(x / 6.3 + layer)
            d.line([(x, round(y)), (x, 76)], fill=col + (255,))
    # prairie
    for y in range(72, H):
        t = (y - 72) / (H - 72)
        col = mix((112, 206, 78), (86, 178, 60), t)
        if y % 7 in (0, 1):
            col = mix(col, (130, 220, 96), 0.35)
        d.line([(0, y), (W, y)], fill=col + (255,))
    # touffes d'herbe
    for _ in range(170):
        x, y = rng.randrange(0, W), rng.randrange(75, H)
        px(img, x, y, (64, 150, 46))
        px(img, x - 1, y - 1, (64, 150, 46))
        px(img, x + 1, y - 1, (64, 150, 46))
        px(img, x, y - 1, (140, 224, 100))
    # champ de patates labouré, au fond à droite (derrière la clôture)
    d.rectangle([110, 70, 192, 88], fill=(126, 84, 48, 255))
    for y in range(72, 88, 3):
        d.line([(110, y), (192, y)], fill=(96, 62, 34, 255))
        for x in range(113 + (y % 2) * 3, 192, 6):
            px(img, x, y - 1, (90, 170, 60)); px(img, x + 1, y - 2, (120, 200, 80)); px(img, x - 1, y - 2, (120, 200, 80))
    # grange rouge à gauche
    d.rectangle([4, 46, 46, 86], fill=(176, 46, 40, 255))
    for x in range(6, 46, 4):
        d.line([(x, 47), (x, 86)], fill=(150, 34, 32, 255))
    d.polygon([(0, 48), (25, 28), (50, 48)], fill=(110, 36, 34, 255))
    d.line([(0, 48), (25, 28)], fill=(240, 236, 226, 255)); d.line([(25, 28), (50, 48)], fill=(240, 236, 226, 255))
    d.rectangle([20, 37, 30, 44], fill=(240, 236, 226, 255)); d.rectangle([22, 39, 28, 44], fill=(60, 36, 30, 255))
    d.rectangle([14, 60, 36, 86], fill=(240, 236, 226, 255)); d.rectangle([16, 62, 34, 86], fill=(150, 34, 32, 255))
    d.line([(16, 62), (34, 86)], fill=(240, 236, 226, 255)); d.line([(34, 62), (16, 86)], fill=(240, 236, 226, 255))
    # silo
    d.rectangle([50, 36, 62, 86], fill=(176, 182, 194, 255)); d.rectangle([50, 36, 52, 86], fill=(212, 218, 228, 255))
    for y in range(40, 86, 6):
        d.line([(50, y), (62, y)], fill=(140, 146, 160, 255))
    d.pieslice([49, 29, 63, 43], 180, 360, fill=(130, 136, 150, 255))
    # botte de foin
    ellipse(img, 158, 96, 10, 7, (214, 176, 70)); ellipse(img, 157, 94, 8, 5, (240, 208, 100))
    for k in range(-6, 7, 3):
        px(img, 158 + k, 94 + (k % 2), (190, 150, 50))
    # clôture à droite
    for x in range(142, 192, 11):
        d.rectangle([x, 70, x + 3, 86], fill=(150, 98, 48, 255))
        d.rectangle([x, 70, x, 86], fill=(196, 142, 80, 255))
    d.rectangle([140, 74, 192, 76], fill=(170, 116, 58, 255))
    d.rectangle([140, 81, 192, 83], fill=(170, 116, 58, 255))
    d.line([(140, 74), (192, 74)], fill=(206, 152, 90, 255))
    d.line([(140, 81), (192, 81)], fill=(206, 152, 90, 255))
    # buissons
    def bush(cx, cy, r):
        disc(img, cx, cy, r, (36, 112, 50))
        disc(img, cx - 2, cy - 2, r - 3, (58, 148, 64))
        disc(img, cx - 4, cy - 4, max(2, r - 7), (90, 190, 84))
    bush(176, 72, 8)
    bush(3, 106, 13)
    bush(14, 116, 11)
    bush(188, 108, 13)
    bush(178, 118, 10)
    # rochers
    for rx_, ry_, rw in ((58, 96, 7), (134, 101, 5)):
        ellipse(img, rx_, ry_, rw, rw * 0.6, (96, 100, 112))
        ellipse(img, rx_ - 1, ry_ - 1, rw - 1, rw * 0.5, (150, 154, 166))
        px(img, rx_ - 2, ry_ - 2, (210, 214, 224))
    # fleurs
    for _ in range(26):
        x, y = rng.randrange(30, 175), rng.randrange(80, 116)
        petal = rng.choice([(255, 255, 255), (255, 244, 120), (255, 170, 200), (255, 255, 255)])
        for dx_, dy_ in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            px(img, x + dx_, y + dy_, petal)
        px(img, x, y, (255, 200, 40))
        px(img, x, y + 2, (50, 130, 40))
    out = os.path.join(ROOT, "backgrounds")
    os.makedirs(out, exist_ok=True)
    img.convert("RGB").save(os.path.join(out, "meadow.png"))
    print("  décor meadow.png")


# ----------------------------------------------------------------------------
# Icônes 16x16 (et 24x24 pour le chifoumi)
# ----------------------------------------------------------------------------

DK = (40, 36, 60)


def icon16():
    return Image.new("RGBA", (16, 16), (0, 0, 0, 0))


def finish(im, path, color=DK):
    outline(im, color).save(path)


def make_icons():
    out = os.path.join(ROOT, "ui")
    os.makedirs(out, exist_ok=True)
    P = lambda n: os.path.join(out, n + ".png")

    # --- jauges
    im = icon16(); d = ImageDraw.Draw(im)
    for x in (3, 5, 7):
        d.line([(x, 1), (x, 6)], fill=(232, 236, 244, 255))
    d.line([(3, 6), (7, 6)], fill=(232, 236, 244, 255)); d.line([(5, 7), (5, 14)], fill=(232, 236, 244, 255))
    d.rectangle([11, 1, 12, 8], fill=(232, 236, 244, 255)); d.line([(12, 9), (12, 14)], fill=(210, 214, 226, 255))
    finish(im, P("gauge_hunger"))
    im = icon16(); d = ImageDraw.Draw(im)
    d.polygon([(8, 1), (3, 9), (13, 9)], fill=(90, 170, 255, 255)); d.ellipse([3, 6, 13, 15], fill=(90, 170, 255, 255))
    px(im, 6, 10, (210, 236, 255)); px(im, 6, 11, (210, 236, 255)); px(im, 7, 9, (210, 236, 255))
    finish(im, P("gauge_cleanliness"))

    def smiley(base=(255, 220, 60), eyes="dot", mouth="smile", extra=None):
        im = icon16(); d = ImageDraw.Draw(im)
        d.ellipse([1, 1, 14, 14], fill=base + (255,))
        px(im, 4, 3, mix(base, (255, 255, 255), 0.6)); px(im, 5, 3, mix(base, (255, 255, 255), 0.6))
        if eyes == "dot":
            for x in (5, 10):
                px(im, x, 6, DK); px(im, x, 7, DK)
        elif eyes == "x":
            for x in (4, 9):
                for k in range(3):
                    px(im, x + k, 5 + k, DK); px(im, x + 2 - k, 5 + k, DK)
        elif eyes == "swirl":
            for x in (5, 10):
                px(im, x, 6, DK); px(im, x + 1, 6, DK); px(im, x, 7, DK)
        if mouth == "smile":
            for x, y in ((4, 9), (5, 10), (6, 11), (7, 11), (8, 11), (9, 11), (10, 10), (11, 9)):
                px(im, x, y, DK)
        elif mouth == "frown":
            for x, y in ((4, 11), (5, 10), (6, 9), (7, 9), (8, 9), (9, 9), (10, 10), (11, 11)):
                px(im, x, y, DK)
        elif mouth == "flat":
            for x in range(5, 11):
                px(im, x, 10, DK)
        elif mouth == "teeth":
            for x in range(4, 12):
                px(im, x, 9, DK); px(im, x, 11, DK)
            for x in range(5, 11, 2):
                px(im, x, 10, DK)
        if extra:
            extra(im)
        return im

    finish(smiley(), P("gauge_happiness"))
    # --- états
    finish(smiley(), P("state_happy"))
    im = icon16(); d = ImageDraw.Draw(im)
    d.pieslice([1, 4, 15, 18], 180, 360, fill=(190, 120, 60, 255))
    d.ellipse([3, 1, 13, 9], fill=(255, 150, 90, 255)); d.rectangle([1, 8, 15, 9], fill=(190, 120, 60, 255))
    px(im, 6, 3, (255, 220, 180)); px(im, 7, 3, (255, 220, 180))
    finish(im, P("state_full"))
    im = icon16(); d = ImageDraw.Draw(im)
    d.polygon([(8, 5), (12, 11), (4, 11)], fill=(90, 170, 255, 255)); d.ellipse([4, 8, 12, 15], fill=(90, 170, 255, 255))
    finish(im, P("state_clean"))
    sparkle(im := Image.open(P("state_clean")).convert("RGBA"), 12, 3, 2, (255, 250, 170))
    sparkle(im, 2, 6, 1, (255, 250, 170)); im.save(P("state_clean"))
    im = icon16(); d = ImageDraw.Draw(im)
    pts = [(8 + 7.2 * math.sin(math.radians(a)), 8.5 - 7.2 * math.cos(math.radians(a))) if i % 2 == 0 else
           (8 + 3 * math.sin(math.radians(a)), 8.5 - 3 * math.cos(math.radians(a))) for i, a in enumerate(range(0, 360, 36))]
    d.polygon(pts, fill=(255, 210, 60, 255))
    finish(im, P("state_thriving"))
    im = smiley((130, 175, 255), "dot", "frown", lambda im: [tear(im, 12, 8)])
    finish(im, P("state_sad"))
    im = icon16(); d = ImageDraw.Draw(im)
    d.ellipse([1, 6, 15, 15], outline=(230, 235, 245, 255), fill=(120, 124, 140, 255))
    d.ellipse([4, 8, 12, 13], fill=(60, 62, 76, 255))
    for x in (7, 9):
        px(im, x, 3, (150, 210, 255)); px(im, x, 4, (110, 180, 250))
    finish(im, P("state_hungry"))
    im = icon16(); d = ImageDraw.Draw(im)
    d.ellipse([2, 6, 14, 15], fill=(130, 90, 46, 255)); d.ellipse([4, 4, 11, 10], fill=(130, 90, 46, 255))
    px(im, 5, 8, (96, 64, 30)); px(im, 10, 11, (96, 64, 30)); px(im, 6, 5, (170, 126, 70))
    for x, off in ((4, 0), (8, 1), (12, 0)):
        for k in range(4):
            px(im, x + (1 if (k + off) % 2 else 0), 1 + k - 1 if k else 0, (150, 180, 60))
    finish(im, P("state_dirty"))
    finish(smiley((170, 196, 80), "swirl", "flat", lambda im: [px(im, 13, 2, (230, 60, 60)), px(im, 13, 3, (240, 240, 245))]), P("state_sick"))
    im = icon16(); d = ImageDraw.Draw(im)
    d.ellipse([2, 1, 13, 10], fill=(235, 238, 244, 255)); d.rectangle([5, 9, 10, 14], fill=(235, 238, 244, 255))
    for x in (4, 8):
        d.rectangle([x, 4, x + 2, 6], fill=DK + (255,))
    px(im, 7, 8, DK); px(im, 8, 8, DK); px(im, 6, 12, DK); px(im, 8, 12, DK)
    finish(im, P("state_dying"))

    # --- boutons d'action
    im = icon16(); d = ImageDraw.Draw(im)
    d.ellipse([2, 4, 14, 15], fill=(226, 54, 54, 255)); d.ellipse([3, 3, 9, 8], fill=(226, 54, 54, 255))
    d.ellipse([7, 3, 13, 8], fill=(226, 54, 54, 255)); px(im, 5, 6, (255, 170, 170)); px(im, 5, 7, (255, 170, 170))
    px(im, 8, 2, (110, 70, 30)); px(im, 8, 1, (110, 70, 30)); d.polygon([(9, 2), (13, 0), (12, 3)], fill=(90, 190, 70, 255))
    finish(im, P("action_feed"))
    im = icon16(); d = ImageDraw.Draw(im)
    d.rounded_rectangle([1, 5, 13, 13], radius=2, fill=(244, 206, 64, 255))
    d.rectangle([1, 5, 13, 6], fill=(255, 232, 130, 255))
    for x, y in ((4, 8), (9, 10), (6, 11), (11, 8)):
        px(im, x, y, (196, 150, 30)); px(im, x + 1, y, (196, 150, 30))
    bubble(im, 12, 3, 2); bubble(im, 14, 8, 1)
    finish(im, P("action_clean"))
    im = icon16(); d = ImageDraw.Draw(im)
    d.ellipse([1, 1, 14, 14], fill=(250, 250, 250, 255))
    d.pieslice([1, 1, 14, 14], 195, 335, fill=(230, 70, 70, 255)); d.pieslice([1, 1, 14, 14], 15, 150, fill=(70, 120, 230, 255))
    d.ellipse([6, 6, 9, 9], fill=(250, 250, 250, 255)); px(im, 4, 3, (255, 255, 255))
    finish(im, P("action_play"))

    # --- divers
    im = icon16(); d = ImageDraw.Draw(im)
    for a in range(0, 360, 45):
        d.line([(7.5, 7.5), (7.5 + 7.4 * math.cos(math.radians(a)), 7.5 + 7.4 * math.sin(math.radians(a)))], fill=(255, 190, 40, 255))
    d.ellipse([3, 3, 12, 12], fill=(255, 220, 60, 255)); px(im, 5, 5, (255, 250, 190))
    im.save(P("sun"))
    heart(im := icon16(), 8, 8); finish(im, P("heart"), (110, 20, 50))

    # --- chifoumi (24x24)
    S = 24
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    d.polygon([(4, 18), (3, 10), (8, 4), (16, 3), (21, 8), (21, 16), (16, 21), (8, 21)], fill=(150, 154, 168, 255))
    d.polygon([(5, 15), (5, 10), (9, 6), (14, 5), (10, 10)], fill=(196, 200, 214, 255))
    d.polygon([(21, 13), (21, 16), (16, 21), (10, 21), (17, 17)], fill=(104, 108, 124, 255))
    px(im, 14, 14, (96, 100, 116)); px(im, 15, 14, (96, 100, 116)); px(im, 8, 17, (96, 100, 116))
    finish(im, P("rps_rock"))
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    d.polygon([(4, 2), (16, 2), (21, 7), (21, 22), (4, 22)], fill=(250, 250, 252, 255))
    d.polygon([(16, 2), (21, 7), (16, 7)], fill=(205, 210, 224, 255))
    for y in (10, 13, 16, 19):
        d.line([(7, y), (18, y)], fill=(130, 150, 200, 255))
    finish(im, P("rps_paper"))
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    d.line([(6, 2), (17, 14)], fill=(214, 220, 232, 255), width=3); d.line([(18, 2), (7, 14)], fill=(190, 196, 212, 255), width=3)
    d.ellipse([3, 14, 9, 21], outline=(226, 54, 54, 255), width=2); d.ellipse([15, 14, 21, 21], outline=(226, 54, 54, 255), width=2)
    d.line([(8, 13), (10, 15)], fill=(226, 54, 54, 255), width=2); d.line([(16, 13), (14, 15)], fill=(226, 54, 54, 255), width=2)
    px(im, 12, 9, (120, 120, 140)); px(im, 12, 8, (120, 120, 140))
    finish(im, P("rps_scissors"))

    # --- icône de la fenêtre
    src = Image.open(os.path.join(ROOT, "creature", "adult_favorable", "idle_0.png")).convert("RGBA")
    box = src.getbbox()
    crop = src.crop(box)
    side = max(crop.size) + 2
    icon = Image.new("RGBA", (side, side), (0, 0, 0, 0))
    icon.alpha_composite(crop, ((side - crop.width) // 2, (side - crop.height) // 2))
    icon.resize((64, 64), Image.NEAREST).save(P("icon"))
    print("  icônes ui/")


if __name__ == "__main__":
    imgs = make_creatures()
    make_background()
    make_icons()
    import make_assets_extra
    make_assets_extra.make_all()
    if "--sheet" in sys.argv:
        contact_sheet(imgs, "/tmp/contact.png")

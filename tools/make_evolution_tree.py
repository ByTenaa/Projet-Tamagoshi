#!/usr/bin/env python3
"""
Dessine docs/arbre_evolution.png à partir des sprites déjà générés (assets/creatures/potato/*/idle_0.png).

    python tools/make_evolution_tree.py      (après tools/make_assets.py)
"""
import os

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
ASSETS = os.path.join(HERE, "..", "assets")
OUT = os.path.join(HERE, "..", "docs", "arbre_evolution.png")

W, H = 1120, 882
BG = (253, 246, 227)
INK = (52, 40, 78)
SUB = (120, 100, 150)
GREEN, BLUE, RED = (40, 150, 70), (60, 100, 200), (190, 50, 50)
SPRITE = 3            # sprite recadré, agrandi x3


def font(name, size):
    return ImageFont.truetype(os.path.join(ASSETS, "fonts", name), size)


TITLE = font("PressStart2P-Regular.ttf", 20)
LABEL = font("VT323-Regular.ttf", 30)
SMALL = font("VT323-Regular.ttf", 23)


def sprite(key):
    im = Image.open(os.path.join(ASSETS, "creatures", "potato", key, "idle_0.png")).convert("RGBA")
    im = im.crop(im.getbbox())
    return im.resize((int(im.width * SPRITE), int(im.height * SPRITE)), Image.NEAREST)


def centered(d, x, y, text, f, color):
    d.text((x, y), text, font=f, fill=color, anchor="ma")


def node(img, d, x, base, key, label, color, sub=None):
    """Sprite posé sur la ligne 'base', nom et condition en dessous."""
    sp = sprite(key)
    img.alpha_composite(sp, (int(x - sp.width / 2), int(base - sp.height)))
    centered(d, x, base + 8, label, LABEL, color)
    if sub:
        centered(d, x, base + 40, sub, SMALL, SUB)


def main():
    img = Image.new("RGBA", (W, H), BG + (255,))
    d = ImageDraw.Draw(img)
    centered(d, W / 2, 16, "EVOLUTION DE LA PATATE", TITLE, INK)

    cx, cols = W / 2, (224, 560, 896)
    node(img, d, cx, 252, "baby", "Bébé", INK)
    centered(d, cx, 300, "1re échéance (2 min de jeu) : on examine les besoins à cet instant", SMALL, SUB)

    fork_y = 338
    for x, col in zip(cols, (GREEN, BLUE, RED)):
        d.line([(cx, fork_y), (x, 380)], fill=col, width=3)

    teens = (("teen_favorable", "Ado favorable", GREEN, "score ≥ 65"),
             ("teen_neutral", "Ado neutre", BLUE, "35 ≤ score < 65"),
             ("teen_unfavorable", "Ado défavorable", RED, "score < 35"))
    for x, (key, label, col, sub) in zip(cols, teens):
        node(img, d, x, 540, key, label, col, sub)
    centered(d, cx, 626, "2e échéance (5 min de jeu) : même règle, sur les besoins à ce moment-là", SMALL, SUB)

    adults = (("adult_favorable", "Adulte favorable", GREEN),
              ("adult_neutral", "Adulte neutre", BLUE),
              ("adult_unfavorable", "Adulte défavorable", RED))
    for x, (key, label, col) in zip(cols, adults):
        node(img, d, x, 826, key, label, col)

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    img.convert("RGB").save(OUT)
    print("  ", os.path.normpath(OUT))


if __name__ == "__main__":
    main()

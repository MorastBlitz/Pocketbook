"""Draw the app icons (grey-scale, 8-bit palette BMP) for the PocketBook desktop.
Run: python3 icons/make_icons.py  -> icons/<app>.bmp and <app>_f.bmp (focused)."""
import math, os
from PIL import Image, ImageDraw, ImageFont, ImageOps

SIZE = 160          # final size in pixels
SS = 4              # supersampling for smooth edges
S = SIZE * SS
OUT = os.path.dirname(os.path.abspath(__file__))
BLACK, GREY, LIGHT, WHITE = 0, 128, 205, 255

def font(px):
    for f in ("/System/Library/Fonts/Supplemental/Arial Bold.ttf",
              "/System/Library/Fonts/Helvetica.ttc", "/Library/Fonts/Arial Bold.ttf"):
        if os.path.exists(f):
            return ImageFont.truetype(f, px)
    return ImageFont.load_default()

def canvas():
    im = Image.new("L", (S, S), WHITE)
    return im, ImageDraw.Draw(im)

def u(v): return int(v * SS)          # design units are final pixels

def star(d, cx, cy, r, fill):
    pts = []
    for i in range(10):
        a = -math.pi / 2 + i * math.pi / 5
        rr = r if i % 2 == 0 else r * 0.45
        pts.append((cx + math.cos(a) * rr, cy + math.sin(a) * rr))
    d.polygon(pts, fill=fill, outline=BLACK, width=u(4))

def spade(d, cx, cy, s, fill=BLACK):
    r = s / 4
    d.polygon([(cx, cy - s / 2), (cx - s / 2, cy + s / 10), (cx + s / 2, cy + s / 10)], fill=fill)
    d.ellipse([cx - 2 * r, cy + s / 10 - r, cx, cy + s / 10 + r], fill=fill)
    d.ellipse([cx, cy + s / 10 - r, cx + 2 * r, cy + s / 10 + r], fill=fill)
    d.polygon([(cx, cy), (cx - s / 5, cy + s / 2), (cx + s / 5, cy + s / 2)], fill=fill)

def heart(d, cx, cy, s, fill=WHITE):
    r = s / 4
    d.ellipse([cx - 2 * r, cy - s / 8 - r, cx, cy - s / 8 + r], fill=BLACK)
    d.ellipse([cx, cy - s / 8 - r, cx + 2 * r, cy - s / 8 + r], fill=BLACK)
    d.polygon([(cx - s / 2 + 2, cy - s / 16), (cx + s / 2 - 2, cy - s / 16), (cx, cy + s / 2)], fill=BLACK)
    if fill != BLACK:
        k = 0.62; r2 = r * k
        d.ellipse([cx - 2 * r2 - u(3), cy - s / 8 - r2, cx - u(3), cy - s / 8 + r2], fill=fill)
        d.ellipse([cx + u(3), cy - s / 8 - r2, cx + 2 * r2 + u(3), cy - s / 8 + r2], fill=fill)
        d.polygon([(cx - s * 0.32, cy - s / 16), (cx + s * 0.32, cy - s / 16), (cx, cy + s * 0.34)], fill=fill)

def card(d, x, y, w, h, angle_dummy=None):
    d.rounded_rectangle([x, y, x + w, y + h], radius=u(10), fill=WHITE, outline=BLACK, width=u(5))

def icon_solitaire():
    im, d = canvas()
    # back card, rotated look via offset
    back = Image.new("L", (u(78), u(110)), WHITE)
    bd = ImageDraw.Draw(back)
    bd.rounded_rectangle([0, 0, u(78) - 1, u(110) - 1], radius=u(10), fill=GREY, outline=BLACK, width=u(5))
    for i in range(-110, 80, 12):
        bd.line([(u(i), u(110)), (u(i + 110), 0)], fill=LIGHT, width=u(3))
    bd.rounded_rectangle([0, 0, u(78) - 1, u(110) - 1], radius=u(10), outline=BLACK, width=u(5))
    back = back.rotate(14, expand=True, fillcolor=WHITE)
    mask = back.point(lambda p: 255 if p < 250 else 0)
    im.paste(back, (u(14), u(20)), mask)
    card(d, u(58), u(30), u(80), u(112))
    f = font(u(30))
    d.text((u(66), u(34)), "A", font=f, fill=BLACK)
    spade(d, u(98), u(96), u(48))
    return im

def icon_juwelen():
    im, d = canvas()
    d.rounded_rectangle([u(8), u(8), u(152), u(152)], radius=u(18), fill=WHITE, outline=BLACK, width=u(5))
    c = [(u(48), u(48)), (u(112), u(48)), (u(48), u(112)), (u(112), u(112))]
    r = u(24)
    x, y = c[0]; d.ellipse([x - r, y - r, x + r, y + r], fill=BLACK)
    d.ellipse([x - r * 0.6, y - r * 0.6, x - r * 0.1, y - r * 0.1], fill=GREY)
    x, y = c[1]; d.polygon([(x, y - r), (x + r, y), (x, y + r), (x - r, y)], fill=GREY, outline=BLACK, width=u(5))
    x, y = c[2]; d.polygon([(x, y - r), (x + r, y + r * 0.8), (x - r, y + r * 0.8)], fill=LIGHT, outline=BLACK, width=u(6))
    x, y = c[3]; star(d, x, y + u(2), r * 1.1, WHITE)
    return im

def icon_mahjong():
    im, d = canvas()
    def tile(x, y, w, h, dots):
        d.rounded_rectangle([x + u(9), y + u(9), x + w + u(9), y + h + u(9)], radius=u(10), fill=GREY, outline=BLACK, width=u(4))
        d.rounded_rectangle([x, y, x + w, y + h], radius=u(10), fill=WHITE, outline=BLACK, width=u(5))
        return x, y
    tile(u(18), u(14), u(70), u(94), 0)
    x, y = tile(u(62), u(46), u(74), u(100), 0)
    # five dots on the front tile
    for (dx, dy) in [(0.28, 0.24), (0.72, 0.24), (0.5, 0.5), (0.28, 0.76), (0.72, 0.76)]:
        cx, cy, r = x + dx * u(74), y + dy * u(100), u(12)
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=BLACK)
        d.ellipse([cx - r * 0.55, cy - r * 0.55, cx + r * 0.55, cy + r * 0.55], fill=WHITE)
    # a bamboo stick on the back tile
    d.rounded_rectangle([u(40), u(26), u(54), u(58)], radius=u(7), fill=GREY, outline=BLACK, width=u(3))
    return im

def icon_denksport():
    im, d = canvas()
    # light bulb
    cx, cy, r = u(80), u(66), u(46)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=WHITE, outline=BLACK, width=u(7))
    d.rectangle([cx - u(22), cy + r - u(6), cx + u(22), cy + r + u(14)], fill=WHITE, outline=BLACK, width=u(6))
    d.rectangle([cx - u(22), cy + r + u(14), cx + u(22), cy + r + u(30)], fill=GREY, outline=BLACK, width=u(6))
    d.rectangle([cx - u(12), cy + r + u(30), cx + u(12), cy + r + u(40)], fill=BLACK)
    f = font(u(54))
    d.text((cx, cy + u(2)), "?", font=f, fill=BLACK, anchor="mm")
    for a in (-150, -110, -70, -30):
        rad = math.radians(a)
        d.line([(cx + math.cos(rad) * (r + u(10)), cy + math.sin(rad) * (r + u(10))),
                (cx + math.cos(rad) * (r + u(24)), cy + math.sin(rad) * (r + u(24)))], fill=BLACK, width=u(6))
    return im


def icon_muehle():
    im, d = canvas()
    o, step = u(16), u(21)
    for k in range(3):
        a = o + k * step; b = u(144) - k * step
        d.rectangle([a, a, b, b], outline=BLACK, width=u(5))
    m = u(80)
    d.line([(m, o), (m, o + 2 * step)], fill=BLACK, width=u(5))
    d.line([(m, u(144) - 2 * step), (m, u(144))], fill=BLACK, width=u(5))
    d.line([(o, m), (o + 2 * step, m)], fill=BLACK, width=u(5))
    d.line([(u(144) - 2 * step, m), (u(144), m)], fill=BLACK, width=u(5))
    def stone(x, y, white):
        r = u(15)
        d.ellipse([x - r, y - r, x + r, y + r], fill=WHITE if white else BLACK, outline=BLACK, width=u(5))
    stone(o, o, False); stone(m, o, False); stone(u(144), o, False)
    stone(o + step, u(144) - step, True); stone(m, u(144) - step, True); stone(u(144) - step, u(144) - step, True)
    return im

def icon_blackjack():
    im, d = canvas()
    card(d, u(16), u(28), u(80), u(112))
    f = font(u(30))
    d.text((u(24), u(32)), "A", font=f, fill=BLACK)
    spade(d, u(56), u(96), u(44))
    card(d, u(64), u(18), u(80), u(112))
    d.text((u(72), u(22)), "K", font=f, fill=BLACK)
    heart(d, u(104), u(84), u(44))
    fs = font(u(26))
    d.rounded_rectangle([u(40), u(124), u(120), u(156)], radius=u(10), fill=BLACK)
    d.text((u(80), u(140)), "21", font=fs, fill=WHITE, anchor="mm")
    return im

def icon_sudoku():
    im, d = canvas()
    a, b = u(14), u(146)
    c = (b - a) / 3
    d.rectangle([a, a, b, b], fill=WHITE, outline=BLACK, width=u(6))
    for k in range(1, 3):
        d.line([(a + k * c, a), (a + k * c, b)], fill=BLACK, width=u(5))
        d.line([(a, a + k * c), (b, a + k * c)], fill=BLACK, width=u(5))
    f = font(u(30))
    for (cx, cy, t) in [(0, 0, "5"), (1, 1, "3"), (2, 0, "7"), (0, 2, "1"), (2, 2, "9"), (1, 0, "8"), (2, 1, "4")]:
        x = a + cx * c + c / 2; y = a + cy * c + c / 2
        d.text((x, y), t, font=f, fill=BLACK, anchor="mm")
    return im

def icon_landpartie():
    im, d = canvas()
    R = u(30)
    def hexpts(cx, cy):
        return [(cx + R * math.cos(math.radians(60 * k - 30)), cy + R * math.sin(math.radians(60 * k - 30))) for k in range(6)]
    centers = [(u(80), u(80))] + [(u(80) + R * math.sqrt(3) * math.cos(math.radians(60 * k)),
                                  u(80) + R * math.sqrt(3) * math.sin(math.radians(60 * k))) for k in range(6)]
    fills = [WHITE, 140, 212, 240, 140, 212, WHITE]
    for (cx, cy), fl in zip(centers, fills):
        d.polygon(hexpts(cx, cy), fill=fl, outline=BLACK, width=u(4))
    # trees on the dark tiles, a house, a river through the middle
    for (cx, cy), fl in zip(centers, fills):
        if fl == 140:
            for dx in (-9, 9):
                x, y = cx + u(dx), cy
                d.polygon([(x, y - u(11)), (x + u(8), y + u(7)), (x - u(8), y + u(7))], fill=BLACK)
        if fl == 240:
            d.rectangle([cx - u(8), cy - u(2), cx + u(8), cy + u(10)], fill=WHITE, outline=BLACK, width=u(3))
            d.polygon([(cx - u(11), cy - u(2)), (cx + u(11), cy - u(2)), (cx, cy - u(13))], fill=80)
    x0, y0 = centers[3]; x1, y1 = centers[0]
    d.line([(x0 - R, y0), (x1, y1)], fill=BLACK, width=u(13))
    d.line([(x0 - R, y0), (x1, y1)], fill=150, width=u(7))
    return im

# ---- PaperGames-style puzzle collection ---------------------------
def frame(d): d.rounded_rectangle([u(8), u(8), u(152), u(152)], radius=u(18), fill=WHITE, outline=BLACK, width=u(5))

def art(im, name, x, y, s, fill=BLACK):
    """paste a game-icons mask (stored in <dir>/art_data.c) onto the icon"""
    src = open(os.path.join(OUT, "..", "kartenduell", "art_data.c")).read()
    block = src.split(": %s */\n" % name)[1].split("},")[0]
    vals = [int(v) for v in block.replace("\n", "").split(",") if v]
    a = []
    for v in vals: a += [(v & 15) * 17, (v >> 4) * 17]
    m = Image.new("L", (160, 160)); m.putdata(a)
    m = m.resize((u(s), u(s)), Image.LANCZOS)
    im.paste(Image.new("L", m.size, fill), (u(x), u(y)), m)

def poly(d, pts, fill, w=4): d.polygon([(u(x), u(y)) for x, y in pts], fill=fill, outline=BLACK, width=u(w))

def icon_gleitpfeile():
    im, d = canvas(); frame(d)
    def line(p): d.line([(u(x), u(y)) for x, y in p], fill=BLACK, width=u(12), joint="curve")
    line([(34, 126), (34, 52)]); poly(d, [(34, 22), (52, 52), (16, 52)], BLACK)
    line([(64, 126), (64, 88), (108, 88)]); poly(d, [(138, 88), (108, 70), (108, 106)], BLACK)
    line([(130, 128), (92, 128)]); poly(d, [(70, 128), (96, 112), (96, 144)], BLACK)
    line([(66, 40), (122, 40)]); poly(d, [(146, 40), (120, 24), (120, 56)], BLACK)
    return im

def icon_formsortierer():
    im, d = canvas()
    for x in (14, 62, 110):
        d.rounded_rectangle([u(x), u(14), u(x + 36), u(148)], radius=u(18), fill=WHITE, outline=BLACK, width=u(5))
    for x, y in ((32, 126), (32, 96)): d.ellipse([u(x - 12), u(y - 12), u(x + 12), u(y + 12)], fill=BLACK)
    for y in (126, 96, 66): poly(d, [(80, y - 13), (93, y + 11), (67, y + 11)], GREY)
    d.rectangle([u(117), u(115), u(139), u(137)], fill=WHITE, outline=BLACK, width=u(5))
    return im

def icon_flotte():
    im, d = canvas(); frame(d)
    poly(d, [(22, 98), (140, 98), (122, 122), (40, 122)], BLACK)
    d.rectangle([u(56), u(74), u(104), u(98)], fill=GREY, outline=BLACK, width=u(4))
    d.rectangle([u(72), u(50), u(90), u(74)], fill=WHITE, outline=BLACK, width=u(4))
    d.line([(u(81), u(50)), (u(81), u(24))], fill=BLACK, width=u(5))
    poly(d, [(81, 24), (108, 34), (81, 44)], BLACK)
    for y in (134,):
        d.line([(u(x), u(y + (6 if i % 2 else -2))) for i, x in enumerate(range(20, 150, 16))], fill=BLACK, width=u(5))
    return im

def icon_suchbild():
    im, d = canvas()
    for x in (10, 84):
        d.rectangle([u(x), u(14), u(x + 66), u(104)], fill=WHITE, outline=BLACK, width=u(5))
        poly(d, [(x + 14, 62), (x + 33, 40), (x + 52, 62)], BLACK)
        d.rectangle([u(x + 20), u(62), u(x + 46), u(86)], fill=GREY, outline=BLACK, width=u(4))
    d.ellipse([u(24), u(22), u(40), u(38)], fill=BLACK)
    d.ellipse([u(62), u(66), u(124), u(128)], fill=WHITE, outline=BLACK, width=u(9))
    d.line([(u(116), u(120)), (u(146), u(150))], fill=BLACK, width=u(16))
    f = font(u(38)); d.text((u(93), u(96)), "?", font=f, fill=BLACK, anchor="mm")
    return im

def icon_kartenduell():
    im, d = canvas()
    card(d, u(12), u(30), u(80), u(112))
    d.rectangle([u(20), u(40), u(84), u(104)], fill=40)
    art(im, "dragon-head", 22, 42, 60, WHITE)
    card(d, u(66), u(14), u(82), u(118))
    art(im, "wolf-head", 74, 28, 66)
    d.ellipse([u(60), u(8), u(92), u(40)], fill=BLACK)
    d.text((u(76), u(24)), "3", font=font(u(24)), fill=WHITE, anchor="mm")
    return im

def icon_kisten():
    im, d = canvas()
    def crate(x, y, s, fl):
        d.rounded_rectangle([u(x), u(y), u(x + s), u(y + s)], radius=u(7), fill=fl, outline=BLACK, width=u(6))
        d.line([(u(x + 8), u(y + 8)), (u(x + s - 8), u(y + s - 8))], fill=BLACK, width=u(6))
        d.line([(u(x + s - 8), u(y + 8)), (u(x + 8), u(y + s - 8))], fill=BLACK, width=u(6))
    crate(14, 80, 66, LIGHT); crate(82, 80, 66, WHITE); crate(48, 14, 66, GREY)
    return im

def icon_minen():
    im, d = canvas(); frame(d)
    c, r = 80, 34
    for a in range(0, 360, 45):
        t = math.radians(a)
        d.line([(u(c), u(c)), (u(c + math.cos(t) * 54), u(c + math.sin(t) * 54))], fill=BLACK, width=u(9))
    d.ellipse([u(c - r), u(c - r), u(c + r), u(c + r)], fill=BLACK)
    d.ellipse([u(c - 18), u(c - 18), u(c - 4), u(c - 4)], fill=WHITE)
    return im

def icon_muster():
    im, d = canvas(); frame(d)
    def circ(x, y): d.ellipse([u(x - 18), u(y - 18), u(x + 18), u(y + 18)], fill=BLACK)
    def sq(x, y): d.rectangle([u(x - 17), u(y - 17), u(x + 17), u(y + 17)], fill=WHITE, outline=BLACK, width=u(6))
    circ(48, 50); sq(112, 50); circ(48, 110)
    d.rounded_rectangle([u(88), u(86), u(136), u(134)], radius=u(8), fill=LIGHT, outline=BLACK, width=u(4))
    d.text((u(112), u(111)), "?", font=font(u(34)), fill=BLACK, anchor="mm")
    return im

def icon_ringe():
    im, d = canvas(); frame(d)
    for x, y, a in ((56, 66, 300), (104, 66, 40), (80, 102, 140)):
        d.arc([u(x - 38), u(y - 38), u(x + 38), u(y + 38)], a + 25, a + 335, fill=BLACK, width=u(11))
    return im

def icon_schiebepuzzle():
    im, d = canvas(); frame(d)
    f = font(u(30))
    for i, t in enumerate(["1", "2", "3", "4", "5", "6", "7", "8"]):
        x, y = 18 + (i % 3) * 43, 18 + (i // 3) * 43
        d.rounded_rectangle([u(x), u(y), u(x + 38), u(y + 38)], radius=u(7), fill=WHITE, outline=BLACK, width=u(4))
        d.text((u(x + 19), u(y + 19)), t, font=f, fill=BLACK, anchor="mm")
    return im

def icon_tangram():
    im, d = canvas()
    def p(pts, fl): poly(d, [(16 + x * 32, 16 + y * 32) for x, y in pts], fl)
    p([(0, 0), (4, 0), (2, 2)], 50); p([(0, 0), (2, 2), (0, 4)], 110); p([(4, 4), (2, 4), (4, 2)], 160)
    p([(4, 0), (4, 2), (3, 1)], 80); p([(3, 1), (4, 2), (3, 3), (2, 2)], 200); p([(2, 2), (3, 3), (1, 3)], 140)
    p([(0, 4), (2, 4), (3, 3), (1, 3)], WHITE)
    return im

def icon_zahlenschloss():
    im, d = canvas()
    d.arc([u(40), u(10), u(120), u(100)], 180, 360, fill=BLACK, width=u(13))
    d.line([(u(46), u(54)), (u(46), u(76))], fill=BLACK, width=u(13))
    d.line([(u(114), u(54)), (u(114), u(76))], fill=BLACK, width=u(13))
    d.rounded_rectangle([u(18), u(68), u(142), u(150)], radius=u(14), fill=BLACK)
    for i, t in enumerate("407"):
        x = 30 + i * 36
        d.rounded_rectangle([u(x), u(88), u(x + 28), u(130)], radius=u(5), fill=WHITE)
        d.text((u(x + 14), u(109)), t, font=font(u(30)), fill=BLACK, anchor="mm")
    return im

def icon_makedonisch():
    im, d = canvas()
    frame(d)
    d.text((u(80), u(70)), "\u0410\u0431", font=font(u(78)), fill=BLACK, anchor="mm")
    d.rounded_rectangle([u(26), u(112), u(134), u(124)], radius=u(6), fill=BLACK)
    for i in range(3):
        star(d, u(0) + 0, 0, 0, WHITE) if False else None
    d.text((u(80), u(140)), "\u0413\u0440", font=font(u(20)), fill=BLACK, anchor="mm") if False else None
    for i, x in enumerate((52, 80, 108)):
        d.ellipse([u(x - 7), u(130), u(x + 7), u(144)], fill=BLACK if i < 2 else WHITE, outline=BLACK, width=u(3))
    return im

def save(name, im):
    small = im.resize((SIZE, SIZE), Image.LANCZOS)
    pal = []
    for i in range(256): pal += [i, i, i]
    def to_bmp(img, path):
        p = img.convert("P", palette=Image.ADAPTIVE, colors=256) if False else img.point(lambda v: v).convert("P")
        p.putpalette(pal)
        p.save(path, "BMP")
    to_bmp(small, os.path.join(OUT, name + ".bmp"))
    # focused: inverted, so the selected icon stands out on the desktop
    to_bmp(ImageOps.invert(small), os.path.join(OUT, name + "_f.bmp"))
    small.save(os.path.join(OUT, name + "_preview.png"))

for name, fn in (("solitaer", icon_solitaire), ("juwelen", icon_juwelen),
                 ("mahjong", icon_mahjong), ("denksport", icon_denksport),
                 ("muehle", icon_muehle), ("blackjack", icon_blackjack),
                 ("sudoku", icon_sudoku), ("landpartie", icon_landpartie),
                 ("gleitpfeile", icon_gleitpfeile), ("formsortierer", icon_formsortierer),
                 ("flotte", icon_flotte), ("suchbild", icon_suchbild), ("kartenduell", icon_kartenduell),
                 ("kisten", icon_kisten), ("minen", icon_minen), ("muster", icon_muster),
                 ("ringe", icon_ringe), ("schiebepuzzle", icon_schiebepuzzle), ("tangram", icon_tangram),
                 ("zahlenschloss", icon_zahlenschloss), ("makedonisch", icon_makedonisch)):
    save(name, fn())
print("ok")

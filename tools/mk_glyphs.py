"""Skeleton strokes for the 31 letters of the Macedonian alphabet (upper and lower case).
Coordinates: x 0..100 (left to right), y 0..100 (top to bottom). Used for tracing guides,
stroke order hints and the handwriting recognizer.
Run directly to write a preview PNG: python3 tools/mk_glyphs.py"""
import math

ALPHABET = "АБВГДЃЕЖЗЅИЈКЛЉМНЊОПРСТЌУФХЦЧЏШ".replace("Џ", "Џ")
ORDER = list("АБВГДЃЕЖЗЅИЈКЛЉМНЊОПРСТЌУФХЦЧЏШ")
# the source above contains the real Џ (U+040F); keep ORDER authoritative
ORDER = [chr(c) for c in (0x410,0x411,0x412,0x413,0x414,0x403,0x415,0x416,0x417,0x405,0x418,0x408,
                          0x41A,0x41B,0x409,0x41C,0x41D,0x40A,0x41E,0x41F,0x420,0x421,0x422,0x40C,
                          0x423,0x424,0x425,0x426,0x427,0x40F,0x428)]

def arc(cx, cy, rx, ry, a0, a1, n=None):
    """points on an ellipse arc, angles in degrees (0 = right, 90 = down)"""
    n = n or max(4, int(abs(a1 - a0) / 22))
    return [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
             cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]

def oval(cx, cy, rx, ry, a0=-90):
    return arc(cx, cy, rx, ry, a0, a0 + 360, 16)

def join(*parts):
    out = []
    for p in parts:
        out.extend(p)
    return out

def bowl(x, y0, y1, w, r=None):
    """a 'D'-like bowl from stem point (x,y0) to (x,y1) bulging right by w"""
    r = r or (y1 - y0) / 2
    return [(x, y0), (x + w - r * 0.6, y0)] + arc(x + w - r * 0.6, y0 + r, r * 0.6 + 0.0, r, -90, 90, 6) [1:-1] + [(x + w - r * 0.6, y1), (x, y1)]

# ---------------- upper case ---------------------------------------------------
UP = {}
UP["А"] = [[(10,100),(50,0),(90,100)], [(27,64),(73,64)]]
UP["Б"] = [[(80,0),(20,0),(20,100)], [(20,48),(55,48),(76,58),(82,76),(74,92),(55,100),(20,100)]]
UP["В"] = [[(20,0),(20,100)],
           [(20,0),(58,0),(76,10),(78,25),(70,40),(55,48),(20,48)],
           [(20,48),(62,48),(80,58),(85,75),(78,92),(62,100),(20,100)]]
UP["Г"] = [[(78,0),(20,0),(20,100)]]
UP["Д"] = [[(32,10),(78,10)], [(42,10),(22,85)], [(68,10),(78,85)], [(8,85),(92,85)], [(8,85),(8,100)], [(92,85),(92,100)]]
UP["Ѓ"] = [[(78,24),(20,24),(20,100)], [(42,14),(62,0)]]
UP["Е"] = [[(80,0),(20,0),(20,100),(80,100)], [(20,50),(66,50)]]
UP["Ж"] = [[(50,0),(50,100)], [(8,0),(50,50),(8,100)], [(92,0),(50,50),(92,100)]]
UP["З"] = [[(22,14),(40,2),(62,2),(78,14),(78,32),(62,46),(40,48)],
           [(40,48),(66,52),(82,66),(82,84),(66,98),(40,100),(20,90)]]
UP["Ѕ"] = [[(80,16),(62,2),(36,2),(18,14),(20,32),(48,48),(78,64),(82,84),(64,98),(38,98),(18,84)]]
UP["И"] = [[(20,0),(20,100),(80,0),(80,100)]]
UP["Ј"] = [[(70,0),(70,76),(62,94),(44,100),(24,92)]]
UP["К"] = [[(20,0),(20,100)], [(78,0),(20,56)], [(40,40),(80,100)]]
UP["Л"] = [[(40,0),(86,0),(86,100)], [(40,0),(36,62),(22,94),(10,100)]]
UP["Љ"] = [[(8,100),(20,92),(26,50),(30,0),(46,0),(46,100)],
           [(46,48),(66,48),(84,58),(90,76),(82,92),(66,100),(46,100)]]
UP["М"] = [[(10,100),(10,0),(50,62),(90,0),(90,100)]]
UP["Н"] = [[(20,0),(20,100)], [(80,0),(80,100)], [(20,50),(80,50)]]
UP["Њ"] = [[(8,0),(8,100)], [(8,50),(44,50)], [(44,0),(44,100)],
           [(44,48),(66,48),(84,58),(90,76),(82,92),(66,100),(44,100)]]
UP["О"] = [oval(50, 50, 40, 50)]
UP["П"] = [[(20,100),(20,0),(80,0),(80,100)]]
UP["Р"] = [[(20,100),(20,0),(60,0),(78,12),(80,28),(70,42),(54,50),(20,50)]]
UP["С"] = [arc(56, 50, 38, 50, -50, -310, 14)]
UP["Т"] = [[(8,0),(92,0)], [(50,0),(50,100)]]
UP["Ќ"] = [[(20,24),(20,100)], [(78,24),(20,70)], [(40,56),(80,100)], [(42,14),(62,0)]]
UP["У"] = [[(10,0),(50,74)], [(90,0),(24,100)]]
UP["Ф"] = [[(50,0),(50,100)], oval(50, 48, 40, 30, -90)]
UP["Х"] = [[(10,0),(90,100)], [(90,0),(10,100)]]
UP["Ц"] = [[(16,0),(16,86),(82,86)], [(82,0),(82,100)]]
UP["Ч"] = [[(20,0),(20,44),(38,58),(80,58)], [(80,0),(80,100)]]
UP["Џ"] = [[(14,0),(14,80),(86,80),(86,0)], [(50,80),(50,100)]]
UP["Ш"] = [[(10,0),(10,100),(90,100),(90,0)], [(50,0),(50,100)]]

def scale(strokes, y0=36, y1=100, x0=None, x1=None):
    """fit the stroke set into the x-height band"""
    xs = [p[0] for s in strokes for p in s]
    ys = [p[1] for s in strokes for p in s]
    ax0, ax1, ay0, ay1 = min(xs), max(xs), min(ys), max(ys)
    sy = (y1 - y0) / max(1, ay1 - ay0)
    return [[(x, y0 + (y - ay0) * sy) for x, y in s] for s in strokes]

def accent(strokes, base):
    return base + [[(42, 6), (60, -8 + 8)]]

LOW = {}
for ch in "ВГДЖЗЅИКЛЉМНЊОПСТХЦЧЏШ":
    LOW[ch] = scale(UP[ch])
LOW["А"] = [oval(40, 66, 28, 32, 0), [(68,34),(68,100)]]
LOW["Б"] = [[(80,0),(52,4),(30,26),(18,62)], oval(46, 70, 28, 30, 180)]
LOW["Е"] = [[(18,68),(82,68),(80,54),(66,40),(46,34),(26,42),(14,62),(16,82),(30,96),(52,100),(74,94),(84,84)]]
LOW["Ѓ"] = [[(74,50),(22,50),(22,100)], [(42,24),(62,8)]]
LOW["Ќ"] = [[(22,50),(22,100)], [(74,50),(22,78)], [(40,68),(76,100)], [(42,24),(62,8)]]
LOW["Ј"] = [[(54,38),(54,86),(48,98),(32,100),(20,96)], [(54,14),(54,20)]]
LOW["Р"] = [[(24,36),(24,100)], [(24,40),(52,34),(74,44),(76,62),(60,76),(24,72)]]
LOW["У"] = [[(12,36),(48,84)], [(88,36),(34,100)]]
LOW["Ф"] = [[(50,0),(50,100)], oval(50, 54, 36, 24, -90)]
LOW["Ж"] = scale(UP["Ж"])
LOW["Д"] = scale(UP["Д"])
assert set(UP) == set(ORDER) and set(LOW) == set(ORDER), (set(ORDER) - set(UP), set(ORDER) - set(LOW))

def glyph_bytes(strokes):
    out = [len(strokes)]
    for s in strokes:
        out.append(len(s))
        for x, y in s:
            out.append(max(0, min(255, int(round(x + 20)))))   # +20 offset so accents may go negative
            out.append(max(0, min(255, int(round(y + 20)))))
    return out

def c_arrays():
    lines = ["/* generated by tools/mk_glyphs.py - do not edit */", '#include "glyphs.h"', ""]
    names = []
    for i, ch in enumerate(ORDER):
        for k, d in enumerate((UP, LOW)):
            lines.append("static const unsigned char g%d_%d[] = { %s };" % (i, k, ", ".join(map(str, glyph_bytes(d[ch])))))
    lines.append("const unsigned char *const mk_glyph[MK_NLET][2] = {")
    for i in range(len(ORDER)):
        lines.append("    { g%d_0, g%d_1 }," % (i, i))
    lines.append("};")
    return "\n".join(lines) + "\n"

if __name__ == "__main__":
    from PIL import Image, ImageDraw, ImageFont
    cell = 150
    cols = 8
    rows = (len(ORDER) * 2 + cols - 1) // cols
    im = Image.new("L", (cols * cell, rows * cell), 255)
    d = ImageDraw.Draw(im)
    f = ImageFont.truetype("/System/Library/Fonts/Supplemental/Arial.ttf", 18)
    n = 0
    for ch in ORDER:
        for k, g in enumerate((UP, LOW)):
            ox, oy = (n % cols) * cell + 25, (n // cols) * cell + 25
            d.rectangle([ox - 5, oy - 5, ox + 105, oy + 105], outline=200)
            for s in g[ch]:
                pts = [(ox + x, oy + y) for x, y in s]
                d.line(pts, fill=0, width=4, joint="curve")
                d.ellipse([pts[0][0] - 5, pts[0][1] - 5, pts[0][0] + 5, pts[0][1] + 5], fill=0)
            d.text((ox - 18, oy - 20), ch if k == 0 else ch.lower(), fill=120, font=f)
            n += 1
    im.save("/private/tmp/claude-501/-Volumes-home--Coding-Pocketbook-Verse-Pro/d42ede70-634a-4927-b2ce-59a5cb23d0eb/scratchpad/glyphs_preview.png")
    print("ok")

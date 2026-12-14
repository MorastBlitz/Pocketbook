"""Build makedonisch/data.c and makedonisch/glyphs.c from makedonisch/data/*.txt.

Format of the course files (UTF-8):
  @ id | A1 | German title | Македонски наслов [| alpha]
  L: letters taught in an alphabet unit (upper case, no spaces)
  N: one line of the grammar / culture note (German); lines are joined with newlines
  W: македонски | Deutsch            (vocabulary)
  S: Македонска реченица. | Deutscher Satz.
  G: Реченица со ___ празно место. | точен | погрешен1 | погрешен2 | Deutsche Übersetzung
Usage: python3 -I tools/make_mk.py
"""
import glob, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mk_glyphs

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "makedonisch")
LEVELS = ["A1", "A2", "B1", "B2"]
LEVEL_TITLES = ["Anfänger", "Grundlagen", "Selbständige Anwendung", "Fortgeschritten"]

# letter: (upper, lower, transliteration, German pronunciation hint, example word, German)
LETTERS = [
    ("А", "а", "a", "wie a in »Mama«", "мајка", "Mutter"),
    ("Б", "б", "b", "wie b in »Bett«", "брат", "Bruder"),
    ("В", "в", "v", "wie w in »Wasser«", "вода", "Wasser"),
    ("Г", "г", "g", "wie g in »Gast«", "град", "Stadt"),
    ("Д", "д", "d", "wie d in »Dach«", "дом", "Haus"),
    ("Ѓ", "ѓ", "gj", "weiches g, ähnlich »gj« (Gjorgji)", "ѓубре", "Müll"),
    ("Е", "е", "e", "wie e in »Bett«", "ена", "Frau (kurz: е)"),
    ("Ж", "ж", "ž", "stimmhaftes sch wie in »Garage«", "жена", "Frau"),
    ("З", "з", "z", "stimmhaftes s wie in »Sonne«", "зима", "Winter"),
    ("Ѕ", "ѕ", "dz", "stimmhaftes ds (d + z)", "ѕвезда", "Stern"),
    ("И", "и", "i", "wie i in »Kind«", "игра", "Spiel"),
    ("Ј", "ј", "j", "wie j in »Jahr«", "јас", "ich"),
    ("К", "к", "k", "wie k in »Katze«", "кафе", "Kaffee"),
    ("Л", "л", "l", "wie l in »Lampe«", "лето", "Sommer"),
    ("Љ", "љ", "lj", "weiches l wie in »Familie« (lj)", "љубов", "Liebe"),
    ("М", "м", "m", "wie m in »Mama«", "мама", "Mama"),
    ("Н", "н", "n", "wie n in »Nase«", "нос", "Nase"),
    ("Њ", "њ", "nj", "weiches n wie in »Cognac« (nj)", "њива", "Feld"),
    ("О", "о", "o", "wie o in »Dorf« (kurz)", "око", "Auge"),
    ("П", "п", "p", "wie p in »Post«", "пат", "Weg"),
    ("Р", "р", "r", "gerolltes Zungenspitzen-r", "рака", "Hand"),
    ("С", "с", "s", "stimmloses s wie in »Haus«", "сок", "Saft"),
    ("Т", "т", "t", "wie t in »Tag«", "тато", "Papa"),
    ("Ќ", "ќ", "kj", "weiches k, ähnlich »tj« (Tjura)", "ќерка", "Tochter"),
    ("У", "у", "u", "wie u in »Mutter«", "улица", "Straße"),
    ("Ф", "ф", "f", "wie f in »Fisch«", "филм", "Film"),
    ("Х", "х", "h", "wie ch in »Bach«", "хлеб", "Brot (Dialekt)"),
    ("Ц", "ц", "c", "wie z in »Zahn«", "цена", "Preis"),
    ("Ч", "ч", "č", "wie tsch in »Matsch«", "чај", "Tee"),
    ("Џ", "џ", "dž", "wie dsch in »Dschungel«", "џеб", "Tasche"),
    ("Ш", "ш", "š", "wie sch in »Schule«", "шума", "Wald"),
]
assert [l[0] for l in LETTERS] == mk_glyphs.ORDER, "letter order differs from glyph order"
TR = {l[1]: l[2] for l in LETTERS}
TR.update({l[0]: l[2] for l in LETTERS})
LOWER = set(l[1] for l in LETTERS)
UPPER = set(l[0] for l in LETTERS)
TR["ѝ"] = "i"

def translit(s):
    out = []
    for i, ch in enumerate(s):
        if ch in TR:
            t = TR[ch]
            if ch in UPPER and t:
                t = t[0].upper() + t[1:]
            out.append(t)
        else:
            out.append(ch)
    return "".join(out)


# ---- Strumica dialect (approximation) -----------------------------------
# Only features documented for the Strumica dialect (mk.wikipedia "Струмички дијалект"):
# pronouns он/она/оно/они, нии/вии, preposition у(ф) for во, article -о for -от, нејн.
# Explicit overrides come from data/strumica.tsv (standard<TAB>dialect, word or sentence).
DIA_TOK = {"тој": "он", "таа": "она", "тоа": "оно", "тие": "они", "ние": "нии", "вие": "вии", "неин": "нејн", "неина": "нејна",
           "неино": "нејно", "неини": "нејни", "домат": "френка", "доматот": "френка"}
DIA_OVER = {}
def load_dia():
    path = os.path.join(ROOT, "data", "strumica.tsv")
    if os.path.exists(path):
        for line in open(path, encoding="utf-8"):
            line = line.rstrip("\n")
            if line and not line.startswith("#") and "\t" in line:
                a, b = line.split("\t", 1); DIA_OVER[a.strip()] = b.strip()

def dia_word(t, nxt):
    m = re.match(r"^([^\w]*)(.*?)([^\w]*)$", t)
    pre, core, post = m.groups()
    low = core.lower()
    if low in DIA_TOK: new = DIA_TOK[low]
    elif low == "во": new = "уф" if nxt[:1].lower() in "кпстфхцчш" else "у"
    elif len(low) > 4 and low.endswith("от") and not low.endswith("иот"): new = core[:-2] + "о"
    else: return t
    if core[:1].isupper(): new = new[0].upper() + new[1:]
    return pre + new + post

def dialect(s):
    if s in DIA_OVER: return DIA_OVER[s]
    toks = s.split(" ")
    out = [dia_word(t, toks[i + 1] if i + 1 < len(toks) else "") for i, t in enumerate(toks)]
    r = " ".join(out)
    return "" if r == s else r

def cesc(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '"'

def cyrillic_only(s, where):
    for ch in s:
        if "\u0400" <= ch <= "\u04ff" and ch.lower() not in LOWER and ch not in UPPER and ch != "ѝ":
            raise SystemExit("%s: unexpected Cyrillic letter %r in %r" % (where, ch, s))

def parse():
    units = []
    cur = None
    for path in sorted(glob.glob(os.path.join(ROOT, "data", "*.txt"))):
        for ln, line in enumerate(open(path, encoding="utf-8"), 1):
            line = line.rstrip("\n")
            where = "%s:%d" % (os.path.basename(path), ln)
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            if line.startswith("@"):
                p = [x.strip() for x in line[1:].split("|")]
                if len(p) < 4 or p[1] not in LEVELS:
                    raise SystemExit(where + ": bad unit header")
                cur = dict(id=p[0], level=LEVELS.index(p[1]), title=p[2], title_mk=p[3],
                           kind="alpha" if len(p) > 4 and p[4] == "alpha" else "normal", letters="", note=[], w=[], s=[], g=[])
                units.append(cur)
                continue
            if cur is None:
                raise SystemExit(where + ": line outside a unit")
            tag, _, rest = line.partition(":")
            rest = rest.strip()
            p = [x.strip() for x in rest.split("|")]
            if tag == "L": cur["letters"] = rest.replace(" ", "")
            elif tag == "N": cur["note"].append(rest)
            elif tag == "W":
                if len(p) != 2: raise SystemExit(where + ": W needs 2 fields")
                cyrillic_only(p[0], where); cur["w"].append(p)
            elif tag == "S":
                if len(p) != 2: raise SystemExit(where + ": S needs 2 fields")
                cyrillic_only(p[0], where)
                if len(p[0].split()) > 11: raise SystemExit(where + ": sentence too long")
                cur["s"].append(p)
            elif tag == "G":
                if len(p) != 5: raise SystemExit(where + ": G needs 5 fields")
                if p[0].count("___") != 1: raise SystemExit(where + ": G needs exactly one ___")
                if len({p[1], p[2], p[3]}) != 3: raise SystemExit(where + ": G options must differ")
                cyrillic_only(p[0] + p[1] + p[2] + p[3], where); cur["g"].append(p)
            else:
                raise SystemExit(where + ": unknown tag " + tag)
    return units

def main():
    load_dia()
    units = parse()
    # exam unit at the end of each level
    full = []
    for lv in range(4):
        lu = [u for u in units if u["level"] == lv]
        full.extend(lu)
        if lu:
            full.append(dict(id="exam_" + LEVELS[lv].lower(), level=lv, title="Abschlusstest " + LEVELS[lv],
                             title_mk="Испит " + LEVELS[lv], kind="exam", letters="", note=[
                "Der Test mischt Wörter und Sätze aus allen Einheiten der Stufe %s. Bestehst du ihn, erhältst du das Zertifikat." % LEVELS[lv]],
                             w=[], s=[], g=[]))
    words, sents, drills = [], [], []
    seen = {}
    lines = ['/* generated by tools/make_mk.py - do not edit */', '#include "data.h"', '']
    ul = []
    for u in full:
        w0, s0, g0 = len(words), len(sents), len(drills)
        for mk, de in u["w"]:
            if mk in seen: print("note: duplicate word %r (%s, %s)" % (mk, seen[mk], u["id"]))
            seen.setdefault(mk, u["id"])
            words.append((mk, translit(mk), de, dialect(mk)))
        for mk, de in u["s"]: sents.append((mk, translit(mk), de, dialect(mk)))
        for g in u["g"]: drills.append(g)
        ul.append((u, w0, len(words), s0, len(sents), g0, len(drills)))
    L = lines
    L.append("const char *const mk_level_names[4] = { %s };" % ", ".join(cesc(x) for x in LEVELS))
    L.append("const char *const mk_level_titles[4] = { %s };" % ", ".join(cesc(x) for x in LEVEL_TITLES))
    L.append("const Letter mk_letters[MK_NLET] = {")
    for up, low, tr, snd, exm, exd in LETTERS:
        L.append("    { %s, %s, %s, %s, %s, %s, %s }," % (cesc(up), cesc(low), cesc(tr), cesc(snd), cesc(exm), cesc(translit(exm)), cesc(exd)))
    L.append("};")
    L.append("const Word mk_words[] = {")
    for w in words: L.append("    { %s, %s, %s, %s }," % tuple(cesc(x) for x in w))
    L.append("    { 0, 0, 0, 0 } };")
    L.append("const Sent mk_sents[] = {")
    for s in sents: L.append("    { %s, %s, %s, %s }," % tuple(cesc(x) for x in s))
    L.append("    { 0, 0, 0, 0 } };")
    L.append("const Drill mk_drills[] = {")
    for g in drills: L.append("    { %s }," % ", ".join(cesc(x) for x in g))
    L.append("    { 0, 0, 0, 0, 0 } };")
    L.append("const Unit mk_units[] = {")
    for u, w0, w1, s0, s1, g0, g1 in ul:
        kind = {"normal": "UK_NORMAL", "alpha": "UK_ALPHA", "exam": "UK_EXAM"}[u["kind"]]
        L.append("    { %s, %s, %s, %s, %s, %d, %s, %d, %d, %d, %d, %d, %d }," % (
            cesc(u["id"]), cesc(u["title"]), cesc(u["title_mk"]), cesc("\n".join(u["note"])), cesc(u["letters"]),
            u["level"], kind, w0, w1, s0, s1, g0, g1))
    L.append("    { 0 } };")
    L.append("const int mk_nwords = %d, mk_nsents = %d, mk_ndrills = %d, mk_nunits = %d;" % (len(words), len(sents), len(drills), len(full)))
    open(os.path.join(ROOT, "data.c"), "w", encoding="utf-8").write("\n".join(L) + "\n")
    open(os.path.join(ROOT, "glyphs.c"), "w", encoding="utf-8").write(mk_glyphs.c_arrays())
    per = {}
    for u in full: per.setdefault(LEVELS[u["level"]], []).append(u)
    for lv, us in per.items():
        print("%s: %d units, %d words, %d sentences, %d drills" % (lv, len(us), sum(len(u["w"]) for u in us),
              sum(len(u["s"]) for u in us), sum(len(u["g"]) for u in us)))
    print("total: %d units, %d words, %d sentences, %d drills" % (len(full), len(words), len(sents), len(drills)))

if __name__ == "__main__":
    main()

"""Register the apps with icons in the PocketBook desktop config (view.json).
Idempotent; keeps a one-time backup as view.json.vor-eigenen-apps."""
import json, os, shutil, sys

DEV = sys.argv[1] if len(sys.argv) > 1 else "/Volumes/NO NAME"
VIEW = os.path.join(DEV, "system/config/desktop/view.json")
APPS = [  # id, file, title, icon base
    ("U_Solitaer", "Solitaer.app", "Solitär", "solitaer"),
    ("U_Juwelen", "Juwelen.app", "Juwelen", "juwelen"),
    ("U_Mahjong", "Mahjong.app", "Mahjong", "mahjong"),
    ("U_Denksport", "Denksport.app", "Denksport", "denksport"),
    ("U_Muehle", "Muehle.app", "M\u00fchle", "muehle"),
    ("U_BlackJack", "BlackJack.app", "Black Jack", "blackjack"),
    ("U_Sudoku", "Sudoku.app", "Sudoku", "sudoku"),
    ("U_Landpartie", "Landpartie.app", "Landpartie", "landpartie"),
    ("U_Gleitpfeile", "Gleitpfeile.app", "Gleitpfeile", "gleitpfeile"),
    ("U_Formsortierer", "Formsortierer.app", "Formsortierer", "formsortierer"),
    ("U_Flottenduell", "Flottenduell.app", "Flottenduell", "flotte"),
    ("U_Suchbild", "Suchbild.app", "Suchbild", "suchbild"),
    ("U_Kartenduell", "Kartenduell.app", "Kartenduell", "kartenduell"),
    ("U_Kistenschieber", "Kistenschieber.app", "Kistenschieber", "kisten"),
    ("U_Minensucher", "Minensucher.app", "Minensucher", "minen"),
    ("U_Musterreihe", "Musterreihe.app", "Musterreihe", "muster"),
    ("U_Ringe", "Ringe.app", "Ringe l\u00f6sen", "ringe"),
    ("U_Schiebepuzzle", "Schiebepuzzle.app", "Schiebepuzzle", "schiebepuzzle"),
    ("U_Tangram", "Tangram.app", "Tangram", "tangram"),
    ("U_Zahlenschloss", "Zahlenschloss.app", "Zahlenschloss", "zahlenschloss"),
    ("U_Makedonisch", "Makedonisch.app", "Mazedonisch lernen", "makedonisch"),
]

backup = VIEW + ".vor-eigenen-apps"
if not os.path.exists(backup):
    shutil.copy2(VIEW, backup)
with open(VIEW, encoding="utf-8") as f:
    view = json.load(f)
apps = view.setdefault("applications", {})
for aid, fname, title, icon in APPS:
    apps[aid] = {
        "path": "/mnt/ext1/applications/" + fname,
        "title": title,
        "icon": "/mnt/ext1/applications/icons/%s.bmp" % icon,
        "focused_icon": "/mnt/ext1/applications/icons/%s_f.bmp" % icon,
    }
groups = view["view"]["groups"]
games = next((g for g in groups if g.get("title") == "@Games"), None)
if games is None:
    games = {"title": "@Games", "sort": "title", "apps": []}
    groups.append(games)
for aid, *_ in APPS:
    if aid not in games["apps"]:
        games["apps"].append(aid)
tmp = VIEW + ".tmp"
with open(tmp, "w", encoding="utf-8") as f:
    json.dump(view, f, ensure_ascii=False, indent=1)
json.load(open(tmp, encoding="utf-8"))      # must still parse
os.replace(tmp, VIEW)
print("view.json aktualisiert:", ", ".join(a[0] for a in APPS))

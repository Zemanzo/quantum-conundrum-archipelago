"""Takes things out of 'normal logic' that certainly aren't needed, and marks doubtful ones in the notes.
Only touches rows whose normal logic is still the first guess. python tighten.py <tour.json>"""
import csv, json, os, sys
import make_table as T
tour, elements = json.load(open(sys.argv[1])), json.load(open(os.path.join(T.HERE, "elements.json")))
MADE = {"safes": ("safe",), "furniture": ("chair", "table", "couch", "ottoman", "trunk", "oval"), "light": ("cardboard", "book"), "vats": ("sphere",)}
NO_RECEPTACLE = {m for m, v in elements.items() if not any(k.startswith("TryDimensionReceptacle") for k in v)}
levels, rows, log = {l.map: l for l in T.LEVELS}, T.rows(), []
for r in rows:
    m, l = r["map"], levels[r["map"]]
    names = lambda ks: " + ".join(T.BACK[k] for k in ks) or "none"
    if r["normal logic"] != names(T.guess(l)):
        log.append(f"{l.title}: filled in by hand, left alone"); continue
    need, why = T.guess(l), []
    if m == "try_wingA_15" and "birds" in need:
        need.remove("birds"); why.append("birds not needed (finished with birds locked in a play test)")
    if m in NO_RECEPTACLE and "ids" in need:
        need.remove("ids"); why.append("ids not needed (no receptacle)")
    made = [k[6:].lower() for k in elements[m] if k.startswith("F:clo_")]
    for k in ("safes", "furniture", "light"):
        loose = tour[m]["things"].get(k, [0, 0])[0]
        if k in need and not loose and not any(w in x for w in MADE[k] for x in made):
            need.remove(k); why.append(f"{T.BACK[k]} not needed (none can be picked up)")
    doubt = [T.BACK[k] for k in ("furniture", "light", "glass") if k in need]
    note = "; ".join(filter(None, [r["notes"], *why, "really needed? " + ", ".join(doubt) if doubt else ""]))
    if why: log.append(f"{l.title}: {'; '.join(why)}")
    r["normal logic"], r["notes"] = names(need), note
    if m == "try_wingB_14" and not r["glitched finish"]:
        r["glitched finish"] = names([k for k in need if k != "Heavy"]); r["notes"] += "; finished without heavy in play (134 s, 87 shifts)"; log.append("H-O-R-S-E: glitched finish without heavy")
with open(T.TABLE, "w", newline="", encoding="utf-8-sig") as f:
    w = csv.DictWriter(f, T.COLUMNS, delimiter=";"); w.writeheader(); w.writerows(rows)
print("\n".join(log))

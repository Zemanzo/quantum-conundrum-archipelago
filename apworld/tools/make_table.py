"""Reads logic_table.csv and writes quantum_conundrum/table.py. Run by build.py.
python make_table.py --new <old table>   writes a fresh table and keeps what was filled in in the old one; never overwrites."""
import csv, json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE); TABLE = os.environ.get("QC_TABLE") or os.path.join(ROOT, "logic_table.csv")
sys.path.insert(0, os.path.join(ROOT, "quantum_conundrum"))
from data import LEVELS
from locks import LOCKS
CONTENTS = json.load(open(os.path.join(HERE, "contents.json")))
KINDS = {"glitched finish": "finish", "glitched collectible": "collectible", "glitched goal time": "time", "glitched goal shifts": "shifts"}
WORDS = {"fluffy": "Fluffy", "heavy": "Heavy", "slow": "SlowMo", "reverse": "ReverseGrav", **{l.word: l.key for l in LOCKS}}
BACK = {v: k for k, v in WORDS.items()}
COLUMNS = ["level", "map", "contains", "normal logic", "normal collectible", *KINDS, "notes"]


def parse(text: str, where: str) -> list:
    """'fluffy + safes or slow' gives two ways. 'none' needs nothing."""
    ways = []
    for part in text.lower().split(" or ") if text.strip() else []:
        words = [w.strip() for w in part.split("+")]
        for w in [] if words == ["none"] else words:
            if w not in WORDS:
                raise SystemExit(f"logic_table.csv, {where}: I don't know '{w}'. Use {', '.join(WORDS)}, none, + and or.")
        ways.append(() if words == ["none"] else tuple(sorted({WORDS[w] for w in words})))
    return ways


# In these levels a lever opens the exit, but finishing them doesn't ask for levers in the table. Until that's confirmed the logic asks for them anyway.
ASK_LEVERS = {"try_wingB_05", "try_wingB_14"}
CHECK = []


def split(ways: list, level, col: str) -> list:
    """Levers were "buttons" at first: in a level that only has levers, "buttons" still means those."""
    have = CONTENTS[level.map]
    if "levers" in have and "buttons" not in have:
        return [tuple(sorted({"levers" if w == "buttons" else w for w in way})) for way in ways]
    if level.map in ASK_LEVERS and "collectible" not in col and any("levers" not in way for way in ways):
        CHECK.append(f"{level.title} ({col})")
        return [tuple(sorted({*way, "levers"})) for way in ways]
    return ways


def contains(level) -> list:
    return [*level.dimensions, *CONTENTS[level.map]]


def guess(level) -> list:
    """First guess for normal logic: everything in the level, except carried things where nothing asks for them."""
    have = contains(level)
    if level.map == "try_wingD_02":
        have.remove("birds")  # a bird, but no place to put it
    return have if level.dimensions else [k for k in have if k not in ("furniture", "light")]


def rows() -> list:
    with open(TABLE, newline="", encoding="utf-8-sig") as f:
        text = f.read()
    lines = [r for r in csv.reader(text.splitlines(), delimiter=";" if text.splitlines()[0].count(";") >= 4 else ",") if any(r)]
    names, maps, found = [n.strip() for n in lines[0] if n.strip()], {l.map for l in LEVELS}, []
    for r in lines[1:]:  # some editors save names and notes with a comma in them without quotes: put those back together
        at = next((i for i, cell in enumerate(r) if cell.strip() in maps), 1)
        r = [",".join(r[:at]), *r[at:]]
        if names[-1] == "notes":
            r = r[:len(names) - 1] + [",".join(r[len(names) - 1:]).rstrip(",")]
        found.append(dict(zip(names, r + [""] * len(names))))
    return found


def new(old_path: str) -> None:
    if os.path.exists(TABLE):
        raise SystemExit("logic_table.csv already exists, not overwriting it")
    with open(old_path, newline="", encoding="utf-8-sig") as f:
        old = {r["map"]: r for r in csv.DictReader(f, delimiter=";")}
    text = lambda names: " + ".join(BACK[n] for n in names) or "none"
    with open(TABLE, "w", newline="", encoding="utf-8-sig") as f:
        w = csv.writer(f, delimiter=";"); w.writerow(COLUMNS)
        for l in LEVELS:
            w.writerow([l.title, l.map, text(contains(l)), text(guess(l)), *(old[l.map].get(k, "") for k in ("normal collectible", *KINDS)), old[l.map]["notes"]])


def cell(row: dict, col: str) -> str:
    """The text of a cell. "same" is an empty cell that isn't forgotten: the same as the normal logic for that check."""
    text = (row.get(col) or "").strip()
    return "" if text.lower() == "same" and col != "normal logic" else text


def write_tests(normal: dict, collectible: dict, glitched: dict, hard: list) -> None:
    """The list for glitched-test.bat: every glitched way that asks for something else than the normal logic, one line each."""
    order, lines = list(WORDS.values()), []
    for level in LEVELS:
        for kind in ("finish", "collectible"):
            usual = (collectible.get(level.map) if kind == "collectible" else None) or normal[level.map]
            for way in glitched.get(level.map, {}).get(kind, ()):
                if way not in usual:
                    lines.append("|".join([level.map, level.title, kind, " ".join(sorted(way, key=order.index)) or "-", "hard" if level.title in hard else "", level.collectible or ""]))
    with open(os.path.join(ROOT, "..", "prototype", "glitched-tests.txt"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print(f"{len(lines)} glitched ways to test")


def write() -> None:
    known, normal, collectible, glitched, hard = {l.map: l for l in LEVELS}, {}, {}, {}, []
    for row in rows():
        if row["map"] not in known:
            raise SystemExit(f"logic_table.csv: unknown map '{row['map']}'")
        level = known[row["map"]]
        normal[level.map] = tuple(split(parse(row["normal logic"] or "", f"{level.title}, normal logic"), level, "normal logic")) or (tuple(sorted(contains(level))),)
        own = cell(row, "normal collectible")  # empty: the same as finishing the level
        if level.collectible and own not in ("", "-"):
            collectible[level.map] = tuple(split(parse(own, f"{level.title}, normal collectible"), level, "normal collectible"))
        found = {kind: tuple(split(parse(cell(row, col), f"{level.title}, {col}"), level, col)) for col, kind in KINDS.items() if cell(row, col) != "-"}
        if any(found.values()):
            glitched[level.map] = {k: v for k, v in found.items() if v}
            if "glitched is very hard" in (row.get("notes") or "").lower():
                hard.append(level.title)
    missing = [l.title for l in LEVELS if l.map not in normal]
    if missing:
        raise SystemExit(f"logic_table.csv: these levels are missing: {', '.join(missing)}")
    body = lambda d: "{\n" + "".join(f"    {m!r}: {v!r},\n" for m, v in d.items()) + "}\n"
    with open(os.path.join(ROOT, "quantum_conundrum", "table.py"), "w", encoding="utf-8", newline="\n") as f:
        f.write('"""Generated by tools/make_table.py from logic_table.csv. Do not edit by hand."""\n\nNORMAL = ' + body(normal) + "\nCOLLECTIBLE = " + body(collectible) + "\nGLITCHED = " + body(glitched) +
                f"\n# Levels with the note \"glitched is very hard\": these keep normal logic unless the YAML says otherwise.\nHARD = {tuple(hard)!r}\n")
    write_tests(normal, collectible, glitched, hard)
    print(f"logic table: {len(normal)} levels, its own logic for the collectible in {len(collectible)}, glitched logic in {len(glitched)}")
    if CHECK:
        print(f"levers added, because the exit needs one: {', '.join(CHECK)}")


if __name__ == "__main__":
    new(sys.argv[2]) if "--new" in sys.argv else write()

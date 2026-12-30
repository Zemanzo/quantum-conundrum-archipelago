"""Turns received items into what the game may use, and the game's level results into checks. No Archipelago imports needed."""
from .data import LEVELS
from .locks import LOCK_BY_KEY, locked_keys
from .logic import possible

BASE = 200010000
JUICE = "Science Juice"  # as in items.py
DIMENSIONS = {"Fluffy Dimension": "Fluffy", "Heavy Dimension": "Heavy", "Slow Motion Dimension": "SlowMo",
              "Reverse Gravity Dimension": "ReverseGrav"}


def find_level(text):
    """The level with this name (capitals and punctuation don't matter) or number, or None."""
    def plain(s):
        return "".join(c for c in str(s).lower() if c.isalnum())
    text = str(text).strip()
    return next((level for level in LEVELS if str(level.number) == text or plain(level.title) == plain(text)), None) if text else None


def wanted_state(items: list, slot_data: dict, finished: int) -> tuple:
    """Dimensions and levels that are open now, and the kinds of things that are still locked."""
    from .data import WINGS
    have = set(items)
    packs = {0} | ({1} if slot_data["desmond_debacle"] else set()) | ({2} if slot_data["ike_aramba"] else set())
    levels = [level for level in LEVELS if level.dlc in packs]
    maps = []
    for level in levels:
        key = {0: f"Level: {level.title}", 1: f"Wing: {WINGS[level.wing]}"}.get(slot_data["level_locks"])  # 2: no locks on levels
        if level.map != slot_data["final_level"]:
            is_open = key is None or key in have
        elif "science_juice_required" in slot_data:
            is_open = items.count(JUICE) >= slot_data["science_juice_required"]
        else:  # seeds from before Science Juice
            is_open = (key is None or key in have) and finished >= min(slot_data["levels_to_finish"], len(levels) - 1)
        if is_open:
            maps.append(level.map)
    return [d for name, d in DIMENSIONS.items() if name in have], sorted(k for k in locked_keys(slot_data) if LOCK_BY_KEY[k].item not in have), maps


def levels_with_checks(maps: list, missing: set, slot_data: dict, won: bool) -> list:
    """The open levels that still have something to find."""
    by_map = {level.map: level for level in LEVELS}
    return [name for name in maps if (name == slot_data["final_level"] and not won) or
            any(BASE + kind + by_map[name].number in missing for kind in (1000, 2000, 3000, 4000))]


def check_letters(all_checks: set, missing: set, slot_data: dict, won: bool) -> list:
    """Every level in this seed with its checks: f, c, t and s for finish, collectible, goal time and goal shifts. A capital is done."""
    found = []
    for level in LEVELS:
        letters = "".join(k if BASE + n + level.number in missing else k.upper()
                          for k, n in zip("fcts", (1000, 2000, 3000, 4000)) if BASE + n + level.number in all_checks)
        if level.map == slot_data["final_level"]:
            letters = "F" if won else "f"
        if letters:
            found.append(f"{level.map}:{letters}")
    return found


def ready_levels(maps: list, dims: list, still_locked: list, missing: set, slot_data: dict) -> list:
    """The levels where a missing check is possible with what you have, by the generator's own rules."""
    by_map, glitched, locked = {level.map: level for level in LEVELS}, bool(slot_data.get("logic")), locked_keys(slot_data)
    have = set(dims) | (locked - set(still_locked))
    normal = slot_data.get("glitched_exclude", ())
    kinds = {"finish": 1000, "collectible": 2000, "time": 3000, "shifts": 4000}
    return [name for name in maps if any(
        possible(by_map[name], kind, glitched and by_map[name].title not in normal, locked, have) for kind, offset in kinds.items()
        if BASE + offset + by_map[name].number in missing or (kind == "finish" and name == slot_data["final_level"]))]


def count_deaths(answer: str) -> tuple:
    """How often the player died since the game started, and the map they are in now, from the mod's 'ap poll' answer. None without the number."""
    lines = dict(line.split(None, 1) for line in answer.splitlines() if " " in line.strip())
    return int(lines["deaths"]) if "deaths" in lines else None, lines.get("level", "").strip()


def find_checks(answer: str, slot_data: dict) -> tuple:
    """Reads the mod's 'ap poll' answer. Returns the location ids that are done, and whether the goal is reached."""
    by_map = {level.map: level for level in LEVELS}
    by_collectible = {level.collectible: level for level in LEVELS if level.collectible}
    checks, won = set(), False
    for line in answer.splitlines():
        word, *rest = line.split()
        if word == "done" and rest[0] in by_map:
            level, time, shifts = by_map[rest[0]], float(rest[1]), int(float(rest[2]))
            if level.map == slot_data["final_level"]:
                won = True
                continue
            checks.add(BASE + 1000 + level.number)
            if time <= level.goal_time:
                checks.add(BASE + 3000 + level.number)
            if 0 <= shifts <= level.goal_shifts:
                checks.add(BASE + 4000 + level.number)
        elif word == "found" and rest[0] in by_collectible:
            checks.add(BASE + 2000 + by_collectible[rest[0]].number)
    return checks, won

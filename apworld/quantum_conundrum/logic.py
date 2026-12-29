"""What each check needs, in normal and glitched logic. No Archipelago imports needed."""
from .table import COLLECTIBLE, GLITCHED, NORMAL


def ways(level, kind: str, glitched: bool, locked: set) -> list:
    """The sets of things that are each enough for this check: dimension names as in data.py, and lock names.
    Glitched logic only adds easier ways. Things that aren't locked in this game are left out."""
    found = (COLLECTIBLE.get(level.map) if kind == "collectible" else None) or NORMAL[level.map]
    found += GLITCHED.get(level.map, {}).get(kind, ()) if glitched else ()
    dims = {"Fluffy", "Heavy", "SlowMo", "ReverseGrav"}
    sets = {frozenset(n for n in way if n in dims or n in locked) for way in found}
    return sorted((s for s in sets if not any(o < s for o in sets)), key=lambda s: (len(s), sorted(s)))


def possible(level, kind: str, glitched: bool, locked: set, have: set) -> bool:
    return any(way <= have for way in ways(level, kind, glitched, locked))

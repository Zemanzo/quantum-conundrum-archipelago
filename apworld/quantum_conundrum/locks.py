"""The things in levels that can be locked, each behind its own item and option. No Archipelago imports needed."""
from typing import NamedTuple


class Lock(NamedTuple):
    key: str  # name in the mod and in the logic
    item: str
    option: str
    default: bool
    word: str  # in logic_table.csv
    text: str


# The order decides the item ids: add new ones at the end only.
LOCKS = (
    Lock("safes", "Safes", "lock_safes", True, "safes", "Safes can't be picked up"),
    Lock("furniture", "Furniture", "lock_furniture", True, "furniture",
         "Chairs, tables, couches, ottomans and suits of armor are gone from every level, also ones that would be launched or made"),
    Lock("light", "Light Items", "lock_light_items", True, "light", "Cardboard boxes, books, vases and lamps can't be picked up"),
    Lock("birds", "Drinking Birds", "lock_drinking_birds", True, "birds", "Drinking birds can't be picked up, and birds at a station stand still. You can press their button yourself"),
    Lock("scales", "Weighted Buttons", "lock_weighted_buttons", True, "weighted", "Weighted buttons don't react to anything"),
    Lock("glass", "Breakable Glass", "lock_breakable_glass", True, "glass", "Glass and windows don't break"),
    Lock("fans", "Fans", "lock_fans", True, "fans", "Fans don't run"),
    Lock("beams", "Blue Beams", "lock_blue_beams", True, "beams", "Blocking a blue beam does nothing"),
    Lock("pads", "Launch Pads", "lock_launch_pads", True, "pads", "Launch pads don't launch anything"),
    Lock("ids", "IDS Power", "lock_ids_power", False, "ids",
         "Dimension batteries do nothing when you put them in their receptacle. One that starts there works until you take it out. They are in almost every level"),
    Lock("dollis", "DOLLIs", "lock_dollis", False, "dollis", "DOLLIs don't make new objects. They are in almost every level"),
    Lock("buttons", "Buttons", "lock_buttons", False, "buttons",
         "Buttons you press by hand do nothing. They are in almost every level"),
    Lock("vats", "Dodecahedrons and Vats", "lock_dodecahedrons", True, "vats",
         "Glowing dodecahedrons can't be picked up and their vats don't react"),
    Lock("levers", "Levers", "lock_levers", False, "levers",
         "Levers do nothing. In half of the levels a lever opens the exit"),
)
LOCK_BY_KEY = {lock.key: lock for lock in LOCKS}


def locked_keys(options: dict) -> set:
    """The categories that are locked in this game. Seeds from before a category existed don't lock it."""
    return {lock.key for lock in LOCKS if options.get(lock.option)}

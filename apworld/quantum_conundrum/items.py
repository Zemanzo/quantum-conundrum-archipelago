from BaseClasses import Item, ItemClassification

from .data import LEVELS, WINGS
from .locks import LOCKS

GAME = "Quantum Conundrum"
BASE_ID = 200010000

DIMENSIONS = {"Fluffy": "Fluffy Dimension", "Heavy": "Heavy Dimension", "SlowMo": "Slow Motion Dimension",
              "ReverseGrav": "Reverse Gravity Dimension"}
FILLER = ("Ike Snack", "Reassuring Professor Comment", "Slightly Used DOLLI Part")
JUICE = "Science Juice"  # opens the final level
VICTORY = "Victory"  # event


class QCItem(Item):
    game = GAME


def level_item(level) -> str:
    return f"Level: {level.title}"


def wing_item(wing: str) -> str:
    return f"Wing: {WINGS[wing]}"


# Ids never depend on options, and must not be renumbered after a release.
item_name_to_id = {name: BASE_ID + 1 + i for i, name in enumerate(DIMENSIONS.values())}
item_name_to_id.update({lock.item: BASE_ID + 10 + i for i, lock in enumerate(LOCKS)})
item_name_to_id.update({name: BASE_ID + 50 + i for i, name in enumerate(FILLER)})
item_name_to_id[JUICE] = BASE_ID + 60
item_name_to_id.update({wing_item(w): BASE_ID + 80 + i for i, w in enumerate(WINGS)})
item_name_to_id.update({level_item(level): BASE_ID + 100 + level.number for level in LEVELS})


def classification(name: str) -> ItemClassification:
    if name == JUICE:
        return ItemClassification.progression_skip_balancing
    return ItemClassification.filler if name in FILLER else ItemClassification.progression

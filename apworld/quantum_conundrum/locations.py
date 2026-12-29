from BaseClasses import Location

from .data import LEVELS
from .items import BASE_ID, GAME


class QCLocation(Location):
    game = GAME


# suffix, id offset, option that turns it on (None is always on)
KINDS = {
    "finish": ("Finished", 1000, None),
    "collectible": ("Collectible", 2000, None),
    "time": ("Goal Time", 3000, "goal_time_checks"),
    "shifts": ("Goal Shifts", 4000, "goal_shift_checks"),
}


def location_name(level, kind: str) -> str:
    return f"{level.title} - {KINDS[kind][0]}"


location_name_to_id = {location_name(level, kind): BASE_ID + KINDS[kind][1] + level.number
                       for kind in KINDS for level in LEVELS if kind != "collectible" or level.collectible}

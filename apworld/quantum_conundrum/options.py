from dataclasses import dataclass

from Options import Choice, DefaultOnToggle, PerGameCommonOptions, Range, Toggle


class DesmondDebacle(Toggle):
    """Include the levels of The Desmond Debacle DLC. Turn this on only if you own it and have it installed."""
    display_name = "The Desmond Debacle DLC"


class IkeAramba(Toggle):
    """Include the levels of the IKE-aramba! DLC. Turn this on only if you own it and have it installed."""
    display_name = "IKE-aramba! DLC"


class LevelLocks(Choice):
    """How levels are unlocked.
    Levels: every level has its own item.
    Wings: one item opens a whole wing."""
    display_name = "Level Locks"
    option_levels = 0
    option_wings = 1
    default = 0


class LockSafes(DefaultOnToggle):
    """Safes can't be picked up until you find the Safes item."""
    display_name = "Lock Safes"


class LockFurniture(DefaultOnToggle):
    """Chairs, tables, couches, ottomans and suits of armor are gone from every level until you find the Furniture item."""
    display_name = "Lock Furniture"


class LockLightItems(DefaultOnToggle):
    """Cardboard boxes, books, vases and lamps can't be picked up until you find the Light Items item."""
    display_name = "Lock Light Items"


class LockDrinkingBirds(DefaultOnToggle):
    """Drinking birds can't be picked up, and birds at a station stand still, until you find the Drinking Birds item."""
    display_name = "Lock Drinking Birds"


class LockWeightedButtons(DefaultOnToggle):
    """Weighted buttons don't react to anything until you find the Weighted Buttons item."""
    display_name = "Lock Weighted Buttons"


class LockBreakableGlass(DefaultOnToggle):
    """Glass and windows don't break until you find the Breakable Glass item."""
    display_name = "Lock Breakable Glass"


class LockFans(DefaultOnToggle):
    """Fans don't run until you find the Fans item."""
    display_name = "Lock Fans"


class LockBlueBeams(DefaultOnToggle):
    """Blocking a blue beam does nothing until you find the Blue Beams item."""
    display_name = "Lock Blue Beams"


class LockLaunchPads(DefaultOnToggle):
    """Launch pads don't launch anything until you find the Launch Pads item."""
    display_name = "Lock Launch Pads"


class LockIdsPower(Toggle):
    """Dimension batteries do nothing in their receptacle, and are in almost every level, until you find the IDS Power item."""
    display_name = "Lock IDS Power"


class LockDollis(Toggle):
    """DOLLIs don't make new objects, and are in almost every level, until you find the DOLLIs item."""
    display_name = "Lock DOLLIs"


class LockButtons(Toggle):
    """Buttons and levers you press by hand do nothing, and are in almost every level, until you find the Buttons and Levers item."""
    display_name = "Lock Buttons and Levers"


class LockDodecahedrons(DefaultOnToggle):
    """Glowing dodecahedrons can't be picked up and their vats don't react until you find the Dodecahedrons and Vats item."""
    display_name = "Lock Dodecahedrons and Vats"


class Logic(Choice):
    """What the randomizer may expect from you.
    Normal: a level needs the things you would normally use there.
    Glitched: levels can also need less, using tricks and speedrun strategies."""
    display_name = "Logic"
    option_normal = 0
    option_glitched = 1
    default = 0


class LevelsToFinish(Range):
    """How many other levels must be finished before the final level counts as reachable."""
    display_name = "Levels Needed for the Final Level"
    range_start = 0
    range_end = 50
    default = 25


class GoalTimeChecks(Toggle):
    """Finishing a level within its goal time is a check."""
    display_name = "Goal Time Checks"


class GoalShiftChecks(Toggle):
    """Finishing a level within its goal number of shifts is a check."""
    display_name = "Goal Shift Checks"


@dataclass
class QCOptions(PerGameCommonOptions):
    desmond_debacle: DesmondDebacle
    ike_aramba: IkeAramba
    level_locks: LevelLocks
    lock_safes: LockSafes
    lock_furniture: LockFurniture
    lock_light_items: LockLightItems
    lock_drinking_birds: LockDrinkingBirds
    lock_weighted_buttons: LockWeightedButtons
    lock_breakable_glass: LockBreakableGlass
    lock_fans: LockFans
    lock_blue_beams: LockBlueBeams
    lock_launch_pads: LockLaunchPads
    lock_ids_power: LockIdsPower
    lock_dollis: LockDollis
    lock_buttons: LockButtons
    lock_dodecahedrons: LockDodecahedrons
    logic: Logic
    levels_to_finish: LevelsToFinish
    goal_time_checks: GoalTimeChecks
    goal_shift_checks: GoalShiftChecks

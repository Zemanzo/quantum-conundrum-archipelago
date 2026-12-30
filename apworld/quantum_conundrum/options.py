from dataclasses import dataclass

from Options import Choice, DeathLink, DefaultOnToggle, OptionSet, PerGameCommonOptions, Range, Toggle

from .checks import find_level
from .data import LEVELS
from .table import HARD


class DesmondDebacle(Toggle):
    """Include the levels of The Desmond Debacle DLC. Turn this on only if you own it and have it installed."""
    display_name = "The Desmond Debacle DLC"


class IkeAramba(Toggle):
    """Include the levels of the IKE-aramba! DLC. Turn this on only if you own it and have it installed."""
    display_name = "IKE-aramba! DLC"


class LevelLocks(Choice):
    """How levels are unlocked.
    Levels: every level has its own item.
    Wings: one item opens a whole wing.
    None: every level is open from the start, except the final one. Only dimensions and puzzle elements are locked."""
    display_name = "Level Locks"
    option_levels = 0
    option_wings = 1
    option_none = 2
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
    """Dimension batteries do nothing when you put them in their receptacle until you find the IDS Power item. One that starts there works until you
    take it out. They are in almost every level."""
    display_name = "Lock IDS Power"


class LockDollis(Toggle):
    """DOLLIs don't make new objects, and are in almost every level, until you find the DOLLIs item."""
    display_name = "Lock DOLLIs"


class LockButtons(Toggle):
    """Buttons you press by hand do nothing, and are in almost every level, until you find the Buttons item."""
    display_name = "Lock Buttons"


class LockLevers(Toggle):
    """Levers do nothing until you find the Levers item. In half of the levels a lever opens the exit."""
    display_name = "Lock Levers"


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


class GlitchedExclude(OptionSet):
    """Levels that keep normal logic when the logic is glitched. By default these are the levels where the glitched way is
    very hard. A list of your own replaces them, and [] uses glitched logic everywhere. Type the name of the level, or its number
    in order of appearance (the list is in the setup guide on GitHub, in apworld/README.md). For example: [Hang Time, 28]"""
    display_name = "Levels Without Glitched Logic"
    default = frozenset(HARD)
    valid_keys = frozenset(level.title for level in LEVELS)

    @classmethod
    def from_any(cls, data):
        if isinstance(data, (str, int)):
            whole = find_level(data)
            data = [data] if whole else [part for part in str(data).split(",") if part.strip()]
        titles = []
        for entry in data or ():
            level = find_level(entry)
            if level is None:
                raise ValueError(f"glitched_exclude: there is no level '{entry}'. Use the name of a level, or a number from 1 to {len(LEVELS)}.")
            titles.append(level.title)
        return cls(titles)

    @classmethod
    def from_text(cls, text: str):
        return cls.from_any(text)


class FinalLevel(Choice):
    """The level you have to beat to reach your goal. It opens when you have enough Science Juice, and it has no checks of its own.
    Minor Setback: Only A Minor Setback Pt. II, the last level of the game.
    Random Level: any level that is in your seed. You can see which one it is in the level select."""
    display_name = "Final Level"
    option_minor_setback = 0
    option_random_level = 1
    default = 0

    @classmethod
    def from_text(cls, text: str):
        return cls(cls.option_random_level) if text.strip().lower() == "random" else super().from_text(text)


class ScienceJuiceAvailable(Range):
    """How much Science Juice there is to find. It takes the place of filler items, so when your other options leave less room you get less."""
    display_name = "Science Juice Available"
    range_start = 1
    range_end = 60
    default = 20


class ScienceJuicePercentage(Range):
    """How much of the Science Juice in your seed you need to open the final level, in percent, rounded up."""
    display_name = "Science Juice Percentage"
    range_start = 1
    range_end = 100
    default = 60


class GoalTimeChecks(Toggle):
    """Finishing a level within its goal time is a check."""
    display_name = "Goal Time Checks"


class GoalShiftChecks(Toggle):
    """Finishing a level within its goal number of shifts is a check."""
    display_name = "Goal Shift Checks"


class QCDeathLink(DeathLink):
    """When you die, everyone who enabled death link dies. Of course, the reverse is true too.
    A death that comes in while you are paused or loading waits until you can play again. In the main menu nothing happens.
    Type /deathlink in the client to turn it on or off while you play."""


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
    lock_levers: LockLevers
    lock_dodecahedrons: LockDodecahedrons
    logic: Logic
    glitched_exclude: GlitchedExclude
    final_level: FinalLevel
    science_juice_available: ScienceJuiceAvailable
    science_juice_percentage: ScienceJuicePercentage
    goal_time_checks: GoalTimeChecks
    goal_shift_checks: GoalShiftChecks
    death_link: QCDeathLink

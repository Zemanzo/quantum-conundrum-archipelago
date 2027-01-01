from BaseClasses import ItemClassification, Region
from worlds.AutoWorld import WebWorld, World
from worlds.LauncherComponents import Component, Type, components, icon_paths, launch as launch_component

import logging
from itertools import combinations

from . import logic
from .data import LEVELS
from .items import (DIMENSIONS, FILLER, GAME, JUICE, VICTORY, QCItem, classification, item_name_to_id,
                    level_item, wing_item)
from .locks import LOCK_BY_KEY, LOCKS
from .locations import KINDS, QCLocation, location_name, location_name_to_id
from .options import FinalLevel, LevelLocks, QCOptions

FINAL_MAP = "try_wingD_02"


def run_client(*args: str) -> None:
    from .client import launch
    launch_component(launch, name="Quantum Conundrum Client", args=args)


icon_paths["quantum_conundrum"] = f"ap:{__name__}/icon.png"
components.append(Component("Quantum Conundrum Client", func=run_client, game_name=GAME, component_type=Type.CLIENT,
                            supports_uri=True, icon="quantum_conundrum"))


class QCWeb(WebWorld):
    theme = "partyTime"


class QCWorld(World):
    """Quantum Conundrum is a first-person puzzle game about shifting between dimensions to find your missing uncle."""
    game = GAME
    web = QCWeb()
    options_dataclass = QCOptions
    options: QCOptions
    item_name_to_id = item_name_to_id
    location_name_to_id = location_name_to_id
    item_name_groups = {"Dimensions": set(DIMENSIONS.values()),
                        "Levels": {level_item(level) for level in LEVELS},
                        "Locks": {lock.item for lock in LOCKS}}
    topology_present = False

    def generate_early(self) -> None:
        packs = {0} | ({1} if self.options.desmond_debacle else set()) | ({2} if self.options.ike_aramba else set())
        self.levels = [level for level in LEVELS if level.dlc in packs]
        self.final = self.random.choice(self.levels) if self.options.final_level == FinalLevel.option_random_level else \
            next(level for level in self.levels if level.map == FINAL_MAP)
        self.juice = self.juice_needed = 0  # known when the items are made
        self.locked = {lock.key for lock in LOCKS if getattr(self.options, lock.option)}
        levels, needs = self.choose_start()
        self.start_items = [self.item_for(name) for name in needs]
        early, more = self.choose_next(levels, needs)
        for name in early[:3]:
            self.multiworld.early_items[self.player][self.item_for(name)] = 1
        self.start_items += [self.item_for(name) for name in early[3:]]
        self.start_items += list(dict.fromkeys(key for key in map(self.key_for, levels + more) if key))
        for name in self.start_items:
            self.multiworld.push_precollected(self.create_item(name))

    def key_for(self, level) -> str | None:
        """The item that opens this level, or None when levels aren't locked. The final level opens with Science Juice instead."""
        if self.options.level_locks == LevelLocks.option_none or level is self.final:
            return None
        return level_item(level) if self.options.level_locks == LevelLocks.option_levels else wing_item(level.wing)

    @staticmethod
    def item_for(name: str) -> str:
        return DIMENSIONS.get(name) or LOCK_BY_KEY[name].item

    def ways(self, level, kind: str) -> list:
        return logic.ways(level, kind, bool(self.options.logic) and level.title not in self.options.glitched_exclude, self.locked)

    def choose_start(self) -> tuple:
        """Three levels to begin with, and the few things that are needed to finish them. Random among the easiest choices."""
        easy = sorted(((way, level) for level in self.levels if level is not self.final for way in self.ways(level, "finish")[:1]),
                      key=lambda x: (len(x[0]), x[1].number))[:24]
        found = []
        for group in combinations(easy, 3):
            needs = frozenset().union(*(way for way, _ in group))
            extra = sum(bool(level.collectible) and any(way <= needs for way in self.ways(level, "collectible")) for _, level in group)
            found.append((max(len(needs), 2) - extra / 2, needs, [level for _, level in group]))
        best = min(cost for cost, _, _ in found)
        reach = 3 if len(self.locked) >= 8 else 1  # wider makes the openings differ more, but with few locks it would give nearly everything away
        _, needs, levels = self.random.choice([f for f in found if f[0] <= best + reach])
        return levels, sorted(needs)

    def choose_next(self, levels: list, needs: list) -> tuple:
        """The second step: up to three things that are found early (more than three are given), and more starting levels that open up with them.
        Without this there are too few checks in the beginning to fit everything."""
        options = [(level, self.ways(level, "finish")) for level in self.levels if level is not self.final and level not in levels]
        rest = [name for name in [*DIMENSIONS, *sorted(self.locked)] if name not in needs]
        target = 6 if len(self.locked) < 11 else 9  # more locks need a wider opening
        found = []
        for size in (1, 2, 3, 4, 5):
            for things in combinations(rest, size):
                have = set(needs) | set(things)
                opened = [level for level, ways in options if any(way <= have for way in ways)]
                found.append((min(len(opened), target + 3), things, opened))
            best = max(found, key=lambda f: f[0])[0]
            if best >= target:
                break
        _, things, opened = self.random.choice([f for f in found if f[0] >= max(best - 1, 1)] or [(0, (), [])])
        return things, self.random.sample(opened, min(len(opened), target - 1))

    def rule_for(self, level, kind: str):
        """Any one of the ways in logic.py is enough."""
        needed = [[self.item_for(n) for n in way] for way in self.ways(level, kind)]
        return lambda state: any(state.has_all(way, self.player) for way in needed)

    def create_regions(self) -> None:
        menu = Region("Menu", self.player, self.multiworld)
        self.multiworld.regions.append(menu)
        for level in self.levels:
            region = Region(level.title, self.player, self.multiworld)
            self.multiworld.regions.append(region)
            key, finish = self.key_for(level), self.rule_for(level, "finish")
            if level is self.final:
                menu.connect(region, rule=lambda state: state.has(JUICE, self.player, self.juice_needed))
                self.add_event(region, "Final level finished", VICTORY, finish)
                continue
            menu.connect(region, rule=lambda state, k=key: k is None or state.has(k, self.player))
            for kind, (_, _, option) in KINDS.items():
                if (option is None or getattr(self.options, option)) and (kind != "collectible" or level.collectible):
                    name = location_name(level, kind)
                    location = QCLocation(self.player, name, self.location_name_to_id[name], region)
                    location.access_rule = self.rule_for(level, kind)
                    region.locations.append(location)
        self.multiworld.completion_condition[self.player] = lambda state: state.has(VICTORY, self.player)

    def add_event(self, region: Region, location: str, item: str, rule) -> None:
        spot = QCLocation(self.player, location, None, region)
        spot.access_rule = rule
        spot.place_locked_item(QCItem(item, ItemClassification.progression, None, self.player))
        region.locations.append(spot)

    def create_item(self, name: str) -> QCItem:
        return QCItem(name, classification(name), self.item_name_to_id[name], self.player)

    def get_filler_item_name(self) -> str:
        return self.random.choice(FILLER)

    def create_items(self) -> None:
        names = list(DIMENSIONS.values()) + [key for key in map(self.key_for, self.levels) if key]
        names += [LOCK_BY_KEY[key].item for key in sorted(self.locked)]
        pool = [name for name in dict.fromkeys(names) if name not in self.start_items]
        free = len(self.multiworld.get_unfilled_locations(self.player)) - len(pool)
        self.juice = min(self.options.science_juice_available.value, free)
        self.juice_needed = -(-self.juice * self.options.science_juice_percentage.value // 100)
        if self.juice < self.options.science_juice_available.value:
            logging.info(f"Quantum Conundrum ({self.player_name}): there is room for {self.juice} {JUICE}, the final level needs {self.juice_needed}.")
        pool += [JUICE] * self.juice + [self.get_filler_item_name() for _ in range(free - self.juice)]
        self.multiworld.itempool += [self.create_item(name) for name in pool]

    def write_spoiler_header(self, spoiler_handle) -> None:
        spoiler_handle.write(f"Goal:                            {self.final.title}, opens with {self.juice_needed} of {self.juice} {JUICE}\n")

    def fill_slot_data(self) -> dict:
        data = self.options.as_dict("desmond_debacle", "ike_aramba", "level_locks", "logic",
                                    *(lock.option for lock in LOCKS), "goal_time_checks", "goal_shift_checks", "death_link")
        data["final_level"] = self.final.map
        data["science_juice_required"], data["science_juice_total"] = self.juice_needed, self.juice
        data["glitched_exclude"] = sorted(self.options.glitched_exclude.value)
        return data

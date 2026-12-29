# Quantum Conundrum for Archipelago (early version)
- `quantum_conundrum/`: the world. `python build.py` packs `quantum_conundrum.apworld`.
- `quantum_conundrum/data.py` is generated: `python tools/make_data.py tools/levels.json <TryGame folder>`.
- Test it in `../testap`, a copy of the Archipelago generator: `bash gen.sh <name> "<yaml lines>" <seeds>`.

Lockable things are listed in `quantum_conundrum/locks.py`: each has its own item and YAML option. A seed starts with three
levels you can finish, what they need, and a few more levels that open up with items that are found early.

## Filling in logic_table.csv
One row per level. `contains` is only information. `normal logic` is what the randomizer expects for every check of the level:
prefilled with nearly everything the level contains, so it is stricter than the game. Take out what you don't need.
The four `glitched` columns are used on top of that with `logic: glitched`.
- Words: `fluffy`, `heavy`, `slow`, `reverse`, `safes`, `furniture`, `light`, `birds`, `weighted`, `glass`, `fans`, `beams`, `pads`, `ids`, `dollis`, `buttons`, `vats`, or `none` when nothing is needed.
- `+` for things needed together, `or` for another way: `fluffy + safes or slow`.
- An empty glitched cell keeps the normal logic for that check. `-` means the level has no collectible.
- `glitched goal time` and `glitched goal shifts` only matter when those checks are turned on in the YAML.
- `notes` is free text and is ignored. Things whose lock is off in the YAML are ignored too.

`python build.py ../testap/custom_worlds` reads the table, and names the level if it doesn't understand a cell. A new seed is needed to use changes.

Not included yet: the hub's collectible.

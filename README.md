# Quantum Conundrum for Archipelago

A mod for Quantum Conundrum (Windows, Steam) and a world for the [Archipelago](https://archipelago.gg) multiworld randomizer.
This is an early test version, and it is not affiliated with the makers of the game.

**You need your own copy of the game.** This repository holds only code written for the mod. It has no game files, and none may be added.

- Levels, dimensions and puzzle elements (safes, furniture, fans, DOLLIs and more) are items. Each kind of element has its own YAML option.
- Finishing a level and finding its collectible are checks. Goal time and goal shifts are optional, and so is each DLC.
- `logic: glitched` allows tricks.

## What is where
- `prototype/`: the mod, a `dinput8.dll` that loads next to the game. `build.bat` builds it with the Visual Studio 2022 C++ tools (32-bit).
- `apworld/`: the Archipelago world. The rules per level are in `apworld/logic_table.csv`, see `apworld/README.md`.
- `release/`: the installer, and the script that packs a release.
- `practice.bat`: starts a separate copy of the game with every level open and a panel to switch the locks. It expects that copy in `testgame/`.
- `check_public.py`: run before every push. It checks every file in the whole history against the game's own files, and for private details.

While the mod is installed, the game uses its own save folder, and it doesn't write to Steam Cloud, achievements or leaderboards.

## License
The code in this repository is under the [MIT License](LICENSE). That does not cover Quantum Conundrum itself, which belongs to its owners.

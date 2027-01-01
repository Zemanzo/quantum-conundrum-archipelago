# Quantum Conundrum for Archipelago

A mod for Quantum Conundrum (Windows, Steam) and a world for the [Archipelago](https://archipelago.gg) multiworld randomizer.
This is an early version, and it is not affiliated with the makers of the game.

**You need your own copy of the game.** This repository holds only code written for the mod. It has no game files, and none may be added.

- Levels, dimensions and puzzle elements (safes, furniture, fans, DOLLIs and more) are items. Each kind of element has its own YAML option.
- The goal is to beat the final level, which opens when you have found enough Science Juice. It can also be a random level.
- Finishing a level and finding its collectible are checks. Goal time and goal shifts are optional, and so is each DLC.
- `logic: glitched` allows tricks, and `glitched_exclude` leaves levels out of it.
- `level_locks: none` opens every level from the start, so that only dimensions and puzzle elements are locked.
- The pause menu shows which dimensions and elements are still locked.
- Level Select is one list of every level per wing, with what is locked, done, or still has checks.

## Installing
Download the zip from the [releases page](https://github.com/Zemanzo/quantum-conundrum-archipelago/releases/latest) and follow [INSTALL.md](INSTALL.md).
You can use the installer, or copy the files by hand without running a script. The same page explains how to play and how to remove the mod.

## What is where
- `prototype/`: the mod, a `dinput8.dll` that loads next to the game. `build.bat` builds it with the Visual Studio 2022 C++ tools (32-bit).
- `apworld/`: the Archipelago world. The rules per level are in `apworld/logic_table.csv`, see `apworld/README.md`.
- `release/`: the installer, and the script that packs a release. `INSTALL.md` goes into the zip as `README.txt`.
- `practice.bat`: starts a separate copy of the game with every level open and a panel to switch the locks. It expects that copy in `testgame/`.
- `glitched-test.bat`: the same copy, but it starts one level or collectible after another with only what a glitched route in `logic_table.csv` needs,
  and marks the route when you make it. It can also test what the collectibles need in normal logic. The results go to `apworld/glitched_results.csv`.
- `check_public.py`: run before every push. It checks every file in the whole history against the game's own files, and for private details.

While the mod is installed, the game uses its own save folder, and it doesn't write to Steam Cloud, achievements or leaderboards.

## License
The code in this repository is under the [MIT License](LICENSE). That does not cover Quantum Conundrum itself, which belongs to its owners.

The six circles that the mod draws in the main menu follow the Archipelago logo, © 2022 by Krista Corkos and Christopher Wilson, licensed under [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/). `prototype/menu.h` draws them in code, inside the Q of the game's own logo. The client's icon (`apworld/tools/icon.svg` and `apworld/quantum_conundrum/icon.png`) follows the same logo, with darker colors and a symbol in each circle. These designs are under CC BY-NC 4.0, not under the MIT License.

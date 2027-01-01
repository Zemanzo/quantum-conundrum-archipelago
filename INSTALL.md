# Installing Quantum Conundrum for Archipelago

You need:
- Quantum Conundrum on Steam, on Windows. The DLC is optional.
- Archipelago 0.6.3 or newer (tested with 0.6.8): https://github.com/ArchipelagoMW/Archipelago/releases
- `QuantumConundrum-Archipelago-<version>.zip` from https://github.com/Zemanzo/quantum-conundrum-archipelago/releases

There are two parts: the mod, which goes into the game folder, and the APWorld, which goes into Archipelago.
Everyone who plays needs both. Someone who only generates the multiworld needs just the APWorld.

Unpack the whole zip into a new folder first. Don't run anything from inside the zip.

## Part 1: the mod
Close the game, then choose A or B. Both put the same mod in the same place.

### A. With the installer
1. Double-click `install.bat`. It looks for the game in your Steam libraries, shows the folder it found, and asks before it changes anything.
2. If it can't find the game, drag the "Quantum Conundrum" folder onto `install.bat`.

`install.bat` only starts `install.ps1`. Both are plain text, so you can open them in Notepad to see what they do.

### B. By hand, without running a script
1. In Steam, right-click Quantum Conundrum and choose Manage > Browse local files. The game folder opens.
2. In that folder, open `Binaries`, then `Win32`. You are in the right place if you see `TryGame-Win32-Shipping.exe`.
3. Look for a file called `dinput8.dll`. The game doesn't come with one. If there is one, it belongs to another mod (or to an older version
   of this one). Another mod that uses this file can't be combined with this one, so stop here or remove that mod first.
   To update this mod, see Updating below.
4. Copy `dinput8.dll` from the unpacked zip into `Win32`. That is the whole mod.
5. Optional, to keep your own key binds: the mod gives the game its own settings folder, which starts with the default settings.
   To start with yours, do this before you start the game with the mod for the first time:
   - Go back to the game folder (the one with `Binaries` in it) and make a new folder called `playuser`.
   - In `playuser`, make a folder `My Games`, in that a folder `UnrealEngine3`, and in that a folder `TryGame`.
   - Open your Documents folder, and in it `My Games\UnrealEngine3\TryGame`. Copy the `Config` folder from there into the new `TryGame` folder.
     Copy it, don't move it.

With A and with B, the settings that the game keeps in your save, such as the mouse sensitivity, start at their defaults. Set them again in the game's menu.

## Part 2: the APWorld
Double-click `quantum_conundrum.apworld`, and Archipelago installs it.
Or do it by hand: copy `quantum_conundrum.apworld` into the `custom_worlds` folder of Archipelago, which is usually `C:\ProgramData\Archipelago\custom_worlds`.

If the Archipelago Launcher was open, close it and start it again.

## Making a multiworld
1. In the Archipelago Launcher, click "Generate Template Options". That makes `Quantum Conundrum.yaml` in `Players\Templates`, in the Archipelago folder.
2. Copy that file into `Players`, open it in a text editor, and fill in your name and options. Every option is explained in the file.
   Turn on a DLC only if you have it installed.
3. Put the files of the other players in `Players` too, and click "Generate" in the launcher. The result is a zip in `output`.
4. Upload that zip at https://archipelago.gg/uploads and create a room there. Generate on your own computer: the website itself doesn't have this game.

## Playing
1. Start the game from Steam as usual. With the mod installed, the main menu has the six Archipelago circles in the Q of the logo.
2. In the Archipelago Launcher, start "Quantum Conundrum Client". Fill in the address of your room at the top, and connect with the name from your YAML.
3. The client says "Quantum Conundrum connected". Go to Level Select in the game and pick an open level.

Type `/game` in the client to see whether it found the game, and `/levels` for the levels you can play.

The goal is to beat the final level, "Only A Minor Setback Pt.II" by default. It opens when you have found enough Science Juice, by default 12 of 20.
Level Select puts a gold frame around the final level and shows how much you have. The options `final_level`, `science_juice_available` and
`science_juice_percentage` change this.

## Your own save
While the mod is installed, the game keeps its saves and settings in `playuser`, inside the game folder.
The mod doesn't touch your normal save, Steam Cloud, achievements or leaderboards, and the game uses them again after you uninstall.

## Updating
Close the game and unpack the new zip.
- Installed with A: run the new `install.bat`.
- Installed with B: copy the new `dinput8.dll` over the old one.

Replace `quantum_conundrum.apworld` in the same way as in part 2. Your saves in `playuser` stay. Finish a running multiworld with the version it was made with.

`install.bat` and `uninstall.bat` only work on a mod that `install.bat` installed. They leave a `dinput8.dll` that you copied by hand alone.

## Uninstalling the mod
Close the game first.

### A. With the uninstaller
Double-click `uninstall.bat`. It removes what the installer added, but keeps your Archipelago saves in `playuser`.

### B. By hand
This works however you installed the mod.
1. Open the game folder as in part 1, and go to `Binaries\Win32`.
2. Delete `dinput8.dll`, and also `qcap.log` and `qc_archipelago.json` if they are there. The game is back to normal now.
3. Your Archipelago saves are still in `playuser`, in the game folder. Delete that folder if you don't need them any more.

The mod doesn't change any of the game's own files, so you don't need "Verify integrity of game files" in Steam.
To remove the APWorld, delete `quantum_conundrum.apworld` from `custom_worlds`.

## If something doesn't work
- No circles in the main menu: `dinput8.dll` is not in `Binaries\Win32`, or a virus scanner removed it. The mod isn't signed, and it loads into the game
  the way many mods do, so a scanner can be suspicious of it. You can build it from the source yourself, see the README on GitHub.
- The client doesn't find the game: the mod and the client talk over port 38200 on your own computer. Restart the game, and check that no second copy is running.
- Anything else: open an issue at https://github.com/Zemanzo/quantum-conundrum-archipelago/issues and describe what happened.
  `Binaries\Win32\qcap.log` helps. Read through it first, because it can contain folder names from your computer.

## Credits
This mod is not affiliated with the makers of Quantum Conundrum or with Archipelago. The code is under the MIT License, see LICENSE.txt in the zip.
The six circles in the main menu and in the client's icon follow the Archipelago logo, (c) 2022 by Krista Corkos and Christopher Wilson, CC BY-NC 4.0
(https://creativecommons.org/licenses/by-nc/4.0/). They were changed to fit the menu, and got symbols and darker colors in the icon.

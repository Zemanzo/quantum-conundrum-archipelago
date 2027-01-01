# Quantum Conundrum for Archipelago (early version)
- `quantum_conundrum/`: the world. `python build.py` packs `quantum_conundrum.apworld`.
- `quantum_conundrum/data.py` is generated: `python tools/make_data.py tools/levels.json <TryGame folder>`.
- `quantum_conundrum/icon.png` is the client's icon in the Launcher, made from `tools/icon.svg` at 256 x 256. We drew it ourselves: it follows the Archipelago logo (see the license in the main README) and holds no files from the game.
- Test it in `../testap`, a copy of the Archipelago generator: `bash gen.sh <name> "<yaml lines>" <seeds>`.

Lockable things are listed in `quantum_conundrum/locks.py`: each has its own item and YAML option. A seed starts with three
levels you can finish, what they need, and a few more levels that open up with items that are found early.

## Filling in logic_table.csv
One row per level. `contains` is only information. `normal logic` is what the randomizer expects for every check of the level:
prefilled with nearly everything the level contains, so it is stricter than the game. Take out what you don't need.
`normal collectible` is the same for picking up the collectible; leave it empty when that needs the same as finishing the level.
The four `glitched` columns are used on top of that with `logic: glitched`.
- Words: `fluffy`, `heavy`, `slow`, `reverse`, `safes`, `furniture`, `light`, `birds`, `weighted`, `glass`, `fans`, `beams`, `pads`, `ids`, `dollis`, `buttons`, `levers`, `vats`, or `none` when nothing is needed.
- `buttons` are the ones you press by hand, `levers` are pulled and mostly open the exit. In a level that only has levers, `buttons` means those too.
- A level with "glitched is very hard" in its notes keeps normal logic by default, see `glitched_exclude`.
- `ids` is for putting a dimension battery in its receptacle, also putting one back. Grabbing one needs nothing, and one that starts in the
  receptacle works without `ids` until it is taken out.
- `+` for things needed together, `or` for another way: `fluffy + safes or slow`.
- An empty glitched cell keeps the normal logic for that check (`glitched collectible` then uses `normal collectible`). `-` means the level has no collectible.
- `glitched goal time` and `glitched goal shifts` only matter when those checks are turned on in the YAML.
- `same` works like an empty cell, in every column except `normal logic`, to show that you didn't forget it.
- `notes` is free text and is ignored. Things whose lock is off in the YAML are ignored too.

`python build.py ../testap/custom_worlds` reads the table, and names the level if it doesn't understand a cell. A new seed is needed to use changes.

## Options for the levels
- `level_locks`: `levels` (one item per level), `wings` (one item per wing) or `none` (every level is open from the start, except the final one).
- `glitched_exclude`: levels that keep normal logic when `logic: glitched` is on, by name or number: `glitched_exclude: [Hang Time, 28]`.
  By default that is Kalodiophobia, where the glitched way is very hard. Your own list replaces that, and `[]` uses glitched logic everywhere.

## The goal
You win by beating the final level. It opens when you have found enough Science Juice, and it has no checks of its own.
- `final_level`: `minor_setback` (Only A Minor Setback Pt.II) or `random_level` (any level in your seed).
- `science_juice_available`: how much there is to find, 20 by default. It takes the place of filler, so you get less when your other options leave less room.
- `science_juice_percentage`: how much of that opens the final level, 60 by default and rounded up. That makes 12 of 20.

The level select has a gold frame around the final level and shows how much Science Juice you have and need. The pause menu and `/levels` in the client show it too.
`levels_to_finish` is gone. Seeds that were made with it still work.

## DeathLink
`death_link: true` (off by default) kills you when someone else with DeathLink dies, and the other way around. A death that comes in while the game is paused or loading
waits until you can play again, and in the main menu nothing happens. Type `/deathlink` in the client to turn it on or off while you play.

| Number | Level | Wing |
|---|---|---|
| 1 | Hall Of Wonders | Blue Wing |
| 2 | A Shift In Perspective | Blue Wing |
| 3 | Huckin' Stuff | Blue Wing |
| 4 | Air Raising Scheme | Blue Wing |
| 5 | A Fluffy Journey Of Discovery | Blue Wing |
| 6 | Kalodiophobia | Blue Wing |
| 7 | A Weighted Decision | Blue Wing |
| 8 | Stairway To Fluffy | Blue Wing |
| 9 | Needle In A Haystack | Blue Wing |
| 10 | Is This The Real Life, Is This Just Fan-tasy? | Blue Wing |
| 11 | Springing To New Heights | Blue Wing |
| 12 | Mind The Gap | Blue Wing |
| 13 | Around The World | Blue Wing |
| 14 | A Minor In-Conveyance | Blue Wing |
| 15 | End of the Beginning | Blue Wing |
| 16 | Our Safes Will Blot Out The Sun | Yellow Wing |
| 17 | Ticket To Ride | Yellow Wing |
| 18 | Do The Robot | Yellow Wing |
| 19 | Hang Time | Yellow Wing |
| 20 | It's Slow Throwing From Here On Out | Yellow Wing |
| 21 | Cat's In The Cradle | Yellow Wing |
| 22 | Is It Safe To Ride? | Yellow Wing |
| 23 | Time Weighs Heavy Upon Us All | Yellow Wing |
| 24 | The Odds Are Stacked Against You | Yellow Wing |
| 25 | Robot Block Party | Yellow Wing |
| 26 | A Boost Of Confidence | Yellow Wing |
| 27 | Manhattan Transfer | Yellow Wing |
| 28 | Catch And Release | Yellow Wing |
| 29 | H-O-R-S-E | Yellow Wing |
| 30 | What Goes Around... | Yellow Wing |
| 31 | The Path To Higher Learning | Yellow Wing |
| 32 | Land of misfit DOLLIs | Yellow Wing |
| 33 | Reversal Of Fortune | Red Wing |
| 34 | The Safe-est Way To Travel | Red Wing |
| 35 | Lament Of The Flightless Bird | Red Wing |
| 36 | Going Up? | Red Wing |
| 37 | The Greatest Puzzle In The World... Tribute | Red Wing |
| 38 | A Course Of Matter | Red Wing |
| 39 | Not Your Typical Sushi Bar | Red Wing |
| 40 | Through The Glass Flooring | Red Wing |
| 41 | Nothin' But Vat | Red Wing |
| 42 | Whoever Belt It, Dealt It | Red Wing |
| 43 | Flipping Out | Red Wing |
| 44 | Robot Transfer | Red Wing |
| 45 | I Saw The Sine | Red Wing |
| 46 | Couch Surfing | Red Wing |
| 47 | Choose Wisely | Red Wing |
| 48 | Sine Language | Red Wing |
| 49 | Beginning Of The End | Red Wing |
| 50 | Only A Minor Setback | Uber-IDS |
| 51 | Only A Minor Setback Pt.II | Uber-IDS |
| 52 | A Bird in the Hand | The Desmond Debacle |
| 53 | The Mad Ladder | The Desmond Debacle |
| 54 | Stamp of Approval | The Desmond Debacle |
| 55 | Domo Arigato | The Desmond Debacle |
| 56 | Elevator Shafted | The Desmond Debacle |
| 57 | The Aviary Overlord | The Desmond Debacle |
| 58 | All the King's Men | Ike-aramba! |
| 59 | Thread the Needle | Ike-aramba! |
| 60 | Get Up With the Get Down | Ike-aramba! |
| 61 | Vat Chance | Ike-aramba! |
| 62 | All We Need Now Are Sharks | Ike-aramba! |
| 63 | Fire and Ike | Ike-aramba! |

Not included yet: the hub's collectible.

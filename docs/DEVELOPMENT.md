# Toy Story 2 Splitscreen: development notes

The full list of settings, the source layout and how to build. The addresses
the mod uses, with what each does in the game, are in `ADDRESS.md`.

## Settings

`ToyStory2Splitscreen.ini`, next to the `.asi`. The default ini has
`LogLevel`, `Mode` and `[Input]`; any other key can be added, and a missing
key takes its default.

| Key | Values | |
|---|---|---|
| `[General] LogLevel` | `error`, `warn`, `info`, `debug` | |
| `[Split] Mode` | `auto`, `horizontal`, `vertical`, `grid` | |
| `[Split] MinViews` | `1` to `8` | The fewest views shown, for testing the split with fewer devices. |
| `[Players] Missions` | `coop`, `solo` | Timed missions and races. `coop`: the player who starts one owns it (its timer, its token), the others help: they collect its items and can block the race car. `solo`: the race car collides with its racer only. |
| `[Debug] WatchCollision` | `0`, `1` | Logs every change to the level's collision objects with the part of the frame that made it, then which game instructions use the first object touched in play. |
| `[Debug] WatchCreatures` | `0`, `1` | Logs every hit on and event of a creature with the player whose code made it, the player each creature's update runs as, and each frame's changes to the creature records. |
| `[Debug] WatchParticles` | `0`, `1` | Logs each place in the game's code that makes particles (`ParticleAdd`, `SpawnParticle`), once per level for each of: made, or not made because it is far from every camera, with the player it ran as. |
| `[Debug] WatchSurface` | `0`, `1` | Logs each player's surface value (0x52B81C, which level 2 tests for its X and pump) whenever it changes, with his position and the two values the X also tests; and each spring throw in level 13 with every player's contact flags on its object. |
| `[Debug] WatchVars` | addresses | Comma-separated hex addresses of 4-byte game variables, e.g. `0x52F7D8,0x52F7C0`; logs each change, seen before or after each run of the level script, with the run and its player. |
| `[Debug] WatchHurt` | `0`, `1` | Logs each time the game hurts a player (`PlayerHurt`): the place in the game's code that called it, the player it ran as and his health. |
| `[Debug] JoinOnPlayer1` | `0`, `1` | `0` when missing. `1`: a player who joins appears where player 1 is (for testing). `0`: at the level's start point. |
| `[Input] Up` ... `Select` | SDL gamepad input names | One line per game control, named as in the game's control configuration: `Up`, `Down`, `Left`, `Right`, `Jump`, `Fire`, `Spin`, `CameraLeft`, `CameraRight`, `VisorToggle`, `TargetLock`, `Menu`, `Cancel`, and `Select`, e.g. `Jump=south`. |

The keyboard uses the keys set in the game's own options.

## Source layout

| Folder | Holds |
|---|---|
| `src/game/addresses/` | The exe's addresses, one file per system (`addresses.hpp` includes them all). |
| `src/game/levels/` | Each level's own addresses: its script's area sections, owned events and the code its hooks patch. |
| `src/mod/players/` | The rules for several players, one file per system (`shared.hpp` lists them). |
| `src/mod/levels/` | Hooks only one level needs, one file per level that has any. |
| `src/mod/` | The views, input, logs and the mod's entry point. |
| `src/core/`, `src/common/`, `src/hook/`, `src/input/` | Helpers: join slots and view layouts, settings and log, hooking, gamepads. |

To support a new level: add `src/game/levels/levelN.hpp`, a
`src/mod/levels/levelN.cpp` only if it needs its own hooks, and its one line
in `kLevels` (`src/mod/levels/levels.hpp`), with the script variables kept
per player (level 10), a call made before each view is drawn (level 11) and
the place its boss fights in (`levelNInZone`) when it needs them. An area section that tests
`kPlayerArea` instead of `kCameraArea` names it as its last field (levels 8,
10 and 11).
Files are named by the order the levels are played; the game's own number
(`kLevel`) is in the file's first comment when it differs (the bosses).

## Building

Visual Studio 2022 (v143), Win32. `python tools/gen_project.py` rewrites the
project files after a source file is added or removed. The post-build step
copies `SDL3.dll` next to the mod and, when `%TS2_GAME_DIR%` is set, the mod
and `SDL3.dll` to that folder.

The version is set in `src/common/version.hpp` (the numbers and the same as
text); `src/mod/version.rc` writes it into the `.asi`'s file properties.

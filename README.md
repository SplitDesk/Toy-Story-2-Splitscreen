# Toy Story 2 Splitscreen
<sub>Andy's House</sub>
<img width="1920" height="1080" alt="image" src="https://github.com/user-attachments/assets/84711f33-ee4e-485e-ac04-bcdc51471f35" />
<sub>Al's Penthouse</sub>
<img width="1920" height="1080" alt="image" src="https://github.com/user-attachments/assets/893a1fcb-a185-4e35-bdf3-a4d0d40f934d" />


A mod that adds splitscreen multiplayer to the PC version of
Toy Story 2: Buzz Lightyear to the Rescue.

## Features

- Each player has his own Buzz, view, HUD, health and lives.
- Coins and tokens are shared, and a boss fights the players in its arena.
- Gamepads through SDL3: PlayStation, Xbox, Nintendo Switch and more.

## Requirements

The English PC release of the game (`toy2.exe`, 1,290,290 bytes) with the
Direct3D renderer. The mod turns itself off on any other version.

## Installation

1. An ASI loader:
   - Recommended: [ToyStory2Fix](https://github.com/RibShark/ToyStory2Fix),
     whose `dsound.dll` loads `.asi` files from the game's
     `scripts` folder.
2. Download [ToyStory2Splitscreen](https://github.com/SplitDesk/Toy-Story-2-Splitscreen/releases).
3. Extract `ToyStory2Splitscreen.asi`, `ToyStory2Splitscreen.ini` and
   `SDL3.dll` together into the folder your ASI loader reads.

## How to play

- On the title screen, the device whose jump button skips it becomes player 1
  (a gamepad or the keyboard).
- The other players join by pressing jump or Start on their pad, in
  the menus or in a level.

## Limitations

- Progress is saved from the player with the most lives (his lives and
  health).
- With many players the game's effects can run out (it has room for 64
  particles and 64 drawn objects): some effects vanish and, rarely, a Buzz
  is not drawn.

## Credits

- [SDL](https://github.com/libsdl-org/SDL)
- [Microsoft Detours](https://github.com/microsoft/detours)
- [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) by ThirteenAG

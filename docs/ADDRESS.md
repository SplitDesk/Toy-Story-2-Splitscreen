# toy2.exe addresses

## Build

| Item | Value |
|---|---|
| File | `toy2.exe`, English PC release, 1,290,290 bytes |
| PE timestamp | 0x381979B4 (1999-10-29) |
| SHA-256 | `023eb6a9459443b34d24cf685591bfeb3b95e1acf579405f6d8fa4407ccbdaf0` |

## Key

| Mark | Meaning |
|---|---|
| `Name` | The constant in `src/game/addresses/` (by system, all included by `src/game/addresses.hpp`); `levelN::Name` is in `src/game/levels/levelN.hpp`. |
| *Name* | A name the mod does not use. |
| *(inferred)* | Deduced from how the game uses it; everything else is read from the disassembly or a test log. |

## General

| Address | Name | Description |
|---|---|---|
| 0x401000..0x4DBD4B | `kCodeBegin`, `kCodeEnd` | The exe's code (`.text`). |
| 0x4DF000..0xE4ED34 | *kDataBegin*, *kDataEnd* | The exe's variables (`.data` with its uninitialised part). |
| 0x534554 | `kRenderMode` | int16: 1 native software renderer, 2 Direct3D (`kRenderModeD3D`); 0x4909E0 branches on it. |
| 0x884484 | `kSoftwareRender` | int, non-zero while the software renderer draws (0x4B2C80, 0x4B2DE0 branch on it). |
| 0x88278C | `kLevel` | int current level: the game's number, `kLevelOrder`'s entry for the level slot `kLevelSlot` (0x4986F3..0x498701, 0x49DB58..0x49DB66). |
| 0x52AD8A | `kLevelSlot` | int16 the level's slot, in the order the levels are played. |
| 0x50268C | `kLevelOrder` | int[] the game's level number by slot: 1, 2, 6, 4, 5, 3, 7, 8, ... 15. The third level played is the game's level 6 (boss 1), the sixth its level 3 (boss 2). |
| 0x52F2D4 | `kFrameTicks` | int game ticks (1/60 s) in the current frame; set by *FrameLimit*. |
| 0x52B818 | *kPaused* | int16, non-zero while paused. |
| 0x49E180 | `kLevelScriptCall` | *LevelFrame*'s `push ecx; call LevelScript`, the call at 0x49E181 (`kLevelScriptCallAt`). |
| 0x52B7DC | `kExitState` | int16 why the level loop ends: 0 running, 1 a token ended the level (0x4A188F, 0x49FF85), 2 the player died (`kExitDied`; `PlayerHurt`: a fall 0x407302, health below 0 0x4073E2), 5 exit level (0x49F929). The loop ends once it is set and `kFadeTimer` is 0 (0x49DC4B). After `kExitDied` it runs `PlayerRestart` while `kPlayerLives` is not 0 (0x49DCAA..0x49DCB3) and starts again at 0x49DBD6; otherwise the game is over (0x49DCD0). |
| 0x49DC87 | `kDeathBranch` | `mov ax, [kExitState]`, the level loop's first read after it ends. |
| 0x52F2DC | `kFadeTimer` | int16, counted down by `kFrameTicks` to 0 by `FrameTimers` (0x4A2BBE). While `kExitState` is set, passing below 0x2E (`kFadeBlackTicks`) fades to black with the writes of FadeTo(0, 0, 0, 6) (0x4A2BD4..0x4A2C06). The death sets 0x78 (0x4073EA) or 0x2E (0x40730B); the level loop's start sets 0x5A (`kFadeStartTicks`, 0x49DC3A) with FadeTo(0x80, 0x80, 0x80, 6) (0x49DBDB..0x49DC43, returning to 0x49DC48, `kLevelLoopFadeIn`). |
| 0x52F2DA | — | int16 shake, with 0x52EF44 and 0x52EF46 (0x49E9AE). |
| 0x4FE788 | `kSinTable` | int16[4096] sine: 4096 steps per turn (`kAngleTurn`), 16384 = 1 (`kSinOne`). |

## Game flow

| Address | Name | Description |
|---|---|---|
| 0x500E58 | — | The control configuration screen's rows (0x49C4B4): {int bit, name} for up 0x10, down 0x40, left 0x80, right 0x20, jump 0x4000, fire 0x8000, spin 0x2000, camera left 0x100, camera right 0x200, visor toggle 0x400, target lock 0x800, menu 0x8, cancel 0x1000 (`gameinput`). 0x0001 is not listed; the default keys (0x414F4A..0x415032, through 0x415180) give it X, as cancel. |
| 0x49EBA0 | `MapPadActions` | () `kPadActions` = `kPadNow` & 0xFFF, plus 0x8000, 0x4000 and 0x2000 for the buttons the layout chosen by 0x52F0CC & 0x3F gives them (table 0x503860, 3 words a layout; layout 0 keeps them; 0x52F0CC is 0xC0 at start, 0x49D973). |
| 0x49DFE0 | `LevelFrame` | () the level loop's frame while `kPaused` is clear (0x49DC74). It maps `kPadNow` into `kPadActions` (0x49E103) and keeps the last three frames' actions (0x49E0CF); its render reads the next controls (*ReadPad*). |
| 0x49E330 | `PauseFrame` | () the level loop's frame while `kPaused` is set (0x49DC7B): the pause camera, `HudBuild` (0x49E5EB), RenderFrame (0x49E5F7) and `PauseMenu` (0x49E5FF). |
| 0x49F4B0 | `PauseMenu` | () the pause menu's controls from `kPadNow` and `kPadPrev`. Closing (Start 0x49FA2C, continue 0x49F5F4) clears `kPaused`, restarts the music (0x47D880) and puts `kPauseCamera` back into `kCamera` (0x49FA83); exit level sets `kExitState` 5 (0x49F929). |
| 0x52B818 | `kPaused` | int16, nonzero while paused. *LevelFrame* sets it on a new press of Start (0x49E2C7), with `kPauseMenuPage` 0, `kPauseCameraTimer` 0xEC4 (`kPauseMenuTicks`), `kPauseCamera` from `kCamera` and sound 0x3D (`kMenuOpenSound`); it also stops the music (0x436D40). |
| 0x52ADB0 | `kPauseMenuPage` | int16: 0 the menu, 1 camera mode, 2 volume control, 3 "are you sure?" (no, yes; `kPauseConfirmPage`), 4 "continue", "exit game" (Select, 0x49F4E6; `kPauseExitGamePage`). Exit level (0x49F6B0) and exit game (0x49F9D8) open page 3; its "no" goes back to page 0 (0x49F8E5), its "yes" closes the menu (0x49F90D) and sets `kExitState` 5 (0x49F929). `HudBuild` draws pages 0..4 (0x4A0070..0x4A021B). |
| 0x49F95E | `kQuitFade` | Last of page 3's "yes" writes: it fades the screen to black itself, not through `FadeTo`: `kFadeTarget` 0 (0x49F942..0x49F950), `kFadeSpeed` 6 (0x49F957), `kWaterDepth` -1 (0x49F95E, `mov word [0x557A9C], 0xFFFF`), with `kFadeTimer` 0x2E (0x49F939) and 0x52F340 bit 2 (0x49F932). |
| 0x52B7E4 | `kPauseMenuItem` | int16 the selected line of the page (0x49F542, 0x4A0066). |
| 0x830D50 | `kExitGame` | int, set when exit game opens page 3 (0x49F9E8), cleared by its "no" (0x49F8FB); the level loop then leaves the game, not the level (0x49DC9D). |
| 0x529E48 | `kMenuPulse` | int16 the selected line's pulse: `PauseFrame` adds `kFrameTicks` within 0x3F while it is below 100 (0x49E330..0x49E350); opening the menu clears it (0x49E2C0). |
| 0x401FB0 | *QueueText* | (y, text, a, b, c, wide) queues a line of text centred on x 0xA0 (0x100 when wide is set), 8 per character (0x401FC2..0x401FDD); `HudBuild` draws its menus with it. |
| 0x4A3810 | `SoundAt` | int (sample, int, int, const int* at) starts a sound at a position, measured from the listener (0x4A3814..0x4A38E4); `StartSound`'s positioned sounds (0x49E82B) and 0x49E9D0 call it. |
| 0x4A3C80 | `SoundAtObject` | int (int, sample, int, int, const int* at, int) starts a sound at a position (none when null, 0x4A3C8A), measured from the listener; the creatures' and talks' sounds: 0x49EA60, 0x49EA90, 0x4A1CE0, 0x4A1E60. |
| 0x47D880 | `MusicRestart` | (track) stops the music (0x436D40) and plays the track from its start (0x413150, which opens it from the audio folder, 0x413184); `PauseMenu` calls it on closing (0x49F610, 0x49F995, 0x49FA57). |
| 0x830CC8 | `kPauseCameraTimer` | int, counted down by `PauseFrame` (0x49E3CD); `HudBuild` draws the pause menu only while it is nonzero (0x49FFD7). |
| 0x830CB0 | `kPauseCamera` | `kCamera` when the pause began (0x49E2E9), put back on closing (0x49FA83). |
| 0x49E660 | `StartSound` | (sound, at) plays a sound at a position or, with null, everywhere (0x49E2BE, 0x4A1948). Pause menu: 0x3D opening (`kMenuOpenSound`), 0x3E choosing or closing (`kMenuSelectSound`, 0x49FA41). |
| 0x49D910 | *GameFlow* | Front end, level load and the level loop (0x49DC4B..): calls *LevelFrame* or *LevelFramePaused* by *kPaused*. |
| 0x4381F0 | *FrontEnd* | Calls the splash screens (0x438520) and *TitleScreen*. |
| 0x437FB0 | *TitleScreen* | "press jump": a new press of Cross (0x4000 in `kPadNow`) after 30 ticks sets 0x53E4A8 to 2 and calls `MainMenu`; with 0x830C88 = −1 it goes to `MainMenu` at once. |
| 0x437C40 | `MainMenu` | () returns 1 to go back to the title screen. |
| 0x49EC00 | `TiltObject` | (object, node, angle, ?, min, max, speed) tilts a level object by where the player stands on it, while he stands on it (0x49EC2E) and does not hang from it; measures him from `kPlayer` (0x49EC87, 0x49EC90); returns the new angle. Level 1's balance board (0x4183BA). The meaning of the 4th and last three arguments is *(inferred)* from the call. |
| 0x54DEA0 | `kCameraArea` | int area the camera of the view drawn last is in, set by `RenderFrame` (0x440FE8, 0x44107C, 0x44116A); the level scripts run a section per area. Some creature updates read it too: type 26's (0x420AF0, level 7's boss) fires (0x420B4F) and sets the boss health bar's HUD timer 0x52C832 (0x420EA4..0x420EB4) only in area 4. |
| 0x54DE9C, 0x554038, 0x54DD6C | `kScreenColour` | int16 red, green, blue of the screen fade laid over the screen by `DrawScreenFade`, none while all are 0x80; in `kPlayerState`. |
| 0x52ADB8, 0x52AD8C, 0x52C820 | `kFadeTarget` | uint8 target colour of the screen fade, set by `FadeTo`; in `kPlayerState`. |
| 0x529E50 | `kFadeSpeed` | uint8 speed of the screen fade; in `kPlayerState`. |
| 0x557A9C | `kWaterDepth` | int16 depth of the player's camera under water, -1 when not (0x4A3307, 0x4A3356); in `kPlayerState`. |
| 0x4A1BB0 | `FadeTo` | (red, green, blue, speed) starts a screen fade and resets `kWaterDepth`. |
| 0x4A1BE0 | `FadeStep` | () moves `kScreenColour` toward `kFadeTarget` by `kFadeSpeed` and `kFrameTicks`. |
| 0x4A2960 | `FrameTimers` | () the level's frame timers, the fade to black when the level ends (0x4A2BED..0x4A2C06) and `FadeStep` (0x4A2C0F); *LevelFrame* calls it once a frame (0x49E307). |
| 0x4058A6, 0x4058C3, 0x4058FE, 0x40592B | `kCameraFades` | Return addresses of `CameraUpdate`'s `FadeTo` calls. |
| 0x4A32EC..0x4A336A | *PlayerStep4A2D80* | Sets `kScreenColour` to the water colour (0x830D2C, 0x830D2D, 0x830D20) while the camera is below the water surface (0x53C628), and to 1 when it comes out (ebp = 1 from 0x4A2D90). |
| 0x4A1B00 | `LevelScript` | (level), first instructions `mov eax, [esp + 4]; dec eax`: the level's script, by level (0x4A1B0A, level 1: 0x417680); *LevelFrame* calls it with `kLevel` after `PlayerCollideCreatures` (0x49E181). It tests and moves the player in `kPlayer` (0x4177D1: the crib's locks are hittable while he is inside, x at least 0x4C274) and advances its timers by `kFrameTicks`. |
| 0x49DFE0 | *LevelFrame* | One unpaused level frame: input mapping, player, camera, world, HUD, render. |
| 0x49E330 | *LevelFramePaused* | One paused level frame. |
| 0x414720 | `LevelStart` | int (level) level start: resets the level's state, the HUD and the camera; the level loop leaves the level when the result is not 0 (0x49DBCE; the result is ebp, 0x414A70). |
| 0x4909E0 | `FramePump` | Called inside `RenderFrame` (0x4411B6): quit check, window messages, debug keys F3..F6, *ReadPad*, `ScreenMetrics`. |
| 0x490860 | *FrameLimit* | (wait) frame limiter; sets `kFrameTicks`. ToyStory2Fix points its three call sites (0x44190B, 0x4419F6, 0x49BBE2) at its own limiter. |
| 0x449090 | *EmptyStub* | A lone `ret`, called before every `RenderFrame`. |

## Player

| Address | Name | Description |
|---|---|---|
| 0x52F300 | `kPlayer` | The player object: +0x00 int x, y, z (y points down); +0x0C int16 pitch, yaw, roll. Buzz faces (sin yaw, cos yaw) in x and z (0x403491). |
| 0x52F340 | `kPlayerFlags` | uint16; bit 0 visible, bit 2 (`kPlayerHeld`) limits the actions to 0x309 (`kHeldActions`, 0x49E108, 0x49E124). *LevelFrame* does the same while `kExitState` is 0 and `kFadeTimer` is above 0x3C (`kFadeHoldTicks`, 0x49E111). |
| 0x52F34A | `kPlayerWord34A` | int16 cleared by *LevelFrame* before `PlayerPostUpdate`. |
| 0x52F34C | `kRestartPoint` | int x, y, z and int angle (0x52F358) of the restart point, 0x10 bytes; `PlayerRestart` puts Buzz there (0x41411E..0x41417C), `PlayerStep4A28F0` sets it (0x4A2942..0x4A295A). `LevelStart` sets it to the level's start point: *PlayerInit* 0x433D50 (called at 0x414944) puts Buzz at the start in the table 0x4F59A4 and copies it here (0x433DA2..0x433DE3). |
| 0x559E80 | `kHangObject` | int movable collision object the player hangs from, -1 when none: set in `PlayerUpdate` (0x43611D, 0x43620C), read by his collision pass (0x488F13) and the levels' code (0x41C765, 0x41E8C7, 0x49EC00); in `kPlayerState` and `kPlayerHandles`. |
| 0x52B81C | `kPlayerSurface` | int, in `kPlayerState`. `PlayerUpdate`'s 0x434550 sets it from the collision (0x487AB0, 0x4345AF..0x4345B7) or, when `kPlayerSurfaceNext` is not -1, to that (0x434599..0x4345D0), then sets `kPlayerSurfaceNext` to -1 (0x4345D7); at 0..3 it hurts the player (`PlayerHurt`(0, 2) at 0x4346B2, while player +0x94 and +0x98 are 0). `PlayerStep4100F0` also copies `kPlayerSurfaceNext` into it unless -1 (0x410395..0x4103A3); `PlayerRestart` (0x41420A) and `PlayerInit` (0x433E5E) write it. Level 2 tests it for 8, 9, 0xA (the spring) and 0xB (the pump). *(inferred)* what the player stands on. |
| 0x5281A4 | `kPlayerSurfaceNext` | int, in `kPlayerState`: `PlayerStep4100F0` sets it to a touched particle's byte at +4, halved, less 0x5A, while 0x52F38E is not 0 (0x410238..0x41024B; level 2's puddles); `PlayerUpdate` takes it into `kPlayerSurface` and sets it to -1. Read and written only by the player's code (0x41024B, 0x410395, 0x41420F, 0x433E64, 0x434599, 0x4345D7). |
| 0x52F38E, 0x53C64C | `kPlayerWord38E`, `kPlayerWord64C` | int16 and int in `kPlayerState` that level 2 tests with `kPlayerSurface` before its spring and 8/9 tests (0x419119..0x419138: both not 0); meaning not checked. 0x52F38E is 0 while `PlayerStep4100F0` leaves 0x5281A4 alone (0x410238); the spring sets 0x53C64C to 0 when it throws (0x41A157); the pump fills faster while it is below 0 (0x419B26). |
| 0x52F396 | `kPlayerHealth` | int16, 14 when full, below 0 when dead. |
| 0x52F39A | `kPlayerLives` | int16; `PlayerRestart` takes one (0x414155). |
| 0x52EF90 | `kProgress` | The progress kept between levels and in the save: `SaveProgress` (0x4A2C80) writes `kPlayerLives` as a byte at +0x138 and health at +0x144; the level loop's two paths between levels call it (0x453F74, 0x454093), and *LoadProgress* (0x4A2CC0) reads them back at each level's start (0x49DB97). |
| 0x52F3A0 | *kCameraTarget* | The camera's target state, reset from the player by *CameraReset*. |
| 0x53C5D0..0x53C65C, 0x53C660..0x53C680, 0x53C810..0x53C860 | `kPlayerState` | Movement and action state used by *PlayerUpdate*, around the shared pushable blocks. |
| 0x433700 | *PushUpdate* | () called by `PlayerUpdate` at 0x436A78: starts a push on a block whose collision object has `kObjectTouched` and that the player faces (0x433784..0x4337D2), moves every block from `kPushMotion`, then pushes the block in `kPushing`. |
| 0x43383C | `kPushMotion` | `mov eax, [kPushableCount]`: start of *PushUpdate*'s loop that moves every block along its path by `kFrameTicks` (to 0x433A16). |
| 0x53C680 | `kPushables` | The level's pushable blocks: `kPushableCount` (0x53C65C) entries of 0x28 bytes (`kPushableSize`); 0x4335D0 makes them and clears 10 (`kPushableMax`, 0x64 dwords). |
| 0x53C648 | `kPushing` | int index + 1 of the block the player pushes, 0 when none (0x433A1B, 0x433B0B); in `kPlayerHandles`. |
| 0x4335D0 | *PushablesSet* | (list) makes the pushable blocks from a level list; resets the push sound timer 0x53C670. |
| 0x488580 | *ObjectFlags* | (object) the uint16 flags at +0x32 of a movable collision object. |
| 0x4885A0 | *ObjectContact* | (object) the contact pointer at +0x2C, plus 0x20. |
| 0x488510 | *ObjectMove* | (object, x, y, z) moves a movable object's collision instance. |
| 0x488E10 | *ObjectsPass* | (mode) the player's pass over the movable objects (called from 0x484380 at 0x4848FE): carries him on those he stood on (0x488EC2), then clears `kObjectTouched` and `kObjectStoodOn` in every object (0x488ED3). |
| +0x32 | `kObjectFlags` | uint8 flags of a movable collision object: 0x01 `kObjectTouched` (0x483648), 0x02 `kObjectStoodOn` (0x483CBD, 0x4864BC), 0x08 movable, 0x10 `kObjectCarries` (set with 0x02 at 0x4864BC; *ObjectsPass* carries the player by the object's motion when set, 0x488F33, and clears it, 0x4895A8). |
| +0x14 | *kObjectVelocity* | int16 x, y, z of a moving object, set by the level's code after `WorldUpdate` with `SetObjectVelocity`; copied each pass to the motion still to apply at +0x1A (0x488ED5..0x488EF1). |
| 0x488580 | `ObjectFlags` | int (object): a movable collision object's int16 at `kObjectFlags`, with the contact flags (0x488580..0x488592). |
| 0x487900 | `SetObjectVelocity` | (object, x, y, z) sets a movable collision object's velocity (+0x14) and `kObjectMoving`, or clears both when x, y and z are 0 (0x487924..0x487963); nothing when its `kObjectInstance` is 0 (0x48790E). Level 2's duck: 0x419D40, by where it should be less its instance's place (read by 0x4879C0 at 0x419D0E). |
| 0x487970 | `SetObjectSpin` | (object, x, y, z) sets a movable collision object's spin (int16 at +0x20) and `kObjectTurning` 0x08 (0x48797D..0x4879AB); nothing when its `kObjectInstance` is 0. Each pass copies the spin to the turn still to apply (+0x26, 0x488EF5..0x488F0F) and adds that to the object's rotation (int16 at +0x0C, `kObjectRotation`; 0x488D18..0x488D62). Callers: level scripts (level 4's truck 0x41CA37..0x41CB1C, worked out from `kFrameTicks`) and `TiltObject` (0x49EE36). |
| 0x48ACC0 | `MoveObjectPath` | (object, node, int** script, int* timer, int* speed) one step of a movable collision object's path script (level 4 at 0x41C78A and others; callers 0x41C100, 0x420F70, 0x425EB0). Its move commands write the object's velocity directly: `kFrameTicks` × speed toward the target, >> 7 (0x48AF44..0x48AF9F, 0x48B23D..0x48B2A0); when that is 0 they clear the velocity and `kObjectMoving` (0x48AF84 → 0x48B28B). Wait commands count by `kFrameTicks` (0x48B2C7, 0x48B325). |
| +0x30 | `kObjectInstance` | int16 index of the object's collision instance (0x4891CE). |
| 0x80 | `kObjectMoving` | Flag of a moving object: each player's pass moves its instance by the velocity (0x488C50..0x488D11, 0x4891CE..0x48920E). |
| +0x00, +0x04, +0x08, +0x14, +0x1C | `kInstanceMoved` | The dwords of a collision instance a move changes: x, y, z and bounds. |
| +0x2C | `kObjectContact` | Contact pointer written with the flags (0x48364F, 0x483CC4). |
| 0x50A098..0x50A544 | `kPlayerState` | Hand and head positions (0x4011D0), camera and aim state (0x402A10, 0x405860). |
| 0x52AD98..0x52AD9C | `kPlayerState` | Camera (0x4045E0, 0x403450). |
| 0x52B7E8..0x52B818 | `kPlayerState` | Camera path (0x402A10, 0x405860, 0x403450). |
| 0x52B81C | `kPlayerState` | Set to −1 by `PlayerRestart` (0x41420A). |
| 0x52C824..0x52C83C | `kPlayerState` | HUD timers (0x49FD40). |
| 0x52F2E0..0x52F2F0 | `kPlayerState` | HUD slide positions (0x49FD40). |
| 0x52F2FE..0x52F39E, 0x52F3A0..0x52F3D4 | `kPlayerState` | `kPadActionsPrev`, `kPlayer`, restart point, health, lives, camera target; `kCoins` between them is shared. |
| 0x52F39E | `kCoins` | int16 coins, raised by one up to 99 by a coin pickup (0x41020C, 0x4A1641) with a sound at 50 (0x410219, 0x4A164F); the coin talks compare it with 50 (0x49FDEA, 0x4A1DB3). Shared by the players. |
| 0x53E4B8..0x53F750 | `kPlayerState` | `PlayerPostUpdate`'s effect lists (0x43BA80). |
| 0x728698..0x728720, 0x728DA0..0x7295A8, 0x72D298..0x72D2B4 | `kPlayerState` | The collision code's variables around `kCollisionObjects` and `kCollisionInstances`. |
| 0x830C9C..0x830CA4 | `kPlayerState` | Written by `PlayerStep49FB40` and `HudBuild`. |
| 0x830D30 | `kPlayerState` | int Buzz's Y (`kPlayer`+4) at the end of the last frame, written by `PlayerStep4A2D80` (0x4A367E). Entering the water is Buzz's Y greater than the surface's (0x53C628) while this was not (0x4A33B0..0x4A33C4), which spawns the splash and plays its sound. Level scripts set it to the surface height (0x418E8E). |
| 0x830C94, 0x830CC4, 0x830D28 | `kPlayerState` | `kEventChoice`, `kEventState` and the event's 0x830D28 (written by `PlayerStep4A0F80` in event states 3 and 4, 0x4A196A, 0x4A19F8). |
| 0x882920..0x882A20 | `kPlayerState` | Carried and power-up state (0x4A48B0..0x4A5D30) and `kLaserBolts`. |
| 0x882970 | `kLaserBolts` | The player's 4 (`kBoltCount`) laser bolts of 0x2C bytes (`kBoltSize`): +0x24 int16 ticks of flight left, inactive at 0 (`kBoltActive`, 0x4A5C53). 0x4A5C40, run by `PlayerStep4A62A0` (0x4A6362), draws each as a beam (0x4A5CCE) and moves it by its velocity and `kFrameTicks` (0x4A5CF9..0x4A5D1B). |
| 0x882968 | `kShotsLeft` | int the player's laser shots left (`kShotsFull` 6): 6 at a level's start (0x4A48F6); each `PlayerUpdate` (0x4A4910 from 0x436220) sets it to 6 and, while 0x882964 is not 0, takes one for each particle of kind 0x47 or 0x48 with life left (0x4A4924..0x4A4951); firing takes one (0x4A4B48..0x4A4B58). Level 7's locks and boss 2 read 6 as no bolt in flight and then give their creature defs the flags 4, which a bolt particle passes through (0x411C6A). |
| 0x5D2A8C | `kPlayerArea` | int the area Buzz (`kPlayer`) is in, numbered as `kCameraArea`: `RenderFrame` sets it to the camera's area (0x440FED), then to `kPlayer`'s (0x4402B0: 0x43FEF0 from the area it held, or 0x4885C0 with `kPlayer`); `PlayerUpdate`'s 0x435F30 sets it too (0x4360F8, through 0x440260 and 0x43FEF0). Level scripts and creature updates test it (level 8's boss: 0x424279, 0x422690, 0x4228AD). In `kPlayerState`. |
| 0x5D2A94 | `kGrappleTargets` | byte[] the grapple targets on screen: `RenderFrame` (0x440F70) writes the index of each target of the level's list (0x559D5C) its view shows and draws its marker (0x441696..0x441822), then 0xFF (0x441849); the first-person aim (0x4038E0) adds them to its targets while 0x882938 is not 0 (0x403A30..0x403A64). Extent to 0x5D2AB8 (the next address the exe uses) *(inferred)*. In `kPlayerState`. |
| — | `kPlayerState` | *(inferred extents)* The blocks are the ranges the player's functions wrote in a write trace of 8602 frames, widened to their module's variables. |
| 0x830E2C | `kGlowParticle` | int particle index of the glow, −1 when none (0x4A2DDC); in `kPlayerHandles`. |
| 0x50A4DC, 0x50A538 | `kPlayerHandles` | int aim marker particles, −1 when none (0x40211A, 0x402104). |
| 0x50A4DC, 0x50A538 | `kAimMarkers` | The first-person aim markers: the square (created at 0x403BD3) and the marker (0x4041F6). The game ends them with a life of 1 and no handle (0x402104..0x402127), and the glow with a life and sprite of 0 and no handle (0x4A2EC6..0x4A2EDE). |
| 0x445980 | *DrawParticles* | (RenderFrame, each view) draws the particle pool; an entry is drawn only while its life (+0x24) and its sprite byte (+0x2C, `kParticleSprite`) are not 0 (0x4459A4..0x4459B4). |
| 0x882934 | `kPlayerHandles` | Carried object, 0 when none (0x4A5070). |
| 0x436220 | `PlayerUpdate` | (player) per-frame update; called with `kPlayer` at 0x49E13C. |
| 0x4011D0 | `PlayerPostUpdate` | () later per-frame player step (0x49E195); writes the hand and head positions (0x50A098..) and the effect lists at 0x53E4B8..0x53F74D. |
| 0x50A0A0 | `kHand` | int x, y, z where the laser starts, written by `PlayerPostUpdate` each frame: in first person the point (0x5000, 0x1500, −0x3800) from node 0x2F plus `kPlayer`, y less 0x3000 (0x4018BC..0x401922); otherwise `kHandOffset` (−0x85, −0xD3, −6) from bone `kHandBone` 0xF of `kPlayer` through `ModelPoint` 0x43C1C0 (0x401929..0x401953). Both join at `kHandPlaced` (0x40195B). The glow is put there (0x4A2E11..0x4A2E38); the shots are made there by `ParticleAdd`, kind 0x47 at a target (0x4A4A70) and 0x48 straight on (0x4A4B34) (`kShotCallsAt`). |
| 0x52F390 | — | int16 Buzz's animation, picked by `PlayerPostUpdate`: on the ground and slower than 0x200 (0x52F374, 0x52F378), a direction held (`kPadActions` & 0xF0, 0x401243, operand `kMoveTest` 0x401245) gives the moving one (0, 0x4014CC..0x4014DC) unless 0x53C664 is 0x1E; with none, the standing ones (0x401259.., idle state 0x50A098). `kMoveTestBefore` (0x40122E) is on the only path to the test. |
| 0x4A28F0 | `PlayerStep4A28F0` | () updates the restart point (0x52F34C..). |
| 0x4A0F80 | `PlayerStep4A0F80` | () collects the fixed pickups near the player (0x4A1161..): only those with `kPickupNear` set; writes health, lives and `kCoins` (0x52F396..0x52F39E). |
| 0x559D6C | `kPickupList` | Pointer to the fixed pickups: uint16 count, then 0x10-byte records (`kPickupSize`) {int x, y, z, y = 0x80000000 once taken; uint8 type at +0x0C; uint8 flags at +0x0D (`kPickupFlags`): bit 7 `kPickupNear`, bits 0..6 the pickup radius}. `RenderFrame` clears bit 7 in every record (0x441366) and sets it in those it draws near the camera (0x441435, 0x441539). |
| 0x441426 | `kPickupSpin` | In `RenderFrame`'s pickup loop: each pickup of type 0x30 and up near the camera, when not paused, is turned by the frame's ticks (0x4413D2..0x44142D): x by 10, y by 2 × (3 × ((i >> 2) & 3) + 7), z by 2 × ((i & 7) + 4) per tick, for pickup index i (ebx), through 0x4CCD40 (get rotation) and 0x4CCCE0 (set rotation). At 0x441426 (`xor eax, eax; mov al, [esi + 0x0C]`) edx is the new x and the new y and z are on the stack. |
| 0x728720 | `kCollisionObjects` | The level's movable collision objects: 32 (`kCollisionObjectCount`, *ObjectsPass*'s loop ends at 0x728DD0, 0x4895B4) × 0x34 (`kCollisionEntrySize`) bytes (int16 position × 4 at +0x0C, set by 0x488AA0; rotation at +0x14 with flag 0x80 in +0x32, 0x487900; linked instance at +0x30). |
| 0x7295A8 | `kCollisionInstances` | 300 (`kCollisionInstanceCount`, *inferred* from the next variable) × 0x34 bytes: int position at +0, +4, +8; type at +0x2C (8: placed by a collision object, its index at +0x0C). |
| 0x830C90 | `kPickupRespawnTimer` | int ticks until the pickup taken last comes back: set to 0x190 when taken (0x4A15E8), counted down by `kFrameTicks` in `PlayerStep4A0F80` (0x4A10AF), which then restores its y and scale (0x4A10C2). |
| 0x830CC4 | `kEventState` | int the player's event (a token given). `PlayerStep4A0F80` sets 1 on its trigger (0x4A1324), holds Buzz in 1 (0x4A1810), starts the event's cutscene in 2 (`StartCutscene` 0x402290 at 0x4A186E), then sets 3 or 9 (0x4A18A9): 3 when 0x830CAC is not 0, with `kExitState` 1, `kFadeTimer` 1000 and sound 0xA9 (0x4A1885..0x4A189F), which ends the level. Level scripts also set it (0x41B1ED, 0x4207E9, 0x42514D, 0x42BD8A). In 9 `HudBuild` shows "you have collected a token!" (0x49FE2F) and on Jump ends the event: 3 (0x49FF7B) or 0 (0x49FFAD). |
| 0x830C94 | `kEventChoice` | int the choice in event state 9: 0 keep on playing, 1 exit (0x49FE69..0x49FEAD, 0x49FF69).; Down picks 1 (0x49FE57..0x49FE74), Up 0 (0x49FE82..0x49FE9F). State 9 is `kEventMenuState`. |
| 0x49FEFC | `kExitChoiceLineCall` | `push 0x72; call` drawing the event state 9 menu's "exit level?" line; the call is at 0x49FEFE (`kExitChoiceLineCallAt`) and goes to *QueueText* 0x401FB0. |
| 0x4100F0 | `PlayerStep4100F0` | () the player touches the particles near him that have `kParticleTouchable` in `kParticleTouch` (0x410138): picks up the pickups that are particles (tokens dropped by enemies) and is hurt by the harmful ones (`PlayerHurt`, 0x41038D). It measures them from the player raised by `kTouchRaise` (0x410105), x and z in units of 32 and y in units of 64, and adds the squares in 32 bits (0x410142..0x41019A): the sum wraps below 0 and passes for a particle about 1,480,000 or more away. |
| 0x4A62A0 | `PlayerStep4A62A0` | () part of the carried and power-up code (0x4A48B0..0x4A5D30, variables 0x882920..0x88299B). |
| 0x49EEE0 | `PlayerStep49EEE0` | () the player's lighting (0x52F324..0x52F336). |
| 0x4A2D80 | `PlayerStep4A2D80` | () glow particle (`kGlowParticle`). |
| 0x49FB40 | `PlayerStep49FB40` | () particles. |
| 0x410F40 | `ParticlesUpdate` | () updates the particle pool; called by *LevelFrame* after its player functions (returns to 0x49E1AE, `kParticlesFromLevelFrame`). |
| 0x410F5A | `kParticleLoop` | `mov edx, 8` in `ParticlesUpdate`'s loop, after it loads the entry's life; the entry is in esi. |
| 0x40FAE0 | `ParticleAdd` | (11 arguments, *inferred count*) takes a particle, or returns the dummy 0x528168 when the place is far from `kCamera`. An entry is in use while its int16 life at +0x24 (`kParticleLife`) is above 0. |
| 0x529E58 | `kParticles` | The particle pool: 64 (`kParticleCount`) × 0x3C (`kParticleSize`) bytes; +0x00 int32 x, y, z; +0x32 byte (`kParticleTouch`), bit 0x02 (`kParticleTouchable`) lets the player touch it (0x410138). |
| 0x411331 | `kParticleCameraX`, `Y`, `Z` | `ParticlesUpdate` ends a particle farther than 0x190000 (squared, units of 256) from `kCamera` (0x411331..0x41137A: life and +0x2E to 0); it reads the camera's x, y, z through the operands at 0x411332, 0x41133A and 0x411345. |
| 0x40FDF0 | `SpawnParticle` | void* (x, y, z, int, kind) makes a particle of a kind (table 0x4EC948, 0x40FDFB) at a place through `ParticleAdd` (0x41007F). |
| 0x40FAC0 | `ClearParticles` | () clears the pool 0x529E58..0x52AD57 (64 × 0x3C bytes) and its count 0x52AD90; called by `PlayerRestart` (0x41421C) and `LevelStart`. |
| 0x414110 | `PlayerRestart` | () puts Buzz at `kRestartPoint`, takes a life, sets health 14 and clears his state; also clears the particle pool and the shared `kRestartShared`: 0x52F120 (0xA0 bytes) and 0x52AD80, read by `StartSound` (0x49E683, 0x49E671), and the shake 0x52EF44 and 0x52F2DA; also `kPlayerSurfaceNext` (0x41420F), the player's own. Level 12 first sets its own restart point (0x42B2D0). Called only by the level loop (0x49DCB3). |
| 0x4071E0 | `PlayerHurt` | (angle, flags) hurts the player in `kPlayer` unless his health is below 0 (0x4071EA): flag 1 knocks him back along the angle, 2 takes one health and below 0 sets `kExitState` 2 with `kFadeTimer` 0x78 (0x4073E2), 4 is a fatal fall (`kExitState` 2, `kFadeTimer` 0x2E, 0x407302). |
| 0x407440 | `PlayerCollideCreatures` | () for each creature in `kCreatures` the player touches that has bit 0x80 of `kCreatureFlags` (0x407637): sets `kCreatureTalk` (0x40765F), hits it (`CreatureHit`, 0x4076BB) and knocks the player back (`PlayerHurt`, 0x4076C8). *LevelFrame* skips it when health is below 0 (0x49E16C). It measures each creature's touch sphere (`kCreatureSphere`) from the player raised by `kTouchRaise` (0x4074B5), in units of 32, and adds the squares in 32 bits (0x4074D9..0x40752E): the sum wraps below 0 and passes for a creature about 1,480,000 or more away. |
| 0x4086F0 | `WorldUpdate` | () loops over the 64 creature records (0x52C840, 0x9C bytes each), lists those near `kCamera` in *kCreatures* and updates them. |
| 0x40873E | `kActivationCameraX` | `mov eax, [kCamera]` in *WorldUpdate*'s loop; the creature is in ebp. The y and z loads follow with operands at 0x408755 (`kActivationCameraY`) and 0x408763 (`kActivationCameraZ`). |
| 0x52C840 | `kCreatureRecords` | The level's 64 creature records (`kCreatureRecordCount`) of 0x9C bytes (`kCreatureRecordSize`), walked by `WorldUpdate` (0x408702..0x4087CD); +0x12 int16 state (`kCreatureState`, 0x416FBA), +0x14 int16 type (`kCreatureType`, selects the handler at 0x405D96), +0x38 int16 x, y, z touch sphere offsets and +0x3E its radius (`kCreatureSphere`), +0x7E int16 health (`kCreatureHealth`: `CreatureHit` damages only below 100, 0x408B84, and kills at 0 or below, 0x408BA0), +0x98 pointer to the current definition (`kCreatureDef`): byte +0x1A (`kDefFlags`) bit 0 lets hits of kind type 2 count (0x408A7A..0x408A8E), bit 2 lets the laser test it (0x4A58AB). |
| 0x4076F0 | `CreatureUpdate` | (creature) one active creature's update, called by `WorldUpdate` for each (0x40891B); measures the player from `kPlayer` (0x407A87, 0x407AF3). |
| 0x405D20 | `CreatureEvent` | (creature, event) runs the creature's handler for an event by its type (0x405D96); `WorldUpdate` raises 1 (0x40893B) and 2 (0x408A1F), `CreatureHit` raises 1 when it kills (0x408BBE). |
| 0x408A60 | `CreatureHit` | (creature, angle, kind) a hit on a creature by the player (0x4076BB), his laser (0x4A5C1D) or a particle (`ParticlesUpdate`). |
| 0x408B8A | `kCreatureDamage` | In `CreatureHit`, `sub ax, [edi + 0x4E0670]`: the hit's damage, taken only while `kCreatureHealth` is below 100 (0x408B84); esi is the creature, and the return address is `kHitReturnOffset` (0x0C) above esp after its pushes of ebx, esi, edi. `kPlayerHitReturns` 0x4076C0, 0x411C88, 0x4A5C22 are the returns of the player's touch (0x4076BB), a particle (`ParticlesUpdate`, 0x411C83) and the laser (0x4A5C1D); the fourth caller is a creature handler hitting its own creature (0x4069A6). |
| 0x4A0DB0 | `ShowToken` | (token, noCamera): see the level 4 rows. Each normal level's boss token is `kBossToken` 4, shown with `ShowToken(4, 0)` once the boss is beaten: by the level scripts after a count to 0x78 (0x41A554, 0x41D898, 0x41F8AC, 0x4225DA, 0x424344, 0x427F64, 0x42AC9B, 0x42D22F, 0x42EDDB), and by the creature update 0x416AB0 (set at +0x94 by 0x406E12) in its state 7 (0x416CFB..0x416D22). In level 11 the boss's handler sets the phase 0x52FD40 to 3 when its health is below 10 (0x4285AF); the count adds `kFrameTicks` and jumps past the call (0x42AC65..0x42AC70), so the call is made by the next run that reaches it. |
| 0x52C832 | `kBossBarTimer` | int16 HUD timer of item 7, the boss health bar (HUD timers 0x52C824 + 2·item, in `kPlayerState`). 0x49FC60 counts it down by `kFrameTicks` (not at 1000 or more, not while paused) and moves the item's slide 0x52F2E0 + 2·item by 32 a tick toward 0x400 while it is above 0, toward 0 after; the bar is drawn at the slide's offset (0x4A0B9C..0x4A0C35), its length 0x52B7E0 clamped to 0..54, blinking at 10 or less (0x52AD61). The music picker 0x49EAC0 plays music 0xF while it is not 0. Each boss sets it to `kBossBarShow` 0x5A each frame its fight is on and its place test passes: in level scripts (0x4185EF, 0x41B35D, 0x41D86A, 0x41DEB3, 0x420770, 0x42556A, 0x42B7CD, 0x43057F) and in creature callbacks run by `CreatureUpdate` (0x4085CC) as one player (0x418AEB in 0x4189C0, 0x420EB4 in 0x420AF0, 0x4228BD in 0x422660, 0x425983 in 0x425700, 0x428575 in 0x4282D0, 0x42C09D in 0x42BE60, 0x42D58F in 0x42D3E0). |
| 0x830CD0 | `kTokenShown` | int per token, 0x10 apart (`kTokenShownSize`), set by `ShowToken` when it shows the token (0x4A0DC9); 0x830CCC + 0x10·token is its node, 0x830CD4 a pointer that gets the node's y >> 5 (0x4A0DF9). Shared. |
| 0x4A5870 | *LaserHit* | Tests the laser against the active creatures (`kCreatures`) with type flag 4 and +0x70, +0x7C not negative; calls `CreatureHit` (0x4A5C1D). |
| 0x52F1D0 | `kCreatures` | Null-terminated array of the active creature pointers. |
| 0x4039DD | `kAimFlagsTest` | First-person aim (0x4038E0) takes as targets the active creatures with def flags, +0x70 not below 0, `kCreatureFlags` & 3 == 3 (in view and bit 1) and within 0x1000000 (squared, units of 32) of 0x52F3A0 (0x4039C9..0x4039FB); at this instruction (mov al, [esi + 0x40]; and al, 3) esi is the creature. The aim marker is the first of the list 0x50A0D0 or the next after 0x50A4FC on R1 (0x403AD7..0x403B29). |
| 0x447BD0 | `CreatureVisibility` | (camera) called by *WorldUpdate* after the list is made: per creature clears flag bits 0x0001 and 0x2000 (uint16 at +0x40), sets 0x2000 (`kCreatureRoomHidden`) when its room (+0x6C) is not in `kRoomVisible`, and 0x0001 (`kCreatureInView`) when it is near the camera and inside the frustum of the last `SetViewCamera`. *WorldUpdate* then drops creatures with 0x2000, and far ones without 0x0001. |
| +0x40 & 0x200 | `kCreatureTalk` | Creature flag set when the player talks to it, by `PlayerCollideCreatures` (`kTalkFromCollide` 0x40765F, creature in edi) and `PlayerUpdate` (`kTalkFromPlayer` 0x4358DD, creature in esi); the level script's talk code tests and clears it (0x4A1D87..0x4A1DA2, 0x4A1EA8) before `StartTalk`. |
| 0x4027F0 | `StartTalk` | (creature, path, 4 more) fills the talk cutscene at 0x4DF6CC with the creature (0x402859) and the path (0x4027FF) and starts it in `PathControl`, which holds and moves Buzz (0x402BA9). Called by the level scripts and their helpers 0x4A1CE0 (0x4A1E05, 0x4A1E47) and 0x4A1E60 (0x4A1FE0). The first argument is the creature's record index at the helpers (0x4A1D00); at the level scripts' own calls it is *(inferred)*. |
| 0x50A1F8 | `kTalkTimer` | int, not 0 while the talk's cutscene runs (its meaning as a count is not checked), in `kPlayerState` (0x50A098..0x50A544): set by `StartTalk` (0x402935, 0x40293C), cleared by `PathControl` at the talk's end (0x402B03). The races start once it reads 0 (level 1: 0x41809E, level 2: 0x4192AC), and level 4's boss fight (0x41D804); `DrawLetterbox` shows the bars while it is set. |
| 0xA4C414 | `kRoomVisible` | int8[64] by room, non-zero when the room is in the picture drawn last (read through 0x4BC160). |
| 0x50A13C | `kCameraMode` | int, non-zero in first person; leaving it (0x4020F0) sets bit 0 of `kPlayerFlags` again and hides nodes 0x2D..0x2F (`kFirstPersonNodes`). |
| 0x529D48 | `kDrawList` | Creature pointers drawn this frame; 64 entries *(inferred from the next global at 0x529E48)*. |
| 0x4A28B0 | `BuildDrawList` | () copies *kCreatures* to *kDrawList*, then `kPlayer`, then null. |

## Input

| Bit | Name (`gameinput`) | Source |
|---|---|---|
| 0x0010, 0x0020, 0x0040, 0x0080 | up, right, down, left | `PollInput`'s stick code (0x414DAF..0x414DE2). |
| 0x0008 | Start | A new press pauses (0x49E273..0x49E2C7). |
| 0x4000 | Cross | Jump; *TitleScreen*'s "press jump" (0x438136). |
| 0x0100, 0x0200 | L2, R2 | Turn the follow camera (0x404D43). |
| 0x0001, 0x0400, 0x0800, 0x1000, 0x2000, 0x8000 | Select, L1, R1, Triangle, Circle, Square | *(inferred)* the PlayStation pad's bit order. |

| Address | Name | Description |
|---|---|---|
| 0x414AF0 | `PollInput` | () reads the keyboard and joystick into `kPolledButtons` and `kStickX/Y`. The joystick presses a direction past ±0x2BC0 (`kStickThreshold`). |
| 0x414F20 | *DefaultBindings* | () the default keys and joystick buttons of `kBindings`. |
| 0x452180 | *ReadPad* | () *kPadPrev* = *kPadNow*; `PollInput`; *kPadNow* = `kPolledButtons`. |
| 0x49EBA0 | `MapPadActions` | () *kPadNow* through the control scheme table 0x503860 into *kPadActions*. |
| 0x4157E0 | *KeyHit* | (scancode) *(inferred)* returns non-zero when the key is pressed. |
| 0x529B00 | `kPolledButtons` | uint16 button word built by `PollInput`. |
| 0x529B10..0x529C40 | *kBindings* | 38 × {int key, int mask}: key below 0x400 is a keyboard scancode, 0x400..0x41E a joystick button. |
| 0x529A00 | *kKeyState* | uint8[256] DirectInput keyboard state. |
| 0x529C9C | *kKeyboardDevice* | IDirectInputDevice of the keyboard; used when 0x529D3C is non-zero. |
| 0x5298D0 | *kJoystickDevice* | IDirectInputDevice2 of the joystick; used when `kJoystickActive` is non-zero. |
| 0x529CA0 | `kJoystickActive` | int. |
| 0x529CD8 | *kJoystickState* | DIJOYSTATE (0x50 bytes). |
| 0x731CD8 | `kStickX` | int −0x8000..0x8000, positive right. |
| 0x731CDC | `kStickY` | int −0x8000..0x8000, positive up. |
| 0x830C34 | `kAnalogMode` | int, set to 1 by `PollInput` whenever it reads the joystick. |
| 0x88279C | `kPadNow` | uint16 buttons this frame. |
| 0x882794 | `kPadPrev` | uint16 buttons last frame. |
| 0x52AD88 | `kPadActions` | uint16 actions this frame (low 12 bits of `kPadNow` plus three remapped bits). *LevelFrame* keeps the last three frames in `kPadActionsPrev` (0x52F2FE), `kPadActionsOld` (0x53C630) and `kPadActionsOlder` (0x53C632). |
| 0x52F0CC | *kControlScheme* | uint8, low 6 bits select the row of 0x503860. |

## Camera

| Address | Name | Description |
|---|---|---|
| 0x52ADC0 | `kCamera` | The game camera, 20 bytes: int x, y, z; int16 pitch, yaw, roll. |
| 0x402A10 | `PathControl` | () runs before the player update; runs the cutscene paths (the talks' and the events'), moving the camera path state (0x52B7E8..) and the player's position and speed, and queues the talk text box (0x401C30, called at 0x402AB1). |
| 0x405860 | `CameraUpdate` | () writes `kCamera` from *kCameraTarget* and the camera state; calls the follow camera 0x4045E0 and the first-person camera 0x4038E0, which also write the player's yaw (0x52F30E). |
| 0x4045E0 | *FollowCamera* | L2 (0x100) turns the target yaw by +16 per tick and R2 (0x200) by −16 (0x404D43; `kCameraTurnPerTick`). |
| 0x403450 | *CameraReset* | (target, player) puts the target behind the player (sine × 1200 >> 9 along his facing), with the player's yaw. |
| 0x50A0C8..0x50A548 | *kCameraState* | *(inferred extent)* camera mode (0x50A13C), timers and aim state. |
| 0x52B7E8..0x52B818 | *kCameraPath* | *(inferred extent)* camera path state. |
| 0x4CE050 | `SetViewCamera` | (camera) copies the 20 bytes to *kViewCamera* and sets the renderer's view matrix; null changes nothing. The first call creates `kCameraObject`. It also makes the camera the sounds' listener (0x446FC0 sets 0x555314.. and 0x555334..), which a positioned sound is measured from when it starts (0x4A3810..0x4A38E4). |
| 0xB223C8 | `kViewCamera` | Copy of the camera last given to `SetViewCamera` (the sounds' listener). |
| 0xB623FC | `kCameraObject` | nu3d camera: +0x40 float field of view in radians (1.25), +0x44 float aspect (height / width; the game writes 0.75 (`kCameraAspect`) at 0x4CE08F, which ToyStory2Fix removes), +0x48 near (50), +0x4C far (32768). |
| 0x4BBC00 | *ProjectionMatrix* | (matrix, fov, aspect, near, far): [0][0] = cot(fov / 2) × aspect, [1][1] = cot(fov / 2). |
| 0xE4D970 | `kProjScaleX` | float width × aspect × cot(fov / 2); set once, when `kCameraObject` is created (0x4CE0F3). |
| 0xE4D9A0 | `kProjScaleY` | float height × cot(fov / 2); set once (0x4CE10A). |
| 0x4020F0 | `CameraTo` | (object, time, a3) turns the camera of the player in `kPlayer` to `object` for a time: holds him (0x4021B4..0x4021C2), sets `kCameraLookAt` to the object's place (0x4021DD..0x4021F4), `kCameraPlace` (0x402216, 0x40226A, 0x402270) and `kCameraTurnTimer` to `time` (0x402275). |
| 0x402030 | `CameraPath` | (lookAt, place) sets the camera path of the player in `kPlayer` (0x52B7E8..0x52B80E, in `kPlayerState`) from the two points (0x402030..0x4020E8); boss 3's script calls it with `kCameraLookAt` and `kCameraPlace` after its intro and death `CameraTo` (0x424B5B, 0x4249F5). |
| 0x50A500 | `kCameraLookAt` | int32 x, y, z, in `kPlayerState`: where `CameraTo` points the camera; the boss scripts move it. |
| 0x50A520 | `kCameraPlace` | int32 x, y, z, in `kPlayerState`, set by `CameraTo` and the boss scripts. *(inferred)* where the camera stands. |
| 0x50A1F4 | `kCameraTurnTimer` | int, in `kPlayerState`: `CameraTo`'s time; the boss scripts move on when the current player's reaches a value. |
| 0xB62404 | `kViewWobble` | int, non-zero makes `SetViewCamera` wobble the picture (camera +0x58..+0x60); set by 0x4CE020, which `RenderFrame` calls with 0 when it ends (0x441912). |
| 0x44F820 | `StartViewWobble` | () sets `kViewWobble` to 1 (0x4CE020); called only by *PlayerStep4A2D80* (0x4A32D1), in the block that tints the screen for the water, when the depth it works out from 0x53C628 and the camera's y (0x4A329B..0x4A32CD) is 0. `RenderFrame` clears `kViewWobble` when it ends (0x441910..0x441912); `SetViewCamera` wobbles the picture while it is set (0x4CE1C3..0x4CE25F). |
| 0xE4D980 | *kViewPosition* | float x, y, z of the camera. |
| 0xE4D994 | *kViewAngles* | int roll, pitch, yaw (0xE4D994, 0xE4D998, 0xE4D99C). |

## Frame render

| Address | Name | Description |
|---|---|---|
| 0x440F70 | `RenderFrame` | (drawWorld) clears, draws the scene and the queued 2D, ends the scene, flips and calls *FrameLimit*. Called from *LevelFrame* (returns to 0x49E322, `kRenderFromLevelFrame`), *LevelFramePaused* (0x49E5FC, `kRenderFromLevelFramePaused`) and 0x4394CC. |
| 0x441909 | `kRenderFrameLimitCall` | `push 1; call FrameLimit` in `RenderFrame`; the call is at 0x44190B (`kRenderFrameLimitCallAt`). |
| 0x54F08C | `kRainTable` | Pointer to the rain's streaks, 64 entries of 16 bytes (0x400, `kRainTableSize`), made by 0x44ED60 at a rainy level's start (+0xC 0 marks a free one; called at 0x41A8B0, 0x41E394, 0x42E77C). Rain 0x44ED90, called by the level scripts at 0x41B5C2, 0x41FD3C, 0x42EEE2 (`kRainCalls`), moves each by `kFrameTicks` (0x44EDC4..0x44EE1B) and makes new ones as `kRainSpawn` 0x557708 grows by `kFrameTicks` (0x44EE1D..0x44EE42), each in front of the view camera SetViewCamera last had (0x555314..0x55531C, 0x44EEC3..0x44EF5D). `RenderFrame` draws the table in each view (0x44F010). |
| 0x52F1C8..0x52F1CB | — | bytes set by `FrameTimers` when a counter of `kFrameTicks` passes 8, 0x10, 0x20 and 0x40 (0x4A2A74..0x4A2B0E), else 0: once every 8, 16, 32 and 64 ticks. Level scripts time things by them (level 4 and 5 timers: 0x52F1CB; level 5 rain: 0x52F1C8). |
| 0x559C5C | `kRenderOff` | int, `RenderFrame` returns at once when non-zero; no code writes it. |
| 0x441980 | *RenderFrameAlt* | Second frame renderer, used by level start and the front end. |
| 0x4490A0 | *DrawMesh* | *(inferred)* (mesh) transforms a mesh with `kProjScaleX/Y` into the batches of 0x500A10 and 0x500A14. |
| 0x4F72D4 | `kBeamFirst` | int first used entry of the beam list (0x54F640, 100 (`kBeamCount`) × 0x38 bytes, filled downwards by 0x44E100, which drops the beam when it is 0); `RenderFrame` draws from it to 100 and leaves 100 (0x441855). |
| 0x559C64 | `kFlareCount` | int flares queued (at most 8, `kFlareMax`: 0x44F208 drops the flare); drawn and cleared by 0x44F190 with `kFlareLength` (0x54DD50) and `kFlareFlag` (0x54E050). |
| 0x4907E0 | *DrawBatches* | () draws and empties the 64 batches of 0x500A10 and the 32 of 0x500A14 (DrawIndexedPrimitive). |
| 0x490BF0 | `ScreenMetrics` | () screen width and height from the device's render rectangle into *kScreenWidth*, *kScreenHeight* and derived values. |
| 0x882768 | *kScreenWidth* | int; the game's own projections centre on half of it. |
| 0x8828AC | *kScreenHeight* | int. |
| 0x4B8DD0 | `QueueSprite` | (sprite) queues a 2D sprite in `kSpriteList` for `RenderFrame` to draw later; 0x4B8CC0 queues every sprite this way unless its depth is 0x80000000, which it draws at once (0x4B8D97..0x4B8DAB). |
| 0x48F410 | `DrawBackdrop` | (?) draws the level's background picture through the 2D sprite path (0x4B8CC0 at 0x48F522, 0x48F58F, 0x48F5C8); `RenderFrame` calls it after *BeginScene* (0x441260) and clears only the depth, not the colour, when one is set (0x5D2A90 or 0x55A0E0, 0x4411BB..0x4411ED). |
| 0x48F230, 0x830C4C, 0x830C50 | *BackdropUpdate*, `kBackdropYaw`, `kBackdropScroll` | `RenderFrame` calls it at 0x441252: it adds the turn since the yaw it kept (int, 16 bits, the turn wrapped to half a turn either way, 0x48F2D3..0x48F302) to the background picture's scroll (float), kept within the picture's width 0x731CD4 (0x48F32F..0x48F38F); `DrawBackdrop` draws from the scroll (0x830C50 at 0x48F5BF). 0x48F3E0 resets both (called at 0x4419D4). The mod keeps both per view. |
| 0x440E90 | `DrawLetterbox` | () the cutscene letterbox: two black bars from the top and bottom edges, grown to 25 steps (0x559C60) while 0x50A1F8 is set (0x440EC5); `RenderFrame` calls it after the 2D (0x4418DF). |
| 0x44DD80 | `DrawScreenFade` | () the screen fade: one overlay at (0, 0) sized 1 × 1 (0x44DF69) coloured from 0x54DE9C, 0x554038 and 0x54DD6C, none while all are 0x80 (0x44DD90..0x44DDA9); `RenderFrame` calls it last (0x4418E4). |
| 0x4B2C80 | *ClearView* | (colour, flags) IDirect3DViewport3::Clear2 over the render rectangle. |
| 0x4B2D50 | *BeginScene* | () BeginScene, render states, *ApplyViewport*; returns 1 on success. |
| 0x4B2DE0 | `EndScene` | (flip) EndScene, then the flip when `flip` is non-zero. |
| 0x4CD880 | `BuildCreatureBones` | (drawList) poses each entry into its bone slot; leaves the entry's pose in its model's joints. Stores the list in `kBoneDrawList` (0xB223C0). |
| 0x4CD8CF | `kBoneLoop` | `mov ecx, [edi + 4]; xor edx, edx`: start of each entry in `BuildCreatureBones`; edi points at the entry. |
| 0xB62410 | `kScene` | The loaded level: +0x4C named node table (0x74 bytes each, +0x30 the model joint), +0x50 node count, +0x274 model table. |
| 0x4CCB20 | `NodeSetScale` | (node, x, y, z) scale of a named node, 4096 = 1; all 0 sets bit 0 of the joint's dword at +0x8C (hidden). The named nodes are the level's objects (doors, boxes, pickups, set by the level scripts 0x416F30..0x42E1D0 and the pickup code 0x4A0C80..0x4A5170), except 0x2D..0x2F, Buzz's first-person arms, which only the camera code sets (0x4020F0..0x4038E0). |
| 0x4CCC70 | `NodeSetRotation` | (node, x, y, z) added to the joint's own rotation. |
| 0x4CCE30 | `NodeSetPosition` | (node, x, y, z). |
| 0x4CCDA0 | *NodeTransformPoint* | (node, point) transforms a point by the joint's matrix (+0x30), as left by the last pose. |
| 0x4CDC20 | *DrawCreatures* | (drawList). |
| 0x4CDDD0 | *DrawWorld* | (section, mode). |

## Renderer (nu3d, Direct3D 6)

| Address | Name | Description |
|---|---|---|
| 0x884008 | `kDevice` | Pointer to the device object: +0x04 int full screen, +0x08 int width, +0x0C height, +0x10 RECT window, +0x20 RECT render rectangle, +0x30 front surface, +0x34 back surface, +0x3C depth surface, +0x40 IDirect3DDevice3, +0x44 IDirect3DViewport3, +0x4C IDirect3D3. |
| 0x4ABD80 | *RenderRect* | () returns `kDevice` + 0x20. |
| 0x4ABD90 | *RenderWidth* | () right − left of the render rectangle. |
| 0x4ABDA0 | *RenderHeight* | () bottom − top of the render rectangle. |
| 0x4AF5F0 | *ShowFrame* | Full screen: front->Flip. Windowed: front->Blt(window rectangle, back, render rectangle). |
| 0x4AD640 | *ViewportInit* | (viewport, width, height) fills a D3DVIEWPORT2 at 0, 0 with clip −1, 1, 2, 2 and z 0..1. |
| 0x884680 | `kViewport` | D3DVIEWPORT2 (0x2C bytes) applied by *ApplyViewport*. |
| 0x884640 | *kViewportApplied* | Copy of `kViewport` as applied. |
| 0x4B5630 | *ApplyViewport* | () SetViewport2(`kViewport`), then the clip rectangle: 0x8845A0 top = 0, 0x8845A4 left = 0, 0x8845A8 right = `kClipWidth`, 0x8845AC bottom = `kClipHeight` (floats). |
| 0x884638 | `kClipWidth` | int, from `kDevice` + 0x08 (0x4B55D0). |
| 0x884634 | `kClipHeight` | int, from `kDevice` + 0x0C. |
| 0x4ABB30 | *SetViewport2* | (viewport) IDirect3DViewport3::SetViewport2. |
| 0x4ABAF0 | *Clear2* | (colour, flags) IDirect3DViewport3::Clear2 with the render rectangle, z 1.0. |
| 0x508724 | *kDrawPrimitive* | Function pointer used to draw transformed vertices (0x4B6A3E and three more sites). |

## HUD and 2D

| Address | Name | Description |
|---|---|---|
| 0x401B60 | `DrawBox` | (7 ints) a menu box: its fill and four border lines as five sprites (0x493F40 at 0x401B84..0x401C19); the pause and token menus (0x4A02A9, 0x49FF37) and the talk text box (0x401C30) draw theirs with it. |
| 0x49FD40 | `HudBuild` | () builds the HUD, the event's text and choice, the talk text and the pause menu as queued sprites; reads health, lives and `kCoins`; called by *LevelFrame* (0x49E30C, returning to 0x49E311, `kHudFromLevelFrame`) and *PauseFrame* 0x49E330 (0x49E5EB). |
| 0x4B8CC0 | *SpriteAdd* | Takes a node (0x84 bytes, pool at 0x972020) and links it into `kSpriteList`; "sprite buffer underrun" when the pool is empty. |
| 0x4B8DD0 | *SpriteLink* | (node) links at the head, or after the last node for flags 0x60000000. |
| 0x884AC0 | `kSpriteList` | Head of the queued sprites, linked by the node's first dword. |
| 0x5086FC | `kSpriteFree` | int nodes left in the pool, 2000 (`kSpritePoolSize`) when empty. |
| 0x4B8460 | *SpritesDraw* | () draws `kSpriteList`, then 0x4B6300 empties it and refills `kSpriteFree`; called by `RenderFrame` at 0x4418F5. |
| 0x4B68B0 | `DrawSprite` | (node) draws node type 3: +0x0C float x, +0x10 y, +0x40 width, +0x44 height, in fractions of *RenderWidth* and *RenderHeight* from the top left. |

## Levels

Each level's own addresses, in `src/game/levels/`.

### Level 1

Script 0x417680.

| Address | Name | Description |
|---|---|---|
| 0x52F2F8 | `level1::kOwnedEvents` | int the RC car's race (creature 0x1D, record 0x52D9EC): its talk (`StartTalk` at 0x418057) sets 1, 2 while racing (0x4180B1), 3 once won (0x418237). The area 2 section counts the laps from `kPlayer` (0x4180CD..0x418145) into 0x52AD64; `HudBuild` shows them while it is 1 or 2 (0x49FDC6..0x49FDD4, HUD timer 0x52C830, per player). The cancel (0x41858A..0x4185C5): while it is not 0, `kCameraArea` is not 2, the car is not in view (0x52DA2C & kCreatureInView, 0x4185A3) and its token is not given (0x830CF0), it goes back to 0 and the car to its start (0x406CD0). |
| 0x4189C0 | `level2::kBossUpdate` | Level 2's boss (set at 0x406E7C; phase 0x52F664). In phase 2 it fights `kPlayer` while his y is at most 0xFFF8E000 (`kBossZoneTop`): bar, shots and moves to him (0x418AEB..0x418B5C); above it it goes home (+0x5C/+0x64 from +0x50/+0x58) and bolts pass through it (0x418A87..0x418ABE). |
| 0x52F7D4 | `level4::kPlayerVars` | int "was in the paint pool" (0x41D6FA..0x41D76B): each run whose `kPlayer` is in the pool's box (0x49F460 at 0x41D713) above y 0xFFFF7275 sets the liquid (height 0x53C628, kind 0x53C5E8 2) and sets it; a run out of the pool while it is set gives footprints (0x53C60C = 0xB40018) and clears it. Level start sets 0 (0x41C2BE). Kept per player. |
| 0x53C60C | — | int footprints, in `kPlayerState`: high word ticks (0xB4 when set), low word the kind; set by `PlayerStep4A2D80` by `kPlayerSurface` (0x4A3029..0x4A30CC: 1, 2, 3), leaving water (0x4A34E1, 0x4A34F2) and level 4's pool (0x41D755); while above 0 it makes footprint particles (kind low word + 0x1E, 0x4A311E..0x4A3157) and counts down by `kFrameTicks` (0x4A31E3..0x4A31FC). |
| 0x41B780 | `level4::kBossUpdate` | Level 4's boss (set at 0x406EAD; phase 0x52F804, set by level 4's talk): in phase 2 it fires at `kPlayer` only while his y is below 0xFFF821DB (0x41B9C6..0x41BA48). Also `boss2::kBossUpdate`. |
| 0x41DDB0 | `level5::kBossUpdate` | Level 5's boss (set at 0x406F3F; phase 0x52F8E8): bar only while `kCameraArea` is 2 (0x41DE7D..0x41DEB3), its only test of the player's place. |
| 0x420AF0 | `level7::kBossUpdate` | The dinosaur (set at 0x406EF7): fires (0x420B4F), part of its fight (0x420D63..0x420D73) and its bar (0x420EA4) only while `kCameraArea` is 4. |
| 0x422660 | `level8::kBossUpdate` | Level 8's boss (set at 0x406FCC): while `kPlayerArea` is not 5 it goes home (+0x5C..+0x64 from +0x50..+0x58, 0x422690..0x4226A8); its bar needs it too (0x4228AD). |
| 0x425700 | `level10::kBossUpdate` | Level 10's boss (set at 0x406F2C): fights `kPlayer` only while his y is above 0xFFE3DAF7 (0x4257F3..0x425803; bar 0x42596C). |
| 0x42BE60, 0x42D3E0 | — | Levels 13 and 14's bosses (set at 0x407038, 0x406FFE; phases 0x52FF1C, 0x52FFAC): no test of the player's place, only `Near` 0xC8 for their close attack (0x42BF5A, 0x42D490). |
| 0x416AB0 | `level1::kRobotUpdate` | The tin robot's creature callback (`kCreatureCallback` +0x94, set at 0x406E12; called by `CreatureUpdate` at 0x4085FD with a pointer to the creature). Zone test (0x416C55..0x416CF3): `kPlayer` against a rectangle about its home (+0x50 x, +0x58 z), turned by its definition's int16 +0x18 (sine index angle·8, `kSinTable` >> 2), half sizes int16 +0x14, +0x16 << 8; dx, dz = (x − home) >> 5; in when ((cos·dx − sin·dz) >> 7) + halfX < 2·halfX and ((cos·dz + sin·dx) >> 7) + halfZ < 2·halfZ, unsigned; bit 0 of byte +6 of its argument also counts as in (0x416C42). Out of it in state 2 its program becomes [0x4E02D8] + 0x14 (0x416E91..0x416EA6); in it, unless state 7: y above 0xFFFCDEC6 (unsigned), phase 0x52F578 0 with 0x52F39C not 0 and y below 0xFFFD4292 starts its talk (0x416E5D) and sets 1; phase 2 copies its position to 0x50A118. Bar length (health − 9)·54/11 (0x416EAC..0x416ECB). Below 10 health it sets phase 3 (0x416C11); state 7 shows its token (0x416D22). The script shows its bar (0x4185C8..0x4185EF) while the phase equals esi (its value not traced) and `kPlayer` is in a y and z box. |
| 0x41858A | `level1::kOwnedEvents` `cancelTest` | `mov eax, [kCameraArea]` of the race's cancel. |
| 0x41769A..0x417945 | `level1::kAreaSections` | area 1 (test 0x417690). |
| 0x417A63..0x417E56 | `level1::kAreaSections` | area 4 (test 0x417A5A). |
| 0x417E63..0x41823D | `level1::kAreaSections` | area 2 (test 0x417E56). |
| 0x418249..0x418386 | `level1::kAreaSections` | area 3 (test 0x41823D, edi = 3 from 0x417A55). |
| 0x4183A1..0x41841E | `level1::kAreaSections` | area 5 (test 0x41839C). |
| 0x418427..0x41849A | `level1::kAreaSections` | area 6 (test 0x41841E); the end instruction loads `kFrameTicks` into ecx. |

### Level 2

Script: the level's part of 0x418720. Its only area test found is 0x41A591 (area 1, the water); area sections not mapped.

| Address | Name | Description |
|---|---|---|
| 0x52F2F8 | `level2::kOwnedEvents` | int the RC car's race (creature 0x1D, record 0x52D9EC), in the code every script run runs (`kNoArea`): its talk (`StartTalk` at 0x41925B, while 0x52DA2C & kCreatureTalk and it is 0) sets 1, 2 once the talk is over (0x4192BF), 3 once won (0x4194B4, laps 0x52AD64 == 3). Laps counted from `kPlayer` x/z checkpoints (0x4192E0..0x419366, table 0x4F1508, progress 0x52F6B0); the car follows waypoints from 0x559C74 (0x4193C7..0x41949B). The cancel (0x4194C2..0x419516): while it is not 0, `kPlayer` is out of the garden, the car is not in view (0x52DA2C & kCreatureInView) and 0x830CF0 is 0, it goes back to 0 and the car to its start (0x406CD0). |
| 0x559C78 | `level2::kMoundPoints` | Pointer to the mound points: a uint16 count, then 12-byte entries of x, y and z in units of 32 (0x419635..0x419670). Once a tick (0x4196A6..0x41977C) the script makes smoke (kind 3, 0x41971C) at each point whose y equals ebx (0x4196B5) and that the game camera is near: `kCamera`'s y, x and z are read at 0x4196C2, 0x4196CB and 0x4196DD (operands `kMoundCameraY`, `X`, `Z`), measured from the point at y −0xBB0 (`kMoundSmokeY`). The loop starts at 0x4196B2 (`kMoundPointTest`, entry index × 3 in esi, list in ecx). |
| 0x52F690 | `level2::kPumpTarget` | int the duck pump's target: each run the script tests the player in `kPlayer` (`level2::kPumpStand` 0x52B81C == 0xB at 0x419AB2, int16 `level2::kPumpStandWord` 0x52F39C not 0 at 0x419ABB; their meaning beyond this is not checked). Off the pump it is released to 0 (0x419B08); on it, with the wait 0x52F658 at 0 and the target 0 (0x419AC4, 0x419ACC), it is pressed: sound 0x38 at `kPlayer` (0x419AE4), wait 0x1E, target 0xC00 (`level2::kPumpPressed`, 0x419AF2, 0x419AFC). The wait counts down by `kFrameTicks` (0x419A98..0x419AAE; `level2::kPumpWaitStore` 0x419A9F). |
| 0x52F674 | — | int the pump's plunger: follows `level2::kPumpTarget` by `kFrameTicks` (0x419D90..0x419DB3); while it is above the target by more than 0x80 the pump pumps (0x52F60C = 1, 0x419D99). |
| 0x52F6B4 | — | int the duck's fill (its node 6 scale, 0x419BB8): the run after a pump adds 48 a tick while the player's `level2::kPumpRate` 0x53C64C is below 0, else 32 (0x419B1E..0x419B3C), up to 0x1000; without pumping it loses 10 a tick down to 0x400 (0x419B7E..0x419BA6). |
| 0x419AB4, 0x419ABE, 0x419ACE, 0x419B28 | `level2::kPumpStandTest`, `kPumpStandWordTest`, `kPumpTargetTest`, `kPumpRateTest` | Operands of the pump's reads of 0x52B81C, 0x52F39C, 0x52F690 and 0x53C64C. |
| 0x52F66C | `level2::kSpringCount` | int the spring that throws the player up (code 0x419FB6..0x41A1EF, entered only at 0x419FB6 `level2::kSpringStart`, left only at 0x41A1F0 `level2::kSpringEnd`). The script keeps the player's 0x52B81C when it is 8..0xB, 0x52F38E is not 0 and 0x53C64C is not 0 (0x419119..0x419138). With it 0xA, the count 0 and 0x52F610 not 0 (set at 0x419FF0 once 0x52F6C8 and 0x52F6CC both go down, 0x419F05), the count starts at 2 (0x419FDC); while above 0 it grows by the ticks in ebp (0x41A12B); as it passes 6 the player in `kPlayer` is thrown up: sound 0x1C at `kPlayer` (0x41A169), 0x434090(-0x1080, 2) (0x41A175), `kPlayerFlags` \|= 0x44 (0x41A18B). Past 0x20 it goes to -0x20 (0x41A137) and back to 0 by the ticks (0x41A1BC..0x41A1C9). ebp holds `kFrameTicks` there (0x419F80, 0x419FAD, 0x41A1E7) and after it (0x41A210). |
| 0x41A153 | `level2::kSpringThrow` | The spring's throw: `push 1; push 2; mov [0x53C64C], ebx`, reached only by falling through from 0x41A151, as the count passes 6 (`level2::kSpringThrowCount`, 0x41A141..0x41A151). |
| 0xA | `level2::kSpringSurface` | `kPlayerSurface` on the car's top where the spring is: the test log of 2026-11-23 shows it for both players across x 378331..460807, z -472500..-426352, y -46626..-67894, and -1 whenever a player is in the air. The spring started only where 0x52F38E was 1 and 0x53C64C 14 (x 419110..420854, z -448935..-446584). |
| 0x52F5F0 | — | int the angle of the board the player pushes over (code 0x41A1F0..0x41A2EC, entered only from 0x41A1F0, left only at 0x41A2ED `level2::kBoardEnd`). While 0x52F5E4 is not 0x80000000 and the angle is at least 0x299, it turns by 8 a tick, halved, while the player in `kPlayer` pushes the first pushable block (`kPushing` 1, `level2::kBoardPushing`; 0x41A214..0x41A239); below 0x299 it falls by itself (0x41A210). As it passes 0x299: 0x4878D0(2), 0x4878D0(3), 0x4878A0(4), `kPushing` 0 (0x41A251..0x41A275). It turns nodes 5 and 0xB (0x41A2D0, 0x41A2DF). ebp holds `kFrameTicks` there (0x41A210, 0x41A229). |
| 0x52F5EC | `level2::kSecondBoardState` | int the second board (code 0x41A2ED..0x41A3E6, reached only from 0x41A2ED). While it is 0: with `kPlayer`'s y not below 0xFFFEFD07 (`level2::kSecondBoardY`, 0x41A2F6) the second pushable block's progress along its path (int16 at +0x18 of the entry, 0x53C6C0 `level2::kSecondBoardBlock`; `PushUpdate` moves it by `kFrameTicks` while pushed, 0x433ADE) is set to 0 (0x41A347); with it below and the progress not 0 (0x41A302) the board falls: state 1, 0x4878D0(0xB), 0x4878A0(0xC), 0x52F368 and 0x52F370 0, `kPushing` 0 (0x41A30F..0x41A33C). Then it grows by 0x52F640 a tick up to 0x245 (0x41A362..0x41A384). Operands of the two reads: 0x41A2F8 (`level2::kSecondBoardYTest`), 0x41A305 (`level2::kSecondBoardBlockTest`). |

### Boss 2 (the game's level 3)

The sixth level played; the game numbers it level 3 (kLevel 3). Script 0x41AA10. The boss is creature record 0 (0x52C840).

| Address | Name | Description |
|---|---|---|
| 0x52F754 | — | int the boss's phase: 999 while it fights; the run that sees its damage 0x52F6F0 reach 0x3800 sets 1000 (0x41AD23..0x41ADF9). In 1000 every run sets the look-at point 0x50A500..0x50A508 of the player in `kPlayer` to the boss (0x41AFDD..0x41B00A), and the first whose 0x50A1F4 is below 0xB4 sets 1001 (0x41AFF8..0x41B029); in 1001 the first whose 0x50A1F4 is 0 sets 1002 (0x41B1AD..0x41B1C2); from 1002 it grows by `kFrameTicks` while the player's `kEventState` is 0, and past 0x406 sets that `kEventState` to 1 (0x41B1CC..0x41B1ED, `boss2::kBossDeathEnd`): the game's level end (`PlayerStep4A0F80`, 0x4A1806). |
| 0x41AAF9 | `boss2::kBossIntroCallAt` | In phase 0 the first run whose `kPlayer` is near the boss (0x49F3C0, range 0x17C) sets phase 1 and turns his camera to it (`CameraTo`, 0x41AABE..0x41AAF9); in 1 the first run whose `kCameraTurnTimer` is 0 sets 999 (0x41ABA5..0x41ABBA). |
| 0x41AE3E | `boss2::kBossHitCallAt` | Each hit of the boss in phase 999 turns the camera of the player in `kPlayer` to it (`CameraTo`, 0x41ADFE..0x41AE3E). |
| 0x41ADA9 | `boss2::kBossDeathCameraCallAt` | The boss's death turns the camera of the player in `kPlayer` to it: `CameraTo`(boss, 0x1A4, 0x10), with `kPlayer` moved by 0x2710 (`boss2::kBossCameraShift`) along x and z for the call (0x41AD56..0x41ADE2). |
| 0x41AF92 | `boss2::kBossThrowCallAt` | The boss's throw: in the run that sees the boss's request, the int16 at record +0x8A (0x52C8CA) set to 1 by its creature script (`CreatureUpdate`'s opcode at 0x4079D9 writes +0x8A), the script makes a particle of kind 0x3F at the boss (`ParticleAdd`, 0x41AF5C..0x41AF92) and clears the request (0x41AFBF). Kind 0x3F's flags (template 0x4EC160 + 0x3F x 16, +0xA: 0x1AA) have bit 8 and its +0x10 is -1 (the fifth argument -2 halved, 0x40FBF3..0x40FC03), so `ParticlesUpdate` turns it towards `kPlayer` (0x410F7F..0x410FE7). A request of 3 sets the shake 0x50A510 of the player in `kPlayer` to 0x28 (0x41AFAF..0x41AFB5). |
| 0x41B08B | `boss2::kBossFall` | From phase 1001 every run (0x41B067..0x41B0FD) adds `kFrameTicks` x 0x60 to the speed 0x52F6FC, moves the y of the boss's node 0 (0x52F6F4, 0x41B0D8..0x41B0F5) by it, bounces it off the boss's y less 0x7D0 (0x41B099..0x41B0D5), and raises the look-at y 0x50A504 of the player in `kPlayer` by 0x80 (0x41B093, `boss2::kBossTargetRise`). At 0x41B08B the speed is in eax, the look-at y in ebx and the floor in ecx. |
| 0x41B780, 0x41B885 | `boss2::kBossUpdate`, `kBossShotsRead` | The boss's creature update (set at 0x406EAD, called by `CreatureUpdate` at 0x4085CC): it gives the boss's def the flags 4 when the `kShotsLeft` of the player in `kPlayer` is 6, else 5 while 0x52F804 is above 0 (0x41B883..0x41B8C4). `kBossShotsRead` is the operand of that cmp. 0x52F804 is level 4's boss phase (0x41B9C6): the same update is `level4::kBossUpdate`. |

### Level 4

Script 0x41C640.

| Address | Name | Description |
|---|---|---|
| 0x52F2F8 | `level4::kOwnedEvents` | int the dog's wrench mission, in the code every script run runs (`kNoArea`): its talk (`StartTalk` at 0x41D52D, creature 0x1A at 0x52D818, flag 0x52D858) sets 1, 2 once the talk is over (0x41D584..0x41D590) with the timer 0x52AD64 at 0x96, 3 once the five wrenches (0x830D4C) are brought (0x41D5F1). In 2 each run takes one from the timer while the byte 0x52F1CB is not 0 (0x41D602..0x41D60B; what sets it is not traced); below 0x64 the mission goes back to 0 (0x41D61E..0x41D625). |
| 0x52F7E0 | — | int the truck (object 0x1A): a player landing on the button (`kPlayerSurface` 0x24 with `kPlayerWord38E` and `kPlayerWord64C` not 0, 0x41CB84..0x41CBA4) sets 1. In 1 the script turns the object by -8 a tick (`SetObjectSpin`, 0x41CA26..0x41CA37) until its rotation (0x487A20) is at 0xFFFFF667, then sets 2 with no spin (0x41CA50..0x41CA67); from 2 it counts up by `kFrameTicks` to 0xF0, turns it back by 8 a tick, and at rotation 0 sets 0 (0x41CA7D..0x41CB39). |
| 0x41CA43, 0x41CAE7, 0x41CB0A | `level4::kTruckSoundCalls` | The truck's turning sound: `push 0x6E; call StartSound` in each run of the script while it turns (0x41CA41 in state 1, 0x41CAE5 and 0x41CB08 turning back). |
| 0x52F804 | — | int level 4's boss: with it 0 and the player in `kPlayer` near the boss (0x49F400 with record 0x52D6E0, range 0x12C, 0x41D7B2..0x41D7CB), the script starts its talk (`StartTalk` at 0x41D7EC `level4::kBossTalkCallAt`, creature 0x18) and sets 1; in 1, once `kTalkTimer` reads 0 (0x41D804, operand 0x41D806 `level4::kBossTalkTimerRead`) it sets 2 and the fight starts (0x41D815..0x41D82E). 0x41D788 (`level4::kBossStart`) is on every path into it. |
| 0x41CBDD, 0x41CBFA, 0x41CC17 | `level4::kPistonCalls` | The pistons: calls of 0x41BC20 (args: three timers, the piston's node, ...). It runs the piston only while the player in `kPlayer` is within 0x480 (`level4::kPistonRange`) of the node (`NodePosition` and `Near`, 0x41BC23..0x41BC4C): its cycle counts by `kFrameTicks` (0x41BC62, 0x41BD23), and as it slams the camera shake 0x50A510 (in `kPlayerState`) of the player in `kPlayer` within 0x1F4 is set by his distance (0x41BDEF..0x41BE24). |
| 0x52F7D0 | `level4::kGateScale` | int the small gate's y scale (nodes 0x3F, 0x40; 0x41C722, 0x41C739). Once a run (0x41C66E..0x41C739) the script tests `kPlayer` against (0x51B97, 0xFFFEFB03, 0x5E58E) with 0x49F400, range 0xFA (call at 0x41C695, `level4::kGateNearCall`). Near: down by 0x200 (`level4::kGateOpenStep` 0x41C6D3) to 0, and the bytes 0x54F3BC + [0x52F7F0], 0x54F3DC, 0x54F3DE get their near values (0x41C6A1..0x41C6CB). Far: up by 0x200 (`level4::kGateCloseStep` 0x41C70A) to 0x1000, and the bytes their far values (0x41C6DA..0x41C702). The step is by run, not by `kFrameTicks`. |
| 0x52F7D8 | `level4::kPourTimer` | int the paint's pour (code 0x41CFFF..0x41D392, entered only at 0x41CFFF `level4::kPaintStart`). A player landing on a colour pad (`kPlayerSurface` 0x20..0x23, `kPlayerWord38E` and `kPlayerWord64C` not 0; 0x41D013..0x41D031) while it and the mix timer are 0 presses it: colour 0x52F7C0 = surface - 0x1F, the pour 0x3C (0x41D042, `level4::kPaintPress`). In a run where it is 0x3C (0x41D0BC) the colour goes into the can under the pipe (slot 0x52F7C4): 0x52F80C, then 0x52F764 (0x41D0D7..0x41D122). It counts down by `kFrameTicks` (0x41D387, operand 0x41D389 `level4::kPourTicksRead`), in the press's own run first. Test log 2026-11-23: a press in an extra run left it at 0x3C, and the next run put the colour in a second time. |
| 0x52F760 | `level4::kMixTimer` | int the paint's mix: set to 0x20 once the pour is 0 and the can's colours add up (0x52F764 + 2·0x52F80C …, 4, 8 or 0xC; 0x41CFB5..0x41CFDB), which also empties the can; counts down by `kFrameTicks` (0x41D156, operand 0x41D157 `level4::kMixTicksRead`); no press while it is above 0 (0x41D00B). |
| 0x41D4CF | `level4::kPaintTokenCallAt` | The paint's token: once 0x52F770 is 7 (the three mixes, 0x41D3CB..0x41D405) and 0x830D00 is 0, the script calls 0x4A0DB0(3, 0) (`push ebx; push 3; call`, `level4::kPaintTokenCall` 0x41D4CC). |
| 0x4A0DB0 | — | (token, noCamera): marks the level's token `token` out once (0x830CD0 + 0x10·token, 0x4A0DC9) and, with `noCamera` 0, turns the camera of the player in `kPlayer` to it (0x4020F0 at 0x4A0E16, which sets `kPlayerState` variables: 0x50A13C, the aim markers, 0x52F340, 0x52F348, 0x52F3A4, 0x52F3C6, 0x52F3C8). Also called by level 2's race win (0x4194AA). |
| 0x49F400 | `Near` | int (const int* a, const int* b, int range): 1 when a and b, in units of 256, are nearer than range (0x49F400..0x49F450). |
| 0x4CCEF0 | `NodePosition` | (node, int* xyz) a named model node's position, in `kPlayer`'s units (level 4 compares it with `kPlayer`, 0x41BC2E..0x41BC42; `NodeSetPosition` takes it >> 7, 0x41C64F..0x41C669); nothing without a scene (0x4CCEF0..0x4CCF01). |

### Level 5

Script 0x41E880.

| Address | Name | Description |
|---|---|---|
| 0x52F2F8 | `level5::kOwnedEvents` | int the dog's bone mission, in the code every script run runs (`kNoArea`): its talk (`StartTalk` at 0x41FB4E, creature 0x12 at 0x52D338, flag 0x52D378) sets 1, 2 once the talk is over (0x41FBA5..0x41FBB1) with the timer 0x52AD64 at 0x82; back to 0 once the five bones (0x830D4C) are brought (0x41FC10). In 2 each run takes one from the timer while 0x52F1CB is set (0x41FC1D..0x41FC26); below 0x64 the mission goes back to 0 (0x41FC37..0x41FC40). |
| 0x41EAB8, 0x41EB48 | `level5::kStandTestCalls` | Calls of `ObjectFlags` that test what the player in `kPlayer` stands on. The balance's throw (0x41EAA9..0x41EB0F): `kPlayerWord38E` not 0, object 3 stood on and not touched (& 3 == 2) and its end below -0x3000 (0x4885A0, 0x41EAC7..0x41EAD3) throw him up (0x434090 at 0x41EAFE, sound 0x1C). The fan's switch (0x41EB2C..0x41EB7A): object 4 stood on, down, and `kPlayerWord64C` not 0 turn the fan on (0x52F938 \|= 1). |
| 0x41EC33 | `level5::kFanSoundCallAt` | The fan's sound: while 0x52F938 & 1 (0x41EBE1) each run of the script plays sound 0xA3 at node 0xA (`push 0xA3; call StartSound`, 0x41EC24..0x41EC33) and speeds the fan up by `kFrameTicks` (0x41EBEE..0x41EC0C). |
| 0x52F8E8 | `level5::kBossStart`, `kBossTalkCallAt`, `kBossTalkTimerRead` | int the boss's phase. In 0 the first run whose `kPlayerWord38E` is set in `kCameraArea` 2 sets 1 and starts the talk (0x41F816); in 1 the first run whose `kTalkTimer` reads 0 (operand 0x41F82A) sets 2 and the fight starts; from 2 it counts by `kFrameTicks` to 0x78, then 0x4A0DB0(4, 0). The talk wait's start is the script's first instruction (0x41E880). |

### Boss 1 (the game's level 6)

The third level played; the game numbers it level 6 (kLevel 6). Script 0x420060. The boss is creature record 0 (0x52C840).

| Address | Name | Description |
|---|---|---|
| 0x52F9A4 | `boss1::kBossPhase` | int the boss's phase: 0 before the intro, 1 the intro, 2 the fight, 3 the death, 4 after. |
| 0x420274 | `boss1::kBossIntroCallAt` | In phase 0 the first run whose `kPlayer` x is below 0x31F9E sets 1, turns his camera to the boss (`CameraTo`, 0x420242..0x420274) and sets his `kCameraPlace` (0x420279..0x4202AB; the last two writes at 0x4202A5, `boss1::kBossIntroPlace`). In 1 every run moves the `kCameraLookAt` and `kCameraPlace` of the player in `kPlayer` by `kFrameTicks` (0x4203D5..0x420494) and the first whose `kCameraTurnTimer` is 0 sets 2 (0x420432..0x420441). |
| 0x4200DE | `boss1::kBossDeathCallAt` | The run that sees the boss's health (+0x7E) change (0x420085..0x42009F) turns the camera of the player in `kPlayer` to it: at 10 or below for 0x12C ticks, sets his `kCameraPlace` and phase 3 (0x4200B4..0x42011E; the phase's write at 0x42011E, `boss1::kBossDeathPlace`); above 10 for 0x78 ticks (0x420144, `boss1::kBossHitCallAt`). |
| 0x420587, 0x420591 | `boss1::kBossTargetX`, `kBossTargetZ` | In phase 2 every run sets the boss's target 0x52C89C, 0x52C8A4 (record +0x5C, +0x64) to `kPlayer`'s x and z (0x420587..0x420596), and the boss runs at it. |
| 0x42050B | `boss1::kBossShotNearCallAt` | In phase 2, while the byte 0x52F1CB is set and 0x52F990 is 0, a run whose `kPlayer` is near the boss (`Near`, range 0x190) fires a shot (0x40FAE0 at 0x420548). |
| 0x4207CE | `boss1::kBossBurstCallAt` | In phase 3 every run moves the `kCameraLookAt` y of the player in `kPlayer` by `kFrameTicks` (0x4207A8..0x4207BB) and raises event 1 on the boss (`CreatureEvent`) while his `kCameraTurnTimer` is below 0x78 (0x4207C3..0x4207CE); the first whose timer is 0 sets his `kEventState` to 1 (0x4207E9, `boss1::kBossDeathEnd`), the game's level end (`PlayerStep4A0F80`, 0x4A1806), and phase 4. |
| 0x420835 | `boss1::kBossPhasesDone` | `mov bl, [0x52C880]`, where every run has passed the phases. |
| 0x4201E5, 0x4202D6, 0x4205A4 | `boss1::kBossSoundCalls` | Sounds every run starts (`StartSound`): 0x66 at `kCameraLookAt` while 0x52F990 is below 0x5A, 0x61 at the boss in phases 1 and 2 while 0x52F990 is 0, 0x65 at the boss's target while 0x52F9A0 is below 0x226. |

### Level 7

Script 0x421340.

| Address | Name | Description |
|---|---|---|
| 0x52F2F8 | `level7::kOwnedEvents` | int the hen's egg, in the code every script run runs (`kNoArea`): its talk (`StartTalk` at 0x422383 or 0x4223A5, creature 0xD at 0x52D02C, flag 0x52D06C) sets 1 with the timer 0x52AD64 at 0x96 (0x7E the second time), 2 once the player's `kTalkTimer` reads 0 (0x4223D1..0x4223E8). In 2 each run takes one from the timer while the byte 0x52F1CB is set (0x422458..0x422462); below 0x64 it goes back to 0 (0x422473..0x422487); once creature 6's type (0x52CBFC) is 0 the egg is reached (0x42240F..0x422430). The timed door (0x52FA24, started at 0x421438..0x421461 through object 0xF, `kPlayerWord64C` and 0x52F2F8 0) also sets 0x52F2F8 to 2 and 0x52AD64 while it runs (0x421357..0x421392); a run whose `kPlayer` z is above 0xFFFEEDFD ends it (0x421357..0x421363). |
| 0x52CC28 | `level7::kChickFlags` | byte the egg's chick (creature 6, 0x52CBE8) `kCreatureFlags`: every run sets 0x81 (`kChickShown`: in view, touchable) while 0x52F2F8 is not 0 and 0x52FA24 is 0 (0x4224A2..0x4224AE), and clears it otherwise (0x4224CB, `level7::kChickHide`). |
| 0x421499, 0x421B05, 0x421CD6 | `level7::kSoundCalls` | Sounds every run starts (`StartSound`): 0x75 at the door's node 0x21 while it moves, 0x7A at each lift while it rises (pitch 0x830E3C set before). |
| 0x42200F, 0x422099 | `level7::kDispenserBoxCalls` | The dispensers: while the byte 0x52F1CB is set, a run whose `kPlayer` is in a box (0x49F460(point, min x, max x, min z, max z): 1 inside) makes one particle: the gumball machine (0x421FE9..0x42206B, kind 0x19, sound 0x74) and the second (0x422073..0x42210D, kind 0x18). The particle is updated as the player whose run made it. |
| 0x52F9C0 | `level7::kSpringCount` | int the spring on `kPlayerSurface` 8 (0x42186E `kSpringStart` .. 0x421960 `kSpringEnd`): with 0x52F38E and `kPlayerWord64C` not 0 and the count 0, the player on it starts it at 2 (0x421885..0x4218A6); above 0 it grows by `kFrameTicks` (operands 0x4218BF, 0x42194D `level7::kSpringTicksReads`) and as it passes 6 the player in `kPlayer` is thrown up (0x434090 at 0x4218F6); past 0x20 it goes to -0x20 and back up to 0. |
| 0x4214DA | `level7::kStandTestCallAt` | The spring on object 0: while 0x52FA24 is above 0, every run whose object 0 has `kObjectStoodOn` (`ObjectFlags`) throws the player in `kPlayer` up (0x4214D9..0x421572). |
| 0x421C0A, 0x421D7C | `level7::kLiftThrows` | The lifts, objects 0xA and 0xE: stood on and pushed down they start (0x421A9E, 0x421C72), rise by `kFrameTicks` and, past their top (0x421BDB, 0x421D4B), throw up the player in `kPlayer` if the object is stood on and not touched (`ObjectFlags` at 0x421BFB, 0x421D6D), once, in the run that sees the top; the throw runs from 0x421C0A to 0x421C52 and from 0x421D7C to 0x421DC5. |
| 0x421F39 | `level7::kLockShots` | The locks, creatures 7, 8 and 9 (defs at 0x52CD1C, 0x52CDB8, 0x52CE54): every run gives their defs the flags 4 when the `kShotsLeft` of the player in `kPlayer` is 6, else 5 (0x421F39..0x421F79). |
| 0x52FA14 | `level7::kBossStart`, `kBossTalkCallAt`, `kBossTalkTimerRead` | int the dinosaur boss's phase (creature 0, type 26, update 0x420AF0). In 0 the first run with 0x52F38E not 0, `kPlayer` y above -0x63C and `kCameraArea` 4 sets 1 and starts the talk (`StartTalk` at 0x42256D); in 1 the first run whose `kTalkTimer` reads 0 (0x42257E, operand 0x422580) sets 2 and the fight starts (0x422586..0x4225B0); from 3 it counts to 0x78 and ends the level (0x4A0DB0(4, 0) at 0x4225DA). 0x422524 (`mov eax, [0x52FA14]`) is on every path into it. |

### Boss 3 (the game's level 9)

The ninth level played; the game numbers it level 9. Script 0x424490. The boss is creature record 0 (0x52C840); its phase is int 0x52FC04 (`boss3::kBossPhase`).

| Address | Name | Description |
|---|---|---|
| 0x424B24, 0x424B5B, 0x424C0E | `boss3::kBossIntroCallAt`, `kBossIntroPathCallAt`, `kBossIntroMoved` | In phase 0 the first run whose `kPlayer` z is above -0x1BB58 sets 1, restarts the music (0x47D880), turns his camera to the boss (`CameraTo`), puts his `kCameraPlace` above him and sets his camera path (`CameraPath`) (0x424AE7..0x424B5B). In 1 every run moves his `kCameraPlace` up by `kFrameTicks` and his `kCameraLookAt` to the boss (0x424BA1..0x424BE6); the first whose `kCameraTurnTimer` is 0 sets 2 (0x424C0E..0x424C1B). |
| 0x424930, 0x42495E, 0x4249F5 | `boss3::kBossHitCallAt`, `kBossDeathCallAt`, `kBossDeathPathCallAt` | The run that sees the boss's health (+0x7E) change below phase 4 (0x424850..0x42488E): in 2 `CameraTo`(boss, 0x168, 0x10); at 10 or below `CameraTo`(boss, 0xF0, 0x10), `kCameraPlace` by his yaw, the level's token bit, phase 4 and `CameraPath` (0x424944..0x4249F5). |
| 0x424C6A, 0x424CED, 0x424DE3, 0x424F31 | `boss3::kBossScene`, `kBossSceneTimerReads` | In 2, while 0x52FBC0 and the run's `kCameraTurnTimer` are not 0 (the scene after a hit), every run sets his camera at one of the boss's helpers (0x424C68..0x424CE5) and, by his timer, starts the helpers (below 0x12C, 0x424CEB..0x424DD0), makes particles at one (0xB9 to 0x12C, 0x424DE1..0x424E56) and bursts it (below 0x3C, 0x424F2F..0x424FCB). 0x424C6A is on the only path into it; the other three are the operands of its timer reads. |
| 0x425072, 0x425090 | `boss3::kBossLowerNearCallAt`, `kBossLowerYRead` | In 3, while `kPlayer` is near the boss (`Near`, 0xC8), its height 0x52FBCC comes down to his y by `kFrameTicks` (0x425089..0x4250B6), otherwise back up (0x4250C1..0x4250E8). |
| 0x42514D, 0x425180 | `boss3::kBossDeathEnd`, `kBossPhasesDone` | In 4 every run moves his `kCameraPlace` up by `kFrameTicks` (0x4250F7..0x42510C); the first whose timer is below 0x78 raises event 1 on the boss and sets 5; in 5 the first whose timer is 0 sets his `kEventState` to 1 (0x42514D). 0x425180 is on every path after the phases. |
| 0x4251B1 | `boss3::kBossAttackNearCallAt` | While 0x52FC00 is 0, a run whose `kPlayer` is near the boss (`Near`, 0x190) is attacked: beam (0x44E100), sound 0x87, particles, and `PlayerHurt` when the beam's end is near him (0x4251B6..0x4253FC). |
| 0x42449E | `boss3::kAmbientSoundCallAt` | `StartSound`(0x67, 0), the first thing every run of the script does. |

### Level 8

Script 0x423200.

| Address | Name | Description |
|---|---|---|
| 0x4235C9, 0x423FF2 | `level8::kAreaSections` | Its area sections test `kPlayerArea` (their `variable`): area 4, the claw machine (0x4235DB..0x423F29: its button on `kPlayerSurface` 8 at 0x42369E, its moves and drop by `kFrameTicks`); area 2, the cannon (0x423FFF..0x4241B1). The boss's area 5 test (0x424279) is in the code every run runs. |
| 0x52F2F8 | `level8::kOwnedEvents` | int the zipline race, in the code every run runs: its talk (`StartTalk` at 0x42331E, creature 1 at 0x52C8DC) sets 1, then 2 once the player's `kTalkTimer` reads 0 (0x42334C..0x423362). In 2, with 0x52F39C not 0, a `kPlayer` whose y is not below -0x1419A loses (4, 0x423378), one in the end box wins (3, token 0x4A0DB0(2, 0) at 0x4233B8), one out of the course box loses (4, 0x4233E7); the racer reaching the end first also sets 4 (0x42348A..0x423499). |
| 0x4235AD, 0x422D24 | `level8::kLightningBoxCallAt`, `kLightningTicksRead` | The lightning box: every run whose `kPlayer` is in the box (0x49F460) calls 0x422D20(0) and (1) (0x4235B9..0x4235C1), whose timers 0x52FB90 run by `kFrameTicks` (read at 0x422D23) and strike near `kPlayer` (0x422DDF..0x422E4D), adding beams (0x44E100 at 0x422F16). |
| 0x423805 | `level8::kClawSoundCallAt` | The claw machine's motor sound (`StartSound` 0x82 at 0x52FAE8), every frame it moves (0x4237F1..0x423805). |
| 0x42402C, 0x424096, 0x4241AC | `level8::kCannonStep`, `kCannonNearCallAt`, `kCannonFired` | The cannon (area 2, `kPlayer` x below 0x1B467): its timer 0x52FB98 grows by `kFrameTicks`; past 0xC8, each frame the byte 0x52F1C9 is set (0x42402C) it steps along its path 0x52FAF8 (0x424039..0x424081) and fires at `kPlayer` when he is near the new point (`Near`, range 0x300, at 0x424096; `ParticleAdd` at 0x42419B, sound 0xD at 0x4241A7). 0x4241AC is after both. |
| 0x52FAE0 | `level8::kBossStart`, `kBossTalkCallAt`, `kBossTalkTimerRead` | int the boss's phase (update 0x422660). In 0 the first run with 0x52F38E not 0, `kPlayerArea` 5 and `kPlayer` y above -0x27A80 sets 1 and starts the talk (`StartTalk` at 0x4242AE); in 1 the first run whose `kTalkTimer` reads 0 (0x4242C0, operand 0x4242C2) sets 2 and the fight starts (0x4242CC..0x42430E); from 3 it counts to 0x78 and ends the level (0x4A0DB0(4, 0) at 0x424344). 0x424263 (`mov eax, [0x52FAE0]`) is on every path into it. |

### Level 10

Script 0x425F60.

| Address | Name | Description |
|---|---|---|
| 0x427B17 | `level10::kAreaSections` | Its area section tests `kPlayerArea` (its `variable`): areas 7 and 0xC enter the fire spouts (timers 0x52FC2C, 0x52FC64, 0x52FC60 by `kFrameTicks`, 0x427B2F..0x427D60; 0x427B2F loads `kFrameTicks` into ecx); listed as area 7. |
| 0x52F2F8 | `level10::kOwnedEvents` | int the token race down the shaft, in the code every run runs: its talk (`StartTalk` at 0x4280A2, creature 0x16) sets 1, then 2 once the player's `kTalkTimer` reads 0 (0x4280B4..0x4280EE). In 2 a run counts the HUD timer 0x52AD64 down each frame the byte 0x52F1CB is set, to 0x63 at once when `kPlayer` is in the box at the bottom; below 0x64 the race ends (0 and 0x4A0E60(2), 0x4280FE..0x42817D). |
| 0x52FC24 | `level10::kPlayerVars` | int the button puzzle's arm (`kPlayerSurface` 0, 1, 2, 0x426F51..0x427014): a landing (0x52F38E and 0x53C64C not 0) presses the button under `kPlayer` while it is set and clears it; in the air (0x53C64C 0) it is set again (0x4270D8..0x4270E4). Once solved (0x52FC14 bit 4) a timer (0x42715C..0x42716F). Kept per player. |
| 0x426173, 0x4262B3, 0x426412 | `level10::kVentNearCallsAt` | The vents: for three point lists (0x559C80, 0x559C84, 0x559C88), a run whose `kPlayer` is near a point (`Near`, 0x480) makes its steam and, the frame the timer 0x52FCD0 passes 0x78 (0x52FC5C, 0x4260DF..0x42611F), its puff and sound 0x8B. |
| 0x4267D2, 0x42694F, 0x426B29, 0x426CFE, 0x425EB0 | `level10::kColumnTicksReads`, `kColumnAir` | The air columns (lists 0x559C90, 0x559C98, 0x559C74, 0x559C70, 0x426643..0x426D82): a run whose `kPlayer` is in one lifts him (0x52F36C by `kFrameTicks`, the four operands) and shows its air (0x425EB0(point, kind, count): sound 0x8C, particles). |
| 0x425ED4, 0x426E07, 0x427437, 0x4274B5, 0x427EF2 | `level10::kPlaceSoundCallsAt`, `kFrameSoundCallsAt` | Sounds every run starts each frame: at a place, a column's air near `kPlayer` (0x8C in 0x425EB0) and the big fan's near him (0x8C); for him, the lifts' hum by his collision's 0x72D2A4 (0x90, 0x8F between the lift's node and `kCamera`) and the fans' while his boss health bar (0x52C832) shows and 0x52FC34 is not 0 (0x8C, 0x427ED3..0x427EF2). |
| 0x4272B9, 0x427682 | `level10::kLift1Hang`, `kLift0Hang` | Once solved, the lifts run along their paths and stop while `kPlayer` hangs (`kHangObject`) from object 1 or one in the int16 list 0x4F3616 (0x4272B9..0x427682), or object 0 or one in 0x4F362A (0x427682..0x427A62). |
| 0x52FC4C | `level10::kBossStart`, `kBossTalkCallAt`, `kBossTalkTimerRead` | int the boss's phase (update 0x425700). In 0 the first run with 0x52F38E not 0 and `kPlayer` y above -0x1C2509 and below -0x1AC1C9 sets 1 and starts the talk (0x427DB4); in 1 the first run whose `kTalkTimer` reads 0 (0x427DC7, operand 0x427DC9) sets 2 (0x427DD3..0x427E03). 0x425F70 is at the script's start. |

### Level 11

Script 0x42A130; helpers it calls: 0x428E70, 0x4295B0, 0x429910, 0x429FB0.

| Address | Name | Description |
|---|---|---|
| 0x42AAF9, 0x42AEC3, 0x42AFFA | `level11::kAreaSections` | `kCameraArea` 2: the cannon (its first instruction, 0x42AB02, loads `kFrameTicks` into ecx; timers 0x52FD80, 0x52FDF4, a ball every 1.7 s from one of two fixed barrels, `ParticleAdd` kind 0x4C at 0x42AB70, second barrel at 0x42AC72..0x42AC8B); `kPlayerArea` 5: a texture's scroll 0x52FDA8; `kPlayerArea` 4: particles from the table 0x4F3ED4 by the timer 0x52FDB0. |
| 0x52F2F8 | `level11::kOwnedEvents` | int the horseshoes, in the code every run runs: the first talk (`StartTalk` at 0x42A98A, creature 2) sets 1 (and 0x830D4C, 0x42A992), then 2 once the player's `kTalkTimer` reads 0. In 2 the HUD timer 0x52AD64 runs down each frame 0x52F1CB is set (0x42AA9B), to 0x63 at once when `kCameraArea` is not 1, 4 or 8; below 0x64 it ends (0). A talk while it is not 0 wins once 0x830D4C is 5 or more (3, 0x42AA0A..0x42AA63). |
| 0x52F398, 0x42A13E | `level11::kCarryTimer`, `kCarryRead` | int16 in `kPlayerState` the player's carry timer (0x384 when he picks something up, 0x4A5147; `PlayerHurt` writes it at 0x4072A8). While it is not 0 the script turns collision object 0x19 off and 0x1A on (0x4878D0, 0x4878A0), and back at 0 (0x42A13B..0x42A17E, state 0x52FDC0). |
| 0x42A1AF, 0x42A1E0 | `level11::kWaterSoundCallsAt` | The water level 0x52FDFC moves to 0x52FD30 by `kFrameTicks` with sound 0x95 every frame it moves (0x42A19A..0x42A20B). |
| 0x52FD30, 0x52FDFC, 0x53C5E8, 0x42A237 | `level11::kWaterOn`, `kWaterOnSet`, `kBathroomArea` | The bathroom's water: the switches set the target 0x52FD30 (0x42A325..0x42A37C, 0x429B80); each run moves the level 0x52FDFC to it. While the level is not 0 each run sets the player's water on (0x53C5E8 1, in `kPlayerState`) at the height 0x53C628 = level + 0x2EA18 (0x42A225..0x42A231), with no area test; at 0 off (0x42A215). The player code takes him as in water below that height (0x4A2D97..0x4A2DA4, 0x436311..0x43631C). The bathroom is `kPlayerArea` 5 (log a8ac5902). |
| 0x42A28C, 0x42A21B | `level11::kWaterSurfaceCallsAt` | 0x428C80 (nodes): shows the water's surface nodes 0x2B, 0x14..0x17 (table 0x4F3FE8, shown mask 0x52FD3C) by the level, all hidden while `kCamera`'s y is below 0x53C628 (0x428C80..0x428C98); 0 at water level 0. The mod repeats it before each view with that view's camera (`level11View`). |
| 0x42A480 | `level11::kDoorNearCallAt` | `Near`(doorway (0x2CC2E, 0x2EE2B, 0xFFFD03FD), `kPlayer`, 0x80): the run sets the water's target to 0 (0x42A496), so the water drains as the player leaves. |
| 0x42A2B7, 0x42A335, 0x42A65A, 0x429A8F, 0x429FED | `level11::kStandTestCallsAt` | `ObjectFlags` & 3 == 2 tests of what `kPlayer` lands on (0x53C64C -0x28, or 0x52F38E): the two button lists, the spring object 0xC that throws him (0x434090 at 0x42A6A6), the switches (0x429910, `CameraTo` at 0x429B0E) and the floating platforms (0x429FB0). |
| 0x52FD40 | `level11::kBossStart`, `kBossTalkCallAt`, `kBossTalkTimerRead` | int the boss's phase. In 0 the first run whose `kPlayer` is in the box (0x42ABD8) with y below 0x1F448 sets 1 and starts the talk (0x42AC03); in 1 the first run whose `kTalkTimer` reads 0 (0x42AC14, operand 0x42AC15) sets 2 (0x42AC21..0x42AC52). 0x42A145 is at the script's start. |
| 0x4282D0 | `level11::kBossUpdate` | The boss's update (creature callback, set at 0x406F97). At 0x428383 (`mov eax, [0x52F304]`): in phase 2 with its shot timer, bolts hit it (def flags 7, 0x428359, 0x4283A4) only while `kPlayer`'s y is from 0x1BCA1 to 0x22405 (`kBossHitLow`, `kBossHitHigh`) and its hit timer 0x52FD10 (0x3C after each health change, 0x4282FF) is 0; otherwise they pass through (def flags 4) and it goes home (+0x5C/+0x64 from +0x50/+0x58, 0x4283A9..0x4283BB). It shoots kind 0x61 (ParticleAdd at 0x4284DC) when its timer +0x8A runs out, at `kPlayer`'s x and z (0x4520D0 at 0x428474) when within 0x100 of its facing (+0x0E), else straight on. In phase 2 it sets the bar length (health − 9)·54/20 and `kBossBarTimer` while `kCameraArea` is 2 and `kPlayer`'s y is below 0x22405 (0x42852F..0x428575), and phase 3 below 10 health (0x42857E..0x4285AF). |
| 0x4295B0 | — | (area, node, node, bit) a turret, called for six at 0x42A5F0..0x42A634. In a run whose `kPlayerArea` is `area`, with `kPlayer` within 0x480 of it (0x4295E8): `PlayerHurt` when within 0x32 (0x429604); smoke while its bit of 0x52FD48 is set (inferred destroyed); otherwise it turns toward `kPlayer` by `kFrameTicks` * 8 and calls 0x428700. |
| 0x428700 | — | (position, angle) a turret's shot while 0x52FD8C is above 1000 and `kPlayer` is 0x7D0 or more away (units of 32, x and z only, each with a random offset of -0x80..0x7F times 0x80, 0x428715..0x428793; `level11::kTurretNearest`): `ParticleAdd` kind 0x5C (touch type 4, damage 8) along the angle, aimed at `kPlayer`'s height, sound 0x92. |
| 0x42A5F0, 0x42A5FD, 0x42A60A, 0x42A617, 0x42A627, 0x42A634 | `level11::kTurretCallsAt` | The six turret calls (areas 3, 2, 5, 4, 1, 2; first nodes 0x32..0x36, 0x3A in `kTurretNodes`; range 0x480 `kTurretRange`). |
| 0x52FD8C, 0x428702, 0x42972B, 0x429744 | `level11::kTurretTimer`, `kTurretTimerRead`, `kTurretTicksReads` | int the turret timer: it advances by `kFrameTicks` (0x42A5AB..0x42A5C3), gains 1000 above 300 (0x42A5CD) and loses 1300 above 1000 after the turrets (0x42A639..0x42A64A), one volley a time; 0 at the level's start (0x429F42). The reads are the operands of 0x428700's test of it (0x428701) and of the turrets' turn by `kFrameTicks` (0x429729, 0x429742). |

### Boss 4 (game level 12)

Script 0x42B3A0..0x42BE57; level start 0x42B300, restart point 0x42B2D0. The boss is creature record 0.

| Address | Name | Description |
|---|---|---|
| 0x52FE24 | `boss4::kBossPhase` | int the phase. 0: the first run whose `kPlayer` x is above 0xFFFE74D5 sets 1, restarts the music, `CameraTo`(boss, 0x12C, 0x10) at 0x42B5ED (`kBossIntroCallAt`) and sets his `kCameraLookAt` y and `kCameraPlace` by the boss, sound 0xD8 (0x42B5CE..0x42B62F; `kBossIntroSet` 0x42B634 after). 1: every run moves the boss up and the current `kCameraPlace` by `kFrameTicks` while his `kCameraTurnTimer` is not 0; the first whose timer is 0 sets 2 (0x42B69F..0x42B73D); `kBossPhaseTest` 0x42B746 on every path after. 2: the run that sees the boss's health change from 0x52FE00 makes him unhurtable 0x3C ticks (def flags 4, 0x52FE04); below 10 sets 3 with `CameraTo` at 0x42B859 (`kBossDeathCallAt`) and the token bit; shots and moves by the timer 0x52FE30 (ParticleAdd kinds 0x6C, 0x6D). 3: the boss spins and rises; every run starts sound 0x9E (0x42BC50, `kRiseSoundCallAt`) and a particle (kind 0x70 at 0x42BCB8, `kRiseParticleCallAt`) and sets his camera by the boss; the first whose timer is 0 sets `kEventState` 1 (0x42BD8A, `kBossDeathEnd`) and 4. Phases 1 and 3 put a `kPlayer` below y 0xFFFEEE90 back at (0xFFFE2584, 0xFFFED430, 0xF699). |
| 0x42BAEA | `boss4::kBossShotCallAt` | The boss's shot (`ParticleAdd`) at 0x92, 0x8A and 0x7E of the timer 0x52FE30: kind 0x6C straight along its yaw, or kind 0x6D (while 0x52FE34 is set, or at 0x8A with health below 0x14), which homes on the `kPlayer` of the run that updates it (flags 8, +0x10 -1; 0x410FC3..0x410FFA). The mod gives each shot to the player the boss's update runs as. |
| 0x42B3AC | `boss4::kAmbientSoundCallAt` | StartSound 0x67, first in every run. |
| 0x52B7E0 | — | int the boss's health bar, (health - 9) * 54 / 10 (0x42BD9E..0x42BDD2). |

### Level 13

Script 0x42CA60..0x42D3C4; helpers it calls: 0x42C3E0 (the five moving platforms, paths from 0x559C70, `SetObjectVelocity` by `kFrameTicks`), 0x42C810 (an air point's particles).

| Address | Name | Description |
|---|---|---|
| 0x52F2F8 | `level13::kOwnedEvents` | int the weights mission, in the code every run runs: the first talk (creature 5, 0x52CB4C) sets 1, then 2 once the player's `kTalkTimer` reads 0 (HUD timer 0x52AD64 at 0xA0); it ends below 0x64 (0x42D119..0x42D16A); a talk with 0x830D4C at 5 or more wins (3). |
| 0x42CA92, 0x42CAC1 | `level13::kTiltCallsAt` | The two balancing wings: while `kPlayerArea` is 2, 4 or 5 each run tilts collision objects 3 and 4 (`TiltObject`, nodes 6 and 7) by `kFrameTicks`, angles in 0x52FF20 and 0x52FF24. The mod tilts each once a frame with the frame's ticks: in LevelFrame's run, else in the first own run that gets there. |
| 0x42CE3C..0x42CE64, 0x52FE48 | `level13::kPlatformCallsAt`, `kPlatformLastX` | The five moving platforms (the luggage, 0x42C3E0 (index, 0x7D)), 0x20 bytes each from 0x52FE48: path position, speed, last x (0x52FE50) and z, object. Once its speed is above half, a run that finds its x and z as the last run left them takes it as stuck and turns it back (0x42C4D7..0x42C517; platforms 2 and 3 both go back, 0x42C524..0x42C5B4); every run keeps its x and z (0x42C5D0, 0x42C5E7). The mod tests it in LevelFrame's run only. |
| 0x42CD1C, 0x42CD75, 0x42C72C | `level13::kStandTestCallsAt` | `ObjectFlags` & 2 tests of what `kPlayer` lands on (0x53C64C not 0): the pads, objects 0 and 0xE, and the moving platforms; each throws him up (0x434090 (vertical speed, 2) at 0x42CD47, 0x42CD9B, 0x42C754, `level13::kThrowCallsAt`; it sets his vertical speed and jump state, 0x434090..0x4340CB) with sound 0x1C. The mod throws every player standing on the object with him. |
| 0x48B660 | — | (collision entry, x, y, z) adds a push to the collision body of entry 0 (0x729180, `kPlayerState`) by the ramp 0x7295A0, which grows by 0x100 a call (0x48B6DC..0x48B737); nothing while 0x53C660, 0x53C668 or 0x53C618 is set. Called by level 10's air columns (0x425EB0) and level 13 (`level13::kPushCallsAt`: the fans' air 0x42CCEF, the conveyors by `kPlayerSurface` 0x20..0x24, 0x42CEE8..0x42CF50). |
| 0x52FF18, 0x42CB2C, 0x42CB30 | `level13::kFanPower`, `kFanPowerStore`, `kFanPowerUsed` | int the fans' power: while the byte 0x54DA10 is set, every run moves it by 2 towards 0 or 0x80 by the half of the turn 0x52FF28 (0x42CAFF..0x42CB2A), then turns nodes 0..3 by it and `kFrameTicks`. In `kPlayerArea` 4 each air point of 0x559C74 flips it (0x80 - power, 0x42CBCE..0x42CBDE), makes particles (0x42C810 at 0x42CC27) and pushes `kPlayer` up inside it. |
| 0x52FE40 | `level13::kAreaNodesShown` | int nodes 0x10..0x13 shown (1) while `kPlayerArea` is 3, hidden otherwise (0x42CE69..0x42CECD); the mod sets them before each view by its player's area (`level13View`). |
| 0x52FF1C | `level13::kBossStart`, `kBossTalkCallAt`, `kBossTalkTimerRead` | int the boss's talk: in 0 the first run whose `kPlayer` is within 0x12C of creature 32 (0x52DBC0), y below 0xFFFC99F2 and 0x52F38E set sets 1 and starts the talk (0x42D1BD); in 1 the first whose `kTalkTimer` reads 0 (operand 0x42D1D1) sets 2; from 3 it counts by `kFrameTicks` to 0x78, then 0x4A0DB0(4, 0) (0x42D22F). The talk wait's start is 0x42CADA (`kBossStart`). |

### Level 14

Script 0x42E790..0x42F30E; helpers it calls: 0x42DCB0 (the spinning machine: object 0 spun by `kFrameTicks`, nodes 0xA, 0xB, 0xD hurt a `kPlayer` within 0x50), 0x42E1D0 (nodes moved by 0x52FFEC, which grows by `kFrameTicks`), 0x42D710 / 0x42D8B0 / 0x42D9C0 / 0x42DB10 (the pad puzzle's state 0x52FFD0 and nodes).

| Address | Name | Description |
|---|---|---|
| 0x52F2F8 | `level14::kOwnedEvents` | int the path without jumping, in the code every run runs: the first talk (creature 0x26, 0x52DF68) sets 1, then 2 once the player's `kTalkTimer` reads 0 (HUD timer 0x52AD64 at 0xAA). In 2: 0x830CF0 at 2 ends it (0); a jump of `kPlayer` (0x52F38C 1..4) or his `kPlayerSurface` 0 sets the timer to 0x63; below 0x64 it ends (0x4A0E60(2)). |
| 0x42E7CD, 0x42EA4A, 0x42E9A1 | `level14::kPuzzleNearCallAt`, `kPuzzleEnd`, `kLandedRead` | The pad puzzle, for a run whose `kPlayer` is within 0x1F4 of (0xFFF2D540, 0xFFFF0609, 0xFFF6728E): timers 0x52FF70, 0x52FF7C and its intro 0x52FFC8 (`CameraTo` node 0x74) by `kFrameTicks`; while 0x52FF70 is above 0 a landing (`kPlayerWord64C` -0x28) on a pad (`kPlayerSurface` 0x20..0x23) takes one from it and presses the pad (0x42D710). The mod runs it with the frame's ticks once a frame in the first run whose player is near, and takes each landing in its player's own run. |
| 0x42E79C, 0x42EE5C, 0x42EED1 | `level14::kSoundCallsAt` | Sounds every run starts: 0x6F, and 0x9C, 0x9B at points three quarters of the way from nodes 0 and 0x44 to `kCamera`. |
| 0x42EFA1 | `level14::kDripCallAt` | While the byte 0x52F1C8 is set every run makes a particle (kind 0x1B) near `kCamera` where the ground is below it. |
| 0x52FFA8 | — | int the lightning timer by `kFrameTicks`: below 0x20 the run's screen colour (`kScreenColour`) flashes, thunder 0x70 at 0x52FFD8 by 0x52FFB0 (0x42EFA9..0x42F0E4). |
| 0x52FFAC | `level14::kBossStart`, `kBossTalkCallAt`, `kBossTalkTimerRead` | int the boss's talk: in 0 the first run whose `kPlayer` is within 0x12C of creature 46 (0x52E448) sets 1 and starts the talk (0x42ED6C); in 1 the first whose `kTalkTimer` reads 0 (operand 0x42ED80) sets 2; from 3 it counts by `kFrameTicks` to 0x78, then 0x4A0DB0(4, 0). The talk wait's start is 0x42EA97. |

### Boss 5 (game level 15)

Script 0x42FC50..0x430913; the bosses are creature records 0, 1 and 2 (health 0x1D each at 0x42FE03..0x42FE0F). The game's level 16 script (0x430940) is a lone ret.

| Address | Name | Description |
|---|---|---|
| 0x52FFF8, 0x430136, 0x430169 | `boss5::kIntroTimer`, `kIntroCallAt`, `kIntroPathCallAt` | int the intro's timer. In 0 the first run whose `kPlayer` x is below 0xFFFE9427 sets 0x50, `CameraTo`(0x530038, 0x1E0, 0x38), raises his `kCameraPlace` and `kCameraLookAt` and sets his camera path (`CameraPath`). It counts by `kFrameTicks` to 0x3E8, with sounds and the bosses' moves at 0x96, 0x118, 0x14F, 0x1AE. While his `kCameraTurnTimer` is between 0xF0 and 0x168 (phase below 3) every run moves his `kCameraPlace` by `kFrameTicks`; the first run whose timer is below 0x1E starts the fight (0x530008). |
| 0x530064, 0x4305D9, 0x4306B4, 0x430700, 0x430602, 0x430736 | `boss5::kPhase`, `kFallenCallAt`, `kEndCallAt`, `kEndPathCallAt`, `kFallenSet`, `kPhasesDone` | int the phase, raised to 3 by the bosses' code. 3: the first run sets 4, `CameraTo`(boss 0x52FFF4, 0x78, 0x20) and lowers his camera points. 4: the first whose `kCameraTurnTimer` is 0 sets the token bit and 5, `CameraTo`(creature 4, 0x12C, 0x40), `CameraPath`, `kExitState` 1 and `kFadeTimer` 0xF0. 5: every run moves his `kCameraPlace` z by `kFrameTicks`. |
| 0x430545 | `boss5::kAmbientSoundCallAt` | StartSound 0xA8 every run, its pitch 0x830E3C by the timer 0x530068. |

## Messages

| Address | Name | Description |
|---|---|---|
| 0x4A66A0 | `GameLog` | (fmt, ...) appends to `toy2.log` when 0x882F38 is non-zero. |
| 0x4A8710 | `GameFatal` | (fmt, ...) "Soft Abort - file Line n" to `toy2.err` and a message box, then exits. |
| 0x4A87E0 | `GameWarn` | (fmt, ...) "WarnError - file Line n" message box. |
| 0x4A8870 | `GameDebugPrint` | (fmt, ...) OutputDebugString; reports e.g. "sprite buffer underrun". |
| 0x431900 | `D3DError` | (call, result) logs a failed Direct3D call. |

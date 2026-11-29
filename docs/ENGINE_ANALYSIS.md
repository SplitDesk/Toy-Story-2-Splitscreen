# Toy Story 2 (`toy2.exe`) Engine Analysis for 64-Player Single-Window Splitscreen

## 1. Verified Executable & Environment
- **Target binary**: `toy2.exe` (English PC CD release, unmodified on disk)
  - Size: `1,290,290` bytes
  - SHA-256: `023EB6A9459443B34D24CF685591BFEB3B95E1ACF579405F6D8FA4407CCBDAF0`
  - ImageBase: `0x00400000`
  - `.text` section: `0x00401000 .. 0x004dbd4b` (raw offset = `VA - 0x00400000`)
  - `.rdata` section: `0x004dc000 .. 0x004de400`
  - `.data` + BSS section: `0x004df000 .. 0x00e4ed34`
- **Plugin Loader**: DxWrapper (`dsound.dll` + `dsound.ini` with `LoadPlugins=1`), loading `.asi` modules from `plugins\`.

---

## 2. Player & Creature Structs (`CREATURE_SIZE = 0x9C`)

### 2.1 `Creature` (`0x9C` = 156 bytes)
Player 1 (Buzz Lightyear) resides at `0x0052f300` (`0x0052f300 .. 0x0052f39b`), followed directly by player-specific state through `0x0052f3c7`.

| Offset | Type | Field | Notes |
|---|---|---|---|
| `+0x00` | `int32_t` | `x` | World X coordinate (fixed-point) |
| `+0x04` | `int32_t` | `y` | World Y coordinate |
| `+0x08` | `int32_t` | `z` | World Z coordinate |
| `+0x0C` | `int16_t` | `rotX` | Pitch (12-bit `0..0xFFF`) |
| `+0x0E` | `int16_t` | `rotY` | Yaw (12-bit `0..0xFFF`) |
| `+0x10` | `int16_t` | `rotZ` | Roll (12-bit `0..0xFFF`) |
| `+0x12` | `int16_t` | `animA` | Primary animation ID (`-1` = none) |
| `+0x14` | `int16_t` | `modelId` | `1` = Buzz Lightyear |
| `+0x16` | `int16_t` | `animB` | Secondary animation ID (`-1` = none) |
| `+0x18` | `int32_t` | `frameA` | Primary animation frame (`(frame << 16) | blend`) |
| `+0x1C` | `int32_t` | `frameB` | Secondary animation frame |
| `+0x20` | `int32_t` | `floorY` | Ground probe height (`0x80000000` reset) |
| `+0x24..+0x28` | `int16_t[3]` | `lightDir[3]` | Directional lighting/tint vector (used if `+0x34 == 1` at `0x004cdc65` & `0x0044120e`) |
| `+0x2C..+0x30` | `int16_t[3]` | `scale[3]` | Model scale (`0x1000` = 1.0f) |
| `+0x32` | `int16_t` | `scaleMode` | `0x8000` / bit-0 uniform/axis scaling mode |
| `+0x34` | `int32_t` | `tintRgbAndFlag` | `1` = use `lightDir` in `0x004cdc65`; low 24 bits also read as tint bytes at `0x004411f5` |
| `+0x38..+0x3C` | `int16_t[3]` | `bbox[3]` | Bounding extents |
| `+0x3E` | `int16_t` | `radius` | Collision radius |
| `+0x40` | `uint16_t` | `flags` | Bit 0 (`0x0001`): visible in render list; Bit 8 (`0x0100`): special movement flag |
| `+0x42` | `int16_t` | `cullDist` | Visibility cull distance |
| `+0x48` | `int16_t` | `targetRotY` | Target yaw |
| `+0x68..+0x70` | `int32_t[3]` | `vel[3]` | `velX`, `velY`, `velZ` |
| `+0x7E` | `int16_t` | `state` | Creature / action state |
| `+0x8E` | `int16_t` | `grounded` | Grounded indicator |

### 2.2 Per-Player Globals Swapped Across Player Contexts
To run up to 64 independent Buzz players inside one `toy2.exe` process, each `PlayerContext` saves and restores these exact global regions during simulation and rendering:
- `0x0052f300 .. 0x0052f3c7` (`0xC8` bytes): Player `Creature`, health (`+0x96`), hurt timer (`+0x98`), lives (`+0x9A`), grounded2 (`+0x9C`), coins (`+0x9E`), camera target position (`+0xA0..+0xAB`) & target rotation (`+0xC0..+0xC5`).
- `0x0053c5d0 .. 0x0053c85f` (`0x290` bytes): Buzz movement, jump/hover, spin, stomp, laser, grapple, and state machine globals (`UpdateBuzz` at `0x00436220`).
- `0x005281d8 .. 0x005282f3` (`0x11C` bytes): Buzz surface/collision contact state.
- `0x0052ad88 .. 0x0052adbf` (`0x38` bytes): Mapped pad word (`0x0052ad88`), action timers, active flags (stops right before camera transform at `0x0052adc0`).
- `0x0052adc0 .. 0x0052add3` (`0x14` bytes): Active camera transform (`int x, y, z; short pitch, yaw, roll; short pad`).
- `0x0050a0d0 .. 0x0050a547` (`0x478` bytes): Camera controller timers, modes, interpolation & lookaround state (`UpdateCamera` at `0x00405860`).
- `0x0052b7e8 .. 0x0052b817` (`0x30` bytes): Camera spline/transition state (stops immediately before `0x0052b818` `g_Paused`).
- `0x00882794 .. 0x0088279F` (`0x0C` bytes): Raw pad state (`0x00882794` = prev buttons, `0x0088279c` = current buttons). Note `0x0088278c` is the current level ID and must NOT be swapped per player.
- `0x00882920 .. 0x00882967` (`0x48` bytes): Edge-triggered pad state & weapon/shield timers.
- `0x00731cd8 .. 0x00731cdf` (`0x08` bytes): Analog stick axes (`int axisX, axisY` in `-0x8000 .. +0x8000`).

---

## 3. Hardcoded 64-Slot Render List & Bone Matrix Buffer Limits

In vanilla `toy2.exe`, `0x00529d48` holds only `64 * 4 = 0x100` bytes before colliding with `0x00529e48`, and all three bone tables are fixed at 64 creature slots (`64 NPCs` leaves 0 room for 64 players). We relocate all four buffers to 256-slot aligned arrays in the plugin:

1. **`g_RenderList`**: `0x00529d48` (`Creature*[64]` -> `Creature*[256]`)
   - `.text` immediate VAs (`0x00529d48`):
     `0x0041496c`, `0x0043dac8`, `0x0043dad8`, `0x0043dafc`, `0x0043db99`, `0x0043dba2`, `0x0043dbbc`, `0x0043dbd2`, `0x004411aa`, `0x00441281`, `0x004a28c1`, `0x004a28d9`.
   - Plus `0x004a28e4` (`0x00529d4c` = `g_RenderList + 4` in `BuildRenderList`, which we replace via hook at `0x004a28b0`).
2. **`g_BoneRotOverrides`**: `0x00b1c3c0` (`int[64][32][3]` = `0x6000` bytes -> `int[256][32][3]`)
   - `.text` VAs:
     - `0x004cd122`: `mov ecx, 0x1800` -> patched to `0x6000` (dwords to zero-fill)
     - `0x004cd129`: `0x00b1c3c0` (`mov edi, ...`)
     - `0x004cdbda`: `0x00b1c3c0`
     - `0x004cd8c3`: `0x00b1c3c4` (`+4`)
     - `0x004cdbe4`: `0x00b1c3c4` (`+4`)
     - `0x004cdbea`: `0x00b1c3c8` (`+8`)
3. **`g_LocalBoneMatrices`**: `0x00b223e8` (`float[64][32][16]` = `0x20000` bytes -> `float[256][32][16]`)
   - `.text` VAs: `0x004cd15b`, `0x004cd847`
4. **`g_WorldBoneMatrices`**: `0x00b423f0` (`float[64][32][16]` = `0x20000` bytes -> `float[256][32][16]`)
   - `.text` VAs: `0x004cd84d`, `0x004cd8cb`, `0x004cdc53`

Additionally, `0x004cd8cf` (`8b 4f 04 33 d2 85 c9 8b 0d 10 24 b6 00 0f 94 c2`) only sets `*(int*)0x00e4d98c = 1` for the last entry in `g_RenderList` (`*(edi+4) == NULL`). Patching it to check `word ptr [eax + 0x14] == 1` (`modelId == 1`, Buzz Lightyear) gives every Buzz player proper torso/hip animation.

---

## 4. Gameplay Loop & Multi-Viewport D3D6 Rendering Pipeline

- **Main gameplay unpaused frame**: `0x0049dfe0` (called at `0x0049dc74` when `*(short*)0x0052b818 == 0`):
  - `0x0049e137`: `push 0x52f300; call 0x436220` (`UpdateBuzz`)
  - `0x0049e141`: `call 0x405860` (`UpdateCamera`)
  - `0x0049e146`: `push 0x52adc0; call 0x4ce050` (`Setup3DCamera`)
  - `0x0049e175`: `call 0x407440` (`UpdatePlayerCollisions`, skipped if `*(short*)0x0052f396 < 0`)
  - `0x0049e30c`: `call 0x49fd40` (`QueueHUD`)
  - `0x0049e311`: `call 0x4a28b0` (`BuildRenderList`)
  - `0x0049e31d`: `push 1; call 0x440f70` (`RenderSceneAndPresent`)
- **Scene render & present**: `0x00440f70(int presentFlag)`:
  - Clears active viewport via `0x004b2c80` -> `0x004abaf0` (`Clear2` using `*(RECT*)(*(BYTE**)0x00884008 + 0x20)`).
  - Applies `D3DVIEWPORT2` from `0x00884680` to D3D device via `0x004b2d50` -> `0x004b5630`.
  - `0x004b5630` copies `0x00884680 -> 0x00884640` and sets floating-point bounds `0x00884670..0x0088466c` and polygon clipper bounds `0x008845a0..0x008845ac`. Note `0x004b56aa` / `0x004b56b9` zeroes `0x008845a0` (`clipMinY`) and `0x008845a4` (`clipMinX`), assuming `dwX == 0, dwY == 0`! After `0x004b5630`, we must update `0x008845a4 = (float)vx`, `0x008845a0 = (float)vy`, `0x008845a8 = (float)(vx + vw)`, `0x008845ac = (float)(vy + vh)`.
  - Camera object `*(float**)0x00b623fc` stores `+0x44` = `invAspect = (float)vh / (float)vw`.
  - 2D sprites (`0x004b68b0` -> `call [0x00508724]` at `0x004b6a3e`) transform normalized `[0..1]` coords using `0x004abd90()` (`vw`) and `0x004abda0()` (`vh`) relative to `(0, 0)`. Intercepting at `0x004b6a3e` shifts the 4 `TLVERTEX` positions (`stride = 0x18`) by `+(float)vx, +(float)vy` when rendering split viewports.
  - `0x004418ff`: `call 0x004b2de0` (`EndScene` + optional backbuffer Flip); suppressed (`bFlip = 0`) on passes `0 .. N-2`, enabled on final pass `N-1`.
  - `0x0044190b`: `call 0x00490860` (frame limiter + `0x00452180` input poll); skipped on passes `0 .. N-2`, executed once on final pass `N-1`.

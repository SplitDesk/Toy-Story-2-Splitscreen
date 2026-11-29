#pragma once
// The player's event: a token given, a talk's reward, and the token menu.

#include <cstddef>
#include <cstdint>

#include "hook/hook.hpp"

namespace ts2::game::addr {

using hook::Code;

// The player's event (a token given, a talk's reward). PlayerStep4A0F80 sets
// kEventState 1 on its trigger (0x4A1324), holds Buzz in 1 (0x4A1810), starts
// the event's cutscene in 2 (0x4A186E), then sets 3 (the level ends) or 9
// (0x4A18A9). In 9 HudBuild shows "you have collected a token!" (0x49FE2F)
// with kEventChoice (0 keep on playing, 1 exit, 0x49FE69..0x49FEAD) and on
// Jump ends the event (3 at 0x49FF7B, 0 at 0x49FFAD).
// int, in kPlayerState (0x50A098..0x50A544): not 0 while the player's talk
// runs. StartTalk sets it (0x402935, 0x40293C), PathControl clears it at the
// talk's end (0x402B03). The level scripts wait for it before what follows a
// talk (level 1 0x41809E, level 2 0x4192AC, level 4 0x41D804).
inline constexpr uintptr_t kTalkTimer        = 0x0050A1F8;
inline constexpr uintptr_t kEventState       = 0x00830CC4;
inline constexpr uintptr_t kEventChoice      = 0x00830C94;
inline constexpr int32_t   kEventMenuState   = 9;
// In event state 9 Down picks "exit level?" (kEventChoice 1, 0x49FE57..
// 0x49FE74) and Up "keep on playing" (0, 0x49FE82..0x49FE9F). HudBuild draws
// the "exit level?" line with `push 0x72; call` (kExitChoiceLineCall), the
// call at kExitChoiceLineCallAt going to the text routine 0x401FB0.
inline constexpr Code      kExitChoiceLineCall = {0x0049FEFC, 3, {0x6A, 0x72, 0xE8}};
inline constexpr uintptr_t kExitChoiceLineCallAt = 0x0049FEFE;

}  // namespace ts2::game::addr

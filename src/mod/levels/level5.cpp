// Level 5's own hooks: its fan's sound plays once a frame, what the player
// stands on is his own, and its boss fights once its talk is over.

#include "mod/levels/levels.hpp"

#include "game/levels/level5.hpp"
#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

namespace level5 = game::addr::level5;

// The boss's fight waits for the end of its talk.
constexpr boss::TalkWait kBossTalk = {level5::kBossTalkCall, level5::kBossTalkCallAt, level5::kBossStart,
                                      level5::kBossTalkTimerRead};

// The fan's sound plays once a frame, in LevelFrame's run: every run of the
// script played it, three times a frame with two players.
using StartSoundFn = void(__cdecl*)(int sound, const void* at);
StartSoundFn g_startSound = nullptr;

void __cdecl fanSound(int sound, const void* at) {
    if (players::mainScriptRun()) g_startSound(sound, at);
}

// The balance throws, and the fan's switch takes, the player in kPlayer
// standing on them: their tests read the object's contact flags, which hold
// every player's, so player 1's run threw him when player 2 stood on the
// balance. The tests read the current player's own contacts.
using ObjectFlagsFn = int(__cdecl*)(int object);
ObjectFlagsFn g_objectFlags = nullptr;

int __cdecl standTest(int object) { return players::ownObjectFlags(object, g_objectFlags(object)); }

bool installStandTests() {
    for (const hook::Code& call : level5::kStandTestCall)
        if (!hook::codeMatches(call, "level 5 stand test call")) return false;
    for (uintptr_t at : level5::kStandTestCalls) {
        uintptr_t previous = 0;
        if (!hook::redirectCall(at, reinterpret_cast<void*>(&standTest), &previous, "level 5 stand test"))
            return false;
        g_objectFlags = reinterpret_cast<ObjectFlagsFn>(previous);
    }
    return true;
}

}  // namespace

bool installLevel5() {
    if (!installStandTests()) return false;
    uintptr_t previous = 0;
    if (!hook::codeMatches(level5::kFanSoundCall, "level 5 fan sound call") ||
        !hook::redirectCall(level5::kFanSoundCallAt, reinterpret_cast<void*>(&fanSound), &previous,
                            "level 5 fan sound"))
        return false;
    g_startSound = reinterpret_cast<StartSoundFn>(previous);
    return boss::installTalkWait(kBossTalk, "level 5 boss talk");
}

bool level5InZone(const uint8_t* creature, int slot) {
    return !boss::isUpdate(creature, level5::kBossUpdate) || boss::cameraArea(slot) == level5::kBossArea;
}

}  // namespace ts2::levels

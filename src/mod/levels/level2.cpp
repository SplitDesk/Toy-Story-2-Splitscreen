// Level 2's own hooks.

#include "mod/levels/levels.hpp"

#include <array>

#include "mod/levels/boss.hpp"
#include "mod/players/shared.hpp"

namespace ts2::levels {
namespace {

using game::Camera;
using game::mem;
using game::Player;
using players::g;
namespace addr = game::addr;
namespace level2 = game::addr::level2;

// The camera the script measures the mound point it is looking at from.
int32_t g_moundX = 0, g_moundY = 0, g_moundZ = 0;

// The mound smoke rises at a mound point near any player's camera: the
// script measures each point from the camera nearest to it.
void __cdecl moundPointTest(hook::Registers* registers) {
    const auto* entry = reinterpret_cast<const int32_t*>(registers->ecx + registers->esi * 4);
    const int32_t x = entry[1] * 32, z = entry[3] * 32;
    const Camera* camera = players::nearestCamera(x, level2::kMoundSmokeY, z);
    g_moundX = camera->x;
    g_moundY = camera->y;
    g_moundZ = camera->z;
}

// What the pump's test reads, filled by pumpTest.
int32_t g_pumpStand = 0;
int16_t g_pumpStandWord = 0;
int32_t g_pumpTarget = 0;
int32_t g_pumpRate = 0;

bool onPump(int slot) {
    return players::varOf<int32_t>(slot, level2::kPumpStand) == level2::kPumpStandValue &&
           players::varOf<int16_t>(slot, level2::kPumpStandWord) != 0;
}

// The pump is pressed by any player on it, as the game's one player presses
// it. Each player's run of the script tests only the player in kPlayer, so
// the run of a player off the pump would release it under another. Its test
// reads the player on it: the current player when he is, else another who
// is, else the current player. Only a run of a player on the pump presses it
// (its sound is at his Buzz): for the others the pump reads as pressed, so
// their run neither presses nor releases it.
void __cdecl pumpTest(hook::Registers*) {
    int on = onPump(g.current) ? g.current : -1;
    for (int slot = 0; slot < kMaxPlayers && on < 0; ++slot)
        if (slot != g.current && players::alive(slot) && onPump(slot)) on = slot;
    const int reader = on >= 0 ? on : g.current;
    g_pumpStand = players::varOf<int32_t>(reader, level2::kPumpStand);
    g_pumpStandWord = players::varOf<int16_t>(reader, level2::kPumpStandWord);
    g_pumpRate = players::varOf<int32_t>(reader, level2::kPumpRate);
    g_pumpTarget = on >= 0 && on != g.current ? level2::kPumpPressed : mem<int32_t>(level2::kPumpTarget);
}

// Parts of the script that advance by the frame's ticks (in ebp and
// kFrameTicks) and act on the player in kPlayer advance in one player's own
// run only, the run of the player they are for; every other run sees no ticks
// there. The run's own ticks are put back after them.
int32_t g_runTicks = 0, g_runEbp = 0;

void saveRunTicks(const hook::Registers* registers) {
    g_runTicks = mem<int32_t>(addr::kFrameTicks);
    g_runEbp = static_cast<int32_t>(registers->ebp);
}

// Enters a part for player `slot`, or for each player's own run with -1.
void enterPart(hook::Registers* registers, int slot) {
    const bool advances = players::ownScriptRun() && (slot < 0 || slot == g.current);
    const int32_t ticks = advances ? players::scriptFrameTicks() : 0;
    mem<int32_t>(addr::kFrameTicks) = ticks;
    registers->ebp = static_cast<uint32_t>(ticks);
}

void leaveParts(hook::Registers* registers) {
    mem<int32_t>(addr::kFrameTicks) = g_runTicks;
    registers->ebp = static_cast<uint32_t>(g_runEbp);
}

// The spring throws up the player in kPlayer when its count passes 6, which
// the frame's ticks advance in player 1's run: it threw player 1 when another
// player stepped on it. It is for the player whose run starts the count, until
// the count is back at 0; with the count at 0 it is for each player's own run,
// as for the game's one run.
int g_springOwner = -1;
int32_t g_springCountBefore = 0;

// The spring throws every player standing on the car's top with it
// (kSpringSurface), each by the game's own throw in his own context: as the
// throw runs for the player in kPlayer, each other player there is marked,
// and his next run of the spring's code is given the count just before the
// throw and one tick, so the throw runs for him; the count is then put back.
std::array<bool, kMaxPlayers> g_throwPending{};
bool g_extraThrow = false;
int32_t g_countBeforeExtraThrow = 0;

void __cdecl springThrow(hook::Registers*) {
    if (g_extraThrow) return;
    for (int slot = 0; slot < kMaxPlayers; ++slot)
        if (slot != g.current && players::alive(slot) &&
            players::varOf<int32_t>(slot, addr::kPlayerSurface) == level2::kSpringSurface)
            g_throwPending[slot] = true;
}

void __cdecl springStart(hook::Registers* registers) {
    saveRunTicks(registers);
    g_springCountBefore = mem<int32_t>(level2::kSpringCount);
    if (g_throwPending[g.current]) {
        g_throwPending[g.current] = false;
        g_extraThrow = true;
        g_countBeforeExtraThrow = g_springCountBefore;
        mem<int32_t>(level2::kSpringCount) = level2::kSpringThrowCount;
        mem<int32_t>(addr::kFrameTicks) = 1;
        registers->ebp = 1;
        return;
    }
    enterPart(registers, g_springCountBefore != 0 && players::has(g_springOwner) ? g_springOwner : -1);
}

// Returns the player who pushes the board's block: the current player when he
// does, else the first other player who does, else player 1.
int boardPusher() {
    auto pushes = [](int slot) {
        return players::alive(slot) && players::varOf<int32_t>(slot, addr::kPushing) == level2::kBoardPushing;
    };
    if (pushes(g.current)) return g.current;
    for (int slot = 0; slot < kMaxPlayers; ++slot)
        if (pushes(slot)) return slot;
    return 0;
}

// The spring's end is the board's start. The board turns while the player in
// kPlayer pushes its block, by the frame's ticks in player 1's run: another
// player could not push it over. It is for its pusher.
void __cdecl springEndBoardStart(hook::Registers* registers) {
    if (g_extraThrow) {
        mem<int32_t>(level2::kSpringCount) = g_countBeforeExtraThrow;
        g_extraThrow = false;
    } else {
        const int32_t count = mem<int32_t>(level2::kSpringCount);
        if (count == 0) g_springOwner = -1;
        else if (g_springCountBefore == 0) g_springOwner = g.current;
    }
    enterPart(registers, boardPusher());
}

// The second board falls in the run of a player up by it (kPlayer's y below
// kSecondBoardY) once its block has moved; the run of a player not up there
// puts the block's progress back to 0. Each run tests only its own player, so
// player 1's runs undid every push of another player before his run could see
// it. A run of a player not up there, while another player is, now neither
// puts the progress back nor lets the board fall: its test reads him as up
// there and the progress as 0.
int32_t g_secondBoardY = 0;
int16_t g_secondBoardBlock = 0;

bool upBySecondBoard(int slot) {
    return players::varOf<Player>(slot, addr::kPlayer).y < level2::kSecondBoardY;
}

void __cdecl boardEnd(hook::Registers* registers) {
    leaveParts(registers);
    bool otherUp = false;
    for (int slot = 0; slot < kMaxPlayers; ++slot)
        if (slot != g.current && players::alive(slot) && upBySecondBoard(slot)) otherUp = true;
    const bool skip = !upBySecondBoard(g.current) && otherUp;
    g_secondBoardY = skip ? level2::kSecondBoardY - 1 : mem<Player>(addr::kPlayer).y;
    g_secondBoardBlock = skip ? 0 : mem<int16_t>(level2::kSecondBoardBlock);
}

bool installSpringAndBoards() {
    const hook::Patch32 patches[] = {
        {level2::kSecondBoardYTest, static_cast<uint32_t>(addr::kPlayer + 4),
         reinterpret_cast<uint32_t>(&g_secondBoardY)},
        {level2::kSecondBoardBlockTest, static_cast<uint32_t>(level2::kSecondBoardBlock),
         reinterpret_cast<uint32_t>(&g_secondBoardBlock)},
    };
    return hook::matches(patches, "level 2 second board") &&
           hook::installInline(level2::kSpringStart, &springStart, "SpringStart") &&
           hook::installInline(level2::kSpringThrow, &springThrow, "SpringThrow") &&
           hook::installInline(level2::kSpringEnd, &springEndBoardStart, "SpringEndBoardStart") &&
           hook::installInline(level2::kBoardEnd, &boardEnd, "BoardEnd") && hook::apply(patches);
}

bool installPump() {
    const hook::Patch32 patches[] = {
        {level2::kPumpStandTest, static_cast<uint32_t>(level2::kPumpStand), reinterpret_cast<uint32_t>(&g_pumpStand)},
        {level2::kPumpStandWordTest, static_cast<uint32_t>(level2::kPumpStandWord),
         reinterpret_cast<uint32_t>(&g_pumpStandWord)},
        {level2::kPumpTargetTest, static_cast<uint32_t>(level2::kPumpTarget),
         reinterpret_cast<uint32_t>(&g_pumpTarget)},
        {level2::kPumpRateTest, static_cast<uint32_t>(level2::kPumpRate), reinterpret_cast<uint32_t>(&g_pumpRate)},
    };
    return hook::matches(patches, "level 2 pump") &&
           hook::installInline(level2::kPumpWaitStore, &pumpTest, "PumpTest") && hook::apply(patches);
}

bool installMoundSmoke() {
    const hook::Patch32 patches[] = {
        {level2::kMoundCameraY, static_cast<uint32_t>(addr::kCamera + 4), reinterpret_cast<uint32_t>(&g_moundY)},
        {level2::kMoundCameraX, static_cast<uint32_t>(addr::kCamera), reinterpret_cast<uint32_t>(&g_moundX)},
        {level2::kMoundCameraZ, static_cast<uint32_t>(addr::kCamera + 8), reinterpret_cast<uint32_t>(&g_moundZ)},
    };
    return hook::matches(patches, "level 2 mound smoke") &&
           hook::installInline(level2::kMoundPointTest, &moundPointTest, "MoundPointTest") &&
           hook::apply(patches);
}

}  // namespace

bool installLevel2() { return installMoundSmoke() && installPump() && installSpringAndBoards(); }

bool level2InZone(const uint8_t* creature, int slot) {
    return !boss::isUpdate(creature, level2::kBossUpdate) || boss::playerY(slot) <= level2::kBossZoneTop;
}

}  // namespace ts2::levels

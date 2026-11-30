#pragma once
// What the players' files share: the state of every player, and the functions
// one file offers the others. Each file keeps its own hooks and the variables
// only it uses.
//
// Files, by system:
// - context.cpp:   each player's copy of the game's variables, the Buzz model
//                  nodes and the draw list;
// - frame.cpp:     the other players' frame, the level's start;
// - script.cpp:    the level script's runs, area sections, owned events, talks;
// - lives.cpp:     death, restart, out of lives, saving the lives;
// - pause.cpp:     the pause menus and leaving the game;
// - hud.cpp:       the HUD, talk text and token menu per player;
// - world.cpp:     shared collision objects and creatures;
// - particles.cpp: particles, aim markers, [Debug] WatchParticles;
// - sound.cpp:     each sound heard from the nearest player;
// - fade.cpp:      the screen fade per player;
// - rain.cpp:      the rain's streaks per player;
// - views.cpp:     what happens around drawing each player's view;
// - players.cpp:   install().

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "core/limits.hpp"
#include "game/addresses.hpp"
#include "game/engine.hpp"
#include "mod/levels/levels.hpp"
#include "hook/hook.hpp"

namespace ts2::players {

using namespace game;

using VoidFn = void(__cdecl*)();
using PlayerFn = void(__cdecl*)(Player* player);
using LevelScriptFn = void(__cdecl*)(int level);
using SetViewCameraFn = void(__cdecl*)(const Camera* camera);

template <typename Fn>
Fn game_fn(uintptr_t address) {
    return reinterpret_cast<Fn>(address);
}

// A context: kPlayerState, then the current level's player variables.
constexpr size_t contextSize() {
    size_t size = levels::kMaxPlayerVarBytes;
    for (const addr::Block& b : addr::kPlayerState) size += b.size;
    return size;
}

// What the game sets on a named model node.
enum NodeKind { kNodeScale, kNodeRotation, kNodePosition, kNodeKinds };

// Buzz's own named nodes, his first-person arms, are the only ones the
// player's code sets (0x4020F0..0x4038E0, 0x403450); every other named node is
// part of the level and is shared by the players.
constexpr int kPlayerNodes = static_cast<int>(std::size(addr::kFirstPersonNodes));

struct NodeValue {
    bool set = false;
    int x = 0, y = 0, z = 0;
};
using NodeValues = std::array<std::array<NodeValue, kPlayerNodes>, kNodeKinds>;

constexpr size_t kInstanceMovedCount = std::size(addr::kInstanceMoved);

// A moving or turning collision object over a round of player passes: where
// its collision instance and its rotation were when the round began, and
// where a pass moved or turned them.
struct MovingObject {
    int32_t* instance = nullptr;   // when it moves (kObjectMoving)
    int16_t* rotation = nullptr;   // when it turns (kObjectTurning)
    bool moved = false;
    std::array<int32_t, kInstanceMovedCount> start{}, now{};
    std::array<int16_t, 3> turnStart{}, turnNow{};
};

struct ObjectContact {
    uint8_t flags;
    uint32_t contact;
};

// The pause menu's variables, which the game keeps once.
struct PauseMenuState {
    int16_t page = 0;
    int16_t item = 0;
    int32_t exitGame = 0;
};

// The shared variables PauseMenu reads and writes besides its own page, line
// and kExitGame: kPaused, the pause camera and its timer, and what its "yes"
// sets, kExitState and kFadeTimer (0x49F929, 0x49F939).
struct PauseShared {
    int16_t paused, exitState, fadeTimer;
    int32_t cameraTimer;
    Camera camera;
    PauseMenuState menu;

    static PauseShared read() {
        return {mem<int16_t>(addr::kPaused),
                mem<int16_t>(addr::kExitState),
                mem<int16_t>(addr::kFadeTimer),
                mem<int32_t>(addr::kPauseCameraTimer),
                mem<Camera>(addr::kPauseCamera),
                {mem<int16_t>(addr::kPauseMenuPage), mem<int16_t>(addr::kPauseMenuItem),
                 mem<int32_t>(addr::kExitGame)}};
    }
    void write() const {
        mem<int16_t>(addr::kPaused) = paused;
        mem<int16_t>(addr::kExitState) = exitState;
        mem<int16_t>(addr::kFadeTimer) = fadeTimer;
        mem<int32_t>(addr::kPauseCameraTimer) = cameraTimer;
        mem<Camera>(addr::kPauseCamera) = camera;
        writeMenu(menu);
    }
    static void writeMenu(const PauseMenuState& m) {
        mem<int16_t>(addr::kPauseMenuPage) = m.page;
        mem<int16_t>(addr::kPauseMenuItem) = m.item;
        mem<int32_t>(addr::kExitGame) = m.exitGame;
    }
};

struct State {
    // Contexts (context.cpp). contexts[n] holds player n's variables while he
    // is not current; player 1's is used only while another player is
    // current.
    std::array<std::array<uint8_t, contextSize()>, kMaxPlayers> contexts{};
    // The current level's player variables (levels::Level::playerVars), kept
    // in the contexts after kPlayerState.
    std::span<const addr::Block> levelVars{};
    // The level's per-view call (levels::Level::view), or null.
    void (*levelView)() = nullptr;
    bool (*levelZone)(const uint8_t* creature, int slot) = nullptr;
    std::array<bool, kMaxPlayers> valid{};
    int current = 0;
    // The draw list: the number of creatures before the players, and the
    // number of other players written after them, -1 before the first list.
    int listCreatures = -1;
    int listOthers = 0;
    bool loggedListFull = false;
    // The model nodes are shared by every Buzz: what each player's code last
    // set on them, and the player whose values the nodes hold now.
    std::array<NodeValues, kMaxPlayers> nodes{};
    int nodesOf = 0;
    bool nodesSeenFromOutside = false;
    bool applyingNodes = false;
    // A player in first person whose object is marked visible while he is
    // not current.
    std::array<bool, kMaxPlayers> shown{};
    // The creatures in each player's own view, by record, at the last
    // CreatureVisibility, and whether they are known.
    std::array<std::array<bool, addr::kCreatureRecordCount>, kMaxPlayers> creatureInView{};
    std::array<bool, kMaxPlayers> creatureInViewKnown{};

    // Views (views.cpp). The rooms in each player's view and its camera area
    // when it was last drawn.
    std::array<std::array<int8_t, addr::kRoomCount>, kMaxPlayers> rooms{};
    std::array<bool, kMaxPlayers> roomsKnown{};
    std::array<int32_t, kMaxPlayers> area{};
    std::array<bool, kMaxPlayers> areaKnown{};
    // The background picture's kept yaw and scroll of each player's view.
    struct Backdrop {
        int32_t yaw;
        float scroll;
    };
    std::array<Backdrop, kMaxPlayers> backdrop{};
    std::array<bool, kMaxPlayers> backdropKnown{};

    // World (world.cpp). What each player's collision pass last left in the
    // movable collision objects (kContactFlags and the contact), whether it
    // is known, and the moving collision objects in the current round of
    // player passes.
    std::array<std::array<ObjectContact, addr::kCollisionObjectCount>, kMaxPlayers> contacts{};
    std::array<bool, kMaxPlayers> contactsKnown{};
    std::array<MovingObject, addr::kCollisionObjectCount> moving{};
    // The player whose hit last hurt a creature, -1 when none, and the ticks
    // since each player's boss health bar timer was last above 0, counted up
    // to kBossFightTicks + 1.
    int lastHitter = -1;
    std::array<int32_t, kMaxPlayers> bossBarAge{};

    // Particles (particles.cpp). The player whose code made each particle.
    std::array<uint8_t, addr::kParticleCount> particleOwner{};
    // [Debug] WatchParticles: the places that made particles this level, each
    // with whether it was seen making one and being refused one.
    struct ParticleSite {
        uintptr_t at;
        bool made, refused;
    };
    std::array<ParticleSite, 256> particleSites{};
    size_t particleSiteCount = 0;

    // Script (script.cpp). The player who last talked to each creature, plus
    // one, and the player who started each of the level's owned events, plus
    // one; 0 when none.
    std::array<uint8_t, addr::kCreatureRecordCount> talker{};
    std::array<uint8_t, levels::kMaxOwnedEvents> eventOwner{};

    // Pause (pause.cpp). Whether each player's pause menu is open, its page,
    // line and kExitGame for the players past the first, and the buttons
    // each of them held at his last frame.
    std::array<bool, kMaxPlayers> menuOpen{};
    std::array<PauseMenuState, kMaxPlayers> menus{};
    std::array<uint16_t, kMaxPlayers> menuButtons{};
    // The buttons held when each player's pause menu closed, which his Buzz
    // gets only after they are released.
    std::array<uint16_t, kMaxPlayers> releaseMask{};

    // Lives (lives.cpp). The ticks left of each player's death fade, 0 while
    // he is not dying (player 1's is the game's own).
    std::array<int32_t, kMaxPlayers> dying{};
    // Whether each player is out of lives and watching another, and the
    // restart point that player had when he began.
    std::array<bool, kMaxPlayers> watching{};
    std::array<std::array<uint8_t, addr::kRestartPointSize>, kMaxPlayers> watchedRestart{};
    // The ticks a respawn holds a player past the first, as kFadeTimer holds
    // player 1 after the level loop's start.
    std::array<int32_t, kMaxPlayers> respawnHold{};
    // Whether kFadeTimer holds the players past the first too: at the level's
    // start, not after player 1 respawns.
    bool sharedHold = true;
    // The level's start point (kRestartPoint after LevelStart), and where a
    // player who joins appears.
    std::array<uint8_t, addr::kRestartPointSize> startPoint{};
    bool startKnown = false;
    bool joinOnPlayerOne = false;
    // [Players] Missions: coop (true) or solo.
    bool coopMissions = true;
};
extern State g;

// ------------------------------------------------------------ context.cpp --
// Returns whether player `slot` has a Buzz (players.hpp).
bool has(int slot);
// Returns whether any player past the first has a Buzz.
bool anyOthers();
// Puts player `slot`'s state into the game's variables.
void switchTo(int slot);
// Returns where a game variable of player `slot` is kept in his context.
uint8_t* inContext(int slot, uintptr_t address);
// Player `slot`'s variable at `address`, wherever his state is.
template <typename T>
T& varOf(int slot, uintptr_t address) {
    return slot == g.current ? mem<T>(address) : *reinterpret_cast<T*>(inContext(slot, address));
}
// Returns the camera of player `slot`, wherever his state is.
const Camera* cameraOf(int slot);
// Returns the camera nearest to a place, of the players who have a Buzz.
const Camera* nearestCamera(int32_t x, int32_t y, int32_t z);
// Makes player `slot` a copy of the current player, without his particles.
void createContext(int slot);
// Forgets the other players' state when a level starts.
void dropContexts();
// Builds the current player's joints, which the game reads his hands and
// head from.
void buildCurrentJoints();
// Rewrites the players at the end of the draw list.
void writeDrawListPlayers();
bool installContext();

// -------------------------------------------------------------- frame.cpp --
bool installFrame(bool watchSurface);
// Whether [Debug] WatchSurface is on.
bool watchingSurface();

// ------------------------------------------------------------- script.cpp --
// The current level's owned events; empty when it has none.
std::span<const addr::OwnedEvent> ownedEvents();
// The state of the current level's owned event `n`, also in a run of the
// script that hides it (reads 0 there).
int32_t eventState(size_t n);
// Returns the player who started the current level's active owned event `n`
// and still has a Buzz, or -1.
int eventOwner(size_t n);
// Returns the owner of the active event whose creature `creature` is, or -1.
int creatureOwner(const uint8_t* creature);
// The camera area the script runs with for player `slot`: an active event's
// area is only its owner's.
int32_t scriptArea(int slot, int32_t area);
// The area player `slot` is in for area sections that test `variable`:
// kCameraArea as his view left it, or his own kPlayerArea; kNoArea when not
// known.
int32_t sectionArea(int slot, uintptr_t variable);
// Returns whether the current level's area sections are known.
bool levelHasSections();
// Whether a run of the script advances the area sections it enters, for the
// sections that test each area variable.
struct LiveSections {
    bool camera = false;  // kCameraArea
    bool player = false;  // kPlayerArea
};
// Returns whether this run of the script advances the area section it is in
// that tests `variable`: LevelFrame's run, whose sections are player 1's own
// areas, or an extra run that was given its area's sections this frame.
bool sectionAdvances(uintptr_t variable);
// Runs the level's script again for the current player, in his camera area.
void runLevelScript(LiveSections live);
// Returns whether the script's run now is the current player's own: player
// 1's in LevelFrame, another player's in his frame (not the extra run as
// player 1 that ends the other players' frames).
bool ownScriptRun();
// Returns whether the script's run now is LevelFrame's, the game's own run.
bool mainScriptRun();
// The frame's ticks, in any run of the script.
int32_t scriptFrameTicks();
bool installScript(const std::vector<uintptr_t>& watchVars);

// -------------------------------------------------------------- lives.cpp --
// Returns whether player `slot` plays on.
bool alive(int slot);
// Returns the player a player out of lives watches, or -1.
int watchTarget(int slot);
// The exit state the code of player `slot`, past the first, runs with.
int16_t ownExitState(int slot, int16_t shared);
// One frame of the current player's death.
void stepDeath();
// Ends the death of player `slot` that his code began, or the game.
void checkDeath(int slot, int16_t own, int16_t exitState, int16_t fadeTimer);
// Puts a player who joins at the level's start point.
void placeAtStart(int slot);
// Brings back the players out of lives whose watched player reached a new
// restart point.
void reviveWatchers();
bool installLives(bool watchHurt);

// -------------------------------------------------------------- pause.cpp --
// The pause menu of player `slot`, past the first; returns whether he left.
bool otherPauseMenu(int slot);
// Removes a player past the first, his Buzz and his view.
void leaveGame(int slot);
bool installPause();

// ---------------------------------------------------------------- hud.cpp --
bool installHud();

// -------------------------------------------------------------- world.cpp --
// Begins a round of player passes over the moving collision objects.
void beginMovingRound();
// Returns `flags`, an object's flags as ObjectFlags read them, with the
// contact flags of the current player's own last pass in place of every
// player's.
int ownObjectFlags(int object, int flags);
// The same with player `slot`'s own contact flags.
int playerObjectFlags(int slot, int object, int flags);
// Returns the living player nearest to `creature`; player 1 on a tie or when
// nobody lives.
int nearestPlayer(const uint8_t* creature);
bool installWorld();

// The laser of a player aiming in first person, as the others see it
// (visor.cpp).
bool installVisor();
// Forgets the shot in particle `index`, made again.
void forgetVisorShot(int index);
// Forgets every hand and shot (level start).
void forgetVisor();
// Counts the shots' ticks; once a frame.
void visorFrame();
// Moves the other players' glows and shots to their hands for the view being
// drawn, and back after it.
void moveVisorEffects();
void restoreVisorEffects();
// A player whose boss health bar was up within kBossFightTicks is in the
// boss's fight (the mod's choice: the token comes about 0x78 ticks after the
// boss's last bar).
inline constexpr int32_t kBossFightTicks = 0xB4;
// Counts each player's boss bar age; once a frame, before the other players.
void bossBarFrame();
// Forgets every player's boss bar.
void forgetBossBars();

// ---------------------------------------------------------- particles.cpp --
// Returns the particle a handle of player `slot` points to, or null.
uint8_t* handleParticle(int slot, uintptr_t handle);
// Ends the particles a player who goes keeps alive.
void endPlayerParticles(int slot);
// Returns the fewest laser shots left (kShotsLeft) of the players who have a
// Buzz: below kShotsFull while any of them has a bolt in flight.
int32_t fewestShots();

// Makes player `slot` the owner of `particle`, which is then updated as him;
// nothing when it is not in the pool.
void setParticleOwner(const void* particle, int slot);
bool installParticles(bool watchParticles);

// -------------------------------------------------------------- sound.cpp --
bool installSound();

// -------------------------------------------------------------- views.cpp --
// Forgets which players made the views wobble, as a level frame starts.
void beginViewsFrame();
bool installViews();

// --------------------------------------------------------------- rain.cpp --
// Puts player `slot`'s rain streaks where the renderer draws them.
void showRain(int slot);
// Forgets the players' rain streaks, as a level starts.
void forgetRain();
bool installRain();

// --------------------------------------------------------------- fade.cpp --
// Starts a fade of the current player's screen only.
void fadeOwn(int red, int green, int blue, int speed);
bool installFade();

}  // namespace ts2::players

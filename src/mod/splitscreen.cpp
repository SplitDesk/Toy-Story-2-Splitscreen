#include "mod/splitscreen.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "common/log.hpp"
#include "core/limits.hpp"
#include "core/pad_mapping.hpp"
#include "core/split_layout.hpp"
#include "core/view_window.hpp"
#include "game/addresses.hpp"
#include "game/engine.hpp"
#include "hook/hook.hpp"
#include "mod/input.hpp"
#include "mod/players.hpp"

namespace ts2::split {
namespace {

using namespace game;

using RenderFrameFn = void(__cdecl*)(int drawWorld);
using EndSceneFn = void(__cdecl*)(int flip);
using FramePumpFn = void(__cdecl*)();
using FrameLimitFn = int(__cdecl*)(int wait);
using ScreenMetricsFn = void(__cdecl*)();
using SetViewCameraFn = void(__cdecl*)(const Camera* camera);
using DrawSpriteFn = void(__cdecl*)(SpriteNode* node);
using DrawBackdropFn = void(__cdecl*)(int);
using DrawOverlayFn = void(__cdecl*)();
using QueueSpriteFn = void(__cdecl*)(SpriteNode* node);
using DrawBoxFn = void(__cdecl*)(int, int, int, int, int, int, int);

hook::Hook<RenderFrameFn> g_renderFrame;
hook::Hook<EndSceneFn> g_endScene;
hook::Hook<FramePumpFn> g_framePump;
hook::Hook<DrawSpriteFn> g_drawSprite;
hook::Hook<DrawBackdropFn> g_drawBackdrop;
hook::Hook<DrawOverlayFn> g_drawLetterbox, g_drawScreenFade;
hook::Hook<QueueSpriteFn> g_queueSprite;
hook::Hook<DrawBoxFn> g_drawBox;

const auto ScreenMetrics = reinterpret_cast<ScreenMetricsFn>(addr::fn::ScreenMetrics);
const auto SetViewCamera = reinterpret_cast<SetViewCameraFn>(addr::fn::SetViewCamera);

// Which of a split frame's renders is running.
enum class Pass { None, Extra, Last };

struct State {
    SplitMode mode = SplitMode::Auto;
    int minViews = 1;
    Pass pass = Pass::None;
    RECT fullRect{};
    // What RenderFrame's frame limiter call called before the mod took it.
    FrameLimitFn frameLimit = nullptr;
    bool frameLimitFailed = false;
    // The angle of each view's camera around Buzz, in the game's angle units.
    std::array<int, kMaxPlayers> orbit{};
    int loggedViews = 0;
    bool loggedBlit = false;
    // The part of a view's width and height the 2D sprites are drawn in.
    float spriteScaleX = 1, spriteScaleY = 1;
    // Whether 2D that covers the whole screen (the background picture, the
    // letterbox, the screen fade) is being drawn.
    bool drawingFullScreen = false;
    // The queued sprites of that 2D in the render running now.
    std::array<const SpriteNode*, 16> fullScreenSprites{};
    size_t fullScreenCount = 0;
    // The sprites of the menu boxes queued this frame, each with the middle
    // of its box, and whether a box is being queued.
    std::array<const SpriteNode*, 64> boxSprites{};
    std::array<float, 64> boxCentres{};
    size_t boxCount = 0;
    bool drawingBox = false;
    // The player whose 2D is being queued (-1 for every view), and the
    // sprites queued for one player.
    int spriteOwner = -1;
    std::array<const SpriteNode*, addr::kSpritePoolSize> ownedSprites{};
    std::array<int8_t, addr::kSpritePoolSize> ownedBy{};
    size_t ownedCount = 0;
    // This frame's time in the frame limiter and the frame pump, and the
    // totals since the last timing line.
    double limiterMs = 0, pumpMs = 0;
    int timedFrames = 0;
    double drawMs = 0, slowestDrawMs = 0, slowestLimiterMs = 0, slowestPumpMs = 0;
    // Whether a full beam or flare list has been logged.
    bool loggedBeamsFull = false, loggedFlaresFull = false;
    // The split frame's ticks, and the pickups a view has turned this frame.
    int32_t frameTicks = 0;
    std::vector<uint8_t> pickupTurned;
};

State g;

double nowMs() {
    static LARGE_INTEGER frequency{};
    if (!frequency.QuadPart) QueryPerformanceFrequency(&frequency);
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return static_cast<double>(counter.QuadPart) * 1000.0 / static_cast<double>(frequency.QuadPart);
}

// Logs, every kTimedFrames split frames, the time spent drawing them (the
// views without the frame limiter and the frame pump) on average and at most,
// and the longest limiter wait and pump.
void logFrameTime(double totalMs) {
    constexpr int kTimedFrames = 1800;
    const double drawMs = totalMs - g.limiterMs - g.pumpMs;
    g.drawMs += drawMs;
    g.slowestDrawMs = std::max(g.slowestDrawMs, drawMs);
    g.slowestLimiterMs = std::max(g.slowestLimiterMs, g.limiterMs);
    g.slowestPumpMs = std::max(g.slowestPumpMs, g.pumpMs);
    g.limiterMs = g.pumpMs = 0;
    if (++g.timedFrames < kTimedFrames) return;
    TS2_LOG_INFO("split frames: drawing %.1f ms on average, %.1f ms at most; frame limiter %.1f ms at most; "
                 "frame pump %.1f ms at most",
                 g.drawMs / g.timedFrames, g.slowestDrawMs, g.slowestLimiterMs, g.slowestPumpMs);
    g.timedFrames = 0;
    g.drawMs = g.slowestDrawMs = g.slowestLimiterMs = g.slowestPumpMs = 0;
}

// The frame limiter of a split frame runs once, after the last render.
int __cdecl frameLimit(int wait) {
    if (g.pass == Pass::Extra) return 0;
    const double started = nowMs();
    const int result = g.frameLimit(wait);
    if (g.pass == Pass::Last) g.limiterMs = nowMs() - started;
    return result;
}

// Takes over RenderFrame's call of the frame limiter. The call is redirected
// rather than the limiter hooked because ToyStory2Fix points the same call at
// its own limiter; whatever it calls when the first split frame is drawn
// stays in use.
bool takeFrameLimitCall() {
    if (g.frameLimit) return true;
    if (g.frameLimitFailed) return false;
    uintptr_t previous = 0;
    if (!hook::codeMatches(addr::kRenderFrameLimitCall, "RenderFrame FrameLimit call") ||
        !hook::redirectCall(addr::kRenderFrameLimitCallAt, reinterpret_cast<void*>(&frameLimit), &previous,
                            "RenderFrame FrameLimit")) {
        TS2_LOG_ERROR("split screen off: unexpected code at RenderFrame's frame limiter call");
        g.frameLimitFailed = true;
        return false;
    }
    g.frameLimit = reinterpret_cast<FrameLimitFn>(previous);
    return true;
}

// The player a queued sprite belongs to, or -1 when it is every view's.
int spriteOwnerOf(const SpriteNode* node) {
    for (size_t n = 0; n < g.ownedCount; ++n)
        if (g.ownedSprites[n] == node) return g.ownedBy[n];
    return -1;
}

// The 2D sprites queued for this frame. RenderFrame empties the list, and
// what it adds itself may be linked after the last queued node, so the list
// is put back before each render, without the sprites of the other players.
// The beams and flares queued for this frame are emptied the same way.
struct SpriteQueue {
    std::array<SpriteNode*, addr::kSpritePoolSize> nodes{};
    std::array<int8_t, addr::kSpritePoolSize> owners{};
    size_t count = 0;
    int32_t free = 0;
    int32_t beamFirst = 0, flareCount = 0, flareLength = 0;
    int16_t flareFlag = 0;

    void save() {
        count = 0;
        for (SpriteNode* node = mem<SpriteNode*>(addr::kSpriteList); node && count < nodes.size(); node = node->next) {
            nodes[count] = node;
            owners[count++] = static_cast<int8_t>(spriteOwnerOf(node));
        }
        free = mem<int32_t>(addr::kSpriteFree);
        beamFirst = mem<int32_t>(addr::kBeamFirst);
        flareCount = mem<int32_t>(addr::kFlareCount);
        flareLength = mem<int32_t>(addr::kFlareLength);
        flareFlag = mem<int16_t>(addr::kFlareFlag);
    }
    // Puts back the list for the view of player `slot`.
    void restore(int slot) const {
        SpriteNode* head = nullptr;
        SpriteNode* last = nullptr;
        for (size_t n = 0; n < count; ++n) {
            if (owners[n] >= 0 && owners[n] != slot) continue;
            (last ? last->next : head) = nodes[n];
            last = nodes[n];
        }
        if (last) last->next = nullptr;
        mem<SpriteNode*>(addr::kSpriteList) = head;
        mem<int32_t>(addr::kSpriteFree) = free;
        mem<int32_t>(addr::kBeamFirst) = beamFirst;
        mem<int32_t>(addr::kFlareCount) = flareCount;
        mem<int32_t>(addr::kFlareLength) = flareLength;
        mem<int16_t>(addr::kFlareFlag) = flareFlag;
    }
};

// The game state that depends on the size of the picture, as it is for the
// full screen.
struct ScreenState {
    RECT renderRect;
    ViewportDesc viewport;
    int32_t clipWidth, clipHeight;
    float fov, aspect, projScaleX, projScaleY;

    void save(const Device& device, const CameraObject& camera) {
        renderRect = device.renderRect;
        viewport = mem<ViewportDesc>(addr::kViewport);
        clipWidth = mem<int32_t>(addr::kClipWidth);
        clipHeight = mem<int32_t>(addr::kClipHeight);
        fov = camera.fov;
        aspect = camera.aspect;
        projScaleX = mem<float>(addr::kProjScaleX);
        projScaleY = mem<float>(addr::kProjScaleY);
    }
    void restore(Device& device, CameraObject& camera) const {
        device.renderRect = renderRect;
        mem<ViewportDesc>(addr::kViewport) = viewport;
        mem<int32_t>(addr::kClipWidth) = clipWidth;
        mem<int32_t>(addr::kClipHeight) = clipHeight;
        camera.fov = fov;
        camera.aspect = aspect;
        mem<float>(addr::kProjScaleX) = projScaleX;
        mem<float>(addr::kProjScaleY) = projScaleY;
        ScreenMetrics();
    }
};

// Sizes the game's picture to `width` x `height` at the top left of the back
// buffer, with the field of view of a view of that shape. The projection
// follows SetViewCamera (0x4CE0BC) and the renderer's projection matrix
// (0x4BBC00): column scale cot(fov / 2) * aspect, row scale cot(fov / 2).
void applyViewSize(Device& device, CameraObject& camera, const ScreenState& full, int width, int height) {
    device.renderRect = {0, 0, width, height};
    ViewportDesc& viewport = mem<ViewportDesc>(addr::kViewport);
    viewport.x = viewport.y = 0;
    viewport.width = static_cast<uint32_t>(width);
    viewport.height = static_cast<uint32_t>(height);
    mem<int32_t>(addr::kClipWidth) = width;
    mem<int32_t>(addr::kClipHeight) = height;
    ScreenMetrics();

    const float fullWidth = static_cast<float>(full.renderRect.right - full.renderRect.left);
    const float fullHeight = static_cast<float>(full.renderRect.bottom - full.renderRect.top);
    const float base = std::tan(full.fov * 0.5f) / addr::kCameraAspect;
    const float viewWidth = static_cast<float>(width), viewHeight = static_cast<float>(height);
    const ViewWindow window = computeViewWindow(base, viewWidth / viewHeight, fullWidth / fullHeight, 1.0f);
    camera.fov = 2.0f * std::atan(window.y);
    camera.aspect = window.y / window.x;
    mem<float>(addr::kProjScaleX) = viewWidth / window.x;
    mem<float>(addr::kProjScaleY) = viewHeight / window.y;
}

int sine(int angle) {
    return mem<int16_t[addr::kAngleTurn]>(addr::kSinTable)[angle & (addr::kAngleTurn - 1)];
}

// Returns the game camera turned around Buzz by a view's angle, which the
// view's player changes with CameraLeft and CameraRight at the speed of the
// game's own camera.
// Buzz faces (sin yaw, cos yaw) in x and z, and the camera's yaw is measured
// the same way (CameraReset, 0x403491) [inferred for the camera].
Camera orbitCamera(int view, int ticks) {
    const uint16_t held = input::buttons(view);
    int& angle = g.orbit[view];
    if (hasInput(held, gameinput::kCameraLeft)) angle += addr::kCameraTurnPerTick * ticks;
    if (hasInput(held, gameinput::kCameraRight)) angle -= addr::kCameraTurnPerTick * ticks;
    angle &= addr::kAngleTurn - 1;

    Camera camera = mem<Camera>(addr::kCamera);
    const Player& player = mem<Player>(addr::kPlayer);
    const double s = static_cast<double>(sine(angle)) / addr::kSinOne;
    const double c = static_cast<double>(sine(angle + addr::kAngleTurn / 4)) / addr::kSinOne;
    const double dx = camera.x - player.x, dz = camera.z - player.z;
    camera.x = player.x + static_cast<int32_t>(std::lround(dx * c + dz * s));
    camera.z = player.z + static_cast<int32_t>(std::lround(dz * c - dx * s));
    camera.yaw = static_cast<int16_t>((camera.yaw + angle) & (addr::kAngleTurn - 1));
    return camera;
}

// Copies the picture at the top left of the back buffer to a view's place.
void copyToView(Device& device, int width, int height, int x, int y) {
    RECT from = {0, 0, width, height};
    RECT to = {x, y, x + width, y + height};
    const HRESULT result = device.back->Blt(&to, device.back, &from, DDBLT_WAIT, nullptr);
    if (FAILED(result) && !g.loggedBlit) {
        g.loggedBlit = true;
        TS2_LOG_ERROR("copying a view on the back buffer failed (0x%08lX)", static_cast<unsigned long>(result));
    }
}

// Blacks out the back buffer; used when the views do not cover the screen.
void clearBackBuffer(Device& device) {
    DDBLTFX fx{};
    fx.dwSize = sizeof fx;
    fx.dwFillColor = 0;
    device.back->Blt(nullptr, nullptr, nullptr, DDBLT_COLORFILL | DDBLT_WAIT, &fx);
}

// The game lays its 2D out for a 4:3 screen [inferred] and stretches it over
// whatever it draws on. In a view the sprites keep that shape instead: they are drawn in a
// 4:3 area as wide or as high as the view. A view taller than 4:3 keeps its
// top third against the top edge and its bottom third against the bottom, so
// the HUD stays in the corners and each line of text stays whole; a wider view
// centres the area.
void setSpriteArea(int width, int height) {
    constexpr float kLayoutAspect = 4.0f / 3.0f;
    const float w = static_cast<float>(width), h = static_cast<float>(height);
    g.spriteScaleX = std::min(1.0f, h * kLayoutAspect / w);
    g.spriteScaleY = std::min(1.0f, w / kLayoutAspect / h);
}

// Maps a sprite's top to the view; `centre` is the sprite's middle.
float spriteTop(float top, float centre, float scale) {
    constexpr float kEdgeZone = 1.0f / 3.0f;
    if (centre < kEdgeZone) return top * scale;
    if (centre > 1.0f - kEdgeZone) return 1.0f - (1.0f - top) * scale;
    return 0.5f + (top - 0.5f) * scale;
}

// The 2D the game lays over the whole screen, the level's background picture
// (which stands in for the colour clear), the letterbox and the screen fade,
// is drawn over the whole view, as the game draws it over the whole screen.
void __cdecl drawBackdrop(int a) {
    g.drawingFullScreen = true;
    g_drawBackdrop.original(a);
    g.drawingFullScreen = false;
}

void __cdecl drawLetterbox() {
    g.drawingFullScreen = true;
    g_drawLetterbox.original();
    g.drawingFullScreen = false;
}

void __cdecl drawScreenFade() {
    g.drawingFullScreen = true;
    g_drawScreenFade.original();
    g.drawingFullScreen = false;
}

// Most sprites are queued and drawn later in the render, so the ones the
// full-screen 2D queues are remembered.
void __cdecl queueSprite(SpriteNode* node) {
    if (g.drawingFullScreen && g.fullScreenCount < g.fullScreenSprites.size())
        g.fullScreenSprites[g.fullScreenCount++] = node;
    if (g.drawingBox && g.boxCount < g.boxSprites.size()) g.boxSprites[g.boxCount++] = node;
    if (g.spriteOwner >= 0 && g.ownedCount < g.ownedSprites.size()) {
        g.ownedSprites[g.ownedCount] = node;
        g.ownedBy[g.ownedCount++] = static_cast<int8_t>(g.spriteOwner);
    }
    g_queueSprite.original(node);
}

// The sprites of a menu box are placed by the middle of the whole box, so its
// border lines stay on it.
void __cdecl drawBox(int a, int b, int c, int d, int e, int f, int h) {
    const size_t first = g.boxCount;
    g.drawingBox = true;
    g_drawBox.original(a, b, c, d, e, f, h);
    g.drawingBox = false;
    if (g.boxCount == first) return;
    float top = 1.0f, bottom = 0.0f;
    for (size_t n = first; n < g.boxCount; ++n) {
        top = std::min(top, g.boxSprites[n]->y);
        bottom = std::max(bottom, g.boxSprites[n]->y + g.boxSprites[n]->height);
    }
    for (size_t n = first; n < g.boxCount; ++n) g.boxCentres[n] = (top + bottom) * 0.5f;
}

// Returns the middle a sprite is placed by: its box's, or its own.
float spriteCentre(const SpriteNode* node) {
    for (size_t n = 0; n < g.boxCount; ++n)
        if (g.boxSprites[n] == node) return g.boxCentres[n];
    return node->y + node->height * 0.5f;
}

bool isFullScreen(const SpriteNode* node) {
    if (g.drawingFullScreen) return true;
    for (size_t n = 0; n < g.fullScreenCount; ++n)
        if (g.fullScreenSprites[n] == node) return true;
    return false;
}

void __cdecl drawSprite(SpriteNode* node) {
    if (g.pass == Pass::None || isFullScreen(node)) {
        g_drawSprite.original(node);
        return;
    }
    const float x = node->x, y = node->y, width = node->width, height = node->height;
    node->x = 0.5f + (x - 0.5f) * g.spriteScaleX;
    node->y = spriteTop(y, spriteCentre(node), g.spriteScaleY);
    node->width = width * g.spriteScaleX;
    node->height = height * g.spriteScaleY;
    g_drawSprite.original(node);
    node->x = x;
    node->y = y;
    node->width = width;
    node->height = height;
}

// RenderFrame turns the pickups near the view it draws by the frame's ticks;
// the extra views of a split frame are drawn with none. A pickup is turned,
// by the frame's ticks, in the first view that draws it, and the last view's
// own turn is taken back from a pickup an extra view has turned.
void __cdecl pickupSpin(hook::Registers* registers) {
    if (g.pass == Pass::None) return;
    const uint32_t index = registers->ebx;
    if (index >= g.pickupTurned.size()) return;
    int32_t ticks = g.frameTicks;
    if (g.pass == Pass::Extra) {
        if (g.pickupTurned[index]) return;
        g.pickupTurned[index] = 1;
    } else {
        if (!g.pickupTurned[index]) return;
        ticks = -ticks;
    }
    auto* turned = reinterpret_cast<int32_t*>(registers->esp + 8);
    const int32_t i = static_cast<int32_t>(index);
    registers->edx += static_cast<uint32_t>(10 * ticks);
    turned[0] += 2 * (3 * ((i >> 2) & 3) + 7) * ticks;
    turned[1] += 2 * ((i & 7) + 4) * ticks;
}

// Returns the number of views this frame shows.
int wantedViews() {
    return std::clamp(std::max(input::players(), g.minViews), 1, kMaxPlayers);
}

// Returns whether the game is in a state the split can draw in.
bool canSplit() {
    const Device* device = mem<Device*>(addr::kDevice);
    return mem<int16_t>(addr::kRenderMode) == addr::kRenderModeD3D && !mem<int32_t>(addr::kSoftwareRender) &&
           !mem<int32_t>(addr::kRenderOff) && device && device->back && device->d3dViewport &&
           mem<CameraObject*>(addr::kCameraObject) && takeFrameLimitCall();
}

// Draws a level frame once per view.
void renderSplit(int drawWorld, int views) {
    Device& device = *mem<Device*>(addr::kDevice);
    CameraObject& cameraObject = *mem<CameraObject*>(addr::kCameraObject);

    ScreenState full;
    full.save(device, cameraObject);
    const int fullWidth = full.renderRect.right - full.renderRect.left;
    const int fullHeight = full.renderRect.bottom - full.renderRect.top;
    const float screenWidth = static_cast<float>(fullWidth), screenHeight = static_cast<float>(fullHeight);
    const std::vector<Viewport> layout = computeSplitLayout(views, g.mode, screenWidth / screenHeight);
    const int width = static_cast<int>(screenWidth * layout[0].w);
    const int height = static_cast<int>(screenHeight * layout[0].h);
    if (width <= 0 || height <= 0) {
        g_renderFrame.original(drawWorld);
        return;
    }
    if (g.loggedViews != views) {
        g.loggedViews = views;
        TS2_LOG_INFO("split screen: %d views of %dx%d on %dx%d", views, width, height, fullWidth, fullHeight);
    }

    const double started = nowMs();
    setSpriteArea(width, height);
    SpriteQueue sprites;
    sprites.save();
    const int32_t ticks = mem<int32_t>(addr::kFrameTicks);
    // Every view's render clears kViewWobble when it ends (0x441912).
    const int32_t wobble = mem<int32_t>(addr::kViewWobble);
    g.frameTicks = ticks;
    const uint8_t* pickups = mem<uint8_t*>(addr::kPickupList);
    g.pickupTurned.assign(pickups ? *reinterpret_cast<const uint16_t*>(pickups) : 0, 0);
    g.fullRect = full.renderRect;
    if (width * height * views < fullWidth * fullHeight) clearBackBuffer(device);
    applyViewSize(device, cameraObject, full, width, height);

    // The other views first: drawn with no time passing, then moved to their
    // places.
    g.pass = Pass::Extra;
    mem<int32_t>(addr::kFrameTicks) = 0;
    for (int view = views - 1; view >= 1; --view) {
        // A view whose player has a Buzz is drawn with his state in the
        // game's variables, so the game camera is his; a view without one
        // turns player 1's camera.
        const Camera camera = players::makeCurrent(view) ? mem<Camera>(addr::kCamera) : orbitCamera(view, ticks);
        sprites.restore(view);
        g.fullScreenCount = 0;
        mem<int32_t>(addr::kViewWobble) = players::wobbles() ? wobble : 0;
        SetViewCamera(&camera);
        g_renderFrame.original(drawWorld);
        players::viewDrawn();
        copyToView(device, width, height, static_cast<int>(screenWidth * layout[view].x),
                   static_cast<int>(screenHeight * layout[view].y));
    }

    // View 1 last, with the game camera: this render ends the frame.
    g.pass = Pass::Last;
    players::makeCurrent(0);
    mem<int32_t>(addr::kFrameTicks) = ticks;
    sprites.restore(0);
    g.fullScreenCount = 0;
    mem<int32_t>(addr::kViewWobble) = players::wobbles() ? wobble : 0;
    SetViewCamera(&mem<Camera>(addr::kCamera));
    g_renderFrame.original(drawWorld);
    players::viewDrawn();
    players::viewsDrawn();

    // Back to the full screen, with the renderer's projection rebuilt for it.
    g.pass = Pass::None;
    full.restore(device, cameraObject);
    SetViewCamera(&mem<Camera>(addr::kCamera));
    logFrameTime(nowMs() - started);
}

// The beam and flare lists are sized for one player and the game drops what
// does not fit (0x44E100, 0x44F208); logs, once each, a frame that fills one.
void checkLists() {
    if (!g.loggedBeamsFull && mem<int32_t>(addr::kBeamFirst) == 0) {
        g.loggedBeamsFull = true;
        TS2_LOG_WARN("the beam list is full (%d beams): the game drops further beams", addr::kBeamCount);
    }
    if (!g.loggedFlaresFull && mem<int32_t>(addr::kFlareCount) >= addr::kFlareMax) {
        g.loggedFlaresFull = true;
        TS2_LOG_WARN("the flare list is full (%d flares): the game drops further flares", addr::kFlareMax);
    }
}

void __cdecl renderFrame(int drawWorld) {
    checkLists();
    const uintptr_t from = TS2_RETURN_ADDRESS();
    const bool level = from == addr::kRenderFromLevelFrame || from == addr::kRenderFromLevelFramePaused;
    const int views = level ? wantedViews() : 1;
    if (views < 2 || !canSplit())
        g_renderFrame.original(drawWorld);
    else
        renderSplit(drawWorld, views);
    g.ownedCount = 0;
    g.boxCount = 0;
}

// Only the last render of a split frame shows the picture, and it shows the
// whole back buffer: a windowed game copies the device's render rectangle.
void __cdecl endScene(int flip) {
    if (g.pass == Pass::Extra) {
        g_endScene.original(0);
        return;
    }
    if (g.pass == Pass::Last) mem<Device*>(addr::kDevice)->renderRect = g.fullRect;
    g_endScene.original(flip);
}

// The frame pump runs inside RenderFrame. The extra renders of a split frame
// keep only its screen metrics, so messages and the controls are read once
// per frame.
void __cdecl framePump() {
    if (g.pass == Pass::Extra) {
        ScreenMetrics();
        return;
    }
    const double started = nowMs();
    g_framePump.original();
    if (g.pass == Pass::Last) g.pumpMs = nowMs() - started;
}

}  // namespace

void setSpriteOwner(int slot) { g.spriteOwner = slot; }

bool install(const Config& cfg) {
    g.mode = cfg.splitMode;
    g.minViews = cfg.minViews;
    if (!hook::installInline(addr::kPickupSpin, &pickupSpin, "PickupSpin")) return false;
    return g_renderFrame.install(addr::fn::RenderFrame, &renderFrame, "RenderFrame") &&
           g_endScene.install(addr::fn::EndScene, &endScene, "EndScene") &&
           g_framePump.install(addr::fn::FramePump, &framePump, "FramePump") &&
           g_drawSprite.install(addr::fn::DrawSprite, &drawSprite, "DrawSprite") &&
           g_drawBackdrop.install(addr::fn::DrawBackdrop, &drawBackdrop, "DrawBackdrop") &&
           g_drawLetterbox.install(addr::fn::DrawLetterbox, &drawLetterbox, "DrawLetterbox") &&
           g_drawScreenFade.install(addr::fn::DrawScreenFade, &drawScreenFade, "DrawScreenFade") &&
           g_queueSprite.install(addr::fn::QueueSprite, &queueSprite, "QueueSprite") &&
           g_drawBox.install(addr::fn::DrawBox, &drawBox, "DrawBox");
}

}  // namespace ts2::split

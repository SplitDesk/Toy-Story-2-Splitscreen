#pragma once
// The game's structures the mod reads and writes, and typed access to its
// memory. Offsets are read from the disassembly unless marked [inferred].

#include <windows.h>

#include <ddraw.h>

#include <cstddef>
#include <cstdint>

namespace ts2::game {

// Returns the value of type T at a game address.
template <typename T>
T& mem(uintptr_t address) {
    return *reinterpret_cast<T*>(address);
}

// A camera as SetViewCamera takes it: position and angles (kAngleTurn per
// turn). Y points down; yaw 0 looks along +Z and grows towards +X.
struct Camera {
    int32_t x, y, z;
    int16_t pitch, yaw, roll;
    int16_t pad;
};
static_assert(sizeof(Camera) == 0x14);

// The start of the player object.
struct Player {
    int32_t x, y, z;
    int16_t pitch, yaw, roll;
};

// The nu3d camera behind kCameraObject.
struct CameraObject {
    uint8_t matrix[0x40];
    float fov;     // +0x40 radians, top to bottom
    float aspect;  // +0x44 height / width
    float nearZ;   // +0x48
    float farZ;    // +0x4C
};
static_assert(offsetof(CameraObject, aspect) == 0x44);

// The renderer's device object behind kDevice.
struct Device {
    uint32_t unknown00;
    int32_t fullscreen;              // +0x04 the frame is shown by a flip, otherwise by a blit to the window
    int32_t width, height;           // +0x08
    RECT windowRect;                 // +0x10
    RECT renderRect;                 // +0x20 the part of the back buffer drawn to and shown
    IDirectDrawSurface4* front;      // +0x30
    IDirectDrawSurface4* back;       // +0x34
    void* unknown38;
    IDirectDrawSurface4* depth;      // +0x3C
    void* d3dDevice;                 // +0x40 IDirect3DDevice3
    void* d3dViewport;               // +0x44 IDirect3DViewport3
};
static_assert(offsetof(Device, renderRect) == 0x20 && offsetof(Device, d3dViewport) == 0x44);

// D3DVIEWPORT2 as the game keeps it in kViewport.
struct ViewportDesc {
    uint32_t size;
    uint32_t x, y, width, height;
    float clipX, clipY, clipWidth, clipHeight;
    float minZ, maxZ;
};
static_assert(sizeof(ViewportDesc) == 0x2C);

// The scene behind kScene, and its named nodes: parts of models the game
// scales, turns and moves by index.
struct NamedNode {
    uint8_t unknown00[0x30];
    uint8_t* joint;          // +0x30 the model joint; bit 0 of its dword at kJointHidden hides it
    uint8_t unknown34[0x40];
};
static_assert(sizeof(NamedNode) == 0x74);
inline constexpr uint32_t kJointHidden = 0x8C;

struct Scene {
    uint8_t unknown00[0x4C];
    NamedNode* nodes;        // +0x4C
    int32_t nodeCount;       // +0x50
};

// A node of the 2D sprite list. The rectangle is in fractions of the render
// rectangle, from its top left.
struct SpriteNode {
    SpriteNode* next;        // +0x00
    uint32_t type;           // +0x04
    uint32_t unknown08;
    float x, y;              // +0x0C
    uint8_t unknown14[0x2C];
    float width, height;     // +0x40
};
static_assert(offsetof(SpriteNode, width) == 0x40);

}  // namespace ts2::game

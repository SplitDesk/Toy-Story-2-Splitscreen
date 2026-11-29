#pragma once
// The game camera and the renderer's camera.

#include <cstddef>
#include <cstdint>

#include "hook/hook.hpp"

namespace ts2::game::addr {

using hook::Code;

inline constexpr uintptr_t kCamera           = 0x0052ADC0;  // game::Camera, the game camera
// game::Camera, the copy SetViewCamera keeps of the camera it was last given.
inline constexpr uintptr_t kViewCamera       = 0x00B223C8;
// float height / width SetViewCamera gives a new kCameraObject (0x4CE08F).
inline constexpr float     kCameraAspect     = 0.75f;
inline constexpr uintptr_t kCameraObject     = 0x00B623FC;  // game::CameraObject*, 0 until the first SetViewCamera
inline constexpr uintptr_t kProjScaleX       = 0x00E4D970;  // float width * aspect * cot(fov / 2)
inline constexpr uintptr_t kProjScaleY       = 0x00E4D9A0;  // float height * cot(fov / 2)
// int, non-zero makes SetViewCamera wobble the picture (0x4CE1C3..0x4CE25F);
// set by StartViewWobble, cleared by RenderFrame when it ends (0x441912).
inline constexpr uintptr_t kViewWobble       = 0x00B62404;
inline constexpr uintptr_t kSinTable         = 0x004FE788;  // int16[4096] sine, 16384 = 1, 4096 steps per turn
inline constexpr int       kAngleTurn        = 0x1000;
inline constexpr int       kSinOne           = 0x4000;
// Angle the follow camera turns per tick while L2 or R2 is held (0x404D55).
inline constexpr int       kCameraTurnPerTick = 16;

// In kPlayerState. CameraTo (fn::CameraTo, 0x4020F0) turns the camera of the
// player in kPlayer to an object for a time: it holds him (0x4021B4..0x4021C2),
// sets the int32 x, y, z kCameraLookAt to the object's place (0x4021DD..
// 0x4021F4), the int32 x, y, z kCameraPlace (0x402216, 0x40226A, 0x402270;
// [inferred] where the camera stands) and the int kCameraTurnTimer to its
// second argument (0x402275). The boss scripts move both points and test the
// timer.
inline constexpr uintptr_t kCameraLookAt     = 0x0050A500;
inline constexpr uintptr_t kCameraPlace      = 0x0050A520;
inline constexpr uintptr_t kCameraTurnTimer  = 0x0050A1F4;

}  // namespace ts2::game::addr

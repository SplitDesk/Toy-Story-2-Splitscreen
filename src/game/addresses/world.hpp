#pragma once
// The level's shared things: pushable blocks, creatures, particles, model
// nodes, pickups and collision objects.

#include <cstddef>
#include <cstdint>

#include "hook/hook.hpp"

namespace ts2::game::addr {

using hook::Code;

// The level's pushable blocks, shared by the players: kPushableCount entries
// of kPushableSize bytes at kPushables, made by 0x4335D0 (which clears
// kPushableMax entries, 0x433609). PushUpdate (called by PlayerUpdate at
// 0x436A78) starts a push when the player faces a block whose collision object
// he touched (0x433784), moves every block along its path by kFrameTicks
// from kPushMotion (0x43383C..0x433A16), then pushes the block in kPushing
// (0x433A16..).
inline constexpr uintptr_t kPushables        = 0x0053C680;
inline constexpr uint32_t  kPushableSize     = 0x28;
inline constexpr int       kPushableMax      = 10;
inline constexpr uintptr_t kPushableCount    = 0x0053C65C;  // int
inline constexpr uintptr_t kPushing          = 0x0053C648;  // int index + 1 of the block the player pushes, 0 when none
// mov eax, [kPushableCount]: the start of the loop that moves every block.
inline constexpr Code      kPushMotion       = {0x0043383C, 5, {0xA1, 0x5C, 0xC6, 0x53, 0x00}};
// Creature pointers drawn this frame, null-terminated, the player last.
inline constexpr uintptr_t kDrawList         = 0x00529D48;
inline constexpr int       kDrawListSize     = 64;          // [inferred] from the next variable at 0x529E48

// The level's creature records are made active, and so updated and drawn,
// when they are near the camera. WorldUpdate's loop loads the camera at these
// places; the creature is in ebp at the first.
inline constexpr Code      kActivationCameraX = {0x0040873E, 5, {0xA1, 0xC0, 0xAD, 0x52, 0x00}};  // mov eax, [kCamera]
inline constexpr uintptr_t kActivationCameraY = 0x00408755;  // operand of mov ecx, [kCamera + 4]
inline constexpr uintptr_t kActivationCameraZ = 0x00408763;  // operand of mov edx, [kCamera + 8]

// The particle pool: kParticleCount entries of kParticleSize bytes.
inline constexpr uintptr_t kParticles        = 0x00529E58;
inline constexpr int       kParticleCount    = 64;
inline constexpr uint32_t  kParticleSize     = 0x3C;
inline constexpr uint32_t  kParticleLife     = 0x24;        // int16 ticks left, in use while above 0
// uint8 sprite; DrawParticles (0x445980, called by RenderFrame for each view)
// draws an entry only while its life and this are not 0 (0x4459A4..0x4459B4).
inline constexpr uint32_t  kParticleSprite   = 0x2C;
// PlayerStep4100F0 tests only particles with kParticleTouchable in the byte
// at kParticleTouch (0x410138), and measures them from the player raised by
// kTouchRaise (0x410105): x and z in units of 32, y in units of 64, squares
// added in 32 bits (0x410142..0x41019A).
inline constexpr uint32_t  kParticleTouch    = 0x32;
inline constexpr uint8_t   kParticleTouchable = 0x02;
// ParticlesUpdate ends a particle farther than 0x190000 (squared, in units of
// 256) from kCamera (0x411331..0x41137A); it reads kCamera's x, y and z
// through the operands kParticleCameraX, Y and Z.
inline constexpr uintptr_t kParticleCameraX  = 0x00411332;
inline constexpr uintptr_t kParticleCameraY  = 0x0041133A;
inline constexpr uintptr_t kParticleCameraZ  = 0x00411345;
// ParticlesUpdate's loop, after it loads the entry's life; the entry is in esi.
inline constexpr Code      kParticleLoop     = {0x00410F5A, 5, {0xBA, 0x08, 0x00, 0x00, 0x00}};  // mov edx, 8

// The creature bone builder's loop, at the start of each draw list entry;
// edi points at the entry.
// mov ecx, [edi + 4]; xor edx, edx
inline constexpr Code      kBoneLoop         = {0x004CD8CF, 5, {0x8B, 0x4F, 0x04, 0x33, 0xD2}};
inline constexpr uintptr_t kBoneDrawList     = 0x00B223C0;  // the draw list the bones were last built for
// int8[64], by room: whether the room is in the picture drawn last
// (CreatureVisibility reads it through 0x4BC160).
inline constexpr uintptr_t kRoomVisible      = 0x00A4C414;
inline constexpr size_t    kRoomCount        = 64;
// Creature flags (uint16 at +0x40) set by CreatureVisibility.
inline constexpr uint32_t  kCreatureFlags    = 0x40;
inline constexpr uint16_t  kCreatureInView   = 0x0001;      // drawn, and kept active when far
inline constexpr uint16_t  kCreatureRoomHidden = 0x2000;    // its room is not in the picture: made inactive
// First-person aim (0x4038E0) takes as its targets the active creatures with
// def flags, +0x70 not below 0, kCreatureFlags & 3 == 3 (in view and bit 1)
// and within 0x1000000 (squared, units of 32) of 0x52F3A0 (0x4039C9..
// 0x4039FB). Here esi is the creature and al its flags & 3.
// mov al, [esi + 0x40]; and al, 3
inline constexpr Code      kAimFlagsTest     = {0x004039DD, 5, {0x8A, 0x46, 0x40, 0x24, 0x03}};
// PlayerCollideCreatures measures each creature's touch sphere (int16 x, y
// and z offsets from its position, then its radius) from the player's
// position raised by kTouchRaise (0x4074B5), in units of 32; it adds the
// squares in 32 bits (0x4074D9..0x40752E).
inline constexpr uint32_t  kCreatureSphere   = 0x38;
inline constexpr int32_t   kTouchRaise       = -0x1CC0;
// Set when the player talks to the creature: by PlayerCollideCreatures
// (kTalkFromCollide, creature in edi) and PlayerUpdate (kTalkFromPlayer,
// creature in esi); the level script's talk code tests and clears it
// (0x4A1D87..0x4A1DA2, 0x4A1EA8) before StartTalk.
inline constexpr uint16_t  kCreatureTalk     = 0x0200;
inline constexpr Code      kTalkFromCollide  = {0x0040765F, 7, {0x80, 0x4F, 0x41, 0x02, 0x83, 0xC4, 0x08}};
inline constexpr Code      kTalkFromPlayer   = {0x004358DD, 5, {0x80, 0x4E, 0x41, 0x02, 0x56}};
inline constexpr uintptr_t kCreatures        = 0x0052F1D0;  // null-terminated active creature pointers
// The level's creature records, walked by WorldUpdate (0x408702..0x4087CD).
inline constexpr uintptr_t kCreatureRecords  = 0x0052C840;
inline constexpr int       kCreatureRecordCount = 64;
inline constexpr uint32_t  kCreatureRecordSize = 0x9C;
inline constexpr uint32_t  kCreatureState    = 0x12;        // int16, compared and set by the creature handlers (0x416FBA)
inline constexpr uint32_t  kCreatureType     = 0x14;        // int16, selects the handler (0x405D96)
// int16; CreatureHit takes the hit's damage from it only while below 100
// (0x408B84) and kills the creature at 0 or below (0x408BA0).
inline constexpr uint32_t  kCreatureHealth   = 0x7E;
// CreatureHit takes the damage there (sub ax, [edi + 0x4E0670]; esi the
// creature). It has pushed ebx, esi and edi, so its return address is
// kHitReturnOffset bytes above esp.
inline constexpr Code      kCreatureDamage   = {0x00408B8A, 7, {0x66, 0x2B, 0x87, 0x70, 0x06, 0x4E, 0x00}};
inline constexpr uint32_t  kHitReturnOffset  = 0x0C;
// CreatureHit's return addresses for the hits a player gives: his touch
// (PlayerCollideCreatures, 0x4076BB), a particle (ParticlesUpdate, 0x411C83)
// and his laser (0x4A5C1D). Its fourth caller is a creature handler hitting
// its own creature (0x4069A6).
inline constexpr uintptr_t kPlayerHitReturns[] = {0x004076C0, 0x00411C88, 0x004A5C22};
// The boss health bar is HUD item 7 (0x4A0B9C): HudBuild slides it in while
// its HUD timer (0x52C824 + 2 * item, in kPlayerState) is above 0, counting
// it down by kFrameTicks, and out once it is 0 (0x49FC60). Each boss sets the
// timer to kBossBarShow every frame its fight is on and its place test
// passes: some in the level script, which runs for each player, others in
// the boss's own creature update (0x420EB4, 0x4228BD, 0x425983, 0x428575,
// 0x42C09D, 0x42D58F, 0x418AEB), which runs as one player.
inline constexpr uintptr_t kBossBarTimer     = 0x0052C832;
inline constexpr int16_t   kBossBarShow      = 0x5A;
// int per token, 0x10 apart: set once ShowToken has shown the token
// (0x4A0DBB..0x4A0DC9); shared by the players.
inline constexpr uintptr_t kTokenShown       = 0x00830CD0;
inline constexpr uint32_t  kTokenShownSize   = 0x10;
// Pointer to the creature's current definition; CreatureHit ignores a hit of
// a kind marked 2 unless bit 0 of the definition's byte at kDefFlags is set
// (0x408A7A..0x408A8E), and the laser only tests creatures with bit 2 of it
// (0x4A58AB).
inline constexpr uint32_t  kCreatureDef      = 0x98;
// The creature's type callback, void (void** creature), called at the end of
// CreatureUpdate when not null (0x4085CC..0x4085FD).
inline constexpr uint32_t  kCreatureCallback = 0x94;
inline constexpr uint32_t  kDefFlags         = 0x1A;
// int, non-zero while the camera is in first person (0x4020F0); the player
// object is then not drawn (bit 0 of kPlayerFlags clear) and the named nodes
// kFirstPersonNodes, hidden otherwise, show his arms.
inline constexpr uintptr_t kCameraMode       = 0x0050A13C;
inline constexpr int       kFirstPersonNodes[] = {0x2D, 0x2E, 0x2F};
// game::Scene*: the loaded level's models and its table of named model nodes.
inline constexpr uintptr_t kScene            = 0x00B62410;

// The level's fixed pickups (tokens, batteries and the like): a uint16 count,
// then kPickupSize-byte records {int x, y, z (y 0x80000000 once taken);
// uint8 type; uint8 flags}. RenderFrame clears kPickupNear in every record
// and sets it again in those near the camera it draws (0x441358, 0x441435,
// 0x441539); PickupsUpdate collects only pickups with it (0x4A11CC).
inline constexpr uintptr_t kPickupList       = 0x00559D6C;  // pointer
inline constexpr uint32_t  kPickupSize       = 0x10;
inline constexpr uint32_t  kPickupFlags      = 0x0D;
inline constexpr uint8_t   kPickupNear       = 0x80;
// RenderFrame turns each pickup of type 0x30 and up near the camera by the
// frame's ticks (0x4413D2..0x44142D): x by 10, y by 2 * (3 * ((i >> 2) & 3) + 7)
// and z by 2 * ((i & 7) + 4) per tick, for pickup index i. At kPickupSpin
// (xor eax, eax; mov al, [esi + 0x0C]) ebx is i, edx the new x, and the new y
// and z are the two values on the stack.
inline constexpr Code      kPickupSpin       = {0x00441426, 5, {0x33, 0xC0, 0x8A, 0x46, 0x0C}};
// The collision code's two arrays of the level's objects, kCollisionEntrySize
// bytes per entry: the movable collision objects (positioned by 0x488AA0) and
// the collision instances.
inline constexpr uintptr_t kCollisionObjects = 0x00728720;
inline constexpr int       kCollisionObjectCount = 32;      // ObjectsPass's loop ends at 0x728DD0 (0x4895B4)
inline constexpr uintptr_t kCollisionInstances = 0x007295A8;
inline constexpr int       kCollisionInstanceCount = 300;   // [inferred] from the next variable at 0x72D298
inline constexpr uint32_t  kCollisionEntrySize = 0x34;
// A movable collision object's uint8 flags and its contact pointer. The
// player's collision pass (0x488E10, called from 0x4857E0 at 0x436AF6, after
// PushUpdate) clears kObjectTouched and kObjectStoodOn in every object
// (0x488ED3), and kObjectCarries after carrying him (0x4895A8); then sets
// kObjectTouched (0x483648), kObjectStoodOn (0x483CBD) or kObjectStoodOn and
// kObjectCarries (0x4864BC) with the contact (0x48364F, 0x483CC4) for the
// objects he touches. PushUpdate (0x433784) and the carrying of the player
// (0x488EC2, 0x488F33) read them on his next frame; all of these run inside
// PlayerUpdate (0x436A78, 0x436A7E, 0x436AF6). The level's own code reads
// them too (level 2's floating duck, 0x419BC5..0x419BDD).
inline constexpr uint32_t  kObjectFlags      = 0x32;
inline constexpr uint8_t   kObjectTouched    = 0x01;
inline constexpr uint8_t   kObjectStoodOn    = 0x02;
inline constexpr uint8_t   kObjectCarries    = 0x10;
// A moving object (the floating duck, platforms): at the start of each
// player's collision pass its velocity (int16 x, y, z at +0x14) is copied to
// the motion still to apply (+0x1A, 0x488ED5..0x488EF1), which the pass then
// applies to its collision instance (0x488C50..0x488D11, or 0x4891CE..0x48920E
// when it carries the player). The level's code sets the velocity after
// WorldUpdate with SetObjectVelocity, so each pass moves the object by a
// frame.
inline constexpr uint8_t   kObjectMoving     = 0x80;
inline constexpr uint32_t  kObjectInstance   = 0x30;  // int16 index of its collision instance (0x4891CE)
// A turning object (level 4's truck): SetObjectSpin sets its spin (int16 x, y,
// z at +0x20) and kObjectTurning (0x48798C..0x4879AB); at the start of each
// pass the spin is copied to the turn still to apply (+0x26, 0x488EF5..
// 0x488F0F), which the pass adds to the object's rotation (int16 x, y, z at
// kObjectRotation, 0x488D18..0x488D62), so each pass turns the object by a
// frame. The flag is not cleared by SetObjectSpin.
inline constexpr uint8_t   kObjectTurning    = 0x08;
inline constexpr uint32_t  kObjectRotation   = 0x0C;
// The dwords of a collision instance a move changes: x, y, z and the bounds
// at +0x14 and +0x1C (0x488C85..0x488CD7, 0x4891DE..0x48920E).
inline constexpr uint32_t  kInstanceMoved[] = {0x00, 0x04, 0x08, 0x14, 0x1C};
inline constexpr uint32_t  kObjectContact    = 0x2C;
// int ticks until the pickup taken last comes back (set to 0x190 when it is
// taken, 0x4A15E8); PlayerStep4A0F80 counts it down by kFrameTicks
// (0x4A10AF) and then restores the pickup.
inline constexpr uintptr_t kPickupRespawnTimer = 0x00830C90;

}  // namespace ts2::game::addr

#include "core/hook.h"
#include "game/car/physics/body_registry.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::posevectors {
void NFS_THISCALL Chassis_DoJumpStabilizer(void* self, void* state);
}  // namespace nfs::posevectors



// Unreferenced relays of the chassis and rigid-body code: the jump
// stabiliser of the chassis (0x006A8F40, car/posevectors.cpp), the two
// instance collision passes (0x006BA510 and 0x00699CC0) and the two
// by-index getters of the rigid bodies (0x0068BA30, 0x0068BBE0).

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006A8F40 -- Chassis_DoJumpStabilizer: thiscall, one word (`ret 0x4`),
// nothing comes back.
using Stabilize6ac460Fn = void NFS_THISCALL(void* self, void* state);

// 0x006AC460, 25 bytes. With bit 1 of the byte at +0xC4 of the stack word
// set, returns (`ret 0x4`); otherwise the same word goes on to the jump
// stabiliser with ecx untouched -- ecx is `this` of 0x006A8F40. Thiscall,
// one word, `ret 0x4`.
void NFS_THISCALL Stabilize_6ac460(void* self, void* state) {
    if ((At<unsigned char>(state, 0xc4u) & 0x2u) != 0u) {
        return;
    }
    ::nfs::Named<Stabilize6ac460Fn>(&::nfs::posevectors::Chassis_DoJumpStabilizer)(self, state);
}

// 0x0068BA30 and 0x0068BBE0 -- the rigid body (below 0x40) and the simple
// rigid body (below 0x60) of an index, +0x48 into the slot, or 0: cdecl,
// one word, `ret`.

// 0x006E8BC0, 16 bytes. The rigid body of `index` (0x0068BA30); its answer
// stays in eax. ecx is not read: stdcall, one word, `ret 0x4`.
void* NFS_STDCALL RigidBodyAt_6e8bc0(unsigned index) {
    return PhysicsBodyRegistry::Rigid().InterfaceAt(index);
}

// 0x006E8BD0, 16 bytes. The simple rigid body of `index` (0x0068BBE0).
// Stdcall, one word, `ret 0x4`.
void* NFS_STDCALL SimpleRigidBodyAt_6e8bd0(unsigned index) {
    return PhysicsBodyRegistry::Simple().InterfaceAt(index);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006ac460, nfs::car::Stabilize_6ac460);
NFS_DIAGNOSTIC_CODE(0x006ac460, nfs::car::Stabilize_6ac460);
NFS_BIND_CODE(0x006e8bc0, nfs::car::RigidBodyAt_6e8bc0);
NFS_DIAGNOSTIC_CODE(0x006e8bc0, nfs::car::RigidBodyAt_6e8bc0);
NFS_BIND_CODE(0x006e8bd0, nfs::car::SimpleRigidBodyAt_6e8bd0);
NFS_DIAGNOSTIC_CODE(0x006e8bd0, nfs::car::SimpleRigidBodyAt_6e8bd0);

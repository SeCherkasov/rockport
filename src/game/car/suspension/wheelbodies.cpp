#include "game/car/suspension/suspension_drive_torque.h"
#include "game/math/vectors/vector_constants.h"
#include "game/car/suspension/suspension_wheel_forces.h"
#include "game/car/suspension/chassis_state.h"
#include "game/car/suspension/chassis_rest.h"
#include "game/car/suspension/chassis_balance.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car
namespace nfs::night01 {
}  // namespace nfs::night01



// A thirty-ninth slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band.
//
// One body: 0x006B2420, slot 38 of the vtable at 0x008ABB80.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0068D800, `ret 0x8` -- thiscall, two stack arguments.  The original calls
// it with both arguments zero and with ecx still holding its own `this`: ecx
// is never written between the prologue and the call.
using PrepareFn = ::nfs::car::CenterOfGravityFn;

// 0x0069D4D0, `ret 0x8` -- thiscall, two stack arguments (the step argument
// and the scratch block filled in here).
using GatherFn = void NFS_THISCALL(void* self, void* step, void* scratch);

// 0x0069EE20, 0x0069EE90 and 0x006AB2B0, all `ret 0x4` and all thiscall on the
// same object with the scratch block as their only argument.  0x006AB2B0 reads
// ecx into ebp at 0x006AB2C7 and hands it back to its own callees, so it is a
// member and not a free function that happens to be called with ecx set.
using ConsumeFn = void NFS_THISCALL(void* self, void* scratch);

// 0x0066A460, `ret 0x4` -- thiscall on a wheel body, one stack argument.  It
// opens on `fld DWORD PTR [ecx+0xb0]`, so ecx is the object and not a spare
// register.
using WheelStepFn = void NFS_THISCALL(void* wheel, void* step);

// 0x0069D120, `ret 0x4` -- thiscall, one stack argument, answer in eax.  The
// answer is compared against one and nothing else, but it is an int: the
// original tests `cmp eax,0x1`, not `test al,al`.
using SettleFn = int NFS_THISCALL(void* self, void* scratch);

}  // namespace

// 0x006B2420, `ret 0x4` -- thiscall, one stack argument; slot 38 of the vtable
// at 0x008ABB80, and nothing calls it directly.  Answers nothing.
//
// One step of the four-wheel body.  The three pointers at self+0xE0, +0xE4 and
// +0xE8 have to be present or there is nothing to step, and the four wheels
// live at self+0xFC, +0x100, +0x104 and +0x108.
//
// Before the step each wheel is cleared:
//
//     wheel+0x5C..+0x64  three words copied out of 0x008A2FB4, 0x008A2FB8 and
//                        0x008A2FBC -- all three read zero in the image, but
//                        they are read from memory on every wheel and not
//                        folded, so they are read from memory here as well
//     wheel+0xD8, +0xDC  cleared
//     wheel+0xE0         cleared
//
// Then the scratch block is gathered once and handed to three consumers, each
// wheel is stepped with the caller's argument, and the settle at 0x0069D120 is
// asked whether the body came to rest.  Only when it answers exactly one does
// the second clear run, and that one reaches four further fields per wheel:
// +0xD0, +0xE4, +0xF0 and +0xFC.
//
// The scratch block is 0xDC bytes.  That is not a guess: the frame is 0xE0,
// the loop counter takes the first word of it at [esp+0x10], and everything
// the four callees are handed starts at [esp+0x14].
void NFS_THISCALL StepWheelBodies_6b2420(void* self, void* step) {
    if (At<int>(self, 0xe8u) == 0 || At<int>(self, 0xe4u) == 0 ||
        At<int>(self, 0xe0u) == 0) {
        return;
    }

    unsigned char scratch[0xdc];

    ::nfs::Named<PrepareFn>(&::nfs::car::Chassis::PlaceCenterOfGravityEntry)(self, 0.0f, 0.0f);
    ::nfs::car::Chassis::GatherStateEntry(
        self, __builtin_bit_cast(float, reinterpret_cast<unsigned>(step)), scratch);

    for (unsigned slot = 0; slot < 4; ++slot) {
        void* wheel = At<void*>(self, 0xfcu + slot * 4u);
        At<unsigned>(wheel, 0xe0u) = 0;
        At<unsigned>(wheel, 0x5cu) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
        At<unsigned>(wheel, 0x60u) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
        At<unsigned>(wheel, 0x64u) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
        At<unsigned>(wheel, 0xd8u) = 0;
        At<unsigned>(wheel, 0xdcu) = 0;
    }

    ::nfs::CodeAt<ConsumeFn>(0x0069ee20u)(self, scratch);
    ::nfs::Named<ConsumeFn>(&::nfs::car::TrafficDriveTorque::DistributeEntry)(self, scratch);
    ::nfs::Named<ConsumeFn>(&::nfs::car::SteeredWheelSuspension::SolveWheelForcesEntry)(self, scratch);

    for (unsigned slot = 0; slot < 4; ++slot) {
        ::nfs::CodeAt<WheelStepFn>(0x0066a460u)(At<void*>(self, 0xfcu + slot * 4u), step);
    }

    if (::nfs::Named<SettleFn>(&::nfs::car::Chassis::StabilizeAtRestEntry)(self, scratch) != 1) {
        return;
    }

    for (unsigned slot = 0; slot < 4; ++slot) {
        void* wheel = At<void*>(self, 0xfcu + slot * 4u);
        At<unsigned>(wheel, 0xd0u) = 0;
        At<unsigned>(wheel, 0xe4u) = 0;
        At<unsigned>(wheel, 0xf0u) = 0;
        At<unsigned>(wheel, 0xfcu) = 0;
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b2420, nfs::car::StepWheelBodies_6b2420);
NFS_DIAGNOSTIC_CODE(0x006b2420, nfs::car::StepWheelBodies_6b2420);

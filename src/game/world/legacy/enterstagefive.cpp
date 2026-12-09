#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/sim/cinematic_storage.h"
#include "game/anim/legacy/canimplayer.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/sim/system_publication.h"
#include "game/frontend/online/onlineracer.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::time {
unsigned NFS_THISCALL TicksSinceEpoch(void* /*self*/);
}  // namespace nfs::time
namespace nfs::world {
}  // namespace nfs::world



// EnterStageFive, zWorld.obj.

// 0x00741430 -- the "enter stage five" step of the object 0x00761B30 drives.
//
// Four things happen in it, in this order, and the order is visible in the
// disassembly rather than guessed:
//
//   * the float at +0x3C is set to 2.5 (`mov DWORD PTR [esi+0x3c],0x40200000`)
//     and then, if the global holder at 0x009885C8 hands out a subject, that
//     subject's own measurement is added to it. Both calls go through a real
//     vtable -- `mov eax,[ecx]; call [eax+0x48]` and `mov edx,[eax]; mov
//     ecx,eax; call [edx+0x24]` -- so the object travels in ecx both times;
//   * every listener of the intrusive list at 0x0090DAC4 is asked slot 0x18
//     (0x0044A860, which this project already stands in for);
//   * the four sub-objects at +0x8, +0xC, +0x10 and +0x14 have their timers
//     armed, unless the mode word at +0x1144 is already one of 0, 2, 4, 5, 6.
//     The original writes the block out four times with the same three
//     constants held in ebp, ebx and edx, which is what says it is one shape;
//   * the stage word at +0x0 moves to 5 and, only if it was not 5 already, the
//     time since the epoch at 0x009B0FC0 is turned into a count and handed to
//     the object at 0x009203B0.
//
// The `mov ecx,0x9B42A4` at 0x0074157F is not reproduced: 0x0078B2C0 is
// `call ds:0x8900A4; sub eax,ds:0x9B40D8; ret`, which never reads ecx.
//
// The arithmetic before `call _ftol` stays on the register stack from `fild`
// to the last `fadd` -- the original never spills it -- so it is written
// `long double` here and no rounding slot belongs anywhere in it.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* const* VtableOf(void* self) { return *reinterpret_cast<void* const**>(self); }


// Slot 0x48 of the holder's table answers a subject or nothing; slot 0x24 of
// that subject answers on the register stack. Both are bare `ret` with no
// stack argument. The measurement is taken `long double` because the caller's
// very next instruction is `fadd` -- declaring it `float` would put an
// `fstps`/`flds` pair in front of a value the original uses at full width.
using PickSubjectFn = void* NFS_THISCALL(void* self);
using MeasureFn = long double NFS_THISCALL(void* self);

// 0x0044A860 -- `ret` with nothing on the stack, the object in ecx.
using AskEveryoneFn = unsigned char NFS_THISCALL(void* self);

// 0x0078B2C0 -- bare `ret`, nothing on the stack, the answer in eax.
using TicksSinceEpochFn = NFS_THISCALL unsigned (void* /*self*/);

// 0x00627860 -- `ret 0x4`, the object in ecx.
using PublishCountFn = unsigned NFS_THISCALL(void* self, int count);

// One arm of the four the original writes out. The mode word at +0x1144 is
// compared against 4, 6, 0, 5 and 2 in that order; any hit leaves the block
// alone.
void ArmTimers(void* holder) {
    if (holder == nullptr) {
        return;
    }
    const unsigned mode = static_cast<::nfs::frontend::OnlineRacer*>(holder)->field_1144;
    if (mode == 4u || mode == 6u || mode == 0u || mode == 5u || mode == 2u) {
        return;
    }
    static_cast<::nfs::frontend::OnlineRacer*>(holder)->field_1144 = 2u;
    At<unsigned>(holder, 0x1258u) = 0x13880u;
    At<unsigned>(holder, 0x1254u) = 0x5dc0u;
    static_cast<::nfs::frontend::OnlineRacer*>(holder)->field_1260 = 0u;
}

}  // namespace

// 0x00741430, 414 bytes. thiscall, bare `ret` with nothing on the stack: the
// object arrives in ecx (`mov esi,ecx`) and the epilogue is `pop ecx; ret`,
// where the `push ecx` of the prologue was the one local dword the body needs
// for `fild`.
void NFS_THISCALL EnterStageFive_741430(void* self) {
    At<float>(self, 0x3cu) = 2.5f;

    void* const holder = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    if (holder != nullptr) {
        void* const subject =
            reinterpret_cast<PickSubjectFn*>(VtableOf(holder)[0x48u / 4u])(
                holder);
        if (subject != nullptr) {
            const long double measured =
                reinterpret_cast<MeasureFn*>(VtableOf(subject)[0x24u / 4u])(
                    subject);
            At<float>(self, 0x3cu) =
                static_cast<float>(measured + At<float>(self, 0x3cu));
        }
    }

    ::nfs::CodeAt<AskEveryoneFn>(0x0044a860u)(
        &::nfs::anim::WorldAnimationPlayer());

    At<unsigned>(self, 0xc4u) = 0u;
    ArmTimers(At<void*>(self, 0x8u));
    ArmTimers(At<void*>(self, 0xcu));
    ArmTimers(At<void*>(self, 0x10u));
    ArmTimers(At<void*>(self, 0x14u));

    At<unsigned>(self, 0x24u) = At<unsigned>(self, 0x20u);
    const unsigned stage = At<unsigned>(self, 0x0u);
    At<unsigned>(self, 0x38u) = 0u;
    if (stage == 5u) {
        return;
    }
    At<unsigned>(self, 0x0u) = 5u;

    // `sub eax,ds:0x9B0FC0` then `test eax,eax; jge` past a `fadd` of the
    // 2^32 cell at 0x00891214: the difference is read back unsigned.
    const int elapsed = static_cast<int>(
        ::nfs::Named<TicksSinceEpochFn>(&::nfs::time::TicksSinceEpoch)(nullptr) -
        NFS_OBJ(onlineManagerStorage, .field_1C[1]));
    long double scaled = static_cast<long double>(elapsed);
    if (elapsed < 0) {
        scaled = scaled + Global<const float>(NFS_AT(sharedUnsigned32WrapFloat));
    }
    scaled = scaled * Global<const float>(NFS_AT(earlySharedFloat0p001));
    scaled = scaled * Global<const float>(NFS_AT(sharedFloat4000));
    scaled = scaled + Global<const float>(NFS_AT(sharedGeneralHalf));

    ::nfs::CodeAt<PublishCountFn>(0x00627860u)(sim::SchedulerPublication(),
                                               ::nfs::math::IntegerConversion::ToInt32(scaled));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00741430, nfs::world::EnterStageFive_741430);
NFS_DIAGNOSTIC_CODE(0x00741430, nfs::world::EnterStageFive_741430);

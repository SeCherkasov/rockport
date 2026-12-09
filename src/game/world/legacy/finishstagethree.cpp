#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/race/session/transfer_storage.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/time/published_clock_ticks.h"
#include "game/time/clock.h"
#include "game/sim/system_publication.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/anim/legacy/canimplayer.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/legacy/onlinemanager.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void Publish_7a1030();
}  // namespace nfs::net
namespace nfs::world {
}  // namespace nfs::world



// Batch 16, part M.

namespace nfs::world {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0045CE40 Timer_Read -- cdecl, no arguments, `ret`.
// 0x0078B2C0 -- thiscall, no stack arguments, `ret`.
// 0x00627860 -- thiscall, one stack argument, `ret 4`.
using ReportFn = void NFS_THISCALL(void* self, int value);
// 0x0044A810 -- thiscall, no stack arguments, `ret`.
using PokeFn = void NFS_THISCALL(void* self);
// 0x0078EBA0 and 0x007A1030 -- cdecl, no arguments, `ret`.
using AskFn = unsigned char();
using ThenFn = void();

}  // namespace

// ---------------------------------------------------------------------------
// 0x00741360 -- close out state 3: stamp the clock, move to state 4, and let
// the next stage run.
//
// thiscall, no stack arguments, `ret`. Anything but state 3 returns at once.
//
//     +0x000  the state
//     +0x114  the clock reading
//     +0x048  eight words cleared together with the byte at +0x68
//
// The state is read again after the clock, because reading the clock can move
// it. State 4 and state 5 are both left alone by the assignment that follows
// -- the original writes 4 unconditionally and then branches on what the state
// *was* -- and only the walk out of state 5 reports the elapsed time.
//
// That time is `Ticks() - 0x009B0FC0` taken as **unsigned**: the original
// widens it with `fild`, which is signed, and then adds the constant at
// 0x00891214 when the word came out negative. That constant is 2^32 and the
// addition is the standard fix-up, so the value is the unsigned difference,
// and it is written that way here.
//
// The arithmetic that follows is two multiplies and an add against three
// constants, and it is done in `long double`: `fmul` on a float operand widens
// it and keeps eighty bits all the way to the truncation, which is what the
// runtime helper at 0x007C4B80 consumes.
//
// The body ends on `jmp 0x007A1030`, a call with nothing after it.
// ---------------------------------------------------------------------------
void NFS_THISCALL FinishStageThree_741360(void* self) {
    auto* const obj = static_cast<::nfs::net::OnlineManager*>(self);
    if (At<int>(self, 0x00) != 3) {
        return;
    }
    obj->field_114 = static_cast<int>(::nfs::time::ReadTicker());

    const int was = At<int>(self, 0x00);
    if (was != 4) {
        At<int>(self, 0x00) = 4;
        if (was == 5) {
            const unsigned elapsed = static_cast<unsigned>(
                static_cast<int>(::nfs::time::TicksSinceEpoch(
                    reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress()))) -
                static_cast<int>(NFS_OBJ(onlineManagerStorage, .field_1C[1])));
            long double scaled = static_cast<long double>(elapsed);
            scaled = scaled * NFS_OBJ(earlySharedFloat0p001);
            scaled = scaled * NFS_OBJ(sharedFloat4000);
            scaled = scaled + NFS_OBJ(sharedGeneralHalf);
            ::nfs::CodeAt<ReportFn>(0x00627860u)(sim::SchedulerPublication(),
                                                static_cast<int>(scaled));
        }
    }

    ::nfs::CodeAt<PokeFn>(0x0044a810)(&::nfs::anim::WorldAnimationPlayer());
    if (Global<int>(NFS_AT(activeWorldInstance)) != 0) {
        anim::CAnimPlayer::BeginOnlinePause(
            (&::nfs::anim::WorldAnimationPlayer()));
        Global<int>(NFS_AT(onlineSessionTransferTime)) = NFS_OBJ(publishedWorldClockTicks);
        obj->field_68 = 0;
        obj->field_48 = 0;
        obj->field_4c = 0;
        obj->field_50 = 0;
        obj->field_54 = 0;
        obj->field_58 = 0;
        obj->field_5c = 0;
        obj->field_60 = 0;
        obj->field_64 = 0;
    }

    if (::nfs::CodeAt<AskFn>(0x0078eba0u)() != 0) {
        ::nfs::Named<ThenFn>(&::nfs::net::Publish_7a1030)();
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00741360, nfs::world::FinishStageThree_741360);
NFS_DIAGNOSTIC_CODE(0x00741360, nfs::world::FinishStageThree_741360);

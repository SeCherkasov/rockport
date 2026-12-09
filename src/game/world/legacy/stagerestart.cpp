#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/net/sessions/runtime_storage.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/time/clock.h"
#include "game/sim/system_publication.h"
#include "game/net/sessions/session_ring_owner.h"
#include "core/hook.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "core/original.h"
#include "game/net/legacy/onlinemanager.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void Init_7a15d0();
}  // namespace nfs::net
namespace nfs::world {
}  // namespace nfs::world



// 0x007617D0, 371 bytes. thiscall -- bare `ret` at 0x00761942 -- with nothing
// on the stack: the `push ecx` that opens it is a four-byte slot, not an
// argument. The callers are 0x0055D360 and 0x00761B30.
//
// The object's +0x00 is a stage. The body puts it through 1 and then 2, and
// every step out of stage 5 is told to the object at [0x009203B0] as a number
// of its own; a stage that already stands is not told twice.
//
// With [0x009B4174] standing, only stage 1 may enter at all.
//
// Between the two steps the object is set up again: 0x00761700 makes or finds
// its place 0 and is handed the name at [0x0091CF90]+0x134 and whether
// [0x009B416C] stands; with [0x00926064] clear and [0x009B416C] standing,
// 0x00735B60 runs as well. Then +0x2C is cleared, +0x30 takes Timer_Read,
// +0x34 and +0x108 are cleared, +0x20 and +0x1C take the clock at 0x009B42A4,
// +0x28 takes that clock read twice more with +0x20 taken out, and +0x19 is
// set. The clock is read four times over and never cached: three of the reads
// stand inside one subtraction.
//
// The number told to [0x009203B0] is how far the clock at 0x009B42A4 has come
// past [0x009B0FC0], read as unsigned -- which is what the 2^32 at 0x00891214
// is for -- scaled by 0.001 and then by 4000, with a half added before it is
// cut down to a whole number.
//
// The third word handed to 0x00761700 is a flag in its low byte alone: the
// original leaves the other three bytes as whatever stood in that slot, and
// 0x00760B20 behind it reads one byte (0x00760B63).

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

// 0x0078B2C0, thiscall with nothing on the stack (bare `ret`).
// 0x00627860, thiscall with one stack word (`ret 0x4`).
using TellFn = void NFS_THISCALL(void* sink, int value);
// 0x00761700, thiscall with four stack words (`ret 0x10`).
using SetUpFn = void NFS_THISCALL(void* self, int place, int second, int flag,
                                  const char* name);
// 0x00735B60, thiscall with nothing on the stack (bare `ret`).
using SettleFn = void NFS_THISCALL(void* self);
// 0x0045CE40 Timer_Read and 0x007A15D0, both cdecl and no arguments.
using StepFn = void();

constexpr auto kClock = [] { return ::nfs::net::SessionRingOwner::GlobalAddress(); };
constexpr auto kSettings = NFS_DATA_LOCATION(bss_0091CF90);

int Clock() {
    return static_cast<int>(::nfs::time::TicksSinceEpoch(
        reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kClock))));
}

void TellElapsed() {
    const int delta = Clock() - static_cast<int>(NFS_OBJ(onlineManagerStorage, .field_1C[1]));
    long double value = static_cast<long double>(delta);
    if (delta < 0) {
        value += Global<const float>(NFS_AT(sharedUnsigned32WrapFloat));
    }
    value = value * Global<const float>(NFS_AT(earlySharedFloat0p001));
    value = value * Global<const float>(NFS_AT(sharedFloat4000));
    value = value + Global<const float>(NFS_AT(sharedGeneralHalf));
    ::nfs::CodeAt<TellFn>(0x00627860u)(sim::SchedulerPublication(),
                                       static_cast<int>(value));
}

}  // namespace

void NFS_THISCALL Advance_7617d0(void* self) {
    auto* const obj = static_cast<::nfs::net::OnlineManager*>(self);
    if (Global<void*>(NFS_AT(networkUseLobbies)) != nullptr && At<int>(self, 0x0) != 1) {
        return;
    }

    const int first = At<int>(self, 0x0);
    if (first != 1) {
        At<int>(self, 0x0) = 1;
        if (first == 5) {
            TellElapsed();
        }
    }

    const bool flag = Global<void*>(NFS_AT(networkServerMode)) != nullptr;
    const char* const name = ::nfs::frontend::SelectedIdentityStorage(
        static_cast<unsigned char*>(Global<void*>(NFS_LOCATION_ADDRESS(kSettings))) + 0x134);
    ::nfs::CodeAt<SetUpFn>(0x00761700u)(self, 0, 0, flag ? 1 : 0, name);

    if (Global<void*>(NFS_AT(bss_00926064)) == nullptr &&
        Global<void*>(NFS_AT(networkServerMode)) != nullptr) {
        ::nfs::CodeAt<SettleFn>(0x00735b60u)(self);
    }

    obj->field_2c = 0u;
    At<int>(self, 0x30) = static_cast<int>(::nfs::time::ReadTicker());
    At<int>(self, 0x34) = 0;
    At<int>(self, 0x20) = Clock();
    int span = Clock();
    span -= At<int>(self, 0x20);
    span -= Clock();
    At<int>(self, 0x28) = span;
    At<int>(self, 0x1c) = Clock();
    obj->field_108 = 0;
    ::nfs::Named<StepFn>(&::nfs::net::Init_7a15d0)();

    const int second = At<int>(self, 0x0);
    obj->field_19 = 1u;
    if (second == 2) {
        return;
    }
    At<int>(self, 0x0) = 2;
    if (second != 5) {
        return;
    }
    TellElapsed();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007617d0, nfs::world::Advance_7617d0);
NFS_DIAGNOSTIC_CODE(0x007617d0, nfs::world::Advance_7617d0);

#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/runtime/flow/manager.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/hook.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/sim/system_publication.h"
#include "core/original.h"
#include "game/net/legacy/onlinemanager.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::race {
void NFS_THISCALL OnlineManager_MapRacers2PlayerIDs(void* self);
}  // namespace nfs::race
namespace nfs::world {
}  // namespace nfs::world



// Two setters of the online stage word at +0x00: every step into or out of
// stage 5 tells the object at [0x009203B0] how far the clock has come, the
// same count race/stagerestart builds.

namespace nfs::net {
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
using Clock7412d0Fn = int NFS_THISCALL(void* source);

// How far the clock at 0x009B42A4 has come past [0x009B0FC0], read as
// unsigned (2^32 at 0x00891214 added when negative), scaled by the floats
// at 0x00890D60 and 0x00893718 and moved by 0x008933D4, all on the wide
// register stack, then cut by _ftol (0x007C4B80): no float rounding between.
int Elapsed_7412d0() {
    const unsigned tick = static_cast<unsigned>(::nfs::CodeAt<Clock7412d0Fn>(0x0078b2c0u)(
        reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress())));
    const int delta = static_cast<int>(tick - NFS_OBJ(onlineManagerStorage, .field_1C[1]));
    long double value = static_cast<long double>(delta);
    if (delta < 0) {
        value += Global<const float>(NFS_AT(sharedUnsigned32WrapFloat));
    }
    value = value * Global<const float>(NFS_AT(earlySharedFloat0p001));
    value = value * Global<const float>(NFS_AT(sharedFloat4000));
    value = value + Global<const float>(NFS_AT(sharedGeneralHalf));
    return static_cast<int>(static_cast<long long>(value));
}

}  // namespace

// 0x00736000 OnlineManager::MapRacers2PlayerIDs, thiscall, bare `ret`.
using Map7412d0Fn = void NFS_THISCALL(void* self);
// 0x00627860, thiscall with one stack word (`ret 0x4`).
using Tell7412d0Fn = unsigned NFS_THISCALL(void* sink, int value);
// 0x006596E0 / 0x00666FE0, thiscall, bare `ret`.
using Reset7412d0Fn = void NFS_THISCALL(void* self);

// 0x007412D0, 136 bytes. With [0x009B4174] set the racers are mapped first
// (0x00736000 on this). A stage other than 3 becomes 3, and when it was 5
// the elapsed count goes to [0x009203B0] (0x00627860). Then the object at
// 0x00925E70 is reset by 0x006596E0 when [0x00925E90] is 3, by 0x00666FE0
// otherwise (both tail jumps). The opening `push ecx` is the _ftol slot.
// Thiscall, bare `ret`; neither caller reads eax.
void NFS_THISCALL Signal_7412d0(void* self) {
    auto* const online_manager = static_cast<::nfs::net::OnlineManager*>(self);
    if (Global<int>(NFS_AT(networkUseLobbies)) != 0) {
        ::nfs::Named<Map7412d0Fn>(&::nfs::race::OnlineManager_MapRacers2PlayerIDs)(self);
    }
    const int old = online_manager->field_0;
    if (old != 3) {
        online_manager->field_0 = 3;
        if (old == 5) {
            const int count = Elapsed_7412d0();
            ::nfs::CodeAt<Tell7412d0Fn>(0x00627860u)(
                sim::SchedulerPublication(), count);
        }
    }
    void* const flow = reinterpret_cast<void*>(NFS_AT(publishedGameFlow));
    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 3) {
        ::nfs::CodeAt<Reset7412d0Fn>(0x006596e0u)(flow);
    } else {
        ::nfs::CodeAt<Reset7412d0Fn>(0x00666fe0u)(flow);
    }
}

// 0x00741230, 97 bytes. A new stage different from +0x00 is stored; when
// either the new or the old one is 5 the elapsed count goes to the object
// at [0x009203B0] through 0x00627860 (tail jump). Thiscall, `ret 0x4`;
// nothing calls it directly.
void NFS_THISCALL Set_741230(void* self, int stage) {
    auto* const obj = static_cast<OnlineManager*>(self);
    const int old = obj->field_0;
    if (stage == old) {
        return;
    }
    obj->field_0 = stage;
    if (stage == 5 || old == 5) {
        const int count = Elapsed_7412d0();
        ::nfs::CodeAt<Tell7412d0Fn>(0x00627860u)(sim::SchedulerPublication(),
                                                 count);
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007412D0, nfs::net::Signal_7412d0);
NFS_DIAGNOSTIC_CODE(0x007412D0, nfs::net::Signal_7412d0);
NFS_BIND_CODE(0x00741230, nfs::net::Set_741230);
NFS_DIAGNOSTIC_CODE(0x00741230, nfs::net::Set_741230);

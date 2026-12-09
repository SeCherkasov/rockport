#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/time/clock.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/frontend/screens/unpause_event.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/frontend/online/onlineracer.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
unsigned NFS_THISCALL Ready_736100(void* self);;
using Ready_736100Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::race

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void* self, const char* name);
}  // namespace nfs::frontend
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}  // namespace nfs::memory
namespace nfs::world {
}  // namespace nfs::world



// CheckDeadline, zWorld.obj.

// zWorld.obj: an online racer's finish deadline.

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}


}  // namespace

// 0x00754FD0, 357 bytes. OnlineRacer's deadline check; the stack word is
// never read. Only with a race status at [0x0091E000]: +0x1260 is cleared
// and +0x1264 set to -1. The racer info (0x005E8B20) is looked up for the
// id answered by slot 4 of the player at [[0x0092D87C]] (or of a null one
// when [0x0092D884] is zero). Unless 0x00736100 on 0x009B0FA0 answers, and
// with a deadline [0x009B10A8] that is neither 0 nor 0x7FFFFFFF, the time
// since [0x009B0FC0] (0x0078B2C0 on 0x009B42A4, taken unsigned) is scaled
// by [0x00890D60] and [0x00893718], offset by [0x008933D4] and truncated
// (_ftol); +0x1264 becomes [0x009B10AC] less the ticks past the deadline
// times [0x00890984]. When that is not above zero, the racer has not
// finished (+0x21) and 0x00734FE0 does not answer, an unpause event is
// posted if the package 0x00897464 is pushed ([0x0091CADC], 0x00516B50) and
// the racer is finished (0x00754CF0 with its +0x10, 0, 0xB). Thiscall,
// `ret 0x4`.
using Deadline754fd0IdFn = unsigned NFS_THISCALL(void* self);
using Deadline754fd0InfoFn = void* NFS_THISCALL(void* self, unsigned id);
using Deadline754fd0TestFn = unsigned NFS_THISCALL (void* self);
using Deadline754fd0BusyFn = bool NFS_THISCALL(void* self);
using Deadline754fd0PushedFn = bool NFS_THISCALL(void* self,
                                                 const char* name);
using Deadline754fd0NewFn = void*(unsigned size);
using Deadline754fd0FinishFn = void NFS_THISCALL(void* self, unsigned racer,
                                                 int a, int reason);

void NFS_THISCALL CheckDeadline_754fd0(void* self, unsigned) {
    if (Global<void*>(::nfs::race::PublishedRaceStatus::Address()) == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_1260 = 0;
    ::nfs::StoreWord<unsigned>(&static_cast<::nfs::frontend::OnlineRacer*>(self)->field_1264, 0u, 0xbf800000u);
    void* player = nullptr;
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0) {
        player = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    }
    player = ::nfs::Opaque(player);
    const unsigned id = Slot<Deadline754fd0IdFn>(player, 0x4)(player);
    unsigned char* const info = static_cast<unsigned char*>(
        ::nfs::CodeAt<Deadline754fd0InfoFn>(0x005e8b20u)(
            Global<void*>(::nfs::race::PublishedRaceStatus::Address()), id));
    if (::nfs::Named<::nfs::race::Ready_736100Fn>(&::nfs::race::Ready_736100)(
            reinterpret_cast<void*>(NFS_AT(onlineManagerStorage))) != 0) {
        return;
    }
    if (NFS_OBJ(onlineManagerStorage, .fixed_80.field_88) == 0 ||
        NFS_OBJ(onlineManagerStorage, .fixed_80.field_88) == 0x7fffffff) {
        return;
    }
    const int elapsed = static_cast<int>(
        static_cast<unsigned>(static_cast<int>(::nfs::time::TicksSinceEpoch(
            reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress())))) -
        NFS_OBJ(onlineManagerStorage, .field_1C[1]));
    long double wide = elapsed;
    if (elapsed < 0) {
        wide += NFS_OBJ(sharedUnsigned32WrapFloat);
    }
    wide = wide * NFS_OBJ(earlySharedFloat0p001) * NFS_OBJ(sharedFloat4000) +
           NFS_OBJ(sharedGeneralHalf);
    const int past =
        static_cast<int>(static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(wide)) -
                         static_cast<unsigned>(NFS_OBJ(onlineManagerStorage, .fixed_80.field_88)));
    const long double remain =
        NFS_OBJ(onlineManagerStorage, .field_80[8].field_0C) -
        static_cast<long double>(past) * NFS_OBJ(sharedQuarterMillisecond);
    static_cast<::nfs::frontend::OnlineRacer*>(self)->field_1264 = static_cast<float>(remain);
    if (!(remain <= NFS_OBJ(sharedFloatZero))) {
        return;
    }
    if (At<unsigned char>(info, 0x21) != 0) {
        return;
    }
    if (::nfs::CodeAt<Deadline754fd0BusyFn>(0x00734fe0u)(self)) {
        return;
    }
    if (::nfs::Named<Deadline754fd0PushedFn>(&::nfs::frontend::NameExists_516b50)(
            NFS_OBJ(publishedFrontendController),
            reinterpret_cast<const char*>(NFS_AT(rdata_00897464)))) {
        void* const event = ::nfs::Named<Deadline754fd0NewFn>(&::nfs::memory::BumpAllocate)(0x8);
        if (event != nullptr) {
            ::nfs::frontend::UnpauseEvent::ConstructEntry(event);
        }
    }
    ::nfs::CodeAt<Deadline754fd0FinishFn>(0x00754cf0u)(
        self, At<unsigned>(info, 0x10), 0, 0xb);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00754fd0, nfs::world::CheckDeadline_754fd0);
NFS_DIAGNOSTIC_CODE(0x00754fd0, nfs::world::CheckDeadline_754fd0);

#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/net/sessions/runtime_storage.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/sim/interface_index_storage.h"
#include "game/sim/system_publication.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/sim/registered_interface.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/frontend/online/onlineracer.h"
#include "game/race/racers/racerslot.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::memory {
void HeapFree(void* block);
}
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}
namespace nfs::net {
void NFS_THISCALL LockedClear_790a60(void* self);
void Shutdown_7a12e0();
}
namespace nfs::sweep13 {
}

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

bool Finished_760cd0(void* entry) {
    const int state = static_cast<::nfs::frontend::OnlineRacer*>(entry)->field_1144;
    return state == 4 || state == 6 || state == 0 || state == 5;
}

// Retire the existing player borrows before releasing the racer allocation.
// The synchronous lookup does not introduce a player callback boundary.
void DetachRacerFromPlayers(void* racer) {
    using FindFn = void* NFS_THISCALL(void* self, unsigned key);
    void** const players = reinterpret_cast<void**>(
        Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, words))));
    const unsigned count = Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, count)));
    for (unsigned index = 0; index < count; ++index) {
        void* const player = players[index];
        void* const face = ::nfs::Named<FindFn>(
            &::nfs::stl::SortedFindValue8)(At<void*>(player, 0x4u),
                                        sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::OnlinePlayer>());
        if (face == nullptr) {
            continue;
        }
        const unsigned table = At<unsigned>(face, 0u);
        unsigned field;
        if (table == NFS_AT(rdata_008B0B10, 0xacu)) {
            field = 0x8u;
        } else if (table == NFS_AT(rdata_008B0C80, 0x54u)) {
            field = 0x14u;
        } else {
            continue;
        }
        if (At<void*>(face, field) == racer) {
            At<void*>(face, field) = nullptr;
        }
    }
}
using HeapFree760cd0Fn = void(void* block);
}  // namespace

// 0x00760CD0: retire only finished slots, keeping the established detach order.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL OnlineManager::PruneFinishedParticipants(void* self) {
    auto* const onlinemanager = static_cast<::nfs::net::OnlineManager*>(self);
    void* const current = onlinemanager->field_4;
    if (current != nullptr && Finished_760cd0(current)) {
        onlinemanager->field_4 = nullptr;
    }
    void** slot = &At<void*>(self, 0x8u);
    for (int count = 4; count != 0; --count, ++slot) {
        void* const entry = *slot;
        if (entry == nullptr || !Finished_760cd0(entry)) {
            continue;
        }
        // Unpublish before releasing child objects: callbacks must not get
        // the racer whose destruction has already started.
        *slot = nullptr;
        --At<unsigned char>(self, 0x18u);
        DetachRacerFromPlayers(entry);
        __asm__ volatile("" ::: "memory");
        ::nfs::frontend::OnlineRacer::Destroy(entry);
        ::nfs::Named<HeapFree760cd0Fn>(&::nfs::memory::HeapFree)(entry);
    }
}

// 0x00761140, 247 bytes. When 0x0078EBA0 answers, 0x007A12E0 runs; the
// singleton of 0x0079F090 is flushed (0x00790A60). The flag +0x19 is
// cleared, and each of the four players +8..+0x14 that has +0x1144 set gets
// it cleared. In state +0 == 2 with [0x009B4174] set and the stack byte
// clear the state becomes 1; otherwise a non-zero state becomes 0, and
// state 5 first hands [0x009203B0] (0x00627860) the rounded milliseconds
// since [0x009B0FC0] of the clock 0x009B42A4 (0x0078B2C0), taken unsigned,
// times [0x00890D60] and [0x00893718] plus [0x008933D4] (_ftol). Either way
// 0x00760CD0 finishes. Thiscall, `ret 0x4`.
using Stop761140TestFn = bool();
using Stop761140PlainFn = void();
using Stop761140SingletonFn = void*();
using Stop761140MethodFn = void NFS_THISCALL(void* self);
using Stop761140ClockFn = int NFS_THISCALL(void* self);
using Stop761140SetFn = void NFS_THISCALL(void* self, int value);

__attribute__((force_align_arg_pointer))
void NFS_THISCALL OnlineManager::StopSession(void* self, unsigned char keep) {
    auto* const obj = static_cast<::nfs::net::OnlineManager*>(self);
    if (::nfs::CodeAt<Stop761140TestFn>(0x0078eba0u)()) {
        ::nfs::Named<Stop761140PlainFn>(&::nfs::net::Shutdown_7a12e0)();
    }
    ::nfs::Named<Stop761140MethodFn>(&::nfs::net::LockedClear_790a60)(
        ::nfs::net::ReportingRuntime::Global());
    obj->field_19 = 0;
    __asm__ volatile("" ::: "memory");
    for (unsigned slot = 0x8; slot != 0x18; slot += 4) {
        void* const player = ::nfs::race::RacerSlotAtByteOffset(self, slot - 8u);
        if (player != nullptr && static_cast<::nfs::frontend::OnlineRacer*>(player)->field_1144 != 0) {
            static_cast<::nfs::frontend::OnlineRacer*>(player)->field_1144 = 0;
            __asm__ volatile("" ::: "memory");
        }
    }
    const int state = obj->field_0;
    if (state == 2 && NFS_OBJ(networkUseLobbies) != 0 && keep == 0) {
        obj->field_0 = 1;
        OnlineManager::PruneFinishedParticipants(self);
        return;
    }
    if (state != 0) {
        obj->field_0 = 0;
        if (state == 5) {
            const int elapsed = static_cast<int>(
                static_cast<unsigned>(::nfs::CodeAt<Stop761140ClockFn>(0x0078b2c0u)(
                    reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress()))) -
                NFS_OBJ(onlineManagerStorage, .field_1C[1]));
            long double wide = static_cast<long double>(elapsed);
            if (elapsed < 0) {
                wide += NFS_OBJ(sharedUnsigned32WrapFloat);
            }
            const int rounded = ::nfs::math::IntegerConversion::ToInt32(
                wide * NFS_OBJ(earlySharedFloat0p001) *
                    NFS_OBJ(sharedFloat4000) +
                NFS_OBJ(sharedGeneralHalf));
            ::nfs::CodeAt<Stop761140SetFn>(0x00627860u)(
                sim::SchedulerPublication(), rounded);
        }
    }
    OnlineManager::PruneFinishedParticipants(self);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00760cd0, nfs::net::OnlineManager::PruneFinishedParticipants);
NFS_DIAGNOSTIC_CODE(0x00760cd0, nfs::net::OnlineManager::PruneFinishedParticipants);
NFS_BIND_CODE(0x00761140, nfs::net::OnlineManager::StopSession);
NFS_DIAGNOSTIC_CODE(0x00761140, nfs::net::OnlineManager::StopSession);

#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/sim/interface_list_storage.h"
#include "game/sim/object_index_storage.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/memory/legacy/memory.h"
#include "game/car/vehicles/vehicle_budget_policy.h"
#include "core/hook.h"
#include "game/car/vehicles/physics_vehicle_registry.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::car {
unsigned SumChainedAmounts_683c80();
unsigned Value_739f60(unsigned char flag);
void Purge_6701a0();
}  // namespace nfs::car

// Admission keeps the established provider packets and explicit cleanup policy.
// No additional unwinding action or change to vehicle-removal policy is introduced.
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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// Native scratch vector layout, with inline storage at +0x10.
struct RemovalCandidates {
    unsigned table;
    unsigned char* begin;
    unsigned capacity;
    unsigned size;
    unsigned char storage[0x1e0];
};

// Native scratch map layout; the first word remains uninitialized.
struct SharedKeyCounts {
    unsigned first;
    unsigned* head;
    unsigned size;
};

static_assert(offsetof(RemovalCandidates, table) == 0x0);
static_assert(offsetof(RemovalCandidates, begin) == 0x4);
static_assert(offsetof(RemovalCandidates, capacity) == 0x8);
static_assert(offsetof(RemovalCandidates, size) == 0xc);
static_assert(offsetof(RemovalCandidates, storage) == 0x10);
static_assert(sizeof(RemovalCandidates) == 0x1f0);
static_assert(offsetof(SharedKeyCounts, head) == 0x4);
static_assert(offsetof(SharedKeyCounts, size) == 0x8);
static_assert(sizeof(SharedKeyCounts) == 0xc);

inline unsigned char* CandidateEnd(unsigned char* begin, unsigned size) {
    return begin + size * 0x18;
}

// What the owner and the listeners are handed: +0xAC of the vehicle.
inline void* VehicleInterface(unsigned vehicle) {
    return reinterpret_cast<void*>(vehicle != 0 ? vehicle + 0xac : 0);
}

inline int CandidateCount(unsigned char* first, unsigned char* last) {
    return static_cast<int>(last - first) / 0x18;
}

}  // namespace

using PurgeFn = void();                                // 0x006701A0
using BudgetFn = unsigned(unsigned char flagged);      // 0x00739F60
using HeldFn = unsigned();                             // 0x00683C80
using ReserveFn = void NFS_THISCALL(void*, unsigned);  // 0x00674060
using GrowFn = unsigned NFS_THISCALL(void*, unsigned); // slot 0xC
using AskFn = unsigned NFS_THISCALL(void*, void*, void*);  // slot 0x8
using TellFn = void NFS_THISCALL(void*, void*);        // slot 0xC
using DeleteFn = void* NFS_THISCALL(void*, unsigned);  // slot 0x0
using SortFn = void(unsigned char*, unsigned char*, int,
                          unsigned);                         // 0x00681020
using CopyUnlessFn = unsigned char*(unsigned char*, unsigned char*,
                                          unsigned char*,
                                          unsigned);         // 0x0066F2B0
using EraseFn = unsigned char* NFS_THISCALL(
    void*, unsigned char*, unsigned char*);                  // 0x006740D0
using IndexFn = int* NFS_THISCALL(void*, const unsigned*);  // 0x684890
using EraseTreeFn = unsigned** NFS_THISCALL(
    void*, unsigned**, unsigned*, unsigned*);                // 0x00683410
using FreeFn = void NFS_THISCALL(void*, void*, unsigned,
                                       const char*);         // 0x005D0370
using DestroyFn = void NFS_THISCALL(void*);            // 0x0067D2E0

namespace {

// The common tail of both answers once the map exists: erase it whole,
// hand its head back to the pool, destroy the vector.
inline void ReleaseScratchStorage(SharedKeyCounts* map, RemovalCandidates* vector) {
    unsigned* result;
    unsigned* const head = map->head;
    ::nfs::CodeAt<EraseTreeFn>(0x00683410u)(
        map, &result, reinterpret_cast<unsigned*>(head[0]), head);
    if (map->head != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, map->head, 0x18, nullptr);
    }
    map->head = nullptr;
    map->size = 0;
    ::nfs::CodeAt<DestroyFn>(0x0067d2e0u)(vector);
}

}  // namespace

struct VehicleBudgetPolicy::Admission {
    void* owner;
    void* list;
    unsigned over;
    unsigned surplus;
    RemovalCandidates candidates;
    SharedKeyCounts sharedKeys;
    unsigned char* cut;
};

void VehicleBudgetPolicy::MeasureDemand(Admission& admission) {
    void* const list = admission.list;
    ::nfs::Named<PurgeFn>(&::nfs::car::Purge_6701a0)();

    const unsigned records = At<unsigned>(list, 0x8);
    unsigned* const listHead = At<unsigned*>(list, 0x4);
    auto* const vehicleHead = &PhysicsVehicleRegistry();

    unsigned char flagged = 0;
    unsigned asked = 0;
    for (unsigned* node = reinterpret_cast<unsigned*>(listHead[0]);
         node != listHead; node = reinterpret_cast<unsigned*>(node[0])) {
        if (((node[4] >> 2) & 1u) != 0) {
            flagged = 1;
        }
        unsigned amount = node[3];
        for (void* link = vehicleHead->next; link != vehicleHead;) {
            auto* const vehicle = PhysicsVehicleFromRegistryLink(link);
            if (At<unsigned>(vehicle, 0x18c) == node[2]) {
                const unsigned kind = At<unsigned>(
                    Global<unsigned char*>(NFS_AT(bss_009B09D8)) + node[2] * 0xd0,
                    0x94);
                if (kind == 1 || kind == 2) {
                    amount = 0;
                }
                break;
            }
            link = vehicle->physicsRegistryLink.next;
        }
        asked += amount;
    }

    const unsigned budget =
        ::nfs::Named<BudgetFn>(&::nfs::car::Value_739f60)(flagged);
    const unsigned held = ::nfs::Named<HeldFn>(&::nfs::car::SumChainedAmounts_683c80)();
    unsigned over = 0;
    unsigned surplus = 0;
    if (held + asked > budget) {
        over = held - budget + asked;
    }
    const unsigned count = records + Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(0u)));
    if (count > 0x14) {
        surplus = count - 0x14;
    }
    admission.over = over;
    admission.surplus = surplus;
}

void VehicleBudgetPolicy::GatherCandidates(Admission& admission) {
    auto& vector = admission.candidates;
    auto* const vehicleHead = &PhysicsVehicleRegistry();
    vector.begin = nullptr;
    vector.capacity = 0;
    vector.size = 0;
    vector.table = NFS_AT(vehicleBudgetCandidateVectorDispatch);
    ::nfs::CodeAt<ReserveFn>(0x00674060u)(&vector, 0x14);

    for (void* link = vehicleHead->next; link != vehicleHead;) {
        auto* const vehicle = PhysicsVehicleFromRegistryLink(link);
        const unsigned key = At<unsigned>(vehicle, 0x18c);
        const unsigned amount = At<unsigned>(vehicle, 0x190);
        const unsigned third = At<unsigned>(vehicle, 0x194);
        if (vector.size >= vector.capacity) {
            const unsigned wanted = Slot<GrowFn>(&vector, 0xc)(
                &vector, vector.size + 1);
            ::nfs::CodeAt<ReserveFn>(0x00674060u)(&vector, wanted);
        }
        unsigned* const entry = reinterpret_cast<unsigned*>(
            vector.begin + vector.size * 0x18);
        if (entry != nullptr) {
            entry[0] = reinterpret_cast<unsigned>(vehicle);
            entry[1] = key;
            entry[2] = amount;
            entry[3] = third;
            entry[4] = 1;
            entry[5] = 0;
        }
        ++vector.size;
        link = vehicle->physicsRegistryLink.next;
    }
}

void VehicleBudgetPolicy::ApplyRemovalVetoes(Admission& admission) {
    auto& vector = admission.candidates;
    void* const owner = admission.owner;
    // The owner's word on each vehicle.
    for (unsigned char* at = vector.begin;
         at != CandidateEnd(vector.begin, vector.size); at += 0x18) {
        unsigned* const entry = reinterpret_cast<unsigned*>(at);
        if (entry[4] != 0) {
            entry[4] = Slot<AskFn>(owner, 0x8)(
                owner, VehicleInterface(entry[0]), owner);
        }
    }

    // Every listener but the owner's own gets a veto.
    for (unsigned char* at = vector.begin;
         at != CandidateEnd(vector.begin, vector.size); at += 0x18) {
        unsigned* const entry = reinterpret_cast<unsigned*>(at);
        if (entry[4] == 0) {
            continue;
        }
        for (void** listener = Global<void**>(NFS_AT(vehicleCacheMembershipRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data)));
             listener != Global<void**>(NFS_AT(vehicleCacheMembershipRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data))) +
                             NFS_OBJ(vehicleCacheMembershipRegistry, .count);
             ++listener) {
            void* const other = *listener;
            if (other != nullptr &&
                At<unsigned>(other, 0x4) == At<unsigned>(owner, 0x4)) {
                continue;
            }
            if (Slot<AskFn>(other, 0x8)(
                    other, VehicleInterface(entry[0]), owner) == 0) {
                entry[4] = 0;
                break;
            }
        }
    }
}

void VehicleBudgetPolicy::ProtectRequestedKeys(Admission& admission) {
    auto& vector = admission.candidates;
    void* const list = admission.list;
    const unsigned over = admission.over;
    ::nfs::CodeAt<SortFn>(0x00681020u)(
        vector.begin, CandidateEnd(vector.begin, vector.size),
        CandidateCount(vector.begin, CandidateEnd(vector.begin, vector.size)),
        CodeAddress(0x00668f30u));

    // Nothing the list itself asks for may go.
    for (unsigned* node = reinterpret_cast<unsigned*>(
             At<unsigned*>(list, 0x4)[0]);
         node != At<unsigned*>(list, 0x4);
         node = reinterpret_cast<unsigned*>(node[0])) {
        for (unsigned char* at = vector.begin;
             at != CandidateEnd(vector.begin, vector.size); at += 0x18) {
            unsigned* const entry = reinterpret_cast<unsigned*>(at);
            if (node[2] == entry[1]) {
                entry[4] = 0;
                break;
            }
        }
    }

    // Over the budget, a key goes whole or not at all: the first entry of
    // each key decides for the rest.
    if (over != 0) {
        unsigned key = 0xffffffffu;
        unsigned keep = 1;
        for (unsigned char* at = vector.begin;
             at != CandidateEnd(vector.begin, vector.size); at += 0x18) {
            unsigned* const entry = reinterpret_cast<unsigned*>(at);
            if (entry[1] != key) {
                keep = entry[4];
                key = entry[1];
            }
            if (keep == 0) {
                entry[4] = 0;
            }
        }
    }

    {
        unsigned char* const end = CandidateEnd(vector.begin, vector.size);
        unsigned char* kept = vector.begin;
        while (kept != end && reinterpret_cast<unsigned*>(kept)[4] != 0) {
            kept += 0x18;
        }
        if (kept != end) {
            kept = ::nfs::CodeAt<CopyUnlessFn>(0x0066f2b0u)(
                kept + 0x18, end, kept, CodeAddress(0x00668f70u));
        }
        ::nfs::CodeAt<EraseFn>(0x006740d0u)(
            &vector, kept, CandidateEnd(vector.begin, vector.size));
    }
}

void VehicleBudgetPolicy::CountSharedKeys(Admission& admission) {
    auto& vector = admission.candidates;
    auto& map = admission.sharedKeys;
    map.head = static_cast<unsigned*>(::nfs::containers::AllocateSentinel_675b80());
    reinterpret_cast<unsigned char*>(map.head)[0x15] = 1;
    map.head[1] = reinterpret_cast<unsigned>(map.head);
    map.head[0] = reinterpret_cast<unsigned>(map.head);
    map.head[2] = reinterpret_cast<unsigned>(map.head);
    map.size = 0;
    for (unsigned char* at = vector.begin;
         at != CandidateEnd(vector.begin, vector.size); at += 0x18) {
        ++*::nfs::CodeAt<IndexFn>(0x00684890u)(
            &map, reinterpret_cast<unsigned*>(at) + 1);
    }
    for (unsigned char* at = vector.begin;
         at != CandidateEnd(vector.begin, vector.size); at += 0x18) {
        unsigned* const entry = reinterpret_cast<unsigned*>(at);
        entry[5] = static_cast<unsigned>(
            *::nfs::CodeAt<IndexFn>(0x00684890u)(&map, entry + 1));
    }
}

bool VehicleBudgetPolicy::SelectRemovals(Admission& admission) {
    auto& vector = admission.candidates;
    const unsigned over = admission.over;
    const unsigned surplus = admission.surplus;
    unsigned taken = 0;
    unsigned char* cut = vector.begin;
    if (over != 0) {
        ::nfs::CodeAt<SortFn>(0x00681020u)(
            vector.begin, CandidateEnd(vector.begin, vector.size),
            CandidateCount(vector.begin,
                         CandidateEnd(vector.begin, vector.size)),
            CodeAddress(0x00668eb0u));
        unsigned char* const end = CandidateEnd(vector.begin, vector.size);
        unsigned freed = 0;
        unsigned pending = 0;
        unsigned key = 0xffffffffu;
        while (cut != end) {
            unsigned* const entry = reinterpret_cast<unsigned*>(cut);
            if (entry[1] != key) {
                freed += pending;
                key = entry[1];
            }
            if (freed >= over) {
                pending = 0;
                break;
            }
            pending = entry[2];
            ++taken;
            cut += 0x18;
        }
        freed += pending;
        if (freed < over) {
            return false;
        }
    }
    if (taken < surplus) {
        unsigned char* const end = CandidateEnd(vector.begin, vector.size);
        ::nfs::CodeAt<SortFn>(0x00681020u)(
            cut, end, CandidateCount(cut, end), CodeAddress(0x00668ef0u));
        unsigned char* const last = CandidateEnd(vector.begin, vector.size);
        while (cut != last && taken < surplus) {
            cut += 0x18;
            ++taken;
        }
        if (taken < surplus) {
            return false;
        }
    }

    admission.cut = cut;
    return true;
}

void VehicleBudgetPolicy::RetireSelectedVehicles(Admission& admission) {
    auto& vector = admission.candidates;
    unsigned char* const cut = admission.cut;
    if (cut != CandidateEnd(vector.begin, vector.size)) {
        ::nfs::CodeAt<EraseFn>(0x006740d0u)(
            &vector, cut, CandidateEnd(vector.begin, vector.size));
    }
    for (unsigned char* at = vector.begin;
         at != CandidateEnd(vector.begin, vector.size); at += 0x18) {
        void* const vehicle = reinterpret_cast<void*>(
            reinterpret_cast<unsigned*>(at)[0]);
        for (void** listener = Global<void**>(NFS_AT(vehicleCacheMembershipRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data)));
             listener != Global<void**>(NFS_AT(vehicleCacheMembershipRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data))) +
                             NFS_OBJ(vehicleCacheMembershipRegistry, .count);
             ++listener) {
            void* const other = *listener;
            Slot<TellFn>(other, 0xc)(
                other, VehicleInterface(reinterpret_cast<unsigned>(vehicle)));
        }
        if (vehicle != nullptr) {
            Slot<DeleteFn>(vehicle, 0x0)(vehicle, 1);
        }
    }
}

void VehicleBudgetPolicy::ReleaseScratch(Admission& admission) {
    ReleaseScratchStorage(&admission.sharedKeys, &admission.candidates);
}

bool VehicleBudgetPolicy::MakeRoom(void* owner, void* list) {
    Admission admission;
    admission.owner = owner;
    admission.list = list;
    MeasureDemand(admission);
    if (admission.over == 0 && admission.surplus == 0) return true;
    if (owner == nullptr) return false;

    GatherCandidates(admission);
    ApplyRemovalVetoes(admission);
    ProtectRequestedKeys(admission);
    if (admission.candidates.size == 0) {
        ::nfs::CodeAt<DestroyFn>(0x0067d2e0u)(&admission.candidates);
        return false;
    }

    CountSharedKeys(admission);
    if (!SelectRemovals(admission)) {
        ReleaseScratch(admission);
        return false;
    }
    RetireSelectedVehicles(admission);
    ReleaseScratch(admission);
    return true;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00687710, nfs::car::VehicleBudgetPolicy::MakeRoom);
NFS_DIAGNOSTIC_CODE(0x00687710, nfs::car::VehicleBudgetPolicy::MakeRoom);

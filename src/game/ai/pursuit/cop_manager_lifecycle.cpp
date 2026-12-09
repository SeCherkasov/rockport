#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/ai/actions/registered_activity_tables.h"
#include "game/ai/pursuit/pursuit_disable_gate.h"
#include "game/ai/original_data/low_rdata.h"
#include "game/audio/original_data/low_rdata.h"
#include "game/race/session/runtime_launch_options.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "game/memory/pools/fast_memory.h"
#include "core/hash.h"
#include "game/array/destroy.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/ai/pursuit/pursuit_support_settings.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/spawn/spawn_candidates.h"
#include "game/sim/activity.h"
#include "game/sim/vehicle_cache_interface.h"
#include "game/sim/object.h"
#include "game/message/queues/actionqueue.h"
#include "game/message/events/hermes_handler.h"
#include "core/original.h"
#include "core/field.h"
#include "core/fill.h"
#include "platform/runtime_cleanup.h"
#include "game/memory/legacy/memory.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/manager_publication.h"
#include "core/hook.h"

namespace nfs::stl { void* NFS_THISCALL SortedInsert8(void*, unsigned, const void*); }
namespace nfs::ai {
namespace {
template<class T> T& At(void* base, unsigned offset) { return *reinterpret_cast<T*>(static_cast<unsigned char*>(base)+offset); }
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
}
using Destroy430af0PlainFn = void NFS_THISCALL(void* self);
using Destroy430af0UnlinkFn = void NFS_THISCALL(void* list, void* item);
namespace {

void FreeFast430af0(void* block, unsigned size) {
    ::nfs::memory::FastMemFree(
        ::nfs::memory::kFastMem, block, size, nullptr);
}

void ClearList430af0(CopRequestRing* list, unsigned clear, unsigned size) {
    ::nfs::CodeAt<Destroy430af0PlainFn>(clear)(list);
    void* const head = list->head;
    if (head != nullptr) {
        FreeFast430af0(head, size);
    }
    list->head = nullptr;
}

}  // namespace



enum class CopManagerCredit : int {
    None = -1,
    Activity = 0,
    Interface48 = 1,
    Listener54 = 2,
    VehicleCacheMembership = 3,
    SpawnRequests = 4,
    BreakerZones = 5,
    CachedVehicles = 6,
    Pursuits = 7,
    Roadblocks = 8,
    RecorderAllocation = 9,
};

struct AICopManager::Lifetime {
    AICopManager* object;
    volatile CopManagerCredit credit;
    void* allocation;
    void* cache = nullptr;
    void* pursuitList = nullptr;
    unsigned (*hash)(const char*) = nullptr;
};

// These are the native constructor's ten unwind actions (0x869140..1ba).
// Their input objects and reverse order are part of the lifetime contract.
void AICopManager::ReleasePart(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const CopManagerCredit stage = lifetime.credit;
    lifetime.credit = static_cast<CopManagerCredit>(static_cast<int>(stage) - 1);
    if (stage == CopManagerCredit::RecorderAllocation) {
        ::nfs::memory::FastMem::ReleaseBlock(lifetime.allocation, 0x28cu);
        return;
    }
    if (stage == CopManagerCredit::CachedVehicles) {
        ::nfs::array::Destroy<nfs::array::Vtables_42c990>(
            reinterpret_cast<unsigned char*>(lifetime.object) + 0xc4u);
        return;
    }
    using Cleanup = void NFS_THISCALL(void*);
    constexpr unsigned entries[] = {0x006f82f0, 0x0040b0c0, 0x00410770,
        0x0042e310, 0x004309d0, 0x00430a20, 0, 0x00430a70, 0x00430ac0};
    constexpr unsigned offsets[] = {0, 0x48, 0x54, 0x5c, 0x68, 0x74, 0xc4, 0x124, 0x130};
    CodeAt<Cleanup>(entries[static_cast<int>(stage)])(
        reinterpret_cast<unsigned char*>(lifetime.object) + offsets[static_cast<int>(stage)]);
}

void AICopManager::UnwindParts(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (static_cast<int>(lifetime.credit) >= 0) {
        platform::RunWithRuntimeCleanup(ReleasePart, UnwindParts, payload);
    }
}

void NFS_THISCALL AICopManager::SetPursuitFlagB4(unsigned* pursuitTable) {
    static_assert(offsetof(AICopManager, field_b4) -
                  offsetof(AICopManager, field_54) == 0x60);
    auto* const manager = reinterpret_cast<volatile AICopManager*>(
        reinterpret_cast<unsigned char*>(pursuitTable) - offsetof(AICopManager, field_54));
    manager->field_b4 = 1;
}

void AICopManager::Destroy() {
    Lifetime lifetime{this, CopManagerCredit::Roadblocks, nullptr};
    platform::RunWithRuntimeCleanup(DestroyParts, UnwindParts, &lifetime);
}

void AICopManager::DestroyParts(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    void* const self = lifetime.object;
    unsigned char* const bytes = static_cast<unsigned char*>(self);
    auto* const cm = static_cast<AICopManager*>(self);
    cm->field_0 = dispatch::CopManagerAndVehicleStorage::At<0xa0u>();
    cm->field_8 = dispatch::CopManagerAndVehicleStorage::At<0x98u>();
    cm->field_2c = reinterpret_cast<void*>(dispatch::CopManagerAndVehicleStorage::At<0x84u>());
    cm->field_38 = dispatch::CopManagerAndVehicleStorage::At<0x68u>();
    cm->field_48 = dispatch::CopManagerAndVehicleStorage::At<0x64u>();
    cm->field_54 = dispatch::CopManagerAndVehicleStorage::At<0x28u>();
    cm->field_5c = dispatch::CopManagerAndVehicleStorage::At<0x18u>();
    for (unsigned handle : cm->subscriptions) {
        void* const handler = reinterpret_cast<void*>(handle);
        if (handler != nullptr) {
            ::nfs::message::Unsubscribe(
                reinterpret_cast<unsigned>(handler));
        }
    }
    reinterpret_cast<::nfs::sim::SimObject*>(self)->RemoveTask(cm->field_80);
    void* const queue = cm->field_13c;
    if (queue != nullptr) {
        reinterpret_cast<::nfs::message::ActionQueue*>(queue)->Destroy();
        FreeFast430af0(queue, 0x28cu);
        cm->field_13c = nullptr;
    }
    void* const owned = cm->field_140;
    if (owned != nullptr) {
        cop::TableOf<cop::OwnedTable>(owned).destroy(owned);
    }
    lifetime.credit = CopManagerCredit::Pursuits;
    ClearList430af0(&cm->roadblocks, CodeAddress(0x0040d3c0u), 0xcu);
    lifetime.credit = CopManagerCredit::CachedVehicles;
    ClearList430af0(&cm->pursuits, CodeAddress(0x0041b0d0u), 0xcu);
    lifetime.credit = CopManagerCredit::BreakerZones;
    ::nfs::CodeAt<Destroy430af0PlainFn>(0x0042c990u)(bytes + 0xc4);
    lifetime.credit = CopManagerCredit::SpawnRequests;
    ClearList430af0(&cm->breakerZones, CodeAddress(0x0040d2a0u), 0x1cu);
    lifetime.credit = CopManagerCredit::VehicleCacheMembership;
    ClearList430af0(&cm->spawnRequests, CodeAddress(0x0040d1e0u), 0x44u);
    lifetime.credit = CopManagerCredit::Listener54;
    unsigned char* const part = bytes + 0x5c;
    cm->field_5c = NFS_AT(registeredAiInterfaceTables, offsetof(::nfs::copy::RegisteredAiInterfaceTables, vehicleCache));
    sim::VehicleCacheInterface::ReleaseMembership(part + 0x8);
    cm->field_5c = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    ::nfs::CodeAt<Destroy430af0UnlinkFn>(0x005d5a50u)(cm->field_60,
                                                      part);
    Global<unsigned>(NFS_AT(bss_0092C67C)) = 0u;
    lifetime.credit = CopManagerCredit::Interface48;
    unsigned char* const second = bytes + 0x54;
    cm->field_54 = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    ::nfs::CodeAt<Destroy430af0UnlinkFn>(0x005d5a50u)(
        cm->field_58, second);
    lifetime.credit = CopManagerCredit::Activity;
    cm->field_48 = NFS_AT(spawnManagerBaseTable);
    lifetime.credit = CopManagerCredit::None;
    reinterpret_cast<::nfs::sim::SimActivity*>(self)->Destroy();
}
namespace {

inline unsigned char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<unsigned char*>(self) + offset;
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// "SoundAI" at 0x00890FC0 and "AICopManager" at 0x00891664.
constexpr auto kSoundAi = NFS_DATA_LOCATION(soundAIFactoryName);
constexpr auto kManagerName = NFS_DATA_LOCATION(copManagerActivityLabel, offsetof(::nfs::copy::CopManagerActivityLabel, name));

// 0x006F94D0, still the game's: `ret 0x4`, the object in ecx.
using BaseCtorFn = void NFS_THISCALL(void*, unsigned);

// 0x005CC240, ours (src/core/hash.cpp): plain cdecl, one string.
using HashFn = unsigned(const char*);

// 0x005D7930, ours (stl/sortedmap.cpp): `ret 0x8`, the map in ecx. The key is
// a code address, which is how this game spells a type identity.
using MapInsertFn = void* NFS_THISCALL(void*, unsigned, const void*);

// 0x0042E340, ours (ai/constructbound.cpp): `ret 0x4`, the object in ecx.
using BoundCtorFn = void* NFS_THISCALL(void*, void*);

// 0x0041B990 and 0x0041B9E0, ours (stl/listnodes.cpp): a ring head out of the
// small-block pool. Both end on a bare `ret` and neither reads ecx, although
// the original hands them the list.
using NewHeadFn = void*();

// 0x0041B0D0 and 0x0041AE90, ours (stl/listclear.cpp, array/wordvector.cpp):
// a bare `ret` with the list in ecx, and `ret 0x4` with the vector in ecx.
using ClearNodesFn = void NFS_THISCALL(void*);
using ReserveFn = void NFS_THISCALL(void*, unsigned);

// 0x0041CBF0 and its three neighbours, ours (message/send.cpp): plain cdecl
// with five words -- three of payload, then the target and the sender.
using PostFn = unsigned(void*, unsigned, unsigned, unsigned, unsigned);

// The factory in the chain at 0x0092C668. The pointer sits at +0x4 of the
// node, the call is cdecl and the argument is the same sixteen-byte structure
// this constructor is handed.


// 0x006FBF80, still the game's: `ret 0x4`, the sink in ecx.
using AttachFn = void NFS_THISCALL(void*, void*);

// 0x006EE9B0, still the game's: `ret 0x10`, the object in ecx. The second
// word is a float pushed as its bits.

// Slot 2 of the vector at +0xC4: the block and its size go back to whoever
// handed them out. Two words and no adjustment behind the call, so the callee
// clears them.
using ReleaseFn = void NFS_THISCALL(void*, void*, unsigned);

// 0x005D29D0, ours (memory/fastmem.cpp): `ret 0x8`, gFastMem in ecx.

// 0x00648DB0, still the game's: `ret 0x10`, the fresh block in ecx.
using RecorderCtorFn = void* NFS_THISCALL(void*, unsigned, unsigned,
                                          const char*, unsigned);

// The four callbacks the messages carry, and the tables the subobjects get.
constexpr unsigned kOnAutoSpawnMode = 0x004062f0u;
constexpr unsigned kOnStopCops = 0x00439e60u;

}  // namespace

AICopManager* AICopManager::Initialize() {
    Lifetime lifetime{this, CopManagerCredit::None, nullptr};
    platform::RunWithRuntimeCleanup(InitializeParts, UnwindParts, &lifetime);
    return this;
}

void AICopManager::InitializeParts(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    InitializeInterfaces(lifetime);
    InitializeVehicleStorage(lifetime);
    AttachSoundController(lifetime);
    SubscribeManagerMessages(lifetime);
    PrepareRuntimeTracking(lifetime);
    ConfigureVehicleLimits(lifetime);
    InitializeRecorder(lifetime);
}

void AICopManager::InitializeInterfaces(Lifetime& lifetime) {
    void* const self = lifetime.object;
    auto* const cm = lifetime.object;
    ::nfs::CodeAt<BaseCtorFn>(0x006f94d0u)(self, 2u);

    // The first table at +0x48 is the base's; the derived one lands on it
    // again at the end of the chain of subobjects.
    ::nfs::StoreWord(self, 0x48u, NFS_AT(spawnManagerBaseTable));
    cm->spawnDistance = cop::SupportSettings().baseSpawnDistance;

    // `fst` and not `fstp`: the value stays on the register stack and the
    // comparison behind it is made at full width. Mask 0x41 with `je` leaves
    // both bits clear only on "above", so a tie and an unordered pair both
    // keep what the cell already holds.
    lifetime.credit = CopManagerCredit::Activity;
    const float reach = cop::SupportSettings().maximumSpawnReach;
    cm->spawnReach = reach;
    const float ceiling = spawn::CandidateCache::ReachCeiling();
    spawn::CandidateCache::ReachCeiling() = (reach > ceiling) ? reach : ceiling;

    // One `rep stos DWORD`, so the word form and not the block form.
    ::nfs::FillWords(spawn::CandidateCache::Slots(), 0xffffffffu, spawn::CandidateCache::capacity);

    lifetime.credit = CopManagerCredit::Interface48;
    unsigned char* const listener = Bytes(self, 0x54u);
    void* const base = (self != nullptr) ? Bytes(self, 0x10u) : nullptr;
    ::nfs::StoreWord(listener, 0x0u, NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback)));
    At<void*>(listener, 0x4u) = base;
    ::nfs::Named<MapInsertFn>(&::nfs::stl::SortedInsert8)(base, CodeAddress(0x00404d80u),
                                            listener);

    unsigned char* const shifted = Bytes(self, 0x5cu);
    NFS_OBJ(copManagerPursuitFace) =
        (shifted != nullptr) ? reinterpret_cast<CopManagerFace54*>(shifted - 8) : nullptr;

    ::nfs::StoreWord(listener, 0x0u, NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kPolicePopulationListenerTableOffset));
    lifetime.credit = CopManagerCredit::Listener54;
    void* const again = (self != nullptr) ? Bytes(self, 0x10u) : nullptr;
    ::nfs::CodeAt<BoundCtorFn>(0x0042e340u)(shifted, again);
    ::nfs::StoreWord(shifted, 0x0u, dispatch::CopManagerAndVehicleStorage::At<0x18u>());

    lifetime.credit = CopManagerCredit::VehicleCacheMembership;
    // The derived tables, written over the base ones the chain left behind.
    ::nfs::StoreWord(self, 0x0u, dispatch::CopManagerAndVehicleStorage::At<0xa0u>());
    ::nfs::StoreWord(self, 0x8u, dispatch::CopManagerAndVehicleStorage::At<0x98u>());
    ::nfs::StoreWord(self, 0x2cu, dispatch::CopManagerAndVehicleStorage::At<0x84u>());
    ::nfs::StoreWord(self, 0x38u, dispatch::CopManagerAndVehicleStorage::At<0x68u>());
    ::nfs::StoreWord(self, 0x48u, dispatch::CopManagerAndVehicleStorage::At<0x64u>());
    ::nfs::StoreWord(listener, 0x0u, dispatch::CopManagerAndVehicleStorage::At<0x28u>());
}

void AICopManager::InitializeVehicleStorage(Lifetime& lifetime) {
    void* const self = lifetime.object;
    auto* const cm = lifetime.object;
    cm->spawnRequests.head = static_cast<cop::Links*>(::nfs::CodeAt<NewHeadFn>(0x0041b990u)());
    cm->spawnRequests.count = 0u;

    lifetime.credit = CopManagerCredit::SpawnRequests;
    cm->breakerZones.head = static_cast<cop::Links*>(::nfs::CodeAt<NewHeadFn>(0x0041b9e0u)());
    cm->breakerZones.count = 0u;

    lifetime.credit = CopManagerCredit::BreakerZones;
    unsigned char* const vector = Bytes(self, 0xc4u);
    lifetime.cache = vector;
    cm->maximumCars = 8;
    cm->maximumHelicopters = 1;
    cm->field_8c = 8;
    cm->field_90 = 2u;
    cm->activeCars = 0u;
    cm->wantedCars = 8;
    cm->activeHelicopters = 0u;
    cm->wantedHelicopters = 1;
    cm->field_a4 = 0u;
    cm->field_a8 = 0u;
    // 60.0f, written as a word by the original and read back as a float
    // elsewhere, so it goes through StoreWord.
    ::nfs::StoreWord(self, 0xacu, 0x42700000u);
    cm->field_b0 = 0u;
    cm->field_b4 = 0u;
    cm->field_b8 = 0u;
    cm->field_bc = nullptr;
    cm->spawnedThisUpdate = 0u;
    cm->cachedVehicles = nullptr;
    cm->field_cc = 0u;
    cm->cachedVehicleCount = 0;
    ::nfs::StoreWord(vector, 0x0u, dispatch::CopManagerAndVehicleStorage::At<>());

    lifetime.credit = CopManagerCredit::CachedVehicles;
    unsigned char* const first = Bytes(self, 0x124u);
    lifetime.pursuitList = first;
    cm->pursuits.head = static_cast<cop::Links*>(::nfs::CodeAt<NewHeadFn>(0x0041ba30u)());
    cm->pursuits.count = 0u;

    lifetime.credit = CopManagerCredit::Pursuits;
    cm->roadblocks.head = static_cast<cop::Links*>(::nfs::CodeAt<NewHeadFn>(0x0041ba80u)());
    cm->roadblocks.count = 0u;

    lifetime.credit = CopManagerCredit::Roadblocks;
    cm->field_140 = nullptr;
}

void AICopManager::AttachSoundController(Lifetime& lifetime) {
    void* const self = lifetime.object;
    auto* const cm = lifetime.object;
    const unsigned wanted = ::nfs::HashString_5cc240(Text(NFS_LOCATION_ADDRESS(kSoundAi)));
    void* made = nullptr;
    for (auto* node = static_cast<cop::Factory*>(NFS_OBJ(bss_0092C668));
         node != nullptr; node = node->next) {
        if (node->key == wanted) {
            made = cop::CreateWithEmptyContext(node->create);
            break;
        }
    }
    cm->field_140 = made;
    if (made != nullptr) {
        void* const sink = At<void*>(self, 0x44u);
        if (sink != nullptr) {
            ::nfs::CodeAt<AttachFn>(0x006fbf80u)(sink, made);
        }
    }
}

void AICopManager::SubscribeManagerMessages(Lifetime& lifetime) {
    void* const self = lifetime.object;
    auto* const cm = lifetime.object;
    // Four posts, and the hash of the name is asked for again at each one --
    // the original makes six calls to 0x005CC240 and so does this.
    HashFn* const hash = &::nfs::HashString_5cc240;
    lifetime.hash = hash;
    cm->subscriptions[1] = ::nfs::CodeAt<PostFn>(0x0041cbf0u)(
        self, CodeAddress(kOnAutoSpawnMode), 0u, hash(Text(NFS_LOCATION_ADDRESS(kManagerName))), 0u);
    cm->subscriptions[2] = ::nfs::CodeAt<PostFn>(0x0041cc80u)(
        self, reinterpret_cast<unsigned>(&AICopManager::SetCopsEnabledMessage), 0u, hash(Text(NFS_LOCATION_ADDRESS(kManagerName))), 0u);
    cm->subscriptions[3] = ::nfs::CodeAt<PostFn>(0x0041cd10u)(
        self, CodeAddress(kOnStopCops), 0u, hash(Text(NFS_LOCATION_ADDRESS(kManagerName))), 0u);
    cm->subscriptions[4] = ::nfs::CodeAt<PostFn>(0x0041cda0u)(
        self, reinterpret_cast<unsigned>(&AICopManager::ForcePursuitMessage), 0u, hash(Text(NFS_LOCATION_ADDRESS(kManagerName))), 0u);
}

void AICopManager::PrepareRuntimeTracking(Lifetime& lifetime) {
    void* const self = lifetime.object;
    auto* const cm = lifetime.object;
    void* const vector = lifetime.cache;
    void* const first = lifetime.pursuitList;
    HashFn* const hash = lifetime.hash;
    if (static_cast<int>(cm->cachedVehicleCount) > 0) {
        cm->cachedVehicleCount = 0;
    }
    void* const block = cm->cachedVehicles;
    if (block != nullptr) {
        const unsigned bytes = cm->field_cc;
        cop::TableOf<cop::CacheTable>(vector).release(vector, block, bytes);
        cm->cachedVehicles = nullptr;
        cm->field_cc = 0u;
        cm->cachedVehicleCount = 0u;
    }
    ::nfs::CodeAt<ClearNodesFn>(0x0041b0d0u)(first);
    ::nfs::CodeAt<ReserveFn>(0x0041ae90u)(vector, 0x14u);

    unsigned tag = hash(Text(NFS_LOCATION_ADDRESS(kManagerName)));
    void* const timer = reinterpret_cast<::nfs::sim::SimObject*>(self)->AddTask(&tag, 0x3f000000u, 0u, 0u);
    cm->updateTask = timer;
}

void AICopManager::ConfigureVehicleLimits(Lifetime& lifetime) {
    auto* const cm = lifetime.object;
    int limit = cm->maximumCars;
    const int ceilingOfLimit = cm->field_8c;
    if (ceilingOfLimit < limit) {
        limit = ceilingOfLimit;
    }
    cm->maximumCars = limit;

    const int askedCars = Global<int>(NFS_AT(bss_00926088));
    const int askedHelis = Global<int>(NFS_AT(bss_0092608C));
    if (askedCars > 0 || askedHelis > 0) {
        int cars = limit;
        if (askedCars < cars) {
            cars = askedCars;
        }
        cm->wantedCars = cars;
        int helis = cm->maximumHelicopters;
        if (askedHelis < helis) {
            helis = askedHelis;
        }
        cm->wantedHelicopters = helis;
    }

    Global<unsigned>(::nfs::ai::PursuitDisabledWordAddress()) =
        (Global<int>(NFS_AT(bss_00926064)) != 0 && ::nfs::race::RuntimeLaunchOptions::Current().disableCops != 0) ? 1u
                                                                        : 0u;
}

void AICopManager::InitializeRecorder(Lifetime& lifetime) {
    void* const self = lifetime.object;
    auto* const cm = lifetime.object;
    void* const fresh = ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0x28cu, nullptr);
    lifetime.allocation = fresh;
    lifetime.credit = CopManagerCredit::RecorderAllocation;
    void* recorder = nullptr;
    if (fresh != nullptr) {
        recorder = ::nfs::message::ActionQueue::Construct(fresh, static_cast<int>(0u), 0x98c7a2f5u, reinterpret_cast<const void*>(Text(NFS_LOCATION_ADDRESS(kManagerName))), 0u);
    }
    cm->field_13c = recorder;
    cm->field_144 = 0u;
    Global<void*>(NFS_AT(data_0090D5F4)) = self;
    lifetime.credit = CopManagerCredit::None;
}

}  // namespace nfs::ai

namespace nfs::ai {
const char* AICopManager::NativeTypeName() {
    return reinterpret_cast<const char*>(NFS_AT(copManagerActivityLabel, offsetof(::nfs::copy::CopManagerActivityLabel, name)));
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00430d10, nfs::ai::AICopManager::NativeTypeName);
NFS_DIAGNOSTIC_CODE(0x00430d10, nfs::ai::AICopManager::NativeTypeName);

NFS_BIND_CODE(0x00406540, nfs::ai::AICopManager::SetPursuitFlagB4);
NFS_DIAGNOSTIC_CODE(0x00406540, nfs::ai::AICopManager::SetPursuitFlagB4);

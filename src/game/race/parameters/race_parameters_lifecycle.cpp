#include "game/race/original_data/objects.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/race/parameters/custom_race.h"

#include "game/attrib/vaults/gameplay_manager.h"
#include "game/memory/allocation/attribute_allocator.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
int NFS_THISCALL Sum_452440(const void*);
unsigned NFS_STDCALL MakeUniqueCollectionKey(unsigned, const char*, bool);
}
namespace nfs::sweep27 {
void* NFS_THISCALL Attrib_FindChunkByCollectionKey(void*, unsigned);
}
namespace nfs::race {

namespace {
constexpr unsigned kGameplayClass = 0x5cea9d46u;
constexpr unsigned kHandleSize = sizeof(attrib::CollectionHandle);

struct HandleConstruction {
    RaceParameters* parameters;
    attrib::CollectionHandle* block;
    attrib::CollectionHandle* bound;
    unsigned key;
    bool armed;
};
void ReleaseFailedHandle(void* payload) {
    auto& state = *static_cast<HandleConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        memory::AttributeAllocation::FreeAccounted(state.block, kHandleSize);
    }
}
void BindInitialHandle(void* payload) {
    auto& state = *static_cast<HandleConstruction*>(payload);
    if (state.block != nullptr) {
        state.bound = state.block->BindByKey(kGameplayClass, state.key, 8);
    }
    //6025f4: construction cleanup ends before any fields are published.
    state.armed = false;
}
void BindLazyHandle(void* payload) {
    auto& state = *static_cast<HandleConstruction*>(payload);
    if (state.block != nullptr) {
        // The allocator may replace the packed record before this key read.
        const unsigned key = state.parameters->record->collectionKey;
        state.bound = state.block->BindByKey(kGameplayClass, key, 8);
    }
    //5e3acb: the lazy path publishes while its allocation cleanup is armed.
    state.parameters->attributes = state.bound;
    state.armed = false;
}
void DestroyParameters(RaceParameters* parameters, attrib::CollectionHandle* handle) {
    parameters->vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, parameters));
    if (handle != nullptr) {
        handle->Release();
        memory::AttributeAllocation::FreeAccounted(handle, kHandleSize);
        parameters->attributes = nullptr;
    }
    parameters->record = nullptr;
}
struct CustomConstruction {
    CustomRace* race;
    const RaceParameters* source;
    bool armed;
};
void ReleaseFailedCustom(void* payload) {
    auto& state = *static_cast<CustomConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        state.race->params.Destroy();
    }
}
void InitializeCustom(void* payload) {
    auto& state = *static_cast<CustomConstruction*>(payload);
    CustomRace* const race = state.race;
    race->params.vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, customRace));
    race->activity = nullptr;
    race->opponentCount = 0;
    race->reversed = 0;
    race->owned = 0;
    race->unk_20 = 0xffffffffu;

    const unsigned key = attrib::MakeUniqueCollectionKey(kGameplayClass,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A3BF4)), true);
    attrib::CollectionHandle* const own = race->params.attributes;
    const unsigned capacity = static_cast<unsigned>(attrib::Sum_452440(own));
    attrib::CollectionHandle::CreateOwnedCollection(own, kGameplayClass, key, capacity);
    const unsigned parent = state.source->attributes->Key();
    attrib::CollectionHandle::SetParentIfWritable(race->params.attributes,
        parent);
    race->opponentCount = attrib::ValueCount<0x5839fa1au>(race->params.attributes);
    state.armed = false;
}
struct CustomDestruction {
    CustomRace* race;
    void* activity;
    attrib::CollectionHandle* handle;
    bool armed;
};
void ReleaseCustomBase(void* payload) {
    auto& state = *static_cast<CustomDestruction*>(payload);
    if (state.armed) {
        state.armed = false;
        state.race->params.Destroy();
    }
}
void DestroyActivity(void* payload) {
    auto& state = *static_cast<CustomDestruction*>(payload);
    if (state.activity != nullptr) {
        using Delete = void NFS_THISCALL(void*, int);
        auto* const table = *static_cast<Delete***>(state.activity);
        table[0](state.activity, 1);
        state.race->activity = nullptr;
    }
    state.handle = state.race->params.attributes;
    state.armed = false;
}
}  // namespace

RaceParameters* RaceParameters::Initialize(unsigned key, PackedRaceRecord* packed) {
    vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, parameters));
    record = nullptr;
    auto* const block = static_cast<attrib::CollectionHandle*>(
        memory::AttributeAllocation::AllocateAccounted(kHandleSize));
    HandleConstruction state{this, block, nullptr, key, true};
    platform::RunWithRuntimeCleanup(BindInitialHandle, ReleaseFailedHandle, &state);
    attributes = state.bound;
    firstPending = nullptr;
    secondPending = nullptr;
    PackRecord(packed);
    attrib::CollectionHandle* const packedHandle = attributes;
    record = packed;
    // GetValuePtr454810 permits a null handle before falling back to defaults.
    void* value = attrib::GetValuePtr(packedHandle, 0x93fd9fdau, 0);
    if (value == nullptr) { value = attrib::DefaultValuePtr(4); }
    const unsigned sourceKey = *static_cast<const unsigned*>(value);
    if (sourceKey != 0) {
        auto* const pending = attrib::GameplayManager::Current()->FindVault(
            reinterpret_cast<const char*>(sourceKey));
        attrib::CollectionHandle* const countHandle = attributes;
        secondPending = pending;
        attrib::ValueCount<0x916e0e78u>(countHandle);
    }
    attrib::CollectionHandle* const handle = attributes;
    attrib::GameplayManager* const manager = attrib::GameplayManager::Current();
    const unsigned collectionKey = handle->Key();
    firstPending = static_cast<attrib::GameplayVault*>(
        sweep27::Attrib_FindChunkByCollectionKey(manager, collectionKey));
    return this;
}

attrib::CollectionHandle* RaceParameters::EnsureAttributes() {
    attrib::CollectionHandle* const existing = attributes;
    if (existing != nullptr) { return existing; }
    auto* const block = static_cast<attrib::CollectionHandle*>(
        memory::AttributeAllocation::AllocateAccounted(kHandleSize));
    HandleConstruction state{this, block, nullptr, 0, true};
    platform::RunWithRuntimeCleanup(BindLazyHandle, ReleaseFailedHandle, &state);
    return state.bound;
}

void RaceParameters::Destroy() {
    attrib::CollectionHandle* const handle = attributes;
    DestroyParameters(this, handle);
}

RaceParameters* RaceParameters::Delete(unsigned flags) {
    Destroy();
    if ((flags & 1u) != 0) { memory::runtime::Release(this); }
    return this;
}

CustomRace* CustomRace::Initialize(const RaceParameters* source) {
    unsigned key;
    if (const PackedRaceRecord* const packed = source->record) {
        key = packed->collectionKey;
    } else {
        source->Refresh();
        key = source->attributes->Key();
    }
    params.Initialize(key, nullptr);
    //6026ff/8761f0: only the completed base participates in this unwind.
    CustomConstruction state{this, source, true};
    platform::RunWithRuntimeCleanup(InitializeCustom, ReleaseFailedCustom, &state);
    return this;
}

void CustomRace::Destroy() {
    params.vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, customRace));
    CustomDestruction state{this, activity, nullptr, true};
    platform::RunWithRuntimeCleanup(DestroyActivity, ReleaseCustomBase, &state);
    // Normal destruction uses the handle captured before native disarm5e3b40.
    DestroyParameters(&params, state.handle);
}

}  // namespace nfs::race

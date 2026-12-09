#include "game/world/original_data/world_object_slots.h"
#include "game/world/effects/car_effect_resources.h"

#include <cstddef>

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/memory/stomper.h"
#include "game/string/string.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {
using PayloadWord = unsigned __attribute__((may_alias));
constexpr unsigned kPositiveZero = 0;
constexpr unsigned kOne = 0x3f800000u;
constexpr unsigned kHalf = 0x3f000000u;

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

struct EffectName {
    const char* name;
    unsigned hash;
};
static_assert(sizeof(EffectName) == 8);
static_assert(offsetof(EffectName, hash) == 4);
constexpr unsigned kEffectNameCount = 29;

// Their literal values and layout are known; the remaining field meanings
// are not. In particular, native never initializes the word at +0x24.
struct EmitterDefaults {
    PayloadWord unk_00[4];
    PayloadWord unk_10[2];
    PayloadWord unk_18[2];
    PayloadWord unk_20;
    PayloadWord unk_24;
    PayloadWord unk_28;
    PayloadWord unk_2c;

    void Reset() volatile {
        unk_00[0] = kPositiveZero;
        unk_00[1] = kPositiveZero;
        unk_00[2] = kPositiveZero;
        unk_00[3] = kOne;
        unk_18[0] = kPositiveZero;
        unk_18[1] = kPositiveZero;
        unk_10[0] = kOne;
        unk_10[1] = kOne;
        unk_28 = kOne;
        unk_2c = kPositiveZero;
        unk_20 = 0x80808080u;
    }
};
static_assert(offsetof(EmitterDefaults, unk_20) == 0x20);
static_assert(offsetof(EmitterDefaults, unk_28) == 0x28);
static_assert(sizeof(EmitterDefaults) == 0x30);

constinit volatile EmitterDefaults emitterDefaults{};

void* volatile& PositionPoolSlot() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(carEffectPositionPoolStorage));
}
}  // namespace

alignas(16) constinit CarEffectEmitterTransform CarEffectResources::emitterTransform{};

void CarEffectEmitterTransform::ResetIdentity() volatile {
    // Literal word stores keep this initialization out of the x87 stack.
    for (unsigned i = 0; i != 16; ++i)
        words[i] = i % 5 == 0 ? kOne : kPositiveZero;
}

void CarEffectResources::Initialize() {
    auto* pool = memory::SlotPoolManager::Current().Create(
        0x14, 500, NFS_AT(rdata_008B48D8), 0);
    // Publish even a null allocation result, before hashing the first name.
    PositionPoolSlot() = pool;
    HashEffectNames();
    ResetEmitterState();
}

void CarEffectResources::HashEffectNames() {
    auto* entries = reinterpret_cast<volatile EffectName*>(NFS_AT(data_009033F0));
    for (unsigned i = 0; i != kEffectNameCount; ++i)
        entries[i].hash = str::Hash(entries[i].name);
}

void CarEffectResources::ResetEmitterState() {
    EmitterMatrix().ResetIdentity();
    emitterDefaults.Reset();
}

void CarEffectResources::InitializeEmitterDescriptors() {
    // The boot callback publishes the remaining rows before they can be used.
    volatile memory::StompEntry* const overrides = memory::carEffectOverrides;
    overrides[0].value = kHalf;
    overrides[1].value = kHalf;
    overrides[2].value = kHalf;
    overrides[1].kind = 3u;
    overrides[1].target.storage = &EmitterMatrix().words[5];
    overrides[2].kind = 3u;
    overrides[2].target.storage = &EmitterMatrix().words[10];
    overrides[3].kind = 6u;
    overrides[3].target.storage = memory::CarEffectTailList();
    overrides[3].value = 0u;
    overrides[4].kind = 7u;
    overrides[4].target.storage = nullptr;
    overrides[4].value = 0u;
}

void* CarEffectResources::Shutdown() {
    // Native releases the currently published pool without clearing the slot.
    return reinterpret_cast<void*>(
        ::nfs::memory::SlotPoolManager::DestroyCurrentNative(PositionPoolSlot()));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00737830, nfs::world::CarEffectResources::Initialize);
NFS_DIAGNOSTIC_CODE(0x00737830, nfs::world::CarEffectResources::Initialize);
NFS_BIND_CODE(0x00737980, nfs::world::CarEffectResources::Shutdown);
NFS_DIAGNOSTIC_CODE(0x00737980, nfs::world::CarEffectResources::Shutdown);
NFS_BIND_CODE(0x00886fc0, nfs::world::CarEffectResources::InitializeEmitterDescriptors);
NFS_DIAGNOSTIC_CODE(0x00886fc0, nfs::world::CarEffectResources::InitializeEmitterDescriptors);

#include "game/render/geometry/render_pools.h"
#include "game/sim/world_update_name.h"
#include "game/ai/navigation/current_gps.h"
#include "game/memory/pools/fast_memory.h"
#include "game/math/vectors/vector_constants.h"
#include "core/hash.h"
#include "game/ai/legacy/gps.h"
#include "game/memory/legacy/memory.h"
#include "game/world/roads/wroadnav.h"

#include "core/original.h"
#include "game/memory/pools/slotpool.h"
#include "game/sim/activity.h"
#include "game/sim/object.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep13 {
void* NFS_THISCALL Constructor_77b9e0(void* self);
void NFS_THISCALL Destructor_76e220(void* self);
}

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
using Plain = void NFS_THISCALL(void*);
using ConstructNavigator = void* NFS_THISCALL(void*);
using Hash = unsigned(const char*);
using InitializeModel = void NFS_THISCALL(void*, unsigned);

volatile Word& WordAt(void* storage, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(
        reinterpret_cast<unsigned>(storage) + offset);
}
void* Part(void* storage, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(storage) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

struct Construction {
    Gps* gps;
    volatile int stage;
};

void ReleaseConstruction(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    // FuncInfo 0x008C9088: 2 -> 1 -> 0 -> -1. Each credit is
    // disarmed before invoking its action, as in the native unwind map.
    if (construction.stage == 2) {
        construction.stage = 1;
        Named<Plain>(&sweep13::Destructor_76e220)(Part(construction.gps, 0x78u));
    }
    if (construction.stage == 1) {
        construction.stage = 0;
        Gps::ClearCurrent();
    }
    if (construction.stage == 0) {
        construction.stage = -1;
        reinterpret_cast<sim::SimActivity*>(construction.gps)->Destroy();
    }
}

void CopyInitialVector(void* destination) {
    // Three interleaved DWORD loads/stores; no x87 conversion or snapshot.
    WordAt(destination, 0u) = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    WordAt(destination, 4u) = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    WordAt(destination, 8u) = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
}

void InitializeStorage(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    Gps* const gps = construction.gps;
    sim::SimActivity::Initialize(gps, 0u);
    construction.stage = 0;

    // Preserve MSVC's null adjustment check on the second base at +0x48.
    const unsigned navigated = reinterpret_cast<unsigned>(gps) + 0x48u;
    PublishedGpsSlot() = navigated != 0u
        ? reinterpret_cast<Gps*>(navigated - 0x48u) : nullptr;
    construction.stage = 1;

    WordAt(gps, 0u) = NFS_AT(rdata_008911CC, 0x38);
    WordAt(gps, 8u) = NFS_AT(rdata_008911CC, 0x30);
    WordAt(gps, 0x2cu) = NFS_AT(rdata_008911CC, 0x1c);
    WordAt(gps, 0x38u) = NFS_AT(rdata_008911CC);
    void* const navigator = Part(gps, 0x78u);
    Named<ConstructNavigator>(&sweep13::Constructor_77b9e0)(navigator);
    construction.stage = 2;

    void* const model =
        reinterpret_cast<memory::SlotPool*>(Global<void*>(::nfs::render::kModelPool.Address()))->Allocate();
    if (model != nullptr) {
        WordAt(model, 8u) = 0u;
        WordAt(model, 0xcu) = 0u;
    }
    WordAt(gps, 0x64u) = reinterpret_cast<unsigned>(model);
    // The model slot is loaded after the hash callback. Even a null slot is
    // passed to the native model boundary; construction does not add a gate.
    const unsigned modelKey = CodeAt<Hash>(0x00460bf0u)(Text(NFS_AT(rdata_008911B4)));
    CodeAt<InitializeModel>(0x00506af0u)(
        reinterpret_cast<void*>(WordAt(gps, 0x64u)), modelKey);

    // The model uses bStringHash (0x460BF0); WorldUpdate uses stringhash32
    // (0x5CC240). Their addresses and ordering are distinct in this owner.
    volatile unsigned name = ::nfs::HashString_5cc240(Text(NFS_AT(worldUpdateName)));
    void* const task = reinterpret_cast<sim::SimObject*>(gps)->AddTask(
        const_cast<const unsigned*>(&name), 0x3f800000u, 0u, 1u);
    WordAt(gps, 0x54u) = reinterpret_cast<unsigned>(task);

    CopyInitialVector(Part(gps, 0x48u));
    CopyInitialVector(Part(gps, 0x58u));
    CopyInitialVector(Part(gps, 0x68u));
    gps->guidanceState = 0u;
    gps->pathPolicyWord = 3u;
    world::WRoadNav::SetPathPolicy(static_cast<world::WRoadNav*>(navigator), 3u);
    gps->pathResetWord = 0u;
    gps->pathFlag = 0u;
    gps->headingWord = 0u;
    gps->phaseWord = 0u;
    gps->progressWord = 0u;
    gps->speedWord = 0x41a00000u;
    gps->rangeWord = 0x43480000u;
    construction.stage = -1;
}

struct SingletonConstruction {
    void* allocation;
    void* result;
    volatile bool armed;
};
void ReleaseSingletonAllocation(void* payload) {
    auto& construction = *static_cast<SingletonConstruction*>(payload);
    if (!construction.armed) return;
    construction.armed = false;
    // FuncInfo 0x008C94A4 owns the original allocated block, not the
    // singleton slot which construction has already published.
    ::nfs::memory::FastMem::ReleaseBlock(construction.allocation, 0x378u);
}
void ConstructSingleton(void* payload) {
    auto& construction = *static_cast<SingletonConstruction*>(payload);
    void* const allocation = ::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0x378u, nullptr);
    construction.allocation = allocation;
    construction.armed = true;
    construction.result = allocation != nullptr ? Gps::Construct(allocation) : nullptr;
    construction.armed = false;
}
}  // namespace

Gps* Gps::Construct(void* storage) {
    Construction construction{static_cast<Gps*>(storage), -1};
    platform::RunWithRuntimeCleanup(InitializeStorage, ReleaseConstruction, &construction);
    return construction.gps;
}

void* Gps::GetGuidanceInterface() {
    void* gps = PublishedGpsSlot();
    if (gps == nullptr) {
        SingletonConstruction construction{nullptr, nullptr, false};
        platform::RunWithRuntimeCleanup(
            ConstructSingleton, ReleaseSingletonAllocation, &construction);
        gps = construction.result;
        if (gps == nullptr) return nullptr;
    }
    return Part(gps, 0x2cu);
}
}  // namespace nfs::ai

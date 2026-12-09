#include "game/car/render/draw_car_factories.h"
#include "game/car/render/draw_car_construction.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
namespace {
template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
template<class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
struct Construction {
    DrawPerformanceCarStorage* owner;
    void* parameters;
    unsigned kind;
    volatile bool baseOwned = false;
};
struct Creation {
    volatile DrawCarWord* parameters;
    unsigned kind;
    void* volatile allocation = nullptr;
    void* volatile result = nullptr;
    volatile bool allocationOwned = false;
};
}  // namespace

void DrawPerformanceCarConstruction::Construct(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const owner = state.owner;
    DrawCarConstruction::Initialize(owner, state.parameters, state.kind);
    void* const body = Held(owner->car.body);
    At<volatile DrawCarWord>(owner, 0) = NFS_AT(rdata_008AD798, 0x284);
    At<volatile DrawCarWord>(owner, 8) = NFS_AT(rdata_008AD798, 0x27c);
    At<volatile DrawCarWord>(owner, 0x4c) = NFS_AT(rdata_008AD798, 0x260);
    At<volatile DrawCarWord>(owner, 0x54) = NFS_AT(rdata_008AD798, 0x1e0);
    At<volatile DrawCarWord>(owner, 0x60) = NFS_AT(rdata_008AD798, 0x1c4);
    void* const firstBindings = Held(At<void* volatile>(body, 4));
    state.baseOwned = true;
    owner->primaryBinding = stl::SortedFindValue8(firstBindings, CodeAddress(0x404010u));
    // The first lookup may change the owner or its binding list.
    void* const nextBody = owner->car.body;
    void* const nextBindings = At<void* volatile>(nextBody, 4);
    owner->secondaryBinding = stl::SortedFindValue8(nextBindings, CodeAddress(0x404020u));
    state.baseOwned = false;
}
void DrawPerformanceCarConstruction::ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (!state.baseOwned) return;
    state.baseOwned = false;
    DrawCarRenderService::Destroy(state.owner);
}
void* NFS_THISCALL DrawPerformanceCarConstruction::Initialize(void* storage,
                                                             void* parameters,
                                                             unsigned kind) {
    Construction state{static_cast<DrawPerformanceCarStorage*>(Held(storage)),
                       Held(parameters), Held(kind)};
    platform::RunWithRuntimeCleanup(Construct, ReleaseBase, &state);
    return state.owner;
}

void DrawCarFactories::AllocateAndConstruct(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    const unsigned size = state.kind == 4 ? sizeof(DrawCarRenderService)
                                          : sizeof(DrawPerformanceCarStorage);
    void* const allocation = memory::FastMemAlloc(memory::kFastMem, size, nullptr);
    // Native factories keep allocation in their private unwind slot, unlike
    // the Race factory's repurposed original parameter word.
    state.allocation = allocation;
    state.allocationOwned = true;
    if (allocation) {
        void* const parameters = reinterpret_cast<void*>(*state.parameters);
        if (state.kind == 4)
            DrawCarConstruction::InitializeTraffic(allocation, parameters);
        else if (state.kind == 6)
            DrawCarConstruction::InitializeKind6(allocation, parameters);
        else
            DrawCarConstruction::InitializeKind3(allocation, parameters);
        state.result = allocation;
    }
    state.allocationOwned = false;
}
void DrawCarFactories::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (!state.allocationOwned) return;
    state.allocationOwned = false;
    memory::FastMem::ReleaseBlock(state.allocation, state.kind == 4
        ? sizeof(DrawCarRenderService) : sizeof(DrawPerformanceCarStorage));
}
void* DrawCarFactories::CreateIncoming(volatile DrawCarWord& parameters, unsigned kind) {
    Creation state{&parameters, kind};
    platform::RunWithRuntimeCleanup(AllocateAndConstruct, ReleaseAllocation, &state);
    return state.result;
}
__attribute__((noipa, used)) static void* CreateArgument(volatile DrawCarWord* parameters,
                                                       unsigned kind) {
    return DrawCarFactories::CreateIncoming(*parameters, kind);
}

#define DRAW_CAR_FACTORY_FRONT(name, kind) \
__attribute__((naked)) void* DrawCarFactories::name(void*) { \
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;" \
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;" \
        "leal 8(%%ebp),%%eax; pushl $" #kind "; pushl %%eax;" \
        "call %P[create]; addl $8,%%esp; leave; .cfi_restore %%ebp;" \
        ".cfi_def_cfa %%esp,4; ret" \
        : : [create] "i"(&CreateArgument) : "memory"); \
}
DRAW_CAR_FACTORY_FRONT(CreateTraffic, 4)
DRAW_CAR_FACTORY_FRONT(CreateKind6, 6)
DRAW_CAR_FACTORY_FRONT(CreateKind3, 3)
#undef DRAW_CAR_FACTORY_FRONT
}  // namespace nfs::car

NFS_BIND_CODE(0x006bbf30, nfs::car::DrawPerformanceCarConstruction::Initialize);
NFS_DIAGNOSTIC_CODE(0x006bbf30, nfs::car::DrawPerformanceCarConstruction::Initialize);
NFS_BIND_CODE(0x006bc2d0, nfs::car::DrawCarFactories::CreateTraffic);
NFS_DIAGNOSTIC_CODE(0x006bc2d0, nfs::car::DrawCarFactories::CreateTraffic);
NFS_BIND_CODE(0x006bc360, nfs::car::DrawCarFactories::CreateKind6);
NFS_DIAGNOSTIC_CODE(0x006bc360, nfs::car::DrawCarFactories::CreateKind6);
NFS_BIND_CODE(0x006bc3f0, nfs::car::DrawCarFactories::CreateKind3);
NFS_DIAGNOSTIC_CODE(0x006bc3f0, nfs::car::DrawCarFactories::CreateKind3);

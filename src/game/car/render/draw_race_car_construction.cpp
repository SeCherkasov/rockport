#include "game/car/render/draw_car_factories.h"
#include "game/car/render/draw_race_car_construction.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
template<class T> T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
struct Construction {
    DrawRaceCarStorage* owner;
    void* parameters;
    unsigned kind;
    volatile bool baseOwned = false;
};
struct Creation {
    volatile DrawCarWord* incoming;
    void* parameters;
    unsigned kind = 0;
    void* result = nullptr;
    volatile bool allocationOwned = false;
};

unsigned SelectKind(void* parameters, bool& found) {
    // The original null-owner branch still reads address 4. Preserve the
    // literal borrowed-list boundary without forming a null C++ reference.
    const unsigned owner = At<volatile Word>(parameters, 4);
    const unsigned listOwner = owner ? owner + 0x2c : 0;
    void* const list = *reinterpret_cast<void* volatile*>(listOwner + 4);
    void* const motion = stl::SortedFindValue8(list, CodeAddress(0x4040e0u));
    found = motion != nullptr;
    if (!found) return 0;
    using Mode = int NFS_THISCALL(void*);
    auto* const query = At<Mode*>(*static_cast<void**>(motion), 0x58);
    const int mode = query(motion);
    return mode == 0 ? 0u : mode == 6 ? 1u : 2u;
}
}  // namespace

void DrawRaceCarConstruction::Construct(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const owner = state.owner;
    DrawPerformanceCarConstruction::Initialize(owner, state.parameters,
        state.kind);
    void* const body = Held(owner->car.body);
    At<volatile Word>(owner, 0) = NFS_AT(rdata_008AD798, 0x554);
    At<volatile Word>(owner, 8) = NFS_AT(rdata_008AD798, 0x54c);
    At<volatile Word>(owner, 0x4c) = NFS_AT(rdata_008AD798, 0x530);
    At<volatile Word>(owner, 0x54) = NFS_AT(rdata_008AD798, 0x4b0);
    At<volatile Word>(owner, 0x60) = NFS_AT(rdata_008AD798, 0x494);
    void* const bindings = Held(At<void* volatile>(body, 4));
    state.baseOwned = true;
    owner->raceSource = stl::SortedFindValue8(bindings, CodeAddress(0x604250u));
    state.baseOwned = false;
}
void DrawRaceCarConstruction::ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (!state.baseOwned) return;
    state.baseOwned = false;
    // Native 87E1C0 calls the 6BBC60 tail relay to this same destructor.
    DrawCarRenderService::Destroy(state.owner);
}
void* NFS_THISCALL DrawRaceCarConstruction::Initialize(void* storage,
                                                     void* parameters, unsigned kind) {
    Construction state{static_cast<DrawRaceCarStorage*>(Held(storage)),
                       Held(parameters), Held(kind)};
    platform::RunWithRuntimeCleanup(Construct, ReleaseBase, &state);
    return state.owner;
}
void DrawRaceCarConstruction::AllocateAndConstruct(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    bool found;
    state.kind = SelectKind(state.parameters, found);
    if (!found) return;
    void* const allocation = memory::FastMemAlloc(memory::kFastMem,
                                                  sizeof(DrawRaceCarStorage), nullptr);
    // This native formal becomes the allocation scratch cell. The unwind
    // action rereads that original cell, while parameters remain held apart.
    *state.incoming = reinterpret_cast<unsigned>(allocation);
    state.allocationOwned = true;
    if (allocation)
        state.result = Initialize(allocation, state.parameters, state.kind);
    state.allocationOwned = false;
}
void DrawRaceCarConstruction::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (!state.allocationOwned) return;
    state.allocationOwned = false;
    memory::FastMem::ReleaseBlock(reinterpret_cast<void*>(*state.incoming),
                     sizeof(DrawRaceCarStorage));
}
void* DrawRaceCarConstruction::CreateIncoming(volatile DrawCarWord& incoming) {
    Creation state{&incoming, Held(reinterpret_cast<void*>(incoming))};
    platform::RunWithRuntimeCleanup(AllocateAndConstruct, ReleaseAllocation, &state);
    return state.result;
}
__attribute__((noipa, used)) static void* CreateArgument(volatile DrawCarWord* incoming) {
    return DrawRaceCarConstruction::CreateIncoming(*incoming);
}
__attribute__((naked)) void* DrawRaceCarConstruction::Create(void*) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; call %P[create]; addl $4,%%esp;"
        "leave; .cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret"
        : : [create] "i"(&CreateArgument) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006bc1c0, nfs::car::DrawRaceCarConstruction::Initialize);
NFS_DIAGNOSTIC_CODE(0x006bc1c0, nfs::car::DrawRaceCarConstruction::Initialize);
NFS_BIND_CODE(0x006bc480, nfs::car::DrawRaceCarConstruction::Create);
NFS_DIAGNOSTIC_CODE(0x006bc480, nfs::car::DrawRaceCarConstruction::Create);

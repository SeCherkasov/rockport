#include "game/init/region_unload_transition.h"
#include "game/init/loader_storage.h"
#include "game/init/track_loader.h"

#include "core/hook.h"
#include "game/init/region_load_start.h"
#include "game/memory/allocation/heap.h"
#include "game/runtime/flow/flow_memory_snapshot.h"
#include "game/runtime/flow/manager.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL RegionLoader_Unload(void* self);
}
namespace nfs::attrib {
void NFS_THISCALL GameFlowManager_LoadFrontend(game::GameFlowManager* self);
}

namespace nfs::init {
__attribute__((noipa, optimize("no-optimize-sibling-calls")))
void RegionUnloadTransition::UnloadActiveWorld() {
    TrackLoader::Unload();
    frontend::RegionLoader_Unload(&CurrentRegionLoader());
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned RegionUnloadTransition::SnapshotMemoryAndReadScope() {
    const volatile unsigned anchor = 0;
    auto* const snapshot = &game::FlowMemorySnapshot::Current();
    unsigned rawScope;
    // Two zero words accumulate across three providers. The second PUSH
    // precedes serial publication; scope AL is read before ADD8. Its high
    // three result bytes remain those returned by LargestFreeBlock.
    asm volatile(
        "lea %[anchor], %%eax\n\tpush $0\n\tcall %P[free]\n\t"
        "mov %%eax, (%%esi)\n\tcall %P[number]\n\tpush $0\n\t"
        "mov %%eax, 8(%%esi)\n\tcall %P[largest]\n\t"
        "mov %%eax, 4(%%esi)\n\tmovb %c[scope], %%al\n\tadd $8, %%esp"
        : "=&a"(rawScope)
        : "S"(snapshot), [anchor] "m"(anchor),
          [scope] "i"(NFS_AT(publishedGameFlow, 0x14)),
          [free] "i"(&memory::HeapTotalFree),
          [number] "i"(&memory::HeapAllocationCount),
          [largest] "i"(&memory::HeapLargestFreeBlock)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return rawScope;
}

__attribute__((noipa))
unsigned RegionUnloadTransition::SnapshotAndArmRegion() {
    const unsigned rawScope = SnapshotMemoryAndReadScope();
    auto& flow = *reinterpret_cast<volatile game::GameFlowManager*>(NFS_AT(publishedGameFlow));
    if (static_cast<unsigned char>(rawScope) != 0) {
        flow.asynchronous = 0;
    }
    flow.pendingStep = reinterpret_cast<game::GameFlowManager::StepCallback>(
        &RegionLoadStart::GlobalCallback);
    flow.stepName = reinterpret_cast<const char*>(NFS_AT(rdata_008A922C));
    flow.stepArgument = nullptr;
    return rawScope;
}

// Preserve the original selector's address through both teardown calls.
// The frontend arm is a tail dispatch using the original caller packet.
__attribute__((naked, noipa))
unsigned RegionUnloadTransition::Select(unsigned) {
    asm volatile(
        "call %P[unload]\n\tmov 4(%%esp), %%eax\n\ttest %%eax, %%eax\n\t"
        "jz 1f\n\tdec %%eax\n\tjnz 2f\n\tjmp %P[region]\n\t"
        "1: mov %[manager], %%ecx\n\tjmp %P[frontend]\n\t2: ret"
        : : [unload] "i"(&RegionUnloadTransition::UnloadActiveWorld),
          [region] "i"(&RegionUnloadTransition::SnapshotAndArmRegion),
          [manager] "i"(NFS_AT(publishedGameFlow)),
          [frontend] "i"(&attrib::GameFlowManager_LoadFrontend));
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL RegionUnloadTransition::ToRegion(void*) {
    asm volatile("call %P[unload]\n\tjmp %P[region]"
        : : [unload] "i"(&RegionUnloadTransition::UnloadActiveWorld),
          [region] "i"(&RegionUnloadTransition::SnapshotAndArmRegion));
}
}  // namespace nfs::init

NFS_BIND_CODE(0x00667250, nfs::init::RegionUnloadTransition::Select);
NFS_DIAGNOSTIC_CODE(0x00667250, nfs::init::RegionUnloadTransition::Select);
NFS_BIND_CODE(0x006672d0, nfs::init::RegionUnloadTransition::ToRegion);
NFS_DIAGNOSTIC_CODE(0x006672d0, nfs::init::RegionUnloadTransition::ToRegion);

#include "game/memory/legacy/memory.h"
#include "core/hook.h"
#include "game/ai/pursuit/aivehiclepursuit.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
}

// 432240 publishes the inherited and pursuit interface tables before unlink.
void AIVehiclePursuit::PublishDestructionTables(unsigned char* part) {
    At<unsigned>(this, 0) = NFS_AT(rdata_00891990, 0x530);
    At<unsigned>(this, 8) = NFS_AT(rdata_00891990, 0x528);
    At<unsigned>(this, 0x4c) = NFS_AT(rdata_00891990, 0x450);
    At<unsigned>(this, 0x54) = NFS_AT(rdata_00891990, 0x448);
    At<unsigned>(part, 0) = NFS_AT(rdata_00891990, 0x3b8);
}

struct AIVehiclePursuit::Destruction {
    AIVehiclePursuit* self;
    volatile bool basePending;
};
void AIVehiclePursuit::RunDestruction(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    auto* const part = reinterpret_cast<unsigned char*>(state.self) + 0x758;
    state.self->PublishDestructionTables(part);
    void* const registry = At<void*>(part, 4);
    state.basePending = true;
    asm volatile("" ::: "memory");
    At<unsigned>(part, 0) = NFS_AT(sharedUnitAndBaseInterface, 4);
    stl::SortedRemoveValue8(registry, part);
    state.basePending = false;
    asm volatile("" ::: "memory");
    state.self->base.Destroy();
}
void AIVehiclePursuit::UnwindDestruction(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    if (state.basePending) {
        state.basePending = false;
        state.self->base.Destroy();
    }
}
__attribute__((force_align_arg_pointer))
void NFS_THISCALL AIVehiclePursuit::Destroy(AIVehiclePursuit* self) {
    Destruction state{self, false};
    platform::RunWithRuntimeCleanup(RunDestruction, UnwindDestruction, &state);
}

AIVehiclePursuit* AIVehiclePursuit::DeleteIncoming(AIVehiclePursuit* self,
                                                const volatile unsigned* flags) {
    Destroy(self);
    if ((*reinterpret_cast<const volatile unsigned char*>(flags) & 1u) != 0 && self != nullptr)
        memory::FastMemFree(memory::kFastMem, self, 0x7a4, nullptr);
    return self;
}
AIVehiclePursuit* NFS_THISCALL AIVehiclePursuit::Delete(AIVehiclePursuit*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "leal 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: [body] "i"(&AIVehiclePursuit::DeleteIncoming) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00432240, nfs::ai::AIVehiclePursuit::Destroy);
NFS_DIAGNOSTIC_CODE(0x00432240, nfs::ai::AIVehiclePursuit::Destroy);
NFS_BIND_CODE(0x004336b0, nfs::ai::AIVehiclePursuit::Delete);
NFS_DIAGNOSTIC_CODE(0x004336b0, nfs::ai::AIVehiclePursuit::Delete);

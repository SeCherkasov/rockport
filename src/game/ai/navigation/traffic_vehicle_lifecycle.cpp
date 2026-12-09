#include "game/ai/navigation/aivehicletraffic.h"
#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
}
struct AIVehicleTraffic::Destruction {
    AIVehicleTraffic* self;
    volatile bool basePending;
    void* result;
};
void AIVehicleTraffic::UnwindDestruction(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    if (state.basePending) {
        state.basePending = false;
        state.self->base.Destroy();
    }
}
void AIVehicleTraffic::RunDestruction(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    auto& self = *state.self;
    auto* const words = reinterpret_cast<volatile Word*>(&self);
    words[0] = NFS_AT(rdata_00891990, 0x368);
    words[2] = NFS_AT(rdata_00891990, 0x360);
    words[0x4c / 4] = NFS_AT(rdata_00891990, 0x288);
    words[0x54 / 4] = NFS_AT(rdata_00891990, 0x280);
    words[0x73c / 4] = NFS_AT(rdata_00891990, 0x278);
    void* const registry = *static_cast<void* const volatile*>(&self.field_740);
    state.basePending = true;
    asm volatile("" ::: "memory");
    words[0x73c / 4] = NFS_AT(sharedUnitAndBaseInterface, 4);
    stl::SortedRemoveValue8(registry, &self.field_73c);
    state.basePending = false;
    asm volatile("" ::: "memory");
    state.result = self.base.Destroy();
}
void* AIVehicleTraffic::Destroy() {
    Destruction state{this, false, nullptr};
    platform::RunWithRuntimeCleanup(RunDestruction, UnwindDestruction, &state);
    return state.result;
}
void* NFS_THISCALL AIVehicleTraffic::DestroyEntry(AIVehicleTraffic* self) { return self->Destroy(); }
AIVehicleTraffic* AIVehicleTraffic::DeleteIncoming(AIVehicleTraffic* self,
                                                  const volatile unsigned* flags) {
    self->Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(flags) & 1u) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0x744, nullptr);
    }
    return self;
}
AIVehicleTraffic* NFS_THISCALL AIVehicleTraffic::Delete(AIVehicleTraffic*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "leal 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: [body] "i"(&AIVehicleTraffic::DeleteIncoming) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00432180, nfs::ai::AIVehicleTraffic::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x00432180, nfs::ai::AIVehicleTraffic::DestroyEntry);
NFS_BIND_CODE(0x00433680, nfs::ai::AIVehicleTraffic::Delete);
NFS_DIAGNOSTIC_CODE(0x00433680, nfs::ai::AIVehicleTraffic::Delete);

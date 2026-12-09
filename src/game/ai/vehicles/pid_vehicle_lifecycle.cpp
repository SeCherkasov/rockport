#include "game/ai/vehicles/aivehiclepid.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
void Credit(volatile int& credit, int next) {
    credit = next;
    asm volatile("" : : : "memory");
}
struct ControllerLifetimeTable {
    void NFS_THISCALL (*volatile destroy)(void*, unsigned);
};
void DeleteController(void* controller) {
    if (controller == nullptr) return;
    const auto* table = *static_cast<const ControllerLifetimeTable* const volatile*>(controller);
    asm volatile("" : "+r"(table) : : "memory");
    table->destroy(controller, 1u);
}
}  // namespace

struct AIVehiclePid::Destruction {
    AIVehiclePid* vehicle;
    volatile int credit;
};

void AIVehiclePid::InstallDestructionTables() {
    // These are the inherited interface tables, not the construction reset.
    static_cast<volatile unsigned&>(base.field_0) = NFS_AT(rdata_00891990, 0x228);
    static_cast<volatile unsigned&>(base.field_8) = NFS_AT(rdata_00891990, 0x220);
    *reinterpret_cast<volatile Word*>(base.pad_4c) = NFS_AT(rdata_00891990, 0x148);
    static_cast<volatile unsigned&>(base.field_54) = NFS_AT(rdata_00891990, 0x140);
}

void AIVehiclePid::ReleaseErrorHistory(PidError* history) {
    if (history == nullptr) return;
    // The same held block is freed even if destruction changes its owner slot.
    history->Destroy();
    memory::FastMemFree(memory::kFastMem, history, 0x84u, nullptr);
}

void AIVehiclePid::ReleaseControllers() {
    DeleteController(steeringController);
    // Read the second slot only after the first virtual destructor returns.
    DeleteController(longitudinalController);
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehiclePid::RunDestruction(void* payload) {
    auto& operation = *static_cast<Destruction*>(payload);
    auto& self = *operation.vehicle;
    self.InstallDestructionTables();
    PidError* first = self.headingError;
    asm volatile("" : "+r"(first) : : "memory");
    // 432099 captures the first history before state0 is armed at4320A1.
    Credit(operation.credit, 0);
    ReleaseErrorHistory(first);
    ReleaseErrorHistory(self.courseError);
    ReleaseErrorHistory(self.pedalError);
    self.ReleaseControllers();
    Credit(operation.credit, -1);
    self.base.Destroy();
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehiclePid::UnwindDestruction(void* payload) {
    auto& operation = *static_cast<Destruction*>(payload);
    if (operation.credit == 0) {
        // Own868590 action destroys only the base, not the remaining children.
        Credit(operation.credit, -1);
        operation.vehicle->base.Destroy();
    }
}

void AIVehiclePid::Destroy() {
    Destruction operation{this, -1};
    platform::RunWithRuntimeCleanup(RunDestruction, UnwindDestruction, &operation);
}

__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL AIVehiclePid::DestroyEntry(AIVehiclePid* self) {
    self->Destroy();
}

AIVehiclePid* NFS_THISCALL AIVehiclePid::Delete(AIVehiclePid* self, unsigned flags) {
    self->Destroy();
    if ((flags & 1u) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0x758, nullptr);
    }
    return self;
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00432060, nfs::ai::AIVehiclePid::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x00432060, nfs::ai::AIVehiclePid::DestroyEntry);

NFS_BIND_CODE(0x00433540, nfs::ai::AIVehiclePid::Delete);
NFS_DIAGNOSTIC_CODE(0x00433540, nfs::ai::AIVehiclePid::Delete);

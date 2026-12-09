#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/avoidance/avoidable.h"
#include "game/world/roads/wroadnav.h"
#include "game/attrib/legacy/behavior.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/allocation/attribute_allocator.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/object.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
template<class T> volatile T& Live(T& cell) {
    return reinterpret_cast<volatile T&>(cell);
}
void Credit(volatile int& credit, int value) {
    credit = value;
    asm volatile("" ::: "memory");
}
void DeleteOwned(void* object) {
    if (object == nullptr) return;
    using Delete = void NFS_THISCALL(void*, unsigned);
    auto* const table = *static_cast<Delete* const* const volatile*>(object);
    table[0](object, 1u);
}
}

struct AIVehicle::Destruction {
    AIVehicle* self;
    volatile int credit;
    void* result;
};

void AIVehicle::ReleaseDestructionPart(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    auto* const self = state.self;
    auto* const bytes = reinterpret_cast<unsigned char*>(self);
    switch (state.credit) {
    case 4:
        Credit(state.credit, 3);
        reinterpret_cast<world::WRoadNav*>(bytes + 0x428)->Destroy();
        break;
    case 3:
        Credit(state.credit, 2);
        reinterpret_cast<world::WRoadNav*>(bytes + 0x140)->Destroy();
        break;
    case 2:
        Credit(state.credit, 1);
        reinterpret_cast<Avoidable*>(bytes + 0x54)->Destroy();
        break;
    case 1: {
        *reinterpret_cast<volatile Word*>(bytes + 0x4c) = NFS_AT(sharedUnitAndBaseInterface, 4);
        void* const registry = Live(self->field_50);
        Credit(state.credit, 0);
        stl::SortedRemoveValue8(registry, bytes + 0x4c);
        break;
    }
    case 0:
        Credit(state.credit, -1);
        state.result = attrib::Behavior::ReleaseBaseEntry(self);
        break;
    }
}

void AIVehicle::UnwindDestruction(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    while (state.credit >= 0)
        platform::RunWithRuntimeCleanup(ReleaseDestructionPart, UnwindDestruction, payload);
}

void AIVehicle::RunDestruction(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    auto& self = *state.self;
    Live(self.field_0) = NFS_AT(rdata_00891990, 0xf0);
    Live(self.field_8) = NFS_AT(rdata_00891990, 0xe8);
    *reinterpret_cast<volatile Word*>(self.pad_4c) = NFS_AT(rdata_00891990, 0x10);
    Live(self.field_54) = NFS_AT(rdata_00891990, 8);
    void* const first = Live(self.field_70);
    Credit(state.credit, 4);
    DeleteOwned(first);
    DeleteOwned(Live(self.field_a0));
    DeleteOwned(Live(self.field_e4));
    DeleteOwned(self.pendingGoalAction);
    void* const task = reinterpret_cast<void*>(Live(self.taskEventId));
    if (task != nullptr) reinterpret_cast<sim::SimObject*>(&self)->RemoveTask(task);
    void* const handle = Live(self.field_e8);
    if (handle != nullptr) {
        attrib::HandleRelease(static_cast<attrib::CollectionHandle*>(handle));
        memory::AttributeAllocation::AdjustAccountedBytes(0x14u, 0);
        using GiveBack = void NFS_THISCALL(void*, void*, unsigned, unsigned);
        void* const allocator = static_cast<memory::Allocator* volatile&>(memory::CurrentAttributeAllocatorSlot());
        auto* const table = *static_cast<GiveBack* const* const volatile*>(allocator);
        table[1](allocator, handle, 0x14u, 0u);
    }
    while (state.credit >= 0) ReleaseDestructionPart(payload);
}

void* AIVehicle::Destroy() {
    Destruction state{this, -1, nullptr};
    platform::RunWithRuntimeCleanup(RunDestruction, UnwindDestruction, &state);
    return state.result;
}
void* NFS_THISCALL AIVehicle::DestroyEntry(AIVehicle* self) { return self->Destroy(); }

AIVehicle* AIVehicle::DeleteIncoming(AIVehicle* self, const volatile unsigned* flags) {
    self->Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(flags) & 1u) != 0 && self != nullptr)
        memory::FastMemFree(memory::kFastMem, self, 0x73cu, nullptr);
    return self;
}
AIVehicle* NFS_THISCALL AIVehicle::Delete(AIVehicle*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "leal 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: [body] "i"(&AIVehicle::DeleteIncoming) : "memory");
}

template <unsigned Offset>
AIVehicle* NFS_THISCALL AIVehicle::DeleteFromQueryInterface(void*, unsigned) {
    // The owner reads the original flags cell after destruction.
    asm volatile("subl %[offset], %%ecx\n\tjmp %P[destroy]"
                 :: [offset] "i"(Offset), [destroy] "i"(&AIVehicle::Delete));
}
}

NFS_BIND_CODE(0x00431ae0, nfs::ai::AIVehicle::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x00431ae0, nfs::ai::AIVehicle::DestroyEntry);
NFS_BIND_CODE(0x004331c0, nfs::ai::AIVehicle::Delete);
NFS_DIAGNOSTIC_CODE(0x004331c0, nfs::ai::AIVehicle::Delete);
NFS_BIND_CODE(0x0043ce70, nfs::ai::AIVehicle::Delete);
NFS_BIND_CODE(0x0043ce30, nfs::ai::AIVehicle::DeleteFromQueryInterface<0x08>);
NFS_DIAGNOSTIC_CODE(0x0043ce30, nfs::ai::AIVehicle::DeleteFromQueryInterface<0x08>);
NFS_BIND_CODE(0x0043ce40, nfs::ai::AIVehicle::DeleteFromQueryInterface<0x4c>);
NFS_DIAGNOSTIC_CODE(0x0043ce40, nfs::ai::AIVehicle::DeleteFromQueryInterface<0x4c>);
NFS_BIND_CODE(0x0043ce50, nfs::ai::AIVehicle::DeleteFromQueryInterface<0x54>);
NFS_DIAGNOSTIC_CODE(0x0043ce50, nfs::ai::AIVehicle::DeleteFromQueryInterface<0x54>);

namespace nfs::ai {

struct AIVehicleEmpty;

__attribute__((naked, noipa)) void NFS_THISCALL
OnEmptyVehicleDebugDraw(AIVehicleEmpty*) { asm volatile("ret"); }
}  // namespace nfs::ai

NFS_BIND_CODE(0x0043ce20, nfs::ai::OnEmptyVehicleDebugDraw);
NFS_DIAGNOSTIC_CODE(0x0043ce20, nfs::ai::OnEmptyVehicleDebugDraw);

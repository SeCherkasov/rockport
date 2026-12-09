#include "core/hook.h"
#include "game/memory/pools/fast_memory.h"
#include "game/ai/actions/action.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"

namespace nfs::sim {
// The physical destruction result is retained without assigning it meaning.
void* NFS_THISCALL Sim_Object_Destruct(void* self);
}

namespace nfs::ai {
namespace {
struct Construction {
    AIAction* action;
    const unsigned* const* ownerCell;
    const unsigned* priorityCell;
    volatile int stage;
};

void ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.stage >= 0) {
        state.stage = -1;
        state.action->object.Destroy();
    }
}

void ConstructAction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    AIAction* const action = state.action;
    sim::SimObject::Initialize(action, 0u);
    const unsigned* const record =
        *reinterpret_cast<const unsigned* const volatile*>(state.ownerCell);
    const unsigned priority = *static_cast<const volatile unsigned*>(state.priorityCell);
    action->object.table = NFS_AT(rdata_00890F94, 8u);
    action->object.taskInterface.table = NFS_AT(rdata_00890F94);
    action->owner = reinterpret_cast<ActionOwner*>(
        *static_cast<const volatile unsigned*>(record));
    action->unknown38 = 0;
    ActionOwner* const firstOwner = action->owner;
    action->priority = priority;
    void* const firstRegistry = firstOwner->registry;
    state.stage = 0;
    action->primaryInterface = stl::SortedFindValue8(
        firstRegistry, CodeAddress(0x004040e0u));
    ActionOwner* const secondOwner = action->owner;
    void* const secondRegistry = secondOwner->registry;
    action->secondaryInterface = stl::SortedFindValue8(
        secondRegistry, CodeAddress(0x00403700u));
    state.stage = -1;
}
}  // namespace

AIAction* AIAction::Initialize(void* storage, const unsigned* ownerRecord,
                                unsigned priority) {
    return static_cast<AIAction*>(storage)->InitializeArguments(ownerRecord, priority);
}

AIAction* AIAction::InitializeArguments(const unsigned* const& ownerRecord,
                                       const unsigned& priority) {
    Construction state{this, &ownerRecord, &priority, -1};
    platform::RunWithRuntimeCleanup(ConstructAction, ReleaseBase, &state);
    return this;
}

void* NFS_THISCALL AIAction::DestroyEntry(AIAction* self) {
    self->object.table = NFS_AT(rdata_00890F94, 8u);
    self->object.taskInterface.table = NFS_AT(rdata_00890F94);
    return sim::Sim_Object_Destruct(&self->object);
}

void AIAction::Destroy() { (void)DestroyEntry(this); }

template <unsigned Identity>
AIAction* NFS_THISCALL AIAction::DeleteStorage(AIAction* self, unsigned flags) {
    self->Destroy();
    const auto lowFlags = *reinterpret_cast<const volatile unsigned char*>(&flags);
    if ((lowFlags & 1u) != 0 && self != nullptr) {
        memory::FastMem::Global().Free(self, sizeof(AIAction), nullptr);
    }
    return self;
}

template <unsigned Identity>
AIAction* NFS_THISCALL AIAction::DeleteTaskInterface(sim::RegisteredInterface*, unsigned) {
    // Adjust only ECX; the deleting entry must see the original flag cell.
    asm volatile(
        "sub $%c[offset],%%ecx\n\t"
        "jmp %P[destroy]"
        :: [offset] "i"(offsetof(AIAction, object) + offsetof(sim::SimObject, taskInterface)),
           [destroy] "i"(&AIAction::DeleteStorage<Identity>)
        : "cc");
    __builtin_unreachable();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00410cb0, nfs::ai::AIAction::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x00410cb0, nfs::ai::AIAction::DestroyEntry);

NFS_BIND_CODE(0x00410cf0, nfs::ai::AIAction::DeleteStorage<0x00410cf0>);
NFS_DIAGNOSTIC_CODE(0x00410cf0, nfs::ai::AIAction::DeleteStorage<0x00410cf0>);
NFS_BIND_CODE(0x00410ce0, nfs::ai::AIAction::DeleteTaskInterface<0x00410cf0>);
NFS_DIAGNOSTIC_CODE(0x00410ce0, nfs::ai::AIAction::DeleteTaskInterface<0x00410cf0>);
NFS_BIND_CODE(0x0041fab0, nfs::ai::AIAction::DeleteStorage<0x0041fab0>);
NFS_DIAGNOSTIC_CODE(0x0041fab0, nfs::ai::AIAction::DeleteStorage<0x0041fab0>);
NFS_BIND_CODE(0x0041faa0, nfs::ai::AIAction::DeleteTaskInterface<0x0041fab0>);
NFS_DIAGNOSTIC_CODE(0x0041faa0, nfs::ai::AIAction::DeleteTaskInterface<0x0041fab0>);
NFS_BIND_CODE(0x004219a0, nfs::ai::AIAction::DeleteStorage<0x004219a0>);
NFS_DIAGNOSTIC_CODE(0x004219a0, nfs::ai::AIAction::DeleteStorage<0x004219a0>);
NFS_BIND_CODE(0x00421990, nfs::ai::AIAction::DeleteTaskInterface<0x004219a0>);
NFS_DIAGNOSTIC_CODE(0x00421990, nfs::ai::AIAction::DeleteTaskInterface<0x004219a0>);
NFS_BIND_CODE(0x00421b00, nfs::ai::AIAction::DeleteStorage<0x00421b00>);
NFS_DIAGNOSTIC_CODE(0x00421b00, nfs::ai::AIAction::DeleteStorage<0x00421b00>);
NFS_BIND_CODE(0x00421af0, nfs::ai::AIAction::DeleteTaskInterface<0x00421b00>);
NFS_DIAGNOSTIC_CODE(0x00421af0, nfs::ai::AIAction::DeleteTaskInterface<0x00421b00>);

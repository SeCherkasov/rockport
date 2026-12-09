#include "core/hook.h"
#include "game/frontend/widgets/milestone_board.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/sim/interface_registry.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL DrainPooledList_59c930(void*);
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const unsigned char*>(base)) + offset);
}
void* Offset(const void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
}

void MilestoneBoard::SetInPursuit(unsigned char value) { At<unsigned char>(this, 0x38) = value; }
void MilestoneBoard::SetChallengeSeries(unsigned char value) { At<unsigned char>(this, 0x39) = value; }
void MilestoneBoard::SetNumberOfMilestones(unsigned value) { At<Word>(this, 0x40) = value; }
void MilestoneBoard::SetMilestoneIconHash(unsigned index, unsigned value) {
    MilestoneAt(index).iconHash = value;
}
void MilestoneBoard::SetMilestoneType(unsigned index, unsigned value) {
    MilestoneAt(index).type = value;
}
void MilestoneBoard::SetMilestoneGoal(const volatile unsigned& index, const volatile float& value) {
    const unsigned heldIndex = index;
    volatile float& destination = MilestoneAt(heldIndex).goal;
    // The native setter performs one F32 load/store through x87, retaining
    // signaling-NaN handling, current control word and the F32 store boundary.
    asm volatile("flds %1\n\tfstps %0" : "=m"(destination) : "m"(value)
                 : "st", "memory");
}
void MilestoneBoard::SetMilestoneHeaderHash(unsigned index, unsigned value) {
    MilestoneAt(index).headerHash = value;
}

struct MilestoneBoard::Destruction {
    MilestoneBoard* self;
    volatile bool parentArmed;
};
void MilestoneBoard::UnwindDestruction(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    if (work.parentArmed) {
        work.parentArmed = false;
        DrainPooledList_59c930(work.self);
    }
}
void MilestoneBoard::DestroyArt(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    MilestoneBoard* const self = work.self;
    ObserverPrefix* const observer = &self->ObserverAt();
    auto* const observerFields = static_cast<volatile ObserverPrefix*>(observer);
    At<Word>(self, 0) = NFS_AT(rdata_008A23F8, 0x28);
    observerFields->table = NFS_AT(rdata_008A23F8);
    void* const registry = observerFields->registry;
    work.parentArmed = true;
    observerFields->table = NFS_AT(sharedUnitAndBaseInterface, 4);
    static_cast<sim::InterfaceRegistry*>(registry)->Remove(observer);
    At<Word>(self, 0) = NFS_AT(rdata_008A1E80);
    void* node = At<Pointer>(self, 8);
    void* const head = Offset(self, 8);
    // Native state0 still covers the first head read; pool releases run
    // after that cleanup credit is disarmed.
    work.parentArmed = false;
    while (node != head) {
        void* const next = At<Pointer>(node, 0);
        void* const previous = At<Pointer>(node, 4);
        At<Pointer>(previous, 0) = next;
        At<Pointer>(next, 4) = previous;
        memory::PooledListNodes::Release(node);
        node = At<Pointer>(head, 0);
    }
}
void MilestoneBoard::Destroy() {
    Destruction work{this, false};
    platform::RunWithRuntimeCleanup(DestroyArt, UnwindDestruction, &work);
}
MilestoneBoard* MilestoneBoard::Delete(const volatile unsigned& flags) {
    Destroy();
    // Native reads only the original incoming flag byte, after destruction.
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}
}

namespace nfs::frontend {
namespace {
MilestoneBoard* Whole(MilestoneBoard::ObserverPrefix* secondary) {
    return reinterpret_cast<MilestoneBoard*>(reinterpret_cast<unsigned>(secondary) - 0x30u);
}
void __attribute__((noipa, force_align_arg_pointer)) InPursuitBody(
    MilestoneBoard* self, unsigned char value) { self->SetInPursuit(value); }
}
// Read the incoming byte without normalizing its original stack word.
void NFS_THISCALL __attribute__((naked, noipa)) MilestoneBoard::SetInPursuitStorage(ObserverPrefix*, unsigned char) {
    asm volatile("movzbl 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tleal -48(%%ecx), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&InPursuitBody) : "eax", "memory");
}
namespace {
void __attribute__((noipa, force_align_arg_pointer)) ChallengeSeriesBody(
    MilestoneBoard* self, unsigned char value) { self->SetChallengeSeries(value); }
}
// Read the incoming byte without normalizing its original stack word.
void NFS_THISCALL __attribute__((naked, noipa)) MilestoneBoard::SetChallengeSeriesStorage(ObserverPrefix*, unsigned char) {
    asm volatile("movzbl 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tleal -48(%%ecx), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&ChallengeSeriesBody) : "eax", "memory");
}
void NFS_THISCALL MilestoneBoard::SetNumberOfMilestonesStorage(ObserverPrefix* self, unsigned value) { Whole(self)->SetNumberOfMilestones(value); }
void NFS_THISCALL MilestoneBoard::SetMilestoneIconHashStorage(ObserverPrefix* self, unsigned index, unsigned value) { Whole(self)->SetMilestoneIconHash(index, value); }
void NFS_THISCALL MilestoneBoard::SetMilestoneTypeStorage(ObserverPrefix* self, unsigned index, unsigned value) { Whole(self)->SetMilestoneType(index, value); }
void NFS_THISCALL MilestoneBoard::SetMilestoneHeaderHashStorage(ObserverPrefix* self, unsigned index, unsigned value) { Whole(self)->SetMilestoneHeaderHash(index, value); }
namespace {
void __attribute__((noipa, force_align_arg_pointer)) GoalBody(
    MilestoneBoard* self, const volatile unsigned* index, const volatile float* value) {
    self->SetMilestoneGoal(*index, *value);
}
}
// Secondary receiver, held original S4 index and original S8 float cell.
void NFS_THISCALL __attribute__((naked, noipa)) MilestoneBoard::SetMilestoneGoalStorage(ObserverPrefix*, unsigned, float) {
    asm volatile("leal 8(%%esp), %%eax\n\tleal 4(%%esp), %%edx\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "leal -48(%%ecx), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $8"
                 : : "i"(&GoalBody) : "eax", "edx", "memory");
}
void NFS_THISCALL MilestoneBoard::DestroyStorage(MilestoneBoard* self) { self->Destroy(); }
namespace {
MilestoneBoard* __attribute__((noipa, force_align_arg_pointer))
DeleteBody(MilestoneBoard* self, const volatile unsigned* flags) { return self->Delete(*flags); }
}
MilestoneBoard* NFS_THISCALL __attribute__((naked, noipa)) MilestoneBoard::DeleteStorage(MilestoneBoard*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&DeleteBody) : "eax", "memory");
}
MilestoneBoard* NFS_THISCALL __attribute__((naked, noipa)) MilestoneBoard::DeleteObserverStorage(ObserverPrefix*, unsigned) {
    asm volatile("subl $48, %%ecx\n\tjmp %c0" : : "i"(&MilestoneBoard::DeleteStorage) : "ecx", "memory");
}
}
NFS_BIND_CODE(0x0059f650, nfs::frontend::MilestoneBoard::SetInPursuitStorage);
NFS_DIAGNOSTIC_CODE(0x0059f650, nfs::frontend::MilestoneBoard::SetInPursuitStorage);
NFS_BIND_CODE(0x0059f660, nfs::frontend::MilestoneBoard::SetChallengeSeriesStorage);
NFS_DIAGNOSTIC_CODE(0x0059f660, nfs::frontend::MilestoneBoard::SetChallengeSeriesStorage);
NFS_BIND_CODE(0x0059f670, nfs::frontend::MilestoneBoard::SetNumberOfMilestonesStorage);
NFS_DIAGNOSTIC_CODE(0x0059f670, nfs::frontend::MilestoneBoard::SetNumberOfMilestonesStorage);
NFS_BIND_CODE(0x0059f680, nfs::frontend::MilestoneBoard::SetMilestoneIconHashStorage);
NFS_DIAGNOSTIC_CODE(0x0059f680, nfs::frontend::MilestoneBoard::SetMilestoneIconHashStorage);
NFS_BIND_CODE(0x0059f6a0, nfs::frontend::MilestoneBoard::SetMilestoneTypeStorage);
NFS_DIAGNOSTIC_CODE(0x0059f6a0, nfs::frontend::MilestoneBoard::SetMilestoneTypeStorage);
NFS_BIND_CODE(0x0059f6c0, nfs::frontend::MilestoneBoard::SetMilestoneGoalStorage);
NFS_DIAGNOSTIC_CODE(0x0059f6c0, nfs::frontend::MilestoneBoard::SetMilestoneGoalStorage);
NFS_BIND_CODE(0x0059f6e0, nfs::frontend::MilestoneBoard::SetMilestoneHeaderHashStorage);
NFS_DIAGNOSTIC_CODE(0x0059f6e0, nfs::frontend::MilestoneBoard::SetMilestoneHeaderHashStorage);
NFS_BIND_CODE(0x0059f700, nfs::frontend::MilestoneBoard::DeleteObserverStorage);
NFS_DIAGNOSTIC_CODE(0x0059f700, nfs::frontend::MilestoneBoard::DeleteObserverStorage);
NFS_BIND_CODE(0x0059f710, nfs::frontend::MilestoneBoard::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x0059f710, nfs::frontend::MilestoneBoard::DeleteStorage);
NFS_BIND_CODE(0x0059f730, nfs::frontend::MilestoneBoard::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0059f730, nfs::frontend::MilestoneBoard::DestroyStorage);

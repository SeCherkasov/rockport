#include "game/memory/pools/fast_memory.h"
#include "game/ai/goals/aiactionheliexit.h"
#include "game/ai/goals/aiaction.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::sim {void* NFS_THISCALL Sim_Object_Destruct(void*);}
namespace nfs::ai {
namespace {
using namespace heli_exit;
void* LookupRecord(void* const* record,unsigned key) {
    void* const current=*static_cast<void* const volatile*>(record);
    return stl::SortedFindValue8(static_cast<Owner*>(current)->registry,key);
}
struct Allocation {
    const volatile unsigned* actualOwner;
    void* storage;
    void* result;
    volatile int credit;
};
void UnwindAllocation(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    if(state.credit==0) {
        state.credit=-1;
        ::nfs::memory::FastMem::ReleaseBlock(state.storage,0x74);
    }
}
void AllocateBody(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    state.storage=memory::PoolAlloc(0x74,nullptr);
    state.credit=0;
    if(state.storage!=nullptr) {
        const unsigned owner=*state.actualOwner;
        state.result=AIActionHeliExit::Construct(
            state.storage,reinterpret_cast<void* const*>(owner),0);
    }
    state.credit=-1;
}
}
struct AIActionHeliExit::Construction {
    AIActionHeliExit* self;
    void* const* record;
    unsigned priority;
    volatile int credit;
};
AIActionHeliExit* AIActionHeliExit::Construct(void* storage,void* const* record,unsigned priority) {
    Construction state{static_cast<AIActionHeliExit*>(storage),record,priority,-1};
    platform::RunWithRuntimeCleanup(ConstructBody,UnwindConstruction,&state);
    return state.self;
}
void AIActionHeliExit::ConstructBody(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    auto* const self=state.self;
    AIAction::Initialize(self,reinterpret_cast<const unsigned*>(state.record),state.priority);
    self->table=NFS_AT(rdata_0089134C,0x3c);
    self->secondaryTable=NFS_AT(rdata_0089134C,0x34);
    asm volatile("movl $0,%0":"=m"(self->elapsed)::"memory");
    self->unk60=0;
    self->stage=0;
    // Native credit0 precedes the first lookup; its funclet owns only the base.
    state.credit=0;
    self->BindInterfaces(state.record);
    state.credit=-1;
}
void AIActionHeliExit::UnwindConstruction(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    if(state.credit==0) {
        state.credit=-1;
        reinterpret_cast<AIAction*>(state.self)->Destroy();
    }
}
void AIActionHeliExit::BindInterfaces(void* const* record) {
    actor=LookupRecord(record,CodeAddress(0x00403700));
    unk58=LookupRecord(record,CodeAddress(0x004038e0));
    target=LookupRecord(record,CodeAddress(0x004040e0));
    pilot=LookupRecord(record,CodeAddress(0x00404060));
    void* const current=*static_cast<void* const volatile*>(record);
    body=heli_exit::TableOf<heli_exit::OwnerTable>(current).body(current);
}
void* AIActionHeliExit::Create(const volatile unsigned& actualOwner) {
    Allocation state{&actualOwner,nullptr,nullptr,-1};
    platform::RunWithRuntimeCleanup(AllocateBody,UnwindAllocation,&state);
    return state.result;
}
void* AIActionHeliExit::Destroy() {
    table=NFS_AT(rdata_00890F94,8);
    secondaryTable=NFS_AT(rdata_00890F94);
    return sim::Sim_Object_Destruct(this);
}
void* AIActionHeliExit::Delete(const volatile unsigned& actualFlags) {
    Destroy();
    const auto flags=*reinterpret_cast<const volatile unsigned char*>(&actualFlags);
    void* const storage=Opaque(static_cast<void*>(this));
    if((flags&1u)!=0&&storage!=nullptr)
        memory::FastMemFree(memory::kFastMem,storage,0x74,nullptr);
    return this;
}
unsigned AIActionHeliExit::Finish() {
    asm volatile("movl $0,%0":"=m"(elapsed)::"memory");
    stage=0;
    return 0;
}
namespace {
__attribute__((noipa)) void* CreateArgument(const volatile unsigned* owner) {
    return AIActionHeliExit::Create(*owner);
}
__attribute__((noipa)) void* DeleteArgument(AIActionHeliExit* self,const volatile unsigned* flags) {
    return self->Delete(*flags);
}
}
void* __attribute__((noipa)) NFS_THISCALL ConstructHeliExit_4211b0(
    void* self,void* const* owner,unsigned priority) {
    return AIActionHeliExit::Construct(self,owner,priority);
}
void* NFS_THISCALL DestroyHeliExit_4212d0(void* self) {
    return static_cast<AIActionHeliExit*>(self)->Destroy();
}
unsigned NFS_THISCALL FinishHeliExit_406e10(void* self,unsigned) {
    return static_cast<AIActionHeliExit*>(self)->Finish();
}
__attribute__((naked)) unsigned NFS_THISCALL AttemptHeliExit_421260(void*,unsigned) {
    asm volatile("movb $1,%al\n\tret $4");
}
__attribute__((naked)) unsigned NFS_THISCALL RebindHeliExit_421270(void*,unsigned) {
    asm volatile("ret $4");
}
__attribute__((naked)) unsigned NFS_THISCALL ConstantHeliExit_421280(void*) {
    asm volatile("movb $1,%al\n\tret");
}
__attribute__((naked)) void* CreateHeliExit_4212f0(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"::"i"(&CreateArgument));
}
__attribute__((naked)) void* NFS_THISCALL DeleteHeliExit_4212a0(void*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&DeleteArgument));
}
__attribute__((naked)) void* NFS_THISCALL AdjustHeliExit_421290(void*,unsigned) {
    asm volatile("subl $8,%%ecx\n\tjmp %P0"::"i"(&DeleteHeliExit_4212a0));
}
}
NFS_BIND_CODE(0x004211b0,nfs::ai::ConstructHeliExit_4211b0);
NFS_DIAGNOSTIC_CODE(0x004211b0,nfs::ai::ConstructHeliExit_4211b0);
NFS_BIND_CODE(0x00421260,nfs::ai::AttemptHeliExit_421260);
NFS_DIAGNOSTIC_CODE(0x00421260,nfs::ai::AttemptHeliExit_421260);
NFS_BIND_CODE(0x00421270,nfs::ai::RebindHeliExit_421270);
NFS_DIAGNOSTIC_CODE(0x00421270,nfs::ai::RebindHeliExit_421270);
NFS_BIND_CODE(0x00421280,nfs::ai::ConstantHeliExit_421280);
NFS_DIAGNOSTIC_CODE(0x00421280,nfs::ai::ConstantHeliExit_421280);
NFS_BIND_CODE(0x00421290,nfs::ai::AdjustHeliExit_421290);
NFS_DIAGNOSTIC_CODE(0x00421290,nfs::ai::AdjustHeliExit_421290);
NFS_BIND_CODE(0x004212a0,nfs::ai::DeleteHeliExit_4212a0);
NFS_DIAGNOSTIC_CODE(0x004212a0,nfs::ai::DeleteHeliExit_4212a0);
NFS_BIND_CODE(0x004212d0,nfs::ai::DestroyHeliExit_4212d0);
NFS_DIAGNOSTIC_CODE(0x004212d0,nfs::ai::DestroyHeliExit_4212d0);
NFS_BIND_CODE(0x004212f0,nfs::ai::CreateHeliExit_4212f0);
NFS_DIAGNOSTIC_CODE(0x004212f0,nfs::ai::CreateHeliExit_4212f0);
NFS_BIND_CODE(0x00406e10,nfs::ai::FinishHeliExit_406e10);
NFS_DIAGNOSTIC_CODE(0x00406e10,nfs::ai::FinishHeliExit_406e10);

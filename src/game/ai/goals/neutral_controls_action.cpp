#include "game/memory/pools/fast_memory.h"
#include "game/ai/goals/neutral_controls_action.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::sim { void* NFS_THISCALL Sim_Object_Destruct(void*); }

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void* LookupRecord(void* const* record, unsigned key) {
    auto* const current=*reinterpret_cast<ActionOwner* const volatile*>(record);
    return stl::SortedFindValue8(current->registry,key);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* FindPursuitWithCredit(void* const* record,volatile int* credit) {
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    void* found;
    // Native421EFF publishes the key before acquiring the completed base.
    asm volatile("movl (%%esi),%%eax\n\tmovl 4(%%eax),%%ecx\n\t"
        "pushl $" NFS_ASM_CODE(4210912) "\n\tmovl $0,(%%edi)\n\tcall %P[find]"
        :"=a"(found):"S"(record),"D"(credit),[find]"i"(&stl::SortedFindValue8)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return found;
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
        ::nfs::memory::FastMem::ReleaseBlock(state.storage,0x50);
    }
}
void AllocateBody(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    state.storage=memory::PoolAlloc(0x50,nullptr);
    state.credit=0;
    if(state.storage!=nullptr) {
        const unsigned owner=*state.actualOwner;
        state.result=NeutralControlsAction::Construct(
            state.storage,reinterpret_cast<void* const*>(owner),0x3f800000);
    }
    state.credit=-1;
}
}
struct NeutralControlsAction::Construction {
    NeutralControlsAction* self;
    void* const* record;
    unsigned priority;
    volatile int credit;
};
NeutralControlsAction* NeutralControlsAction::Construct(void* storage,void* const* record,unsigned priority) {
    Construction state{static_cast<NeutralControlsAction*>(storage),record,priority,-1};
    platform::RunWithRuntimeCleanup(ConstructBody,UnwindConstruction,&state);
    return state.self;
}
void NeutralControlsAction::ConstructBody(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    auto* const self=state.self;
    AIAction::Initialize(self,reinterpret_cast<const unsigned*>(state.record),state.priority);
    self->base.field_0=NFS_AT(rdata_008913E4,0x114);
    self->base.field_8=NFS_AT(rdata_008913E4,0x10c);
    self->BindComponents(state);
    state.credit=-1;
}
void NeutralControlsAction::BindComponents(Construction& state) {
    pursuit=static_cast<neutral_controls::PursuitState*>(FindPursuitWithCredit(state.record,&state.credit));
    input=static_cast<neutral_controls::Input*>(LookupRecord(state.record,CodeAddress(0x00403f90)));
}
void NeutralControlsAction::UnwindConstruction(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    if(state.credit==0) {
        state.credit=-1;
        state.self->base.Destroy();
    }
}
void* NeutralControlsAction::Create(const volatile unsigned& actualOwner) {
    Allocation state{&actualOwner,nullptr,nullptr,-1};
    platform::RunWithRuntimeCleanup(AllocateBody,UnwindAllocation,&state);
    return state.result;
}
void* NeutralControlsAction::Destroy() {
    base.field_0=NFS_AT(rdata_00890F94,8);
    base.field_8=NFS_AT(rdata_00890F94);
    return sim::Sim_Object_Destruct(this);
}
void* NeutralControlsAction::Delete(const volatile unsigned& actualFlags) {
    Destroy();
    const auto flags=*reinterpret_cast<const volatile unsigned char*>(&actualFlags);
    void* const storage=Opaque(static_cast<void*>(this));
    if((flags&1u)!=0&&storage!=nullptr)
        memory::FastMemFree(memory::kFastMem,storage,0x50,nullptr);
    return this;
}
unsigned NeutralControlsAction::CanBeAttempted() {
    const auto* const currentPursuit=pursuit;
    if(currentPursuit==nullptr)return 0;
    const unsigned word=reinterpret_cast<unsigned>(input);
    return (word&0xffffff00u)|(word!=0?1u:0u);
}
unsigned NeutralControlsAction::Rebind(const volatile unsigned* kind) {
    unsigned token=*kind;
    asm volatile("":"+r"(token)::"memory");
    // Native leaves the incoming pointer in EAX when the kind does not match.
    if(token!=Global<const volatile unsigned>(NFS_AT(bss_009261B8)))
        return reinterpret_cast<unsigned>(kind);
    auto* const owner=base.owner;
    void* const found=stl::SortedFindValue8(owner->registry,CodeAddress(0x00403f90));
    input=static_cast<neutral_controls::Input*>(found);
    return reinterpret_cast<unsigned>(found);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned NeutralControlsAction::ApplyNeutralControls() {
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    unsigned reply;
    // Each receiver/vptr is captured afresh; the slot is read with one word pending.
    asm volatile(
        "movl 0x4c(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tpushl $0\n\tcall *0x18(%%eax)\n\t"
        "movl 0x4c(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tpushl $0x3f800000\n\tcall *0x1c(%%edx)\n\t"
        "movl 0x4c(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tpushl $0\n\tcall *0x14(%%eax)\n\t"
        "movl 0x4c(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tpushl $0\n\tcall *0x2c(%%edx)\n\t"
        "movl 0x4c(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tpushl $0\n\tcall *0x24(%%eax)"
        :"=a"(reply):"S"(this)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return reply;
}
void NeutralControlsAction::CaptureTail(neutral_controls::Tail& tail) {
    auto* const current=input;
    const auto* const table=current->table;
    tail.input=current;
    tail.table=table;
}
unsigned NeutralControlsAction::Update(neutral_controls::Tail& tail) {
    const unsigned reply=ApplyNeutralControls();
    CaptureTail(tail);
    return reply;
}
namespace {
__attribute__((noipa)) void* CreateArgument(const volatile unsigned* owner) {
    return NeutralControlsAction::Create(*owner);
}
__attribute__((noipa)) void* DeleteArgument(NeutralControlsAction* self,const volatile unsigned* flags) {
    return self->Delete(*flags);
}
__attribute__((noipa)) unsigned UpdateArgument(NeutralControlsAction* self,neutral_controls::Tail* tail) {
    return self->Update(*tail);
}
}
void* __attribute__((noipa)) NFS_THISCALL ConstructNeutralControls_421ec0(
    void* self,void* const* record,unsigned priority) {
    return NeutralControlsAction::Construct(self,record,priority);
}
void* NFS_THISCALL DestroyNeutralControls_421f90(void* self) {
    return static_cast<NeutralControlsAction*>(self)->Destroy();
}
__attribute__((naked)) unsigned NFS_THISCALL FinishedNeutralControls_421f40(void*) {
    asm volatile("xorb %al,%al\n\tret");
}
unsigned NFS_THISCALL RebindNeutralControls_413da0(void* self,const volatile unsigned* kind) {
    return static_cast<NeutralControlsAction*>(self)->Rebind(kind);
}
unsigned NFS_THISCALL AttemptNeutralControls_4073c0(void* self,unsigned) {
    return static_cast<NeutralControlsAction*>(self)->CanBeAttempted();
}
__attribute__((naked)) unsigned NFS_THISCALL StartNeutralControls_4073e0(void*,unsigned) {
    asm volatile("ret $4");
}
__attribute__((naked)) unsigned NFS_THISCALL FinishNeutralControls_4073f0(void*,unsigned) {
    asm volatile("ret $4");
}
__attribute__((naked)) void* CreateNeutralControls_421fb0(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"::"i"(&CreateArgument));
}
__attribute__((naked)) void* NFS_THISCALL DeleteNeutralControls_421f60(void*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&DeleteArgument));
}
__attribute__((naked)) void* NFS_THISCALL AdjustNeutralControls_421f50(void*,unsigned) {
    asm volatile("subl $8,%%ecx\n\tjmp %P0"::"i"(&DeleteNeutralControls_421f60));
}
__attribute__((naked)) unsigned NFS_THISCALL UpdateNeutralControls_407400(void*,unsigned) {
    asm volatile(
        "subl $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\tmovl %%esp,%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "movl (%%esp),%%ecx\n\tmovl 4(%%esp),%%edx\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tmovl $0,4(%%esp)\n\tjmp *0x20(%%edx)"
        ::"i"(&UpdateArgument));
}
__attribute__((naked)) unsigned NFS_THISCALL DebugNeutralControls_407450(void*) {
    asm volatile("ret");
}
}
NFS_BIND_CODE(0x00421ec0,nfs::ai::ConstructNeutralControls_421ec0);
NFS_DIAGNOSTIC_CODE(0x00421ec0,nfs::ai::ConstructNeutralControls_421ec0);
NFS_BIND_CODE(0x00421f90,nfs::ai::DestroyNeutralControls_421f90);
NFS_DIAGNOSTIC_CODE(0x00421f90,nfs::ai::DestroyNeutralControls_421f90);
NFS_BIND_CODE(0x00421f40,nfs::ai::FinishedNeutralControls_421f40);
NFS_DIAGNOSTIC_CODE(0x00421f40,nfs::ai::FinishedNeutralControls_421f40);
NFS_BIND_CODE(0x00413da0,nfs::ai::RebindNeutralControls_413da0);
NFS_DIAGNOSTIC_CODE(0x00413da0,nfs::ai::RebindNeutralControls_413da0);
NFS_BIND_CODE(0x004073c0,nfs::ai::AttemptNeutralControls_4073c0);
NFS_DIAGNOSTIC_CODE(0x004073c0,nfs::ai::AttemptNeutralControls_4073c0);
NFS_BIND_CODE(0x004073e0,nfs::ai::StartNeutralControls_4073e0);
NFS_DIAGNOSTIC_CODE(0x004073e0,nfs::ai::StartNeutralControls_4073e0);
NFS_BIND_CODE(0x004073f0,nfs::ai::FinishNeutralControls_4073f0);
NFS_DIAGNOSTIC_CODE(0x004073f0,nfs::ai::FinishNeutralControls_4073f0);
NFS_BIND_CODE(0x00421fb0,nfs::ai::CreateNeutralControls_421fb0);
NFS_DIAGNOSTIC_CODE(0x00421fb0,nfs::ai::CreateNeutralControls_421fb0);
NFS_BIND_CODE(0x00421f60,nfs::ai::DeleteNeutralControls_421f60);
NFS_DIAGNOSTIC_CODE(0x00421f60,nfs::ai::DeleteNeutralControls_421f60);
NFS_BIND_CODE(0x00421f50,nfs::ai::AdjustNeutralControls_421f50);
NFS_DIAGNOSTIC_CODE(0x00421f50,nfs::ai::AdjustNeutralControls_421f50);
NFS_BIND_CODE(0x00407400,nfs::ai::UpdateNeutralControls_407400);
NFS_DIAGNOSTIC_CODE(0x00407400,nfs::ai::UpdateNeutralControls_407400);
NFS_BIND_CODE(0x00407450,nfs::ai::DebugNeutralControls_407450);
NFS_DIAGNOSTIC_CODE(0x00407450,nfs::ai::DebugNeutralControls_407450);

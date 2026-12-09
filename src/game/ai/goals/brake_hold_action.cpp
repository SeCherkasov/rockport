#include "game/memory/pools/fast_memory.h"
#include "game/ai/goals/brake_hold_action.h"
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
void* FindInputWithCredit(void* const* record,volatile int* credit) {
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    void* found;
    // Native42184F publishes the key before acquiring the completed base.
    asm volatile("movl (%%esi),%%eax\n\tmovl 4(%%eax),%%ecx\n\t"
        "pushl $" NFS_ASM_CODE(4210576) "\n\tmovl $0,(%%edi)\n\tcall %P[find]"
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
        state.result=BrakeHoldAction::Construct(
            state.storage,reinterpret_cast<void* const*>(owner),0);
    }
    state.credit=-1;
}
}
struct BrakeHoldAction::Construction {
    BrakeHoldAction* self;
    void* const* record;
    unsigned priority;
    volatile int credit;
};
BrakeHoldAction* BrakeHoldAction::Construct(void* storage,void* const* record,unsigned priority) {
    Construction state{static_cast<BrakeHoldAction*>(storage),record,priority,-1};
    platform::RunWithRuntimeCleanup(ConstructBody,UnwindConstruction,&state);
    return state.self;
}
void BrakeHoldAction::ConstructBody(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    auto* const self=state.self;
    AIAction::Initialize(self,reinterpret_cast<const unsigned*>(state.record),state.priority);
    self->base.field_0=NFS_AT(rdata_008913E4,0x38);
    self->base.field_8=NFS_AT(rdata_008913E4,0x30);
    self->BindComponents(state);
    state.credit=-1;
}
void BrakeHoldAction::BindComponents(Construction& state) {
    input=static_cast<brake_hold::Input*>(FindInputWithCredit(state.record,&state.credit));
    pursuit=static_cast<brake_hold::PursuitState*>(LookupRecord(state.record,CodeAddress(0x004038e0)));
}
void BrakeHoldAction::UnwindConstruction(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    if(state.credit==0) {
        state.credit=-1;
        state.self->base.Destroy();
    }
}
void* BrakeHoldAction::Create(const volatile unsigned& actualOwner) {
    Allocation state{&actualOwner,nullptr,nullptr,-1};
    platform::RunWithRuntimeCleanup(AllocateBody,UnwindAllocation,&state);
    return state.result;
}
void* BrakeHoldAction::Destroy() {
    base.field_0=NFS_AT(rdata_00890F94,8);
    base.field_8=NFS_AT(rdata_00890F94);
    return sim::Sim_Object_Destruct(this);
}
void* BrakeHoldAction::Delete(const volatile unsigned& actualFlags) {
    Destroy();
    const auto flags=*reinterpret_cast<const volatile unsigned char*>(&actualFlags);
    void* const storage=Opaque(static_cast<void*>(this));
    if((flags&1u)!=0&&storage!=nullptr)
        memory::FastMemFree(memory::kFastMem,storage,0x50,nullptr);
    return this;
}
unsigned BrakeHoldAction::Rebind(const volatile unsigned* kind) {
    unsigned token=*kind;
    asm volatile("":"+r"(token)::"memory");
    unsigned reply=token;
    if(token==Global<const volatile unsigned>(NFS_AT(bss_009261B8))) {
        auto* const owner=base.owner;
        void* const found=stl::SortedFindValue8(owner->registry,CodeAddress(0x00403f90));
        input=static_cast<brake_hold::Input*>(found);
        reply=reinterpret_cast<unsigned>(found);
    }
    // Both the token and its global identity are fresh after the first lookup.
    token=*kind;
    asm volatile("":"+r"(token)::"memory");
    if(token==Global<const volatile unsigned>(NFS_AT(bss_0092C5F0))) {
        auto* const owner=base.owner;
        void* const found=stl::SortedFindValue8(owner->registry,CodeAddress(0x004038e0));
        pursuit=static_cast<brake_hold::PursuitState*>(found);
        reply=reinterpret_cast<unsigned>(found);
    }
    return reply;
}
unsigned BrakeHoldAction::IsFinished() {
    auto* const current=pursuit;
    const unsigned reply=current->table->active(current);
    return (reply&0xffffff00u)|((reply&0xffu)==0?1u:0u);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned BrakeHoldAction::ApplyBrakeHold() {
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    unsigned reply;
    // Each receiver/vptr is captured afresh; the slot is read with one word pending.
    asm volatile(
        "movl 0x48(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tpushl $0\n\tcall *0x18(%%eax)\n\t"
        "movl 0x48(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tpushl $0x3f800000\n\tcall *0x1c(%%edx)\n\t"
        "movl 0x48(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tpushl $0\n\tcall *0x14(%%eax)\n\t"
        "movl 0x48(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tpushl $0\n\tcall *0x2c(%%edx)\n\t"
        "movl 0x48(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tpushl $0x3f800000\n\tcall *0x24(%%eax)"
        :"=a"(reply):"S"(this)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return reply;
}
void BrakeHoldAction::CaptureTail(brake_hold::Tail& tail) {
    auto* const current=input;
    const auto* const table=current->table;
    tail.input=current;
    tail.table=table;
}
unsigned BrakeHoldAction::Update(brake_hold::Tail& tail) {
    const unsigned reply=ApplyBrakeHold();
    CaptureTail(tail);
    return reply;
}
namespace {
__attribute__((noipa)) void* CreateArgument(const volatile unsigned* owner) {
    return BrakeHoldAction::Create(*owner);
}
__attribute__((noipa)) void* DeleteArgument(BrakeHoldAction* self,const volatile unsigned* flags) {
    return self->Delete(*flags);
}
__attribute__((noipa)) unsigned UpdateArgument(BrakeHoldAction* self,brake_hold::Tail* tail) {
    return self->Update(*tail);
}
}
void* __attribute__((noipa)) NFS_THISCALL ConstructBrakeHold_421810(
    void* self,void* const* record,unsigned priority) {
    return BrakeHoldAction::Construct(self,record,priority);
}
void* NFS_THISCALL DestroyBrakeHold_4218f0(void* self) {
    return static_cast<BrakeHoldAction*>(self)->Destroy();
}
unsigned NFS_THISCALL FinishedBrakeHold_406ff0(void* self) {
    return static_cast<BrakeHoldAction*>(self)->IsFinished();
}
unsigned NFS_THISCALL RebindBrakeHold_413c90(void* self,const volatile unsigned* kind) {
    return static_cast<BrakeHoldAction*>(self)->Rebind(kind);
}
__attribute__((naked)) unsigned NFS_THISCALL AttemptBrakeHold_406fe0(void*,unsigned) {
    asm volatile("movb $1,%al\n\tret $4");
}
__attribute__((naked)) unsigned NFS_THISCALL StartBrakeHold_421890(void*,unsigned) {
    asm volatile("ret $4");
}
__attribute__((naked)) unsigned NFS_THISCALL FinishBrakeHold_4218a0(void*,unsigned) {
    asm volatile("ret $4");
}
__attribute__((naked)) void* CreateBrakeHold_4281b0(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"::"i"(&CreateArgument));
}
__attribute__((naked)) void* NFS_THISCALL DeleteBrakeHold_4218c0(void*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&DeleteArgument));
}
__attribute__((naked)) void* NFS_THISCALL AdjustBrakeHold_4218b0(void*,unsigned) {
    asm volatile("subl $8,%%ecx\n\tjmp %P0"::"i"(&DeleteBrakeHold_4218c0));
}
__attribute__((naked)) unsigned NFS_THISCALL UpdateBrakeHold_407000(void*,unsigned) {
    asm volatile(
        "subl $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\tmovl %%esp,%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "movl (%%esp),%%ecx\n\tmovl 4(%%esp),%%edx\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tmovl $0,4(%%esp)\n\tjmp *0x20(%%edx)"
        ::"i"(&UpdateArgument));
}
}
NFS_BIND_CODE(0x00421810,nfs::ai::ConstructBrakeHold_421810);
NFS_DIAGNOSTIC_CODE(0x00421810,nfs::ai::ConstructBrakeHold_421810);
NFS_BIND_CODE(0x004218f0,nfs::ai::DestroyBrakeHold_4218f0);
NFS_DIAGNOSTIC_CODE(0x004218f0,nfs::ai::DestroyBrakeHold_4218f0);
NFS_BIND_CODE(0x00406ff0,nfs::ai::FinishedBrakeHold_406ff0);
NFS_DIAGNOSTIC_CODE(0x00406ff0,nfs::ai::FinishedBrakeHold_406ff0);
NFS_BIND_CODE(0x00413c90,nfs::ai::RebindBrakeHold_413c90);
NFS_DIAGNOSTIC_CODE(0x00413c90,nfs::ai::RebindBrakeHold_413c90);
NFS_BIND_CODE(0x00406fe0,nfs::ai::AttemptBrakeHold_406fe0);
NFS_DIAGNOSTIC_CODE(0x00406fe0,nfs::ai::AttemptBrakeHold_406fe0);
NFS_BIND_CODE(0x00421890,nfs::ai::StartBrakeHold_421890);
NFS_DIAGNOSTIC_CODE(0x00421890,nfs::ai::StartBrakeHold_421890);
NFS_BIND_CODE(0x004218a0,nfs::ai::FinishBrakeHold_4218a0);
NFS_DIAGNOSTIC_CODE(0x004218a0,nfs::ai::FinishBrakeHold_4218a0);
NFS_BIND_CODE(0x004281b0,nfs::ai::CreateBrakeHold_4281b0);
NFS_DIAGNOSTIC_CODE(0x004281b0,nfs::ai::CreateBrakeHold_4281b0);
NFS_BIND_CODE(0x004218c0,nfs::ai::DeleteBrakeHold_4218c0);
NFS_DIAGNOSTIC_CODE(0x004218c0,nfs::ai::DeleteBrakeHold_4218c0);
NFS_BIND_CODE(0x004218b0,nfs::ai::AdjustBrakeHold_4218b0);
NFS_DIAGNOSTIC_CODE(0x004218b0,nfs::ai::AdjustBrakeHold_4218b0);
NFS_BIND_CODE(0x00407000,nfs::ai::UpdateBrakeHold_407000);
NFS_DIAGNOSTIC_CODE(0x00407000,nfs::ai::UpdateBrakeHold_407000);

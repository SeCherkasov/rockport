#if defined(__i386__)
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/memory/pools/fast_memory.h"
#include "game/ai/goals/aiactiontoodamaged.h"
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
using namespace too_damaged;
template<class T> T& Global(unsigned address) {return *reinterpret_cast<T*>(address);}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* FindDriverWithCredit(void* const* record,volatile int* credit) {
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    void* found;
    // The native frame owns the completed base only AFTER this pending key.
    asm volatile("movl (%%esi),%%eax\n\tmovl 4(%%eax),%%ecx\n\tpushl $" NFS_ASM_CODE(4210912) "\n\t"
        "movl $0,(%%edi)\n\tcall %P[find]"
        :"=a"(found):"S"(record),"D"(credit),
         [find]"i"(&stl::SortedFindValue8)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return found;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* FindControls(void* const* record) {
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    void* found;
    asm volatile("movl (%%esi),%%eax\n\tmovl 4(%%eax),%%ecx\n\tpushl $" NFS_ASM_CODE(4210576) "\n\tcall %P[find]"
        :"=a"(found):"S"(record),[find]"i"(&stl::SortedFindValue8)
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
        state.result=AIActionTooDamaged::Construct(
            state.storage,reinterpret_cast<void* const*>(owner),0x3f800000);
    }
    state.credit=-1;
}
}
struct AIActionTooDamaged::Construction {
    AIActionTooDamaged* self;
    void* const* record;
    unsigned priority;
    volatile int credit;
};
AIActionTooDamaged* AIActionTooDamaged::Construct(void* storage,void* const* record,unsigned priority) {
    Construction state{static_cast<AIActionTooDamaged*>(storage),record,priority,-1};
    platform::RunWithRuntimeCleanup(ConstructBody,UnwindConstruction,&state);
    return state.self;
}
void AIActionTooDamaged::ConstructBody(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    auto* const self=state.self;
    AIAction::Initialize(self,reinterpret_cast<const unsigned*>(state.record),state.priority);
    self->table=NFS_AT(rdata_0089125C,0x34);
    self->secondaryTable=NFS_AT(rdata_0089125C,0x2c);
    self->BindInterfaces(state);
    state.credit=-1;
}
void AIActionTooDamaged::BindInterfaces(Construction& state) {
    driver=FindDriverWithCredit(state.record,&state.credit);
    controls=FindControls(state.record);
}
void AIActionTooDamaged::UnwindConstruction(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    if(state.credit==0) {
        state.credit=-1;
        reinterpret_cast<AIAction*>(state.self)->Destroy();
    }
}
void* AIActionTooDamaged::Create(const volatile unsigned& actualOwner) {
    Allocation state{&actualOwner,nullptr,nullptr,-1};
    platform::RunWithRuntimeCleanup(AllocateBody,UnwindAllocation,&state);
    return state.result;
}
void* AIActionTooDamaged::Destroy() {
    table=NFS_AT(rdata_00890F94,8);
    secondaryTable=NFS_AT(rdata_00890F94);
    return sim::Sim_Object_Destruct(this);
}
void* AIActionTooDamaged::Delete(const volatile unsigned& actualFlags) {
    Destroy();
    const auto flags=*reinterpret_cast<const volatile unsigned char*>(&actualFlags);
    void* const storage=Opaque(static_cast<void*>(this));
    if((flags&1u)!=0&&storage!=nullptr)
        memory::FastMemFree(memory::kFastMem,storage,0x50,nullptr);
    return this;
}
unsigned AIActionTooDamaged::Rebind(const volatile unsigned* kind) {
    unsigned token=*kind;
    asm volatile("":"+r"(token)::"memory");
    if(token!=Global<const volatile unsigned>(NFS_AT(bss_009261B8)))
        return reinterpret_cast<unsigned>(kind);
    void* const current=owner;
    void* const found=stl::SortedFindValue8(static_cast<Owner*>(current)->registry,
                                          CodeAddress(0x00403f90));
    controls=found;
    return reinterpret_cast<unsigned>(found);
}
#else
#include "game/ai/goals/aiactiontoodamaged.h"
namespace nfs::ai {
using namespace too_damaged;
#endif
unsigned AIActionTooDamaged::CanBeAttempted() {
    if(driver==nullptr)return 0;
    if(controls==nullptr)return 0;
    void* const current=driver;
    return TableOf<DriverTable>(current).damaged(current);
}
#if defined(__i386__)
unsigned AIActionTooDamaged::Start() {
    void* const current=owner;
    void* const part=stl::SortedFindValue8(static_cast<Owner*>(current)->registry,
                                         CodeAddress(0x004038e0));
    if(part==nullptr)return 0;
    return TableOf<ComponentTable>(part).start(part);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void AIActionTooDamaged::NeutralizeControls() {
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    asm volatile(
        "movl 0x4c(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tpushl $0\n\tcall *0x18(%%eax)\n\t"
        "movl 0x4c(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tpushl $0\n\tcall *0x1c(%%edx)\n\t"
        "movl 0x4c(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tpushl $0\n\tcall *0x14(%%eax)\n\t"
        "movl 0x4c(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tpushl $0\n\tcall *0x2c(%%edx)\n\t"
        "movl 0x4c(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tpushl $0\n\tcall *0x24(%%eax)"
        ::"S"(this)
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
#else
void AIActionTooDamaged::NeutralizeControls() {
    void* current = controls;
    TableOf<ControlTable>(current).neutral18(current, 0);
    current = controls;
    TableOf<ControlTable>(current).brake(current, 0);
    current = controls;
    TableOf<ControlTable>(current).neutral14(current, 0);
    current = controls;
    TableOf<ControlTable>(current).neutral2c(current, 0);
    current = controls;
    TableOf<ControlTable>(current).neutral24(current, 0);
}
#endif
unsigned AIActionTooDamaged::ReadDriverState() {
    void* const current=driver;
    return TableOf<DriverTable>(current).disabled(current);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned AIActionTooDamaged::MeasureSpeed(bool& low) {
#if defined(__i386__)
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    unsigned reply;
    asm volatile("movl 0x30(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tcall *0x54(%%eax)\n\t"
        "movl (%%eax),%%edx\n\tmovl %%eax,%%ecx\n\tcall *0x30(%%edx)\n\t"
        "fcomps %[limit]\n\tfnstsw %%ax\n\ttestb $1,%%ah"
        :"=a"(reply),"=@ccnz"(low):"S"(this),[limit]"m"(NFS_OBJ(earlySharedFloat2p5))
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return reply;
#else
    void* current = owner;
    void* body = TableOf<OwnerTable>(current).body(current);
    low = !(TableOf<BodyTable>(body).speed(body) >= 2.5);
    return 0;
#endif
}
void AIActionTooDamaged::PrepareSlowdown(too_damaged::Slowdown& result) {
    void* const current=controls;
    const auto* const table=&TableOf<ControlTable>(current);
    // Capture receiver and table before the front overwrites the original
    // incoming word. The actual brake slot is read only after that store.
    result.controls=current;
    result.table=table;
}
unsigned AIActionTooDamaged::Update(too_damaged::Slowdown& result) {
    result.controls=nullptr;
    NeutralizeControls();
    unsigned reply=ReadDriverState();
    if(static_cast<unsigned char>(reply)!=0)return reply;
    bool low;
    reply=MeasureSpeed(low);
    if(!low)PrepareSlowdown(result);
    return reply;
}
#if defined(__i386__)
namespace {
__attribute__((noipa)) void* CreateArgument(const volatile unsigned* owner) {
    return AIActionTooDamaged::Create(*owner);
}
__attribute__((noipa)) void* DeleteArgument(AIActionTooDamaged* self,const volatile unsigned* flags) {
    return self->Delete(*flags);
}
__attribute__((noipa)) unsigned UpdateArgument(AIActionTooDamaged* self,too_damaged::Slowdown* result) {
    return self->Update(*result);
}
}
void* __attribute__((noipa)) NFS_THISCALL ConstructTooDamaged_41fb80(
    void* self,void* const* owner,unsigned priority) {
    return AIActionTooDamaged::Construct(self,owner,priority);
}
void* NFS_THISCALL DestroyTooDamaged_41fc50(void* self) {
    return static_cast<AIActionTooDamaged*>(self)->Destroy();
}
unsigned NFS_THISCALL AttemptTooDamaged_406770(void* self,unsigned) {
    return static_cast<AIActionTooDamaged*>(self)->CanBeAttempted();
}
unsigned NFS_THISCALL RebindTooDamaged_411540(void* self,const volatile unsigned* kind) {
    return static_cast<AIActionTooDamaged*>(self)->Rebind(kind);
}
unsigned NFS_THISCALL StartTooDamaged_411570(void* self,unsigned) {
    return static_cast<AIActionTooDamaged*>(self)->Start();
}
__attribute__((naked)) unsigned NFS_THISCALL IdleTooDamaged_41fc00(void*) {
    asm volatile("xorb %al,%al\n\tret");
}
__attribute__((naked)) unsigned NFS_THISCALL FinishTooDamaged_406790(void*,unsigned) {
    asm volatile("ret $4");
}
__attribute__((naked)) unsigned NFS_THISCALL DebugTooDamaged_406820(void*) {
    asm volatile("ret");
}
__attribute__((naked)) void* CreateTooDamaged_41fc70(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"::"i"(&CreateArgument));
}
__attribute__((naked)) void* NFS_THISCALL DeleteTooDamaged_41fc20(void*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&DeleteArgument));
}
__attribute__((naked)) void* NFS_THISCALL AdjustTooDamaged_41fc10(void*,unsigned) {
    asm volatile("subl $8,%%ecx\n\tjmp %P0"::"i"(&DeleteTooDamaged_41fc20));
}
__attribute__((naked)) unsigned NFS_THISCALL UpdateTooDamaged_4067a0(void*,unsigned) {
    asm volatile(
        "subl $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\tmovl %%esp,%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "cmpl $0,(%%esp)\n\tjne 1f\n\t.cfi_remember_state\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4\n\t.cfi_restore_state\n\t"
        "1: movl (%%esp),%%ecx\n\tmovl 4(%%esp),%%eax\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tmovl $0x3e800000,4(%%esp)\n\tjmp *0x1c(%%eax)"
        ::"i"(&UpdateArgument));
}
}
NFS_BIND_CODE(0x0041fb80,nfs::ai::ConstructTooDamaged_41fb80);
NFS_DIAGNOSTIC_CODE(0x0041fb80,nfs::ai::ConstructTooDamaged_41fb80);
NFS_BIND_CODE(0x0041fc00,nfs::ai::IdleTooDamaged_41fc00);
NFS_DIAGNOSTIC_CODE(0x0041fc00,nfs::ai::IdleTooDamaged_41fc00);
NFS_BIND_CODE(0x0041fc10,nfs::ai::AdjustTooDamaged_41fc10);
NFS_DIAGNOSTIC_CODE(0x0041fc10,nfs::ai::AdjustTooDamaged_41fc10);
NFS_BIND_CODE(0x0041fc20,nfs::ai::DeleteTooDamaged_41fc20);
NFS_DIAGNOSTIC_CODE(0x0041fc20,nfs::ai::DeleteTooDamaged_41fc20);
NFS_BIND_CODE(0x0041fc50,nfs::ai::DestroyTooDamaged_41fc50);
NFS_DIAGNOSTIC_CODE(0x0041fc50,nfs::ai::DestroyTooDamaged_41fc50);
NFS_BIND_CODE(0x0041fc70,nfs::ai::CreateTooDamaged_41fc70);
NFS_DIAGNOSTIC_CODE(0x0041fc70,nfs::ai::CreateTooDamaged_41fc70);
NFS_BIND_CODE(0x00406770,nfs::ai::AttemptTooDamaged_406770);
NFS_DIAGNOSTIC_CODE(0x00406770,nfs::ai::AttemptTooDamaged_406770);
NFS_BIND_CODE(0x00411540,nfs::ai::RebindTooDamaged_411540);
NFS_DIAGNOSTIC_CODE(0x00411540,nfs::ai::RebindTooDamaged_411540);
NFS_BIND_CODE(0x00411570,nfs::ai::StartTooDamaged_411570);
NFS_DIAGNOSTIC_CODE(0x00411570,nfs::ai::StartTooDamaged_411570);
NFS_BIND_CODE(0x00406790,nfs::ai::FinishTooDamaged_406790);
NFS_DIAGNOSTIC_CODE(0x00406790,nfs::ai::FinishTooDamaged_406790);
NFS_BIND_CODE(0x00406820,nfs::ai::DebugTooDamaged_406820);
NFS_DIAGNOSTIC_CODE(0x00406820,nfs::ai::DebugTooDamaged_406820);
NFS_BIND_CODE(0x004067a0,nfs::ai::UpdateTooDamaged_4067a0);
NFS_DIAGNOSTIC_CODE(0x004067a0,nfs::ai::UpdateTooDamaged_4067a0);
#else
unsigned AIActionTooDamaged::ApplyBrakes() {
    too_damaged::Slowdown result;
    const unsigned reply = Update(result);
    if (result.controls != nullptr) return result.table->brake(result.controls, 0x3e800000u);
    return reply;
}
} // namespace nfs::ai
#endif

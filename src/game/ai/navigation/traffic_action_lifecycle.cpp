#include "game/memory/pools/fast_memory.h"
#include "game/ai/navigation/aiactiontraffic.h"
#include "game/ai/navigation/traffic_lifecycle_interfaces.h"
#include "game/ai/goals/aiaction.h"
#include "game/message/events/hermes_handler.h"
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
void StoreWord(void* address, unsigned word) {
    asm volatile("movl %1,%0" : "=m"(*static_cast<unsigned*>(address)) : "r"(word) : "memory");
}
// Credit starts after the listener word is pending. Subscription is captured
// before that same outgoing word is removed (411734..411745).
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned ReleaseListener(AIActionTraffic* action, volatile int* credit) {
    volatile unsigned anchor=0; asm volatile(""::"m"(anchor):"memory");
    unsigned subscription;
    asm volatile("leal 0x48(%%esi),%%eax\n\tpushl %%eax\n\t"
        "movl $0,(%%edi)\n\tcall " NFS_ASM_CODE(7307648) "\n\t"
        "movl 0x64(%%esi),%%eax\n\taddl $4,%%esp"
        : "=a"(subscription) : "S"(action), "D"(credit)
        : "ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return subscription;
}
// The accounted size/sign words span the allocator and vptr reloads.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ReleaseLevels(void* instance) {
    volatile unsigned anchor=0; asm volatile(""::"m"(anchor):"memory");
    asm volatile("movl %%esi,%%ecx\n\tcall " NFS_ASM_CODE(4564016) "\n\t"
        "pushl $0\n\tpushl $20\n\tcall %P[account]\n\t"
        "movl %[allocator],%%ecx\n\tmovl (%%ecx),%%eax\n\taddl $8,%%esp\n\t"
        "pushl $0\n\tpushl $20\n\tpushl %%esi\n\tcall *4(%%eax)"
        : : "S"(instance), [account]"i"(&memory::AttributeAllocation::AdjustAccountedBytes), [allocator]"m"(::nfs::memory::CurrentAttributeAllocatorSlot())
        : "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
void UnwindDestruction(void* payload) {
    auto& state=*static_cast<traffic::TrafficDestruction*>(payload);
    if(state.credit==0) {
        state.credit=-1;
        reinterpret_cast<AIAction*>(state.action)->Destroy();
    }
}
void DestroyTraffic(void* payload) {
    auto& state=*static_cast<traffic::TrafficDestruction*>(payload);
    auto* const action=state.action;
    StoreWord(&action->field_0,NFS_AT(rdata_00891000,0xc));
    StoreWord(&action->field_8,NFS_AT(rdata_00891000,4));
    action->listenerTable=NFS_AT(rdata_00891000);
    const unsigned subscription=ReleaseListener(action,&state.credit);
    if(subscription!=0) { message::Unsubscribe(subscription); action->subscription=0; }
    void* const levels=action->levels;
    if(levels!=nullptr) ReleaseLevels(levels);
    state.credit=-1;
    StoreWord(&action->field_0,NFS_AT(rdata_00890F94,8));
    StoreWord(&action->field_8,NFS_AT(rdata_00890F94));
    state.reply=sim::Sim_Object_Destruct(action);
}
struct TrafficAllocation {
    const volatile unsigned* actualOwner;
    void* storage;
    void* result;
    volatile int credit;
};
void UnwindAllocation(void* payload) {
    auto& state=*static_cast<TrafficAllocation*>(payload);
    if(state.credit==0) { state.credit=-1; ::nfs::memory::FastMem::ReleaseBlock(state.storage,0xb8); }
}
void AllocateTraffic(void* payload) {
    auto& state=*static_cast<TrafficAllocation*>(payload);
    state.storage=memory::PoolAlloc(0xb8,nullptr);
    state.credit=0;
    if(state.storage!=nullptr) {
        const unsigned owner=*state.actualOwner;
        state.result=Named<decltype(Construct_41fe30)>(&Construct_41fe30)(
            state.storage,reinterpret_cast<void* const*>(owner),0x3dcccccd);
    }
    state.credit=-1;
}
__attribute__((noipa)) void* CreateArgument(const volatile unsigned* cell) { return AIActionTraffic::Create(*cell); }
__attribute__((noipa)) void* DeleteArgument(AIActionTraffic* self,const volatile unsigned* cell) { return self->Delete(*cell); }
}
void* AIActionTraffic::Create(const volatile unsigned& actualOwner) {
    TrafficAllocation state{&actualOwner,nullptr,nullptr,-1};
    platform::RunWithRuntimeCleanup(AllocateTraffic,UnwindAllocation,&state);
    return state.result;
}
void* AIActionTraffic::Destroy() {
    traffic::TrafficDestruction state{this,-1,nullptr};
    platform::RunWithRuntimeCleanup(DestroyTraffic,UnwindDestruction,&state);
    return state.reply;
}
void* AIActionTraffic::Delete(const volatile unsigned& actualFlags) {
    Destroy();
    const unsigned char flags=*reinterpret_cast<const volatile unsigned char*>(&actualFlags);
    void* const storage=Opaque(static_cast<void*>(this));
    if((flags&1u)!=0 && storage!=nullptr) memory::FastMemFree(memory::kFastMem,storage,0xb8,nullptr);
    return this;
}
void* NFS_THISCALL DestroyTraffic_411700(void* self) { return static_cast<AIActionTraffic*>(self)->Destroy(); }
__attribute__((naked)) void* CreateTraffic_41ffd0(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"::"i"(&CreateArgument));
}
__attribute__((naked)) void* NFS_THISCALL DeleteTraffic_41ffa0(void*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&DeleteArgument));
}
__attribute__((naked)) void* NFS_THISCALL AdjustTraffic_4117c0(void*,unsigned) {
    asm volatile("subl $8,%%ecx\n\tjmp %P0"::"i"(&DeleteTraffic_41ffa0));
}
__attribute__((naked)) unsigned NFS_THISCALL FinishTraffic_406a60(void*,unsigned) { asm volatile("ret $4"); }
__attribute__((naked)) unsigned NFS_THISCALL DebugTraffic_406a80(void*) { asm volatile("ret"); }
}
NFS_BIND_CODE(0x00411700,nfs::ai::DestroyTraffic_411700);
NFS_DIAGNOSTIC_CODE(0x00411700,nfs::ai::DestroyTraffic_411700);
NFS_BIND_CODE(0x0041ffd0,nfs::ai::CreateTraffic_41ffd0);
NFS_DIAGNOSTIC_CODE(0x0041ffd0,nfs::ai::CreateTraffic_41ffd0);
NFS_BIND_CODE(0x0041ffa0,nfs::ai::DeleteTraffic_41ffa0);
NFS_DIAGNOSTIC_CODE(0x0041ffa0,nfs::ai::DeleteTraffic_41ffa0);
NFS_BIND_CODE(0x004117c0,nfs::ai::AdjustTraffic_4117c0);
NFS_DIAGNOSTIC_CODE(0x004117c0,nfs::ai::AdjustTraffic_4117c0);
NFS_BIND_CODE(0x00406a60,nfs::ai::FinishTraffic_406a60);
NFS_DIAGNOSTIC_CODE(0x00406a60,nfs::ai::FinishTraffic_406a60);
NFS_BIND_CODE(0x00406a80,nfs::ai::DebugTraffic_406a80);
NFS_DIAGNOSTIC_CODE(0x00406a80,nfs::ai::DebugTraffic_406a80);

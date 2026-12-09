#include "game/ai/ai_asset_names.h"
#include "game/ai/goals/aiactionjackknife.h"
#include "game/ai/goals/jack_knife_action_interfaces.h"
#include "game/ai/goals/aiaction.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/memory/legacy/memory.h"
#include "game/message/events/hermes_handler.h"
#include "platform/runtime_cleanup.h"
#include "core/hash.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::sim {void* NFS_THISCALL Sim_Object_Destruct(void*);}
namespace nfs::ai {
using namespace jackknife;
namespace {
template<class T> T& Global(unsigned p){return *reinterpret_cast<T*>(p);}
unsigned TypeWord(unsigned p){return *reinterpret_cast<const volatile unsigned*>(p);}
// The completed-base credit is armed while the first lookup word is pending.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* FindActorWithCredit(void* const* record,volatile int* credit) {
    void* reply;
    asm volatile("movl (%%esi),%%eax\n\tmovl 4(%%eax),%%ecx\n\t"
        "pushl $" NFS_ASM_CODE(4210912) "\n\tmovl $0,(%%edi)\n\tcall %P[find]"
        :"=a"(reply):"S"(record),"D"(credit),[find]"i"(&stl::SortedFindValue8)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return reply;
}
}
struct AIActionJackKnife::Construction {AIActionJackKnife* self;void* const* record;unsigned priority;volatile int credit;};
AIActionJackKnife* AIActionJackKnife::Construct(void* storage,void* const* record,unsigned priority) {
    Construction state{static_cast<AIActionJackKnife*>(storage),record,priority,-1};
    platform::RunWithRuntimeCleanup(ConstructBody,UnwindConstruction,&state);
    return state.self;
}
void AIActionJackKnife::UnwindConstruction(void* p) {
    auto& s=*static_cast<Construction*>(p);
    if(s.credit==0){s.credit=-1;reinterpret_cast<AIAction*>(s.self)->Destroy();}
}
void AIActionJackKnife::ConstructBody(void* p) {
    auto& s=*static_cast<Construction*>(p);
    AIAction::Initialize(s.self,reinterpret_cast<const unsigned*>(s.record),s.priority);
    s.self->table=NFS_AT(rdata_008913E4,0xe8);
    s.self->secondaryTable=NFS_AT(rdata_008913E4,0xe0);
    s.self->BindInterfaces(s);
    s.self->SubscribeToActor();
    s.self->pendingMessage=0;s.self->eventSent=0;s.credit=-1;
}
void AIActionJackKnife::BindInterfaces(Construction& s) {
    actor=FindActorWithCredit(s.record,&s.credit);
    void* current=*static_cast<void* const volatile*>(s.record);
    controls=stl::SortedFindValue8(static_cast<OwnerRecord*>(current)->registry,CodeAddress(0x403f90));
    current=*static_cast<void* const volatile*>(s.record);
    target=stl::SortedFindValue8(static_cast<OwnerRecord*>(current)->registry,CodeAddress(0x4040d0));
    current=*static_cast<void* const volatile*>(s.record);
    vehicle=stl::SortedFindValue8(static_cast<OwnerRecord*>(current)->registry,CodeAddress(0x404040));
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void AIActionJackKnife::SubscribeToActor() {
    void* const current=actor;
    void* held=TableOf<ActorTable>(current).owner(current);
    void* result;
    // Kind and the physical hash cell remain pending through HashString;
    // the hash is published only after the final three Post3 words exist.
    asm volatile("movl (%%ecx),%%edx\n\tcall *0x70(%%edx)\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tpushl $" NFS_ASM_AT(aiActionName, +0x0, 0x008912e4) "\n\t"
        "call %P[hash]\n\taddl $4,%%esp\n\tpushl $0\n\tpushl $%P[handler]\n\t"
        "pushl %%esi\n\tmovl %%eax,12(%%esp)\n\t"
        "call " NFS_ASM_CODE(4313632) "\n\taddl $20,%%esp"
        :"=a"(result),"+c"(held):"S"(this),[hash]"i"(&HashString),[handler]"i"(&MessageJackKnife_407390)
        :"edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    subscription=result;
}
struct AIActionJackKnife::Destruction {AIActionJackKnife* self;volatile int credit;void* result;};
void* AIActionJackKnife::Destroy() {
    Destruction state{this,-1,nullptr};
    platform::RunWithRuntimeCleanup(DestroyBody,UnwindDestruction,&state);
    return state.result;
}
void AIActionJackKnife::UnwindDestruction(void* p) {
    auto& s=*static_cast<Destruction*>(p);
    if(s.credit==0){s.credit=-1;reinterpret_cast<AIAction*>(s.self)->Destroy();}
}
void AIActionJackKnife::DestroyBody(void* p) {
    auto& s=*static_cast<Destruction*>(p);auto* self=s.self;
    self->table=NFS_AT(rdata_008913E4,0xe8);self->secondaryTable=NFS_AT(rdata_008913E4,0xe0);
    unsigned held=reinterpret_cast<unsigned>(self->subscription);
    asm volatile("":"+r"(held)::"memory");
    s.credit=0;
    if(held!=0)message::Unsubscribe(held);
    s.credit=-1;
    self->table=NFS_AT(rdata_00890F94,8);self->secondaryTable=NFS_AT(rdata_00890F94);
    s.result=sim::Sim_Object_Destruct(self);
}
void* AIActionJackKnife::Delete(const volatile unsigned& flags) {
    Destroy();
    const unsigned char actual=*reinterpret_cast<const volatile unsigned char*>(&flags);
    void* const storage=Opaque(static_cast<void*>(this));
    if((actual&1)!=0&&storage!=nullptr)memory::FastMemFree(memory::kFastMem,storage,0x64,nullptr);
    return this;
}
unsigned AIActionJackKnife::Rebind(const volatile unsigned& kind) {
    unsigned reply=kind;
    if(reply==TypeWord(NFS_AT(bss_009261B8))){
        void* const current=owner;
        void* found=stl::SortedFindValue8(static_cast<OwnerRecord*>(current)->registry,CodeAddress(0x403f90));
        controls=found;reply=reinterpret_cast<unsigned>(found);
    }
    unsigned secondKind=kind;
    // Native413D75 captures the actual token before the second global read.
    asm volatile("":"+r"(secondKind)::"memory");
    const unsigned secondType=TypeWord(NFS_AT(bss_0092C658));
    if(secondKind==secondType){
        void* const current=owner;
        void* found=stl::SortedFindValue8(static_cast<OwnerRecord*>(current)->registry,CodeAddress(0x404040));
        vehicle=found;reply=reinterpret_cast<unsigned>(found);
    }
    return reply;
}
unsigned AIActionJackKnife::OnMessage(void* const volatile& actualMessage,unsigned incomingReply) {
    void* const current=actor;
    if(current==nullptr)return incomingReply;
    void* const held=TableOf<ActorTable>(current).owner(current);
    void* const message=actualMessage;
    const unsigned wanted=*reinterpret_cast<const volatile unsigned*>(static_cast<unsigned char*>(message)+12);
    const unsigned reply=TableOf<OwnerTable>(held).key(held);
    if(wanted==reply)pendingMessage=1;
    return reply;
}
namespace {
__attribute__((noipa)) void* DeleteArgument(AIActionJackKnife* s,const volatile unsigned* f){return s->Delete(*f);}
__attribute__((noipa)) unsigned MessageArgument(AIActionJackKnife* s,void* const volatile* m,unsigned raw){return s->OnMessage(*m,raw);}
}
void* __attribute__((noipa)) NFS_THISCALL ConstructJackKnife_421cf0(void* s,void* const* o,unsigned p){return AIActionJackKnife::Construct(s,o,p);}
void* NFS_THISCALL DestroyJackKnife_421e50(void* s){return static_cast<AIActionJackKnife*>(s)->Destroy();}
unsigned NFS_THISCALL RebindJackKnife_413d50(void* s,const volatile unsigned* k){return static_cast<AIActionJackKnife*>(s)->Rebind(*k);}
__attribute__((naked)) unsigned char NFS_THISCALL IdleJackKnife_421de0(void*){asm volatile("xorb %al,%al\n\tret");}
__attribute__((naked)) void NFS_THISCALL StartJackKnife_421df0(void*,unsigned){asm volatile("ret $4");}
__attribute__((naked)) void NFS_THISCALL FinishJackKnife_421e00(void*,unsigned){asm volatile("ret $4");}
__attribute__((naked)) void* NFS_THISCALL DeleteJackKnife_421e20(void*,unsigned){
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&DeleteArgument));
}
__attribute__((naked)) void* NFS_THISCALL AdjustJackKnife_421e10(void*,unsigned){asm volatile("subl $8,%%ecx\n\tjmp %P0"::"i"(&DeleteJackKnife_421e20));}
__attribute__((naked)) unsigned NFS_THISCALL MessageJackKnife_407390(void*,void*) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $4"::"i"(&MessageArgument));
}
}
NFS_BIND_CODE(0x00421cf0,nfs::ai::ConstructJackKnife_421cf0);
NFS_DIAGNOSTIC_CODE(0x00421cf0,nfs::ai::ConstructJackKnife_421cf0);
NFS_BIND_CODE(0x00421e50,nfs::ai::DestroyJackKnife_421e50);
NFS_DIAGNOSTIC_CODE(0x00421e50,nfs::ai::DestroyJackKnife_421e50);
NFS_BIND_CODE(0x00413d50,nfs::ai::RebindJackKnife_413d50);
NFS_DIAGNOSTIC_CODE(0x00413d50,nfs::ai::RebindJackKnife_413d50);
NFS_BIND_CODE(0x00421de0,nfs::ai::IdleJackKnife_421de0);
NFS_DIAGNOSTIC_CODE(0x00421de0,nfs::ai::IdleJackKnife_421de0);
NFS_BIND_CODE(0x00421df0,nfs::ai::StartJackKnife_421df0);
NFS_DIAGNOSTIC_CODE(0x00421df0,nfs::ai::StartJackKnife_421df0);
NFS_BIND_CODE(0x00421e00,nfs::ai::FinishJackKnife_421e00);
NFS_DIAGNOSTIC_CODE(0x00421e00,nfs::ai::FinishJackKnife_421e00);
NFS_BIND_CODE(0x00421e20,nfs::ai::DeleteJackKnife_421e20);
NFS_DIAGNOSTIC_CODE(0x00421e20,nfs::ai::DeleteJackKnife_421e20);
NFS_BIND_CODE(0x00421e10,nfs::ai::AdjustJackKnife_421e10);
NFS_DIAGNOSTIC_CODE(0x00421e10,nfs::ai::AdjustJackKnife_421e10);
NFS_BIND_CODE(0x00407390,nfs::ai::MessageJackKnife_407390);
NFS_DIAGNOSTIC_CODE(0x00407390,nfs::ai::MessageJackKnife_407390);

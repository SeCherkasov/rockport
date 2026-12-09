#include "game/memory/pools/fast_memory.h"
#include "game/ai/goals/aiactionram.h"
#include "game/ai/goals/ram_action_interfaces.h"
#include "game/ai/goals/aiaction.h"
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
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using namespace ram;

bool AtMostZero(long double value) {
    unsigned char result;
    asm volatile("fcomps %[zero]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tsetnp %[result]"
        :[result]"=qm"(result):"t"(value),[zero]"m"(NFS_OBJ(sharedFloatZero))
        :"eax","st","cc","memory");
    return result!=0;
}

struct Construction { AIActionRam* action; void* const* owner; unsigned priority; volatile int credit; };
// 4216AF..6BC: the first key is physically pending when credit0 is stored.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* FindControlsWithCredit(void* const* owner,volatile int* credit) {
    void* result;
    asm volatile("movl (%%esi),%%eax\n\tmovl 4(%%eax),%%ecx\n\t"
        "pushl $" NFS_ASM_CODE(4210576) "\n\tmovl $0,(%%edi)\n\tcall %P[find]"
        :"=a"(result):"S"(owner),"D"(credit),[find]"i"(&stl::SortedFindValue8)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return result;
}
void UnwindConstruction(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    if(state.credit==0){state.credit=-1;reinterpret_cast<AIAction*>(state.action)->Destroy();}
}
void ConstructRam(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    AIAction::Initialize(state.action,reinterpret_cast<const unsigned*>(state.owner),state.priority);
    state.action->table=NFS_AT(rdata_008913E4,8);
    state.action->secondaryTable=NFS_AT(rdata_008913E4);
    state.action->BindOwner(state.owner,state.credit);
    state.action->AssignAlternatingSide();
    state.credit=-1;
}
struct Factory { const unsigned* ownerCell; void* allocation; void* result; volatile int credit; };
void UnwindFactory(void* payload) {
    auto& state=*static_cast<Factory*>(payload);
    if(state.credit==0){state.credit=-1;::nfs::memory::FastMem::ReleaseBlock(state.allocation,0x68);}
}
void ConstructAllocation(void* payload) {
    auto& state=*static_cast<Factory*>(payload);
    state.allocation=memory::PoolAlloc(0x68,nullptr);
    state.credit=0;
    if(state.allocation!=nullptr){
        const unsigned owner=*static_cast<const volatile unsigned*>(state.ownerCell);
        state.result=AIActionRam::Construct(state.allocation,reinterpret_cast<void* const*>(owner),0x3dcccccdu);
    }
    state.credit=-1;
}
}

AIActionRam* AIActionRam::Construct(void* storage,void* const* owner,unsigned priority) {
    Construction state{static_cast<AIActionRam*>(storage),owner,priority,-1};
    platform::RunWithRuntimeCleanup(ConstructRam,UnwindConstruction,&state);
    return state.action;
}
void AIActionRam::BindOwner(void* const* record,volatile int& credit) {
    controls=FindControlsWithCredit(record,&credit);
    auto find=[record](unsigned key){
        auto* const holder=static_cast<ActionOwner*>(*reinterpret_cast<void* const volatile*>(record));
        return stl::SortedFindValue8(holder->registry,key);
    };
    vehicle=find(CodeAddress(0x00403700));
    seekOffsets=find(CodeAddress(0x004038e0));
    speedController=find(CodeAddress(0x004040e0));
    part=find(CodeAddress(0x00404010));
    void* const holder=*reinterpret_cast<void* const volatile*>(record);
    rigidBody=TableOf<MoverTable>(holder).body(holder);
}
void AIActionRam::AssignAlternatingSide() {
    const unsigned next=NFS_OBJ(data_0090D984)+1u;
    NFS_OBJ(data_0090D984)=next;
    alternatingSide=static_cast<unsigned char>(next&1u);
}
void* AIActionRam::Destroy() {
    table=NFS_AT(rdata_00890F94,8);
    secondaryTable=NFS_AT(rdata_00890F94);
    return sim::Sim_Object_Destruct(this);
}
void* AIActionRam::Create(const unsigned& owner) {
    Factory state{&owner,nullptr,nullptr,-1};
    platform::RunWithRuntimeCleanup(ConstructAllocation,UnwindFactory,&state);
    return state.result;
}
void* AIActionRam::Delete(const unsigned& flags) {
    Destroy();
    const unsigned char actual=*reinterpret_cast<const volatile unsigned char*>(&flags);
    void* const storage=Opaque(static_cast<void*>(this));
    if((actual&1u)!=0&&storage!=nullptr)memory::FastMemFree(memory::kFastMem,storage,0x68,nullptr);
    return this;
}
void AIActionRam::RebindInterfaces(const unsigned* kind) {
    // 413542 captures the pointer once; its word is reread after each lookup.
    const auto actual=static_cast<const volatile unsigned*>(kind);
    auto find=[this](unsigned key){
        auto* const holder=static_cast<ActionOwner*>(owner);
        return stl::SortedFindValue8(holder->registry,key);
    };
    if(*actual==NFS_OBJ(bss_009261B8))controls=find(CodeAddress(0x00403f90));
    if(*actual==NFS_OBJ(bss_0092C5E0))rigidBody=find(CodeAddress(0x004039f0));
    if(*actual==NFS_OBJ(bss_0092C5A0))part=find(CodeAddress(0x00404010));
}
void AIActionRam::InitializeSpeedLimit() {
    void* const probe=vehicle;
    if(AtMostZero(TableOf<VehicleTable>(probe).stopGate(probe))){
        void* const sink=speedController;
        TableOf<SpeedTable>(sink).limit(sink,0x41d6930c);
    }
    void* const sink=speedController;
    const long double value=TableOf<SpeedTable>(sink).current(sink);
    asm volatile("fstps %0":"=m"(limitedSpeed):"t"(value):"st","memory");
}
unsigned AIActionRam::IsVehicleActive() {
    void* current=vehicle;
    unsigned reply=TableOf<VehicleTable>(current).active(current);
    if(static_cast<unsigned char>(reply)==0)return reply;
    current=vehicle;reply=TableOf<VehicleTable>(current).enabled(current);
    return (reply&0xffffff00u)|(static_cast<unsigned char>(reply)!=0?1u:0u);
}
unsigned AIActionRam::IsTargetClearOrInactive() {
    void* current=vehicle;
    auto* target=static_cast<TargetRecord*>(TableOf<VehicleTable>(current).target(current));
    unsigned reply=reinterpret_cast<unsigned>(target);
    if(target->obstructed==0)return (reply&0xffffff00u)|1u;
    current=vehicle;reply=TableOf<VehicleTable>(current).active(current);
    if(static_cast<unsigned char>(reply)==0)return (reply&0xffffff00u)|1u;
    current=vehicle;reply=TableOf<VehicleTable>(current).enabled(current);
    return (reply&0xffffff00u)|(static_cast<unsigned char>(reply)==0?1u:0u);
}

namespace {
__attribute__((noipa)) void* CreateArgument(const unsigned* owner) { return AIActionRam::Create(*owner); }
__attribute__((noipa)) void* DeleteArgument(AIActionRam* action,const unsigned* flags) { return action->Delete(*flags); }
}
void* NFS_THISCALL ConstructRam_421670(void* self,void* const* owner,unsigned priority) { return AIActionRam::Construct(self,owner,priority); }
void* NFS_THISCALL DestroyRam_421780(void* self) { return static_cast<AIActionRam*>(self)->Destroy(); }
__attribute__((naked)) void* CreateRam_4217a0(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"::"i"(&CreateArgument));
}
__attribute__((naked)) void* NFS_THISCALL DeleteRam_421750(void*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&DeleteArgument));
}
__attribute__((naked)) void* NFS_THISCALL DeleteRamFace_421740(void*,unsigned) {
    asm volatile("subl $8,%%ecx\n\tjmp %P0"::"i"(&DeleteRam_421750));
}
void NFS_THISCALL RebindRam_413540(void* self,const unsigned* kind) { static_cast<AIActionRam*>(self)->RebindInterfaces(kind); }
void NFS_THISCALL StartRam_4135b0(void* self,unsigned) { static_cast<AIActionRam*>(self)->InitializeSpeedLimit(); }
unsigned NFS_THISCALL ActiveRam_406f10(void* self) { return static_cast<AIActionRam*>(self)->IsVehicleActive(); }
unsigned NFS_THISCALL ClearOrInactiveRam_406f80(void* self) { return static_cast<AIActionRam*>(self)->IsTargetClearOrInactive(); }
}

NFS_BIND_CODE(0x00406f10,nfs::ai::ActiveRam_406f10);
NFS_DIAGNOSTIC_CODE(0x00406f10,nfs::ai::ActiveRam_406f10);
NFS_BIND_CODE(0x00406f80,nfs::ai::ClearOrInactiveRam_406f80);
NFS_DIAGNOSTIC_CODE(0x00406f80,nfs::ai::ClearOrInactiveRam_406f80);
NFS_BIND_CODE(0x00413540,nfs::ai::RebindRam_413540);
NFS_DIAGNOSTIC_CODE(0x00413540,nfs::ai::RebindRam_413540);
NFS_BIND_CODE(0x004135b0,nfs::ai::StartRam_4135b0);
NFS_DIAGNOSTIC_CODE(0x004135b0,nfs::ai::StartRam_4135b0);
NFS_BIND_CODE(0x00421670,nfs::ai::ConstructRam_421670);
NFS_DIAGNOSTIC_CODE(0x00421670,nfs::ai::ConstructRam_421670);
NFS_BIND_CODE(0x00421740,nfs::ai::DeleteRamFace_421740);
NFS_DIAGNOSTIC_CODE(0x00421740,nfs::ai::DeleteRamFace_421740);
NFS_BIND_CODE(0x00421750,nfs::ai::DeleteRam_421750);
NFS_DIAGNOSTIC_CODE(0x00421750,nfs::ai::DeleteRam_421750);
NFS_BIND_CODE(0x00421780,nfs::ai::DestroyRam_421780);
NFS_DIAGNOSTIC_CODE(0x00421780,nfs::ai::DestroyRam_421780);
NFS_BIND_CODE(0x004217a0,nfs::ai::CreateRam_4217a0);
NFS_DIAGNOSTIC_CODE(0x004217a0,nfs::ai::CreateRam_4217a0);

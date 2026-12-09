#include "game/memory/pools/fast_memory.h"
#include "game/ai/pursuit/aiactionpursuitoffroad.h"
#include "game/ai/pursuit/offroad_action_interfaces.h"
#include "game/ai/goals/aiaction.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::sim {void* NFS_THISCALL Sim_Object_Destruct(void*);}
namespace nfs::world {void NFS_THISCALL ResetCookieTrail_774230(void*);}
namespace nfs::sweep04 {void NFS_THISCALL WRoadNav_SetCookieTrail(void*,unsigned char);}
namespace nfs::ai {
namespace {
using namespace offroad_action;
template<class T> T& Global(unsigned p) {return *reinterpret_cast<T*>(p);}
void StoreWord(void* p,unsigned word) {asm volatile("movl %1,%0":"=m"(*static_cast<unsigned*>(p)):"r"(word):"memory");}
void* LookupRecord(void* const* record,unsigned key) {
    void* const current=*static_cast<void* const volatile*>(record);
    return stl::SortedFindValue8(static_cast<Owner*>(current)->registry,key);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* FindActorWithCredit(void* const* record,volatile int* credit) {
    volatile unsigned anchor=0;asm volatile(""::"m"(anchor):"memory");
    void* found;
    asm volatile("movl (%%esi),%%eax\n\tmovl 4(%%eax),%%ecx\n\tpushl $" NFS_ASM_CODE(4208384) "\n\t"
        "movl $0,(%%edi)\n\tcall %P[find]"
        :"=a"(found):"S"(record),"D"(credit),[find]"i"(&stl::SortedFindValue8)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return found;
}
struct Allocation {const volatile unsigned* actualOwner;void* storage;void* result;volatile int credit;};
void UnwindAllocation(void* payload) {
    auto& s=*static_cast<Allocation*>(payload);
    if(s.credit==0) {s.credit=-1;::nfs::memory::FastMem::ReleaseBlock(s.storage,0xc0);}
}
void AllocateBody(void* payload) {
    auto& s=*static_cast<Allocation*>(payload);
    s.storage=memory::PoolAlloc(0xc0,nullptr);s.credit=0;
    if(s.storage!=nullptr) {
        const unsigned owner=*s.actualOwner;
        s.result=AIActionPursuitOffRoad::Construct(s.storage,reinterpret_cast<void* const*>(owner),0x3c23d70a);
    }
    s.credit=-1;
}
}
struct AIActionPursuitOffRoad::Construction {AIActionPursuitOffRoad* self;void* const* record;unsigned priority;volatile int credit;};
AIActionPursuitOffRoad* AIActionPursuitOffRoad::Construct(void* storage,void* const* record,unsigned priority) {
    Construction s{static_cast<AIActionPursuitOffRoad*>(storage),record,priority,-1};
    platform::RunWithRuntimeCleanup(ConstructBody,UnwindConstruction,&s);return s.self;
}
void AIActionPursuitOffRoad::ConstructBody(void* payload) {
    auto& s=*static_cast<Construction*>(payload);auto* const self=s.self;
    AIAction::Initialize(self,reinterpret_cast<const unsigned*>(s.record),s.priority);
    StoreWord(&self->field_0,NFS_AT(rdata_00891304,8));StoreWord(&self->field_8,NFS_AT(rdata_00891304));
    StoreWord(&self->field_a8,0);StoreWord(&self->field_ac,0);
    self->BindInterfaces(s);self->AssignAlternatingSide();s.credit=-1;
}
void AIActionPursuitOffRoad::UnwindConstruction(void* payload) {
    auto& s=*static_cast<Construction*>(payload);
    if(s.credit==0) {s.credit=-1;reinterpret_cast<AIAction*>(s.self)->Destroy();}
}
void AIActionPursuitOffRoad::BindInterfaces(Construction& s) {
    vehicleAI=FindActorWithCredit(s.record,&s.credit);
    pursuitAI=LookupRecord(s.record,CodeAddress(0x004038e0));
    vehicle=LookupRecord(s.record,CodeAddress(0x004040e0));
    *static_cast<void* volatile*>(&field_58)=LookupRecord(s.record,CodeAddress(0x00404010));
    input=LookupRecord(s.record,CodeAddress(0x00403f90));
    void* const current=*static_cast<void* const volatile*>(s.record);
    rigidBody=TableOf<OwnerTable>(current).body(current);
}
void AIActionPursuitOffRoad::AssignAlternatingSide() {
    unsigned counter=Global<const volatile unsigned>(NFS_AT(data_0090D97C));
    ++counter;Global<volatile unsigned>(NFS_AT(data_0090D97C))=counter;
    const unsigned char side=static_cast<unsigned char>(counter&1u);
    asm volatile("movb %1,%0":"=m"(field_b4):"q"(side):"memory");
    asm volatile("movb $0,%0":"=m"(field_bc)::"memory");
    StoreWord(&countdownWord,0xbf800000);
}
void* AIActionPursuitOffRoad::Create(const volatile unsigned& actualOwner) {
    Allocation s{&actualOwner,nullptr,nullptr,-1};platform::RunWithRuntimeCleanup(AllocateBody,UnwindAllocation,&s);return s.result;
}
void* AIActionPursuitOffRoad::Destroy() {
    StoreWord(&field_0,NFS_AT(rdata_00890F94,8));StoreWord(&field_8,NFS_AT(rdata_00890F94));
    return sim::Sim_Object_Destruct(this);
}
void* AIActionPursuitOffRoad::Delete(const volatile unsigned& actualFlags) {
    Destroy();const auto flags=*reinterpret_cast<const volatile unsigned char*>(&actualFlags);
    void* const storage=Opaque(static_cast<void*>(this));
    if((flags&1u)!=0&&storage!=nullptr)memory::FastMemFree(memory::kFastMem,storage,0xc0,nullptr);
    return this;
}
unsigned AIActionPursuitOffRoad::Rebind(const volatile unsigned* kind) {
    unsigned first=*kind;asm volatile("":"+r"(first)::"memory");unsigned reply=first;
    if(first==Global<const volatile unsigned>(NFS_AT(bss_0092C5E0))) {
        void* const current=owner;void* const found=stl::SortedFindValue8(static_cast<Owner*>(current)->registry,CodeAddress(0x004039f0));
        rigidBody=found;reply=reinterpret_cast<unsigned>(found);
    }
    unsigned second=*kind;asm volatile("":"+r"(second)::"memory");
    if(second==Global<const volatile unsigned>(NFS_AT(bss_0092C5A0))) {
        void* const current=owner;void* const found=stl::SortedFindValue8(static_cast<Owner*>(current)->registry,CodeAddress(0x00404010));
        *static_cast<void* volatile*>(&field_58)=found;reply=reinterpret_cast<unsigned>(found);
    }
    return reply;
}
unsigned AIActionPursuitOffRoad::CanBeAttempted() {
    if(vehicleAI==nullptr)return 0;if(pursuitAI==nullptr)return 0;
    if(*static_cast<void* const volatile*>(&field_58)==nullptr)return 0;if(rigidBody==nullptr)return 0;
    void* const current=pursuitAI;const unsigned reply=TableOf<PursuitTable>(current).unavailable(current);
    if(static_cast<unsigned char>(reply)!=0)return reply&0xffffff00u;
    const unsigned reach=ChaseReach();return (reach&0xffffff00u)|(static_cast<unsigned char>(reach)!=0?1u:0u);
}
unsigned AIActionPursuitOffRoad::IsIdle() {
    void* const current=vehicleAI;void* const result=TableOf<ActorTable>(current).target(current);
    if(static_cast<Target*>(result)->inactive==0)return (reinterpret_cast<unsigned>(result)&0xffffff00u)|1u;
    const unsigned reach=ChaseReach();return (reach&0xffffff00u)|(static_cast<unsigned char>(reach)==0?1u:0u);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void AIActionPursuitOffRoad::ConfigureInitialSpeed() {
    volatile unsigned anchor=0;asm volatile(""::"m"(anchor):"memory");
    asm volatile("movl 0x48(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tcall *0x84(%%eax)\n\t"
        "fcomps %[zero]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tjp 1f\n\t"
        "movl 0x50(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tpushl $0x41d6930c\n\tcall *0x94(%%edx)\n\t1:"
        ::"S"(this),[zero]"m"(NFS_OBJ(sharedFloatZero))
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void AIActionPursuitOffRoad::BeginRoadNavigation() {
    volatile unsigned anchor=0;asm volatile(""::"m"(anchor):"memory");
    asm volatile("movl 0x48(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tcall *0x48(%%eax)\n\t"
        "movl %%eax,%%edi\n\tpushl $1\n\tmovl %%edi,%%ecx\n\t"
        "movl $2,0x78(%%edi)\n\tmovl $3,0x80(%%edi)\n\tcall %P[trail]\n\t"
        "movl %%edi,%%ecx\n\tcall %P[reset]\n\t"
        "movl 0x48(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tpushl $1\n\tcall *0x50(%%edx)"
        ::"S"(this),[trail]"i"(&sweep04::WRoadNav_SetCookieTrail),[reset]"i"(&world::ResetCookieTrail_774230)
        :"eax","ecx","edx","edi","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void AIActionPursuitOffRoad::InitializePursuitHistory() {
    volatile unsigned rounded;
    asm volatile("movl 0x48(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tcall *0x64(%%eax)\n\t"
        "movl 0x1c(%%eax),%%ecx\n\ttestl %%ecx,%%ecx\n\tjz 1f\n\t"
        "movl (%%ecx),%%edx\n\tcall *0x54(%%edx)\n\tmovl (%%eax),%%edx\n\tmovl %%eax,%%ecx\n\tcall *0x30(%%edx)\n\tjmp 2f\n\t"
        "1: flds %[zero]\n\t2: movl $0,0xac(%%esi)\n\tfsts %[rounded]\n\t"
        "movl %[rounded],%%eax\n\tfstps 0xa4(%%esi)\n\tmovl $0,0xa8(%%esi)\n\t"
        "movl %%eax,0x64(%%esi)\n\tmovl %%eax,0x68(%%esi)\n\tmovl %%eax,0x6c(%%esi)\n\t"
        "movl %%eax,0x70(%%esi)\n\tmovl %%eax,0x74(%%esi)\n\tmovl %%eax,0x78(%%esi)\n\tmovl %%eax,0x7c(%%esi)\n\t"
        "movl %%eax,0x80(%%esi)\n\tmovl %%eax,0x84(%%esi)\n\tmovl %%eax,0x88(%%esi)\n\tmovl %%eax,0x8c(%%esi)\n\t"
        "movl %%eax,0x90(%%esi)\n\tmovl %%eax,0x94(%%esi)\n\tmovl %%eax,0x98(%%esi)\n\tmovl %%eax,0x9c(%%esi)\n\tmovl %%eax,0xa0(%%esi)"
        :[rounded]"=m"(rounded):"S"(this),[zero]"m"(NFS_OBJ(sharedFloatZero))
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned AIActionPursuitOffRoad::PublishSpeedLimit() {
    volatile unsigned anchor=0;asm volatile(""::"m"(anchor):"memory");unsigned reply;
    asm volatile("movl 0x50(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tcall *0x90(%%edx)\n\tfstps 0xb0(%%esi)"
        :"=a"(reply):"S"(this):"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");return reply;
}
unsigned AIActionPursuitOffRoad::Start() {ConfigureInitialSpeed();BeginRoadNavigation();InitializePursuitHistory();return PublishSpeedLimit();}
namespace {
__attribute__((noipa)) void* CreateArgument(const volatile unsigned* p) {return AIActionPursuitOffRoad::Create(*p);}
__attribute__((noipa)) void* DeleteArgument(AIActionPursuitOffRoad* self,const volatile unsigned* p) {return self->Delete(*p);}
}
void* __attribute__((noipa)) NFS_THISCALL ConstructOffRoad_420240(void* self,void* const* record,unsigned priority) {return AIActionPursuitOffRoad::Construct(self,record,priority);}
void* NFS_THISCALL DestroyOffRoad_420370(void* self) {return static_cast<AIActionPursuitOffRoad*>(self)->Destroy();}
unsigned NFS_THISCALL RebindOffRoad_411f90(void* self,const volatile unsigned* kind) {return static_cast<AIActionPursuitOffRoad*>(self)->Rebind(kind);}
unsigned NFS_THISCALL AttemptOffRoad_412180(void* self,unsigned) {return static_cast<AIActionPursuitOffRoad*>(self)->CanBeAttempted();}
unsigned NFS_THISCALL IdleOffRoad_4121d0(void* self) {return static_cast<AIActionPursuitOffRoad*>(self)->IsIdle();}
unsigned NFS_THISCALL StartOffRoad_412200(void* self,unsigned) {return static_cast<AIActionPursuitOffRoad*>(self)->Start();}
__attribute__((naked)) unsigned NFS_THISCALL FinishOffRoad_406b60(void*,unsigned) {asm volatile("ret $4");}
__attribute__((naked)) unsigned NFS_THISCALL DebugOffRoad_406db0(void*) {asm volatile("ret");}
__attribute__((naked)) void* CreateOffRoad_420390(unsigned) {asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"::"i"(&CreateArgument));}
__attribute__((naked)) void* NFS_THISCALL DeleteOffRoad_420340(void*,unsigned) {asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&DeleteArgument));}
__attribute__((naked)) void* NFS_THISCALL AdjustOffRoad_420330(void*,unsigned) {asm volatile("subl $8,%%ecx\n\tjmp %P0"::"i"(&DeleteOffRoad_420340));}
}
NFS_BIND_CODE(0x00420240,nfs::ai::ConstructOffRoad_420240);
NFS_DIAGNOSTIC_CODE(0x00420240,nfs::ai::ConstructOffRoad_420240);
NFS_BIND_CODE(0x00420370,nfs::ai::DestroyOffRoad_420370);
NFS_DIAGNOSTIC_CODE(0x00420370,nfs::ai::DestroyOffRoad_420370);
NFS_BIND_CODE(0x00411f90,nfs::ai::RebindOffRoad_411f90);
NFS_DIAGNOSTIC_CODE(0x00411f90,nfs::ai::RebindOffRoad_411f90);
NFS_BIND_CODE(0x00412180,nfs::ai::AttemptOffRoad_412180);
NFS_DIAGNOSTIC_CODE(0x00412180,nfs::ai::AttemptOffRoad_412180);
NFS_BIND_CODE(0x004121d0,nfs::ai::IdleOffRoad_4121d0);
NFS_DIAGNOSTIC_CODE(0x004121d0,nfs::ai::IdleOffRoad_4121d0);
NFS_BIND_CODE(0x00412200,nfs::ai::StartOffRoad_412200);
NFS_DIAGNOSTIC_CODE(0x00412200,nfs::ai::StartOffRoad_412200);
NFS_BIND_CODE(0x00406b60,nfs::ai::FinishOffRoad_406b60);
NFS_DIAGNOSTIC_CODE(0x00406b60,nfs::ai::FinishOffRoad_406b60);
NFS_BIND_CODE(0x00406db0,nfs::ai::DebugOffRoad_406db0);
NFS_DIAGNOSTIC_CODE(0x00406db0,nfs::ai::DebugOffRoad_406db0);
NFS_BIND_CODE(0x00420390,nfs::ai::CreateOffRoad_420390);
NFS_DIAGNOSTIC_CODE(0x00420390,nfs::ai::CreateOffRoad_420390);
NFS_BIND_CODE(0x00420340,nfs::ai::DeleteOffRoad_420340);
NFS_DIAGNOSTIC_CODE(0x00420340,nfs::ai::DeleteOffRoad_420340);
NFS_BIND_CODE(0x00420330,nfs::ai::AdjustOffRoad_420330);
NFS_DIAGNOSTIC_CODE(0x00420330,nfs::ai::AdjustOffRoad_420330);

#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/memory/pools/fast_memory.h"
#include "game/ai/goals/aiactiongetunstuck.h"
#include "game/ai/goals/get_unstuck_action_interfaces.h"
#include "game/ai/goals/aiaction.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::sim {void* NFS_THISCALL Sim_Object_Destruct(void*);}
namespace nfs::sweep06 {long double Distance_4100a0(const float*,const float*);}
namespace nfs::ai {
namespace {
using namespace unstuck;
template<class T> T& Global(unsigned address) {return *reinterpret_cast<T*>(address);}
void StoreElapsed(AIActionGetUnstuck* self,unsigned word) {
    asm volatile("movl %1,%0":"=m"(self->elapsed):"r"(word):"memory");
}
unsigned FalseByte(unsigned reply) {return reply&0xffffff00u;}
struct Construction {AIActionGetUnstuck* self;void* const* owner;unsigned priority;volatile int credit;};
// 41FD24..2D: the key is already pending when the completed-base credit arms.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* BindMeterWithCredit(void* const* record,volatile int* credit) {
    void* result;
    asm volatile("movl (%%esi),%%eax\n\tmovl 4(%%eax),%%ecx\n\t"
        "pushl $" NFS_ASM_CODE(4210576) "\n\tmovl $0,(%%edi)\n\tcall %P[find]"
        :"=a"(result):"S"(record),"D"(credit),[find]"i"(&stl::SortedFindValue8)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return result;
}
void UnwindConstruction(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    if(state.credit==0){state.credit=-1;reinterpret_cast<AIAction*>(state.self)->Destroy();}
}
void ConstructBody(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    AIAction::Initialize(state.self,reinterpret_cast<const unsigned*>(state.owner),state.priority);
    state.self->table=NFS_AT(rdata_0089125C,0x64);
    state.self->secondaryTable=NFS_AT(rdata_0089125C,0x5c);
    StoreElapsed(state.self,0);
    state.self->meter=BindMeterWithCredit(state.owner,&state.credit);
    state.credit=-1;
}
struct Allocation {const unsigned* ownerCell;void* storage;void* result;volatile int credit;};
void UnwindAllocation(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    if(state.credit==0){state.credit=-1;::nfs::memory::FastMem::ReleaseBlock(state.storage,0x5c);}
}
void AllocateBody(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    state.storage=memory::PoolAlloc(0x5c,nullptr);
    state.credit=0;
    if(state.storage!=nullptr){
        const unsigned owner=*static_cast<const volatile unsigned*>(state.ownerCell);
        state.result=AIActionGetUnstuck::Construct(state.storage,reinterpret_cast<void* const*>(owner),0x3f800000);
    }
    state.credit=-1;
}
// FNSTSW overwrites AX only. The provider's upper sixteen bits are a real
// part of the original raw reply, even on a false-byte exit.
template<unsigned Offset> unsigned CompareMeterReading(void* reading) {
    unsigned reply=reinterpret_cast<unsigned>(reading);
    asm volatile("flds %c[offset](%%eax)\n\tfcomps %[half]\n\tfnstsw %%ax"
        :"+a"(reply):[offset]"i"(Offset),[half]"m"(NFS_OBJ(earlySharedFloatHalf))
        :"cc","memory","st");
    return reply;
}
}
AIActionGetUnstuck* AIActionGetUnstuck::Construct(void* storage,void* const* owner,unsigned priority) {
    Construction state{static_cast<AIActionGetUnstuck*>(storage),owner,priority,-1};
    platform::RunWithRuntimeCleanup(ConstructBody,UnwindConstruction,&state);
    return state.self;
}
void* AIActionGetUnstuck::Create(const unsigned& actualOwner) {
    Allocation state{&actualOwner,nullptr,nullptr,-1};
    platform::RunWithRuntimeCleanup(AllocateBody,UnwindAllocation,&state);
    return state.result;
}
void* AIActionGetUnstuck::Destroy() {
    table=NFS_AT(rdata_00890F94,8);
    secondaryTable=NFS_AT(rdata_00890F94);
    return sim::Sim_Object_Destruct(this);
}
void* AIActionGetUnstuck::Delete(const unsigned& actualFlags) {
    Destroy();
    const unsigned char flags=*reinterpret_cast<const volatile unsigned char*>(&actualFlags);
    void* const storage=Opaque(static_cast<void*>(this));
    if((flags&1u)!=0&&storage!=nullptr)memory::FastMemFree(memory::kFastMem,storage,0x5c,nullptr);
    return this;
}
unsigned AIActionGetUnstuck::Rebind(const unsigned* kind) {
    unsigned reply=reinterpret_cast<unsigned>(kind);
    const unsigned key=*static_cast<const volatile unsigned*>(kind);
    if(key==NFS_OBJ(bss_009261B8)){
        auto* const current=static_cast<Owner*>(owner);
        void* const found=stl::SortedFindValue8(current->registry,CodeAddress(0x00403f90));
        meter=found;reply=reinterpret_cast<unsigned>(found);
    }
    return reply;
}
unsigned AIActionGetUnstuck::IsIdle() {
    void* const current=driver;
    return static_cast<unsigned char>(TableOf<DriverTable>(current).occupied(current))==0?1u:0u;
}
unsigned AIActionGetUnstuck::Update() {
    void* current=driver;
    TableOf<DriverTable>(current).speed(current,0x41700000);
    current=driver;TableOf<DriverTable>(current).releaseBrake(current);
    current=driver;return TableOf<DriverTable>(current).drive(current);
}
struct AIActionGetUnstuck::Attempt {
    unsigned place[3];
    unsigned reply;
    unsigned next; // 0: remember; 1: wait; 2: recover.
    unsigned char answer;
    void* firstMeter;
    const unstuck::MeterTable* firstTable;
};
void AIActionGetUnstuck::ReadPose(Attempt& state) {
    void* const pose=owner;
    const unsigned* const point=TableOf<OwnerTable>(pose).place(pose);
    unsigned x,y,z;
    asm volatile("movl (%%esi),%%eax\n\tmovl 4(%%esi),%%edx\n\tmovl 8(%%esi),%%ecx"
        :"=a"(x),"=d"(y),"=c"(z):"S"(point):"memory");
    void* const current=meter;
    const auto* const held=&TableOf<MeterTable>(current);
    // The callback table is captured before publishing the scratch snapshot.
    asm volatile(""::"r"(x),"r"(y),"r"(z),"r"(current),"r"(held):"memory");
    state.firstMeter=current;state.firstTable=held;
    state.place[0]=x;state.place[1]=y;state.place[2]=z;
}
bool AIActionGetUnstuck::ReadAttemptMeters(Attempt& state) {
    void* reading=state.firstTable->readings(state.firstMeter);
    state.reply=CompareMeterReading<0x14>(reading);
    if((state.reply&0x100u)==0)return true;
    void* const current=meter;
    reading=TableOf<MeterTable>(current).readings(current);
    state.reply=CompareMeterReading<8>(reading);
    if((state.reply&0x100u)==0)return true;
    StoreElapsed(this,0);
    return false;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void AIActionGetUnstuck::MeasureElapsedAndTravel(Attempt& state,const volatile unsigned& actualStep) {
    static_assert(offsetof(Attempt,reply)==12);
    static_assert(offsetof(Attempt,next)==16);
    unsigned reply=state.reply;
    // The wide accumulated sum is compared after FST32. Distance keeps its
    // two-word packet until after FCOMP, then clears elapsed before FNSTSW.
    asm volatile(
        "movl $0,16(%%ebx)\n\t"
        "flds 0x54(%%esi)\n\tfcomps %[zero]\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tjnp 3f\n\t"
        "movl $1,16(%%ebx)\n\tflds (%%edi)\n\tfadds 0x54(%%esi)\n\t"
        "fsts 0x54(%%esi)\n\tfcomps %[three]\n\tfnstsw %%ax\n\t"
        "testb $1,%%ah\n\tjne 3f\n\t"
        "pushl %%ebx\n\tleal 0x48(%%esi),%%edx\n\tpushl %%edx\n\t"
        "call %P[distance]\n\tfcomps %[three]\n\taddl $8,%%esp\n\t"
        "movl $0,0x54(%%esi)\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tjp 3f\n\t"
        "movl $2,16(%%ebx)\n\t3:"
        :"+a"(reply):"S"(this),"b"(&state),"D"(&actualStep),
          [zero]"m"(NFS_OBJ(sharedFloatZero)),[three]"m"(NFS_OBJ(rdata_00890604)),
          [distance]"i"(&sweep06::Distance_4100a0)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    state.reply=reply;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned AIActionGetUnstuck::Recover(Attempt& state) {
    void* current=driver;
    TableOf<DriverTable>(current).recoveryDuration(current,0x40000000);
    StoreElapsed(this,0);
    current=driver;
    auto* const callback=TableOf<DriverTable>(current).state;
    unsigned reply;
    // 4116C1 PUSH0 is pending when the answer byte becomes one.
    asm volatile("pushl $0\n\tmovb $1,(%%edi)\n\tcall *%%ebx"
        :"=a"(reply),"+c"(current):"b"(callback),"D"(&state.answer)
        :"edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return (reply&0xffffff00u)|state.answer;
}
unsigned AIActionGetUnstuck::RememberPlace(Attempt& state,const volatile unsigned& actualStep) {
    unsigned step=actualStep;
    asm volatile("":"+r"(step)::"memory");
    rememberedPlace[0]=state.place[0];rememberedPlace[1]=state.place[1];rememberedPlace[2]=state.place[2];
    StoreElapsed(this,step);
    return FalseByte(state.reply);
}
unsigned AIActionGetUnstuck::CanBeAttempted(const volatile unsigned& actualStep) {
    void* const firstGate=gate;
    unsigned reply=reinterpret_cast<unsigned>(firstGate);
    if(firstGate==nullptr)return FalseByte(reply);
    void* const firstDriver=driver;
    if(firstDriver==nullptr)return FalseByte(reply);
    void* const firstMeter=meter;
    if(firstMeter==nullptr)return 0;
    reply=TableOf<DriverTable>(firstDriver).occupied(firstDriver);
    if(static_cast<unsigned char>(reply)!=0)return FalseByte(reply);
    Attempt state;state.reply=reply;state.answer=0;
    ReadPose(state);
    if(!ReadAttemptMeters(state))return FalseByte(state.reply);
    void* const current=gate;
    state.reply=TableOf<GateTable>(current).reset(current);
    if(static_cast<unsigned char>(state.reply)!=0)return RememberPlace(state,actualStep);
    MeasureElapsedAndTravel(state,actualStep);
    if(state.next==0)return RememberPlace(state,actualStep);
    if(state.next==2)return Recover(state);
    return FalseByte(state.reply);
}
namespace {
__attribute__((noipa)) void* CreateArgument(const unsigned* owner){return AIActionGetUnstuck::Create(*owner);}
__attribute__((noipa)) void* DeleteArgument(AIActionGetUnstuck* self,const unsigned* flags){return self->Delete(*flags);}
__attribute__((noipa)) unsigned AttemptArgument(AIActionGetUnstuck* self,const volatile unsigned* step){return self->CanBeAttempted(*step);}
}
void* __attribute__((noipa)) NFS_THISCALL ConstructGetUnstuck_41fce0(void* self,void* const* owner,unsigned priority) {
    return AIActionGetUnstuck::Construct(self,owner,priority);
}
void* NFS_THISCALL DestroyGetUnstuck_41fda0(void* self){return static_cast<AIActionGetUnstuck*>(self)->Destroy();}
unsigned NFS_THISCALL RebindGetUnstuck_411590(void* self,const unsigned* kind){return static_cast<AIActionGetUnstuck*>(self)->Rebind(kind);}
unsigned NFS_THISCALL IdleGetUnstuck_406860(void* self){return static_cast<AIActionGetUnstuck*>(self)->IsIdle();}
unsigned NFS_THISCALL UpdateGetUnstuck_406870(void* self,unsigned){return static_cast<AIActionGetUnstuck*>(self)->Update();}
// This front must reuse the caller's existing word and return address for
// the driver's tail call. A normal C++ call would create a different packet.
__attribute__((naked)) unsigned NFS_THISCALL FinishGetUnstuck_406830(void*,unsigned) {
    asm volatile("pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "movl %ecx,%esi\n\tmovl 0x40(%esi),%ecx\n\tmovl (%ecx),%eax\n\t"
        "call *0x48(%eax)\n\ttestl %eax,%eax\n\tje 1f\n\t"
        "movl 0x40(%esi),%ecx\n\tmovl (%ecx),%edx\n\tpopl %esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tmovl $2,4(%esp)\n\tjmp *0x50(%edx)\n\t"
        "1:\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\tpopl %esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret $4");
}
__attribute__((naked)) unsigned NFS_THISCALL StartGetUnstuck_41fd50(void*,unsigned){asm volatile("ret $4");}
__attribute__((naked)) void* CreateGetUnstuck_41fdc0(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"::"i"(&CreateArgument));
}
__attribute__((naked)) void* NFS_THISCALL DeleteGetUnstuck_41fd70(void*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&DeleteArgument));
}
__attribute__((naked)) void* NFS_THISCALL AdjustGetUnstuck_41fd60(void*,unsigned) {
    asm volatile("subl $8,%%ecx\n\tjmp %P0"::"i"(&DeleteGetUnstuck_41fd70));
}
__attribute__((naked)) unsigned NFS_THISCALL AttemptGetUnstuck_4115c0(void*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&AttemptArgument));
}
}
NFS_BIND_CODE(0x00406830,nfs::ai::FinishGetUnstuck_406830);
NFS_DIAGNOSTIC_CODE(0x00406830,nfs::ai::FinishGetUnstuck_406830);
NFS_BIND_CODE(0x00406860,nfs::ai::IdleGetUnstuck_406860);
NFS_DIAGNOSTIC_CODE(0x00406860,nfs::ai::IdleGetUnstuck_406860);
NFS_BIND_CODE(0x00406870,nfs::ai::UpdateGetUnstuck_406870);
NFS_DIAGNOSTIC_CODE(0x00406870,nfs::ai::UpdateGetUnstuck_406870);
NFS_BIND_CODE(0x00411590,nfs::ai::RebindGetUnstuck_411590);
NFS_DIAGNOSTIC_CODE(0x00411590,nfs::ai::RebindGetUnstuck_411590);
NFS_BIND_CODE(0x004115c0,nfs::ai::AttemptGetUnstuck_4115c0);
NFS_DIAGNOSTIC_CODE(0x004115c0,nfs::ai::AttemptGetUnstuck_4115c0);
NFS_BIND_CODE(0x0041fce0,nfs::ai::ConstructGetUnstuck_41fce0);
NFS_DIAGNOSTIC_CODE(0x0041fce0,nfs::ai::ConstructGetUnstuck_41fce0);
NFS_BIND_CODE(0x0041fd50,nfs::ai::StartGetUnstuck_41fd50);
NFS_DIAGNOSTIC_CODE(0x0041fd50,nfs::ai::StartGetUnstuck_41fd50);
NFS_BIND_CODE(0x0041fd60,nfs::ai::AdjustGetUnstuck_41fd60);
NFS_DIAGNOSTIC_CODE(0x0041fd60,nfs::ai::AdjustGetUnstuck_41fd60);
NFS_BIND_CODE(0x0041fd70,nfs::ai::DeleteGetUnstuck_41fd70);
NFS_DIAGNOSTIC_CODE(0x0041fd70,nfs::ai::DeleteGetUnstuck_41fd70);
NFS_BIND_CODE(0x0041fda0,nfs::ai::DestroyGetUnstuck_41fda0);
NFS_DIAGNOSTIC_CODE(0x0041fda0,nfs::ai::DestroyGetUnstuck_41fda0);
NFS_BIND_CODE(0x0041fdc0,nfs::ai::CreateGetUnstuck_41fdc0);
NFS_DIAGNOSTIC_CODE(0x0041fdc0,nfs::ai::CreateGetUnstuck_41fdc0);

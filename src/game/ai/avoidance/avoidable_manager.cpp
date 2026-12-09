#include "game/memory/pools/fast_memory.h"
#include "game/ai/actions/activity_names.h"
#include "core/hash.h"
#include "game/ai/avoidance/avoidable_manager.h"
#include "game/sim/tasks/simtask.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/ai/original_data/objects.h"
namespace nfs::sim { void NFS_THISCALL Sim_Activity_Destroy(void*); }

namespace nfs::ai {
void UpdateAvoidables(void*);
namespace {
using HashName = unsigned(const char*);
using AddTask = void* NFS_THISCALL(void*,const unsigned*,unsigned,unsigned,unsigned);
using NameTask = void(void*,const char*);
using RemoveTask = void NFS_THISCALL(void*,const void*);
struct RegistrationPacket {
    const char* name;
    unsigned tables[4];
    HashName* hashName;
    AddTask* addTask;
    NameTask* nameTask;
    volatile unsigned hashWord;
};
static_assert(offsetof(RegistrationPacket, hashName)==20);
static_assert(offsetof(RegistrationPacket, hashWord)==32);

struct Allocation {
    const volatile unsigned* arguments;
    void* storage;
    void* result;
    volatile int credit;
};
void UnwindAllocation(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    if(state.credit==0) {
        state.credit=-1;
        ::nfs::memory::FastMem::ReleaseBlock(state.storage,0x4c);
    }
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* ConstructWithPacket(void* storage,const volatile unsigned* arguments) {
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    void* built;
    // Native copies three late incoming words into four outgoing cells.
    // The fourth cell stays untouched; the constructor consumes all four.
    asm volatile("movl (%%edi),%%ecx\n\tsubl $16,%%esp\n\tmovl %%ecx,(%%esp)\n\t"
        "movl 4(%%edi),%%ecx\n\tmovl %%ecx,4(%%esp)\n\t"
        "movl 8(%%edi),%%ecx\n\tmovl %%ecx,8(%%esp)\n\t"
        "movl %%esi,%%ecx\n\tcall %P[construct]"
        :"=a"(built):"S"(storage),"D"(arguments),
         [construct]"i"(&ConstructAvoidableManager_406560)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return built;
}
void AllocateBody(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    state.storage=memory::PoolAlloc(0x4c,nullptr);
    state.credit=0;
    if(state.storage!=nullptr) {
        void* const built=ConstructWithPacket(state.storage,state.arguments);
        const unsigned address=Opaque(reinterpret_cast<unsigned>(built));
        state.result=address!=0?reinterpret_cast<void*>(address+0x2cu):nullptr;
    }
    state.credit=-1;
}
__attribute__((noipa))
unsigned DestroyBaseRaw(sim::SimActivity* activity) {
    unsigned reply;
    asm volatile("movl %%esi,%%ecx\n\tcall %P[destroy]"
        :"=a"(reply):"S"(activity),[destroy]"i"(&sim::Sim_Activity_Destroy)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return reply;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned DispatchContext(const volatile unsigned* actualContext) {
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    unsigned reply;
    asm volatile("pushl (%%esi)\n\tcall %P[update]\n\taddl $4,%%esp"
        :"=a"(reply):"S"(actualContext),[update]"i"(&UpdateAvoidables)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return reply;
}
}
struct AvoidableManager::Construction {
    AvoidableManager* self;
    volatile int credit;
};
struct AvoidableManager::Destruction {
    AvoidableManager* self;
    unsigned reply;
    volatile int credit;
};
AvoidableManager* AvoidableManager::Construct(void* storage) {
    Construction state{static_cast<AvoidableManager*>(storage),-1};
    platform::RunWithRuntimeCleanup(ConstructBody,UnwindConstruction,&state);
    return state.self;
}
void AvoidableManager::ConstructBody(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    sim::SimActivity::Initialize(state.self,0);
    state.self->RegisterTask(state);
    state.credit=-1;
}
void AvoidableManager::UnwindConstruction(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    if(state.credit==0) {
        state.credit=-1;
        state.self->activity.Destroy();
    }
}
void AvoidableManager::PublishTables() {
    activity.object.table=NFS_AT(rdata_00890CDC,0x38);
    activity.object.taskInterface.table=NFS_AT(rdata_00890CDC,0x30);
    activity.activityInterface.link.table=NFS_AT(rdata_00890CDC,0x1c);
    activity.listener.table=NFS_AT(rdata_00890CDC);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void AvoidableManager::RegisterTask(Construction& state) {
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    RegistrationPacket packet;
    packet.name=reinterpret_cast<const char*>(NFS_AT(avoidableManagerActivityName));
    packet.tables[0]=NFS_AT_INT(rdata_00890CDC,0x38);
    packet.tables[1]=NFS_AT_INT(rdata_00890CDC,0x30);
    packet.tables[2]=NFS_AT_INT(rdata_00890CDC,0x1c);
    packet.tables[3]=NFS_AT_INT(rdata_00890CDC);
    packet.hashName=&::nfs::HashString_5cc240;
    packet.addTask=CodeAt<AddTask>(0x006ee9b0);
    packet.nameTask=&sim::SimTask::IgnoreDebugLabel;
    // Name packet→base credit→tables→Hash; two pending zeroes before
    // hash publication; NameTask's two words before publishing task48.
    asm volatile(
        "pushl (%%ebx)\n\tmovl $0,(%%edi)\n\t"
        "movl 4(%%ebx),%%eax\n\tmovl %%eax,(%%esi)\n\t"
        "movl 8(%%ebx),%%eax\n\tmovl %%eax,8(%%esi)\n\t"
        "movl 12(%%ebx),%%eax\n\tmovl %%eax,0x2c(%%esi)\n\t"
        "movl 16(%%ebx),%%eax\n\tmovl %%eax,0x38(%%esi)\n\t"
        "call *20(%%ebx)\n\taddl $4,%%esp\n\t"
        "pushl $0\n\tpushl $0\n\tmovl %%eax,32(%%ebx)\n\t"
        "pushl $0x3e800000\n\tleal 32(%%ebx),%%eax\n\tpushl %%eax\n\t"
        "movl %%esi,%%ecx\n\tcall *24(%%ebx)\n\t"
        "pushl (%%ebx)\n\tpushl %%eax\n\tmovl %%eax,0x48(%%esi)\n\t"
        "call *28(%%ebx)\n\taddl $8,%%esp"
        ::"S"(this),"D"(&state.credit),"b"(&packet)
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
void* AvoidableManager::Create(const volatile unsigned* arguments) {
    Allocation state{arguments,nullptr,nullptr,-1};
    platform::RunWithRuntimeCleanup(AllocateBody,UnwindAllocation,&state);
    return state.result;
}
unsigned AvoidableManager::Destroy() {
    Destruction state{this,0,-1};
    platform::RunWithRuntimeCleanup(DestroyBody,UnwindDestruction,&state);
    return state.reply;
}
void AvoidableManager::DestroyBody(void* payload) {
    auto& state=*static_cast<Destruction*>(payload);
    state.self->PublishTables();
    state.self->DetachTask(state);
    state.credit=-1;
    state.reply=DestroyBaseRaw(&state.self->activity);
}
void AvoidableManager::UnwindDestruction(void* payload) {
    auto& state=*static_cast<Destruction*>(payload);
    if(state.credit==0) {
        state.credit=-1;
        state.self->activity.Destroy();
    }
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void AvoidableManager::DetachTask(Destruction& state) {
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    const auto remove=CodeAt<RemoveTask>(0x006e9c90);
    // The held token is pending before native destruction credit0.
    asm volatile("movl 0x48(%%esi),%%eax\n\tpushl %%eax\n\tmovl $0,(%%edi)\n\t"
        "movl %%esi,%%ecx\n\tcall *%%ebx"
        ::"S"(this),"D"(&state.credit),"b"(remove)
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
void* AvoidableManager::Delete(const volatile unsigned& actualFlags) {
    Destroy();
    const auto flags=*reinterpret_cast<const volatile unsigned char*>(&actualFlags);
    void* const storage=Opaque(static_cast<void*>(this));
    if((flags&1u)!=0&&storage!=nullptr)
        memory::FastMemFree(memory::kFastMem,storage,0x4c,nullptr);
    return this;
}
unsigned AvoidableManager::OnTask(const volatile unsigned* arguments) {
    const unsigned owner=arguments[0];
    if(owner!=reinterpret_cast<unsigned>(task))return owner&0xffffff00u;
    const unsigned reply=DispatchContext(arguments+1);
    return (reply&0xffffff00u)|1u;
}
namespace {
__attribute__((noipa)) void* CreateArguments(const volatile unsigned* words) {
    return AvoidableManager::Create(words);
}
__attribute__((noipa)) void* DeleteArguments(AvoidableManager* self,const volatile unsigned* flags) {
    return self->Delete(*flags);
}
__attribute__((noipa)) unsigned TaskArguments(AvoidableManager* self,const volatile unsigned* words) {
    return self->OnTask(words);
}
__attribute__((noipa)) void* ConstructArgument(void* self) {
    return AvoidableManager::Construct(self);
}
}
__attribute__((naked)) void* NFS_THISCALL ConstructAvoidableManager_406560(void*,unsigned,unsigned,unsigned,unsigned) {
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $16"::"i"(&ConstructArgument));
}
unsigned NFS_THISCALL DestroyAvoidableManager_406660(void* self) {
    return static_cast<AvoidableManager*>(self)->Destroy();
}
__attribute__((naked)) void* CreateAvoidableManager_4066d0(unsigned,unsigned,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"::"i"(&CreateArguments));
}
__attribute__((naked)) void* NFS_THISCALL DeleteAvoidableManager_411500(void*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&DeleteArguments));
}
__attribute__((naked)) void* NFS_THISCALL AdjustAvoidableTask_40fdf0(void*,unsigned) {
    asm volatile("subl $8,%%ecx\n\tjmp %P0"::"i"(&DeleteAvoidableManager_411500));
}
__attribute__((naked)) void* NFS_THISCALL AdjustAvoidableActivity_40fe00(void*,unsigned) {
    asm volatile("subl $0x2c,%%ecx\n\tjmp %P0"::"i"(&DeleteAvoidableManager_411500));
}
__attribute__((naked)) void* NFS_THISCALL AdjustAvoidableListener_40fe10(void*,unsigned) {
    asm volatile("subl $0x38,%%ecx\n\tjmp %P0"::"i"(&DeleteAvoidableManager_411500));
}
__attribute__((naked)) unsigned NFS_THISCALL TaskAvoidableManager_43cdc0(void*,unsigned,void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tsubl $8,%%ecx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"::"i"(&TaskArguments));
}
__attribute__((naked)) unsigned NFS_THISCALL DebugAvoidableManager_411530(void*) {
    asm volatile("ret");
}
}
NFS_BIND_CODE(0x00406560,nfs::ai::ConstructAvoidableManager_406560);
NFS_DIAGNOSTIC_CODE(0x00406560,nfs::ai::ConstructAvoidableManager_406560);
NFS_BIND_CODE(0x00406660,nfs::ai::DestroyAvoidableManager_406660);
NFS_DIAGNOSTIC_CODE(0x00406660,nfs::ai::DestroyAvoidableManager_406660);
NFS_BIND_CODE(0x004066d0,nfs::ai::CreateAvoidableManager_4066d0);
NFS_DIAGNOSTIC_CODE(0x004066d0,nfs::ai::CreateAvoidableManager_4066d0);
NFS_BIND_CODE(0x00411500,nfs::ai::DeleteAvoidableManager_411500);
NFS_DIAGNOSTIC_CODE(0x00411500,nfs::ai::DeleteAvoidableManager_411500);
NFS_BIND_CODE(0x0040fdf0,nfs::ai::AdjustAvoidableTask_40fdf0);
NFS_DIAGNOSTIC_CODE(0x0040fdf0,nfs::ai::AdjustAvoidableTask_40fdf0);
NFS_BIND_CODE(0x0040fe00,nfs::ai::AdjustAvoidableActivity_40fe00);
NFS_DIAGNOSTIC_CODE(0x0040fe00,nfs::ai::AdjustAvoidableActivity_40fe00);
NFS_BIND_CODE(0x0040fe10,nfs::ai::AdjustAvoidableListener_40fe10);
NFS_DIAGNOSTIC_CODE(0x0040fe10,nfs::ai::AdjustAvoidableListener_40fe10);
NFS_BIND_CODE(0x0043cdc0,nfs::ai::TaskAvoidableManager_43cdc0);
NFS_DIAGNOSTIC_CODE(0x0043cdc0,nfs::ai::TaskAvoidableManager_43cdc0);
NFS_BIND_CODE(0x00411530,nfs::ai::DebugAvoidableManager_411530);
NFS_DIAGNOSTIC_CODE(0x00411530,nfs::ai::DebugAvoidableManager_411530);

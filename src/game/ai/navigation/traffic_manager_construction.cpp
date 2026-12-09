#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/memory/pools/fast_memory.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "core/hash.h"
#include "game/ai/navigation/traffic_manager_internal.h"
#include "game/message/queues/actionqueue.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/manager_publication.h"

namespace nfs::sweep13 { void* NFS_THISCALL Constructor_77b9e0(void*); }
namespace nfs::stl { void NFS_THISCALL Drain_41ae00(void*); }
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
const char* Name() { return reinterpret_cast<const char*>(dispatch::kTrafficManagerFactoryName.Address()); }
#define TRAFFIC_CLOBBERS "eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)"
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void InsertPopulationListener(sim::RegisteredInterface* member,void* registry) {
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    // Native44190D prepares both words before publishing the borrowed link.
    asm volatile("pushl %%ebx\n\tpushl $" NFS_ASM_CODE(4209152) "\n\t"
        "movl %[table],(%%ebx)\n\tmovl %%esi,4(%%ebx)\n\t"
        "movl %%esi,%%ecx\n\tcall %P[insert]"
        ::"b"(member),"S"(registry),[table]"i"(NFS_AT_INT(sharedUnitAndBaseInterface,4)),
          [insert]"i"(&stl::SortedInsert8):TRAFFIC_CLOBBERS);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void BindPopulationPattern(AITrafficManager* self,volatile int* credit) {
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    // Three zero words are pending when the native timer is published.
    asm volatile("pushl $0\n\tpushl $0\n\tpushl $0\n\t"
        "leal 0x3a0(%%ebx),%%ecx\n\tmovl $5,(%%esi)\n\t"
        "movl $0x3f000000,0x39c(%%ebx)\n\t"
        "call " NFS_ASM_CODE(4209168)
        ::"b"(self),"S"(credit):TRAFFIC_CLOBBERS);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void PublishInitialPattern(AITrafficManager* self,volatile int* credit) {
    volatile unsigned anchor=0;
    asm volatile(""::"m"(anchor):"memory");
    asm volatile("pushl $0xeec2271a\n\tmovl %%ebx,%%ecx\n\t"
        "movl $6,(%%esi)\n\tmovl $0,0x8c(%%ebx)\n\tcall %P[set]"
        ::"b"(self),"S"(credit),[set]"i"(&AITrafficManager::SetTrafficPattern):TRAFFIC_CLOBBERS);
}
struct TaskRegistration { sim::SimObject* owner; unsigned hash; unsigned key; };
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* RegisterTask(TaskRegistration& frame) {
    volatile unsigned anchor=0; void* token;
    asm volatile(""::"m"(anchor):"memory");
    // AddTask borrows this local word, published after its address is pending.
    asm volatile("pushl $1\n\tpushl $0x3f000000\n\tpushl $0x3f000000\n\t"
        "leal 8(%%ebx),%%eax\n\tpushl %%eax\n\tmovl (%%ebx),%%ecx\n\t"
        "movl 4(%%ebx),%%eax\n\tmovl %%eax,8(%%ebx)\n\t"
        "call " NFS_ASM_CODE(7268784)
        :"=a"(token):"b"(&frame)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return token;
}
struct FactoryCall { void* storage; const volatile unsigned* arguments; };
__attribute__((noipa,optimize("no-omit-frame-pointer")))
AITrafficManager* ConstructAllocated(FactoryCall& frame) {
    volatile unsigned anchor=0; AITrafficManager* result;
    asm volatile(""::"m"(anchor):"memory");
    // The fourth word is intentionally unwritten; Construct consumes RET16.
    asm volatile("movl 4(%%ebx),%%edx\n\tsubl $16,%%esp\n\t"
        "movl (%%edx),%%eax\n\tmovl %%eax,(%%esp)\n\t"
        "movl 4(%%edx),%%eax\n\tmovl %%eax,4(%%esp)\n\t"
        "movl 8(%%edx),%%eax\n\tmovl %%eax,8(%%esp)\n\t"
        "movl (%%ebx),%%ecx\n\tcall %P[construct]"
        :"=a"(result):"b"(&frame),[construct]"i"(&AITrafficManager::Construct)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return result;
}
struct Allocation { FactoryCall call; AITrafficManager* result=nullptr; volatile int credit=-1; };
void UnwindAllocation(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    if(state.credit==0) {
        state.credit=-1;
        ::nfs::memory::FastMem::ReleaseBlock(state.call.storage,0x3b4);
    }
}
void AllocateManager(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    state.call.storage=memory::PoolAlloc(0x3b4,nullptr);
    state.credit=0;
    if(state.call.storage!=nullptr) state.result=ConstructAllocated(state.call);
    state.credit=-1;
}
#undef TRAFFIC_CLOBBERS
}
void AITrafficManager::RegisterPopulationListener() {
    const unsigned address=Opaque(reinterpret_cast<unsigned>(this));
    void* const registry=reinterpret_cast<void*>(address!=0?address+0x10u:0u);
    InsertPopulationListener(&populationListener,registry);
    const unsigned bound=Opaque(address+0x50u);
    Global<sim::RegisteredInterface* volatile>(NFS_AT(trafficManagerListener)) =
        bound != 0 ? reinterpret_cast<sim::RegisteredInterface*>(bound - 8u) : nullptr;
    populationListener.table=NFS_AT(sharedBaseDispatchTables);
}
void AITrafficManager::RegisterPopulationTask() {
    TaskRegistration task;
    task.owner=&activity.object;
    task.hash=::nfs::HashString_5cc240(Name());
    void* const token=RegisterTask(task);
    populationTask=token;
}
void AITrafficManager::AllocatePopulationQueue(Lifetime& state) {
    state.allocatedQueue=memory::PoolAlloc(0x28c,nullptr);
    state.credit=7;
    message::ActionQueue* queue=nullptr;
    void* const block=state.allocatedQueue;
    if(block!=nullptr) queue=message::ActionQueue::Construct(block,0,0x98c7a2f5u,Name(),0);
    populationQueue=queue;
    state.credit=6;
}
void AITrafficManager::ConstructLifetime(void* payload) {
    auto& state=*static_cast<Lifetime*>(payload);
    auto* const self=state.self;
    sim::SimActivity::Initialize(self,2);
    state.credit=0;
    self->RegisterPopulationListener();
    state.credit=1;
    const unsigned address=Opaque(reinterpret_cast<unsigned>(self));
    sim::VehicleCacheInterface::Initialize(&self->vehicleCache,
        reinterpret_cast<void*>(address!=0?address+0x10u:0u));
    self->vehicleCache.table=dispatch::PursuitVehiclesAndTraffic::At<0x2b4u>();
    state.credit=2;
    self->PublishPopulationTables();
    self->field_60=0;
    self->populationRetryTimer=0;
    self->ownedPopulationVehicles.head=static_cast<containers::RingLinks*>(
        containers::NodeList::CreateSentinel(12));
    self->ownedPopulationVehicles.size=0;
    state.credit=3;
    self->patternCatalog.first=nullptr;
    self->patternCatalog.last=nullptr;
    self->patternCatalog.end=nullptr;
    state.credit=4;
    sweep13::Constructor_77b9e0(self->unk_populationSpawnNavigation);
    BindPopulationPattern(self,&state.credit);
    for(unsigned i=0;i!=10;++i) self->populationBudgets[i]=0;
    PublishInitialPattern(self,&state.credit);
    stl::Drain_41ae00(&self->ownedPopulationVehicles);
    self->RegisterPopulationTask();
    self->AllocatePopulationQueue(state);
    self->BuildPopulationPatternCatalog(state);
    state.credit=-1;
}
AITrafficManager* __attribute__((noipa)) NFS_THISCALL AITrafficManager::Construct(
        AITrafficManager* self,unsigned,unsigned,unsigned,unsigned) {
    Lifetime state{self,true};
    platform::RunWithRuntimeCleanup(ConstructLifetime,ReleaseLifetime,&state);
    return self;
}
void* AITrafficManager::CreateArguments(const volatile unsigned* actualArguments) {
    if(Global<volatile int>(NFS_AT(bss_00926064))!=0&&
       Global<volatile int>(NFS_AT(bss_00926094))!=0) return nullptr;
    Allocation state{{nullptr,actualArguments}};
    platform::RunWithRuntimeCleanup(AllocateManager,UnwindAllocation,&state);
    const unsigned answer=reinterpret_cast<unsigned>(state.result);
    return reinterpret_cast<void*>(answer!=0?answer+0x2cu:0u);
}
void* __attribute__((naked,noipa)) AITrafficManager::Create(unsigned,unsigned,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        ::"i"(&CreateArguments):"memory");
}
}
NFS_BIND_CODE(0x004418d0,nfs::ai::AITrafficManager::Construct);
NFS_DIAGNOSTIC_CODE(0x004418d0,nfs::ai::AITrafficManager::Construct);
NFS_BIND_CODE(0x00441be0,nfs::ai::AITrafficManager::Create);
NFS_DIAGNOSTIC_CODE(0x00441be0,nfs::ai::AITrafficManager::Create);

namespace nfs::ai {

template <unsigned Offset>
__attribute__((naked, noipa)) void* NFS_THISCALL DeleteAITrafficManagerFromInterface(void*, unsigned) {
    // The destructor reads the original flags cell after cleanup.
    asm volatile("subl %[offset],%%ecx\n\tjmp %P[target]"
                 : : [offset] "i"(Offset), [target] "i"(&AITrafficManager::Delete) : "memory");
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00433030, nfs::ai::DeleteAITrafficManagerFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x00433030, nfs::ai::DeleteAITrafficManagerFromInterface<0x08u>);
NFS_BIND_CODE(0x00433040, nfs::ai::DeleteAITrafficManagerFromInterface<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x00433040, nfs::ai::DeleteAITrafficManagerFromInterface<0x2cu>);
NFS_BIND_CODE(0x00433050, nfs::ai::DeleteAITrafficManagerFromInterface<0x38u>);
NFS_DIAGNOSTIC_CODE(0x00433050, nfs::ai::DeleteAITrafficManagerFromInterface<0x38u>);
NFS_BIND_CODE(0x00433060, nfs::ai::DeleteAITrafficManagerFromInterface<0x48u>);
NFS_DIAGNOSTIC_CODE(0x00433060, nfs::ai::DeleteAITrafficManagerFromInterface<0x48u>);
NFS_BIND_CODE(0x00433070, nfs::ai::DeleteAITrafficManagerFromInterface<0x50u>);
NFS_DIAGNOSTIC_CODE(0x00433070, nfs::ai::DeleteAITrafficManagerFromInterface<0x50u>);

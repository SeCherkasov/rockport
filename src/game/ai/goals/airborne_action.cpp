#include "game/math/calculation.h"
#include <bit>
#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/memory/pools/fast_memory.h"
#include "game/ai/goals/aiactionairborne.h"
#include "game/ai/goals/airborne_action_interfaces.h"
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
using namespace airborne;
template<class T> T& Global(unsigned address) {return *reinterpret_cast<T*>(address);}
void StoreElapsed(AIActionAirborne* self,unsigned word) {
    asm volatile("movl %1,%0":"=m"(self->elapsed):"r"(word):"memory");
}
void* LookupRecord(void* const* record,unsigned key) {
    void* const current=*static_cast<void* const volatile*>(record);
    return stl::SortedFindValue8(static_cast<Owner*>(current)->registry,key);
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
        ::nfs::memory::FastMem::ReleaseBlock(state.storage,0x5c);
    }
}
void AllocateBody(void* payload) {
    auto& state=*static_cast<Allocation*>(payload);
    state.storage=memory::PoolAlloc(0x5c,nullptr);
    state.credit=0;
    if(state.storage!=nullptr) {
        const unsigned owner=*state.actualOwner;
        state.result=AIActionAirborne::Construct(
            state.storage,reinterpret_cast<void* const*>(owner),0);
    }
    state.credit=-1;
}
}
struct AIActionAirborne::Construction {
    AIActionAirborne* self;
    void* const* record;
    unsigned priority;
    volatile int credit;
};
AIActionAirborne* AIActionAirborne::Construct(void* storage,void* const* record,unsigned priority) {
    Construction state{static_cast<AIActionAirborne*>(storage),record,priority,-1};
    platform::RunWithRuntimeCleanup(ConstructBody,UnwindConstruction,&state);
    return state.self;
}
void AIActionAirborne::ConstructBody(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    auto* const self=state.self;
    AIAction::Initialize(self,reinterpret_cast<const unsigned*>(state.record),state.priority);
    self->table=NFS_AT(rdata_008913E4,0xbc);
    self->secondaryTable=NFS_AT(rdata_008913E4,0xb4);
    self->airborne=0;
    StoreElapsed(self,0);
    // Native421C12 owns the completed base before the first record lookup.
    state.credit=0;
    self->BindInterfaces(state.record);
    state.credit=-1;
}
void AIActionAirborne::UnwindConstruction(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    if(state.credit==0) {
        state.credit=-1;
        reinterpret_cast<AIAction*>(state.self)->Destroy();
    }
}
void AIActionAirborne::BindInterfaces(void* const* record) {
    body=LookupRecord(record,CodeAddress(0x00404040));
    controls=LookupRecord(record,CodeAddress(0x00403f90));
    eligibility=LookupRecord(record,CodeAddress(0x004039c0));
}
void* AIActionAirborne::Create(const volatile unsigned& actualOwner) {
    Allocation state{&actualOwner,nullptr,nullptr,-1};
    platform::RunWithRuntimeCleanup(AllocateBody,UnwindAllocation,&state);
    return state.result;
}
void* AIActionAirborne::Destroy() {
    table=NFS_AT(rdata_00890F94,8);
    secondaryTable=NFS_AT(rdata_00890F94);
    return sim::Sim_Object_Destruct(this);
}
void* AIActionAirborne::Delete(const volatile unsigned& actualFlags) {
    Destroy();
    const auto flags=*reinterpret_cast<const volatile unsigned char*>(&actualFlags);
    void* const storage=Opaque(static_cast<void*>(this));
    if((flags&1u)!=0&&storage!=nullptr)
        memory::FastMemFree(memory::kFastMem,storage,0x5c,nullptr);
    return this;
}
unsigned AIActionAirborne::Rebind(const volatile unsigned* kind) {
    const unsigned token=*kind;
    unsigned key;
    void* volatile* destination;
    if(token==Global<const volatile unsigned>(NFS_AT(bss_0092C658))) {
        key=CodeAddress(0x00404040);destination=&body;
    } else if(token==Global<const volatile unsigned>(NFS_AT(bss_009261B8))) {
        key=CodeAddress(0x00403f90);destination=&controls;
    } else if(token==Global<const volatile unsigned>(NFS_AT(bss_0092C5E0))) {
        key=CodeAddress(0x004039c0);destination=&eligibility;
    } else {
        return token;
    }
    void* const current=owner;
    void* const found=stl::SortedFindValue8(static_cast<Owner*>(current)->registry,key);
    *destination=found;
    return reinterpret_cast<unsigned>(found);
}
#else
#include "game/ai/goals/aiactionairborne.h"
#include "game/ai/goals/airborne_action_interfaces.h"
namespace nfs::ai {
using namespace airborne;
#endif
unsigned AIActionAirborne::IsIdle() const {return airborne==0?1u:0u;}
bool AIActionAirborne::ReadEligibility(unsigned& reply) const {
#if defined(__i386__)
    reply=reinterpret_cast<unsigned>(body);
    if(reply==0)return false;
    reply=reinterpret_cast<unsigned>(controls);
    if(reply==0)return false;
#else
    reply = 0;
    if (body == nullptr || controls == nullptr) return false;
#endif
    void* const current=eligibility;
    if(current==nullptr)return false;
    reply=TableOf<EligibilityTable>(current).available(current);
    return static_cast<unsigned char>(reply)!=0;
}
bool AIActionAirborne::AccumulateAirborneTime(unsigned& reply,const volatile unsigned& actualStep) {
#if defined(__i386__)
    bool above;
    // Native4070AF publishes F32 while FCOMP still consumes the wide sum.
    // FNSTSW replaces AX only; the readiness reply supplies the upper half.
    asm volatile("flds (%%edi)\n\tfadds 0x58(%%esi)\n\tfsts 0x58(%%esi)\n\t"
        "fcomps %[limit]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah"
        :"+a"(reply),"=@ccz"(above):"S"(this),"D"(&actualStep),
         [limit]"m"(NFS_OBJ(earlySharedFloat1p5)):"cc","memory","st");
    return above;
#else
    (void)reply;
    return math::WithPrecision([&]<class Real>() {
        const Real total = Real(std::bit_cast<float>(unsigned(actualStep))) + elapsed;
        elapsed = static_cast<float>(total);
        return total > Real(1.5);
    });
#endif
}
unsigned AIActionAirborne::RefreshGroundContact() {
    void* const current=body;
    const unsigned contact=TableOf<BodyTable>(current).groundContact(current);
    const unsigned latch=contact==0?1u:0u;
    // NEG EAX / SBB AL,AL / INC AL preserves the negated upper 24 bits.
    const unsigned reply=((0u-contact)&0xffffff00u)|latch;
    airborne=static_cast<unsigned char>(latch);
    return reply;
}
unsigned AIActionAirborne::CanBeAttempted(const volatile unsigned& actualStep) {
    unsigned reply;
    if(!ReadEligibility(reply))return reply&0xffffff00u;
    const unsigned char latch=airborne;
    reply=(reply&0xffffff00u)|latch;
    if(latch!=0&&AccumulateAirborneTime(reply,actualStep))
        return (reply&0xffffff00u)|1u;
    return RefreshGroundContact()&0xffffff00u;
}
void AIActionAirborne::NeutralizeControls() {
    void* current=controls;
    TableOf<ControlTable>(current).neutral18(current,0);
    current=controls;TableOf<ControlTable>(current).neutral1c(current,0);
    current=controls;TableOf<ControlTable>(current).neutral14(current,0);
    current=controls;TableOf<ControlTable>(current).neutral2c(current,0);
    current=controls;TableOf<ControlTable>(current).neutral24(current,0);
}
unsigned AIActionAirborne::Update() {
    NeutralizeControls();
    return RefreshGroundContact();
}
#if defined(__i386__)
namespace {
__attribute__((noipa)) void* CreateArgument(const volatile unsigned* owner) {
    return AIActionAirborne::Create(*owner);
}
__attribute__((noipa)) void* DeleteArgument(AIActionAirborne* self,const volatile unsigned* flags) {
    return self->Delete(*flags);
}
__attribute__((noipa)) unsigned AttemptArgument(AIActionAirborne* self,const volatile unsigned* step) {
    return self->CanBeAttempted(*step);
}
}
void* __attribute__((noipa)) NFS_THISCALL ConstructAirborne_421bd0(
    void* self,void* const* owner,unsigned priority) {
    return AIActionAirborne::Construct(self,owner,priority);
}
void* NFS_THISCALL DestroyAirborne_421cd0(void* self) {
    return static_cast<AIActionAirborne*>(self)->Destroy();
}
unsigned NFS_THISCALL RebindAirborne_413ce0(void* self,const volatile unsigned* kind) {
    return static_cast<AIActionAirborne*>(self)->Rebind(kind);
}
unsigned NFS_THISCALL IdleAirborne_4070e0(void* self) {
    return static_cast<AIActionAirborne*>(self)->IsIdle();
}
unsigned NFS_THISCALL UpdateAirborne_4070f0(void* self,unsigned) {
    return static_cast<AIActionAirborne*>(self)->Update();
}
__attribute__((naked)) unsigned NFS_THISCALL StartAirborne_421c70(void*,unsigned) {
    asm volatile("ret $4");
}
__attribute__((naked)) unsigned NFS_THISCALL FinishAirborne_421c80(void*,unsigned) {
    asm volatile("ret $4");
}
__attribute__((naked)) void* CreateAirborne_428220(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"::"i"(&CreateArgument));
}
__attribute__((naked)) void* NFS_THISCALL DeleteAirborne_421ca0(void*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&DeleteArgument));
}
__attribute__((naked)) void* NFS_THISCALL AdjustAirborne_421c90(void*,unsigned) {
    asm volatile("subl $8,%%ecx\n\tjmp %P0"::"i"(&DeleteAirborne_421ca0));
}
__attribute__((naked)) unsigned NFS_THISCALL AttemptAirborne_407080(void*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&AttemptArgument));
}
}
NFS_BIND_CODE(0x00407080,nfs::ai::AttemptAirborne_407080);
NFS_DIAGNOSTIC_CODE(0x00407080,nfs::ai::AttemptAirborne_407080);
NFS_BIND_CODE(0x004070e0,nfs::ai::IdleAirborne_4070e0);
NFS_DIAGNOSTIC_CODE(0x004070e0,nfs::ai::IdleAirborne_4070e0);
NFS_BIND_CODE(0x004070f0,nfs::ai::UpdateAirborne_4070f0);
NFS_DIAGNOSTIC_CODE(0x004070f0,nfs::ai::UpdateAirborne_4070f0);
NFS_BIND_CODE(0x00413ce0,nfs::ai::RebindAirborne_413ce0);
NFS_DIAGNOSTIC_CODE(0x00413ce0,nfs::ai::RebindAirborne_413ce0);
NFS_BIND_CODE(0x00421bd0,nfs::ai::ConstructAirborne_421bd0);
NFS_DIAGNOSTIC_CODE(0x00421bd0,nfs::ai::ConstructAirborne_421bd0);
NFS_BIND_CODE(0x00421c70,nfs::ai::StartAirborne_421c70);
NFS_DIAGNOSTIC_CODE(0x00421c70,nfs::ai::StartAirborne_421c70);
NFS_BIND_CODE(0x00421c80,nfs::ai::FinishAirborne_421c80);
NFS_DIAGNOSTIC_CODE(0x00421c80,nfs::ai::FinishAirborne_421c80);
NFS_BIND_CODE(0x00421c90,nfs::ai::AdjustAirborne_421c90);
NFS_DIAGNOSTIC_CODE(0x00421c90,nfs::ai::AdjustAirborne_421c90);
NFS_BIND_CODE(0x00421ca0,nfs::ai::DeleteAirborne_421ca0);
NFS_DIAGNOSTIC_CODE(0x00421ca0,nfs::ai::DeleteAirborne_421ca0);
NFS_BIND_CODE(0x00421cd0,nfs::ai::DestroyAirborne_421cd0);
NFS_DIAGNOSTIC_CODE(0x00421cd0,nfs::ai::DestroyAirborne_421cd0);
NFS_BIND_CODE(0x00428220,nfs::ai::CreateAirborne_428220);
NFS_DIAGNOSTIC_CODE(0x00428220,nfs::ai::CreateAirborne_428220);
#else
} // namespace nfs::ai
#endif

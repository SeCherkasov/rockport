#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/ai/pursuit/pursuit_vehicle_construction.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "game/math/vectors/vector_constants.h"
#include "game/sim/registered_interface.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using RawWord = unsigned __attribute__((may_alias));
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void Store(void* object, unsigned offset, unsigned word) {
    *reinterpret_cast<volatile RawWord*>(static_cast<unsigned char*>(object) + offset) = word;
}
void Byte(void* object, unsigned offset, unsigned char value) {
    *reinterpret_cast<volatile unsigned char*>(static_cast<unsigned char*>(object) + offset) = value;
}
void CopySeed(void* object, unsigned offset) {
    for (unsigned i = 0; i != 12; i += 4) {
        const unsigned word = ::nfs::math::vectorConstants.ReadZeroVectorBits(i / 4u);
        Store(object, offset + i, word);
    }
}
#define CONSTRUCTION_FRAME __attribute__((noipa, optimize("no-omit-frame-pointer")))
#define CONSTRUCTION_X87 "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"

struct CapturedOwner { void* owner; unsigned phase; };
CapturedOwner CapturePursuitOwner(const volatile unsigned& ownerWord) {
    unsigned phase = Global<const volatile RawWord>(NFS_AT(data_0090D618));
    asm volatile("" : "+r"(phase) : : "memory");
    return {reinterpret_cast<void*>(ownerWord), phase};
}

// Native reads owner+4 before credit0, even when that holder is null.
CONSTRUCTION_FRAME void* CaptureRegistry(void* owner, volatile int* credit) {
    volatile unsigned anchor = 0;
    void* holder;
    asm volatile("lea %[anchor],%%eax\n\tmovl 4(%%esi),%%eax\n\tmovl $0,(%%edi)"
        : "=&a"(holder) : "S"(owner), "D"(credit), [anchor] "m"(anchor) : "memory");
    return holder == nullptr ? nullptr : reinterpret_cast<void*>(reinterpret_cast<unsigned>(holder) + 0x10u);
}

// PUSH node/key precedes publication of the link's table and back pointer.
CONSTRUCTION_FRAME void RegisterListener(sim::RegisteredInterface* node, void* registry, unsigned key) {
    volatile unsigned anchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tpushl %%esi\n\tpushl %%edi\n\t"
        "movl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x4, 0x00890970) ",0(%%esi)\n\tmovl %%ebx,4(%%esi)\n\t"
        "movl %%ebx,%%ecx\n\tcall %P[insert]"
        : : "S"(node), "D"(key), "b"(registry), [anchor] "m"(anchor),
          [insert] "i"(&stl::SortedInsert8)
        : "eax", "ecx", "edx", "cc", "memory", CONSTRUCTION_X87);
}

// Credit1 is published after the wide sum, before its binary32 store.
CONSTRUCTION_FRAME void AdvancePursuitPhase(volatile int* credit) {
    volatile unsigned anchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tflds %[timer]\n\tfadds %[eighth]\n\t"
        "movl $1,(%%edi)\n\tfsts %[timer]\n\tfcomps %[one]\n\tfnstsw %%ax\n\t"
        "testb $1,%%ah\n\tjne 1f\n\tmovl $0,%[timer]\n\t1:"
        : [timer] "+m"(Global<float>(NFS_AT(data_0090D618)))
        : "D"(credit), [anchor] "m"(anchor),
          [eighth] "m"(Global<const float>(NFS_AT(earlySharedFloatOneEighth))),
          [one] "m"(Global<const float>(NFS_AT(sharedUnitAndBaseInterface)))
        : "eax", "cc", "memory", CONSTRUCTION_X87);
}

// The null hash word stays pending through key and two shared-stamp stores.
CONSTRUCTION_FRAME void PublishInitialPhase(AIVehiclePursuit* self) {
    volatile unsigned anchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tpushl $0\n\tmovl $0,0x79c(%%esi)\n\t"
        "movl $0x42c60000,0x798(%%esi)\n\tcall " NFS_ASM_CODE(6079040) "\n\t"
        "movl %%eax,0x7a0(%%esi)\n\tmovl " NFS_ASM_AT(publishedWorldClockTicks, +0x0, 0x00925ae8) ",%%eax\n\t"
        "movl %%eax,0x774(%%esi)\n\tmovl %%eax,0x770(%%esi)\n\taddl $4,%%esp\n\t"
        "movl %%eax,0x76c(%%esi)"
        : : "S"(self), [anchor] "m"(anchor)
        : "eax", "ecx", "edx", "cc", "memory", CONSTRUCTION_X87);
}

void InstallHelicopterTables(AIVehicleHelicopter* self) {
    asm volatile("flds %[timer]\n\tfadds %[ten]\n\t"
        "movl $" NFS_ASM_AT(rdata_00891F18, +0x1c0, 0x008920d8) ",0(%[self])\n\t"
        "movl $" NFS_ASM_AT(rdata_00891F18, +0x1b8, 0x008920d0) ",8(%[self])\n\t"
        "movl $" NFS_ASM_AT(rdata_00891F18, +0xe0, 0x00891ff8) ",0x4c(%[self])\n\t"
        "movl $" NFS_ASM_AT(rdata_00891F18, +0xd8, 0x00891ff0) ",0x54(%[self])\n\tfstps %[timer]"
        : [timer] "+m"(Global<float>(NFS_AT(data_0090D9A8)))
        : [self] "r"(self), [ten] "m"(Global<const float>(NFS_AT(earlySharedFloatTen)))
        : "memory", "st");
}

// Holder/table lookup precedes PUSH key; credit1 follows it while pending.
CONSTRUCTION_FRAME void* FindHelicopterBody(AIVehicleHelicopter* self, volatile int* credit) {
    volatile unsigned anchor = 0;
    void* body;
    asm volatile("lea %[anchor],%%eax\n\tmovl 0x34(%%esi),%%eax\n\tmovl 4(%%eax),%%ecx\n\t"
        "pushl $" NFS_ASM_CODE(4210768) "\n\tmovl $1,(%%edi)\n\tcall %P[find]"
        : "=&a"(body) : "S"(self), "D"(credit), [anchor] "m"(anchor), [find] "i"(&stl::SortedFindValue8)
        : "ecx", "edx", "cc", "memory", CONSTRUCTION_X87);
    return body;
}
#undef CONSTRUCTION_FRAME
#undef CONSTRUCTION_X87
}  // namespace

struct PursuitVehicleConstruction::State {
    void* storage;
    const volatile unsigned* actualOwner;
    bool helicopter;
    volatile int credit;
};
AIVehiclePursuit* PursuitVehicleConstruction::BuildPursuit(AIVehiclePursuit* self, const volatile unsigned& ownerWord) {
    State s{self, &ownerWord, false, -1};
    platform::RunWithRuntimeCleanup(BuildPursuitBody, Unwind, &s);
    return self;
}
AIVehicleHelicopter* PursuitVehicleConstruction::BuildHelicopter(AIVehicleHelicopter* self, const volatile unsigned& ownerWord) {
    State s{self, &ownerWord, true, -1};
    platform::RunWithRuntimeCleanup(BuildHelicopterBody, Unwind, &s);
    return self;
}
void PursuitVehicleConstruction::BuildPursuitBody(void* payload) {
    auto& s = *static_cast<State*>(payload);
    auto* const self = static_cast<AIVehiclePursuit*>(s.storage);
    const CapturedOwner input = CapturePursuitOwner(*s.actualOwner);
    AIVehiclePid::Construct(&self->base, input.owner, 0x3e000000u, input.phase, 0);
    void* const registry = CaptureRegistry(input.owner, &s.credit);
    auto* const listener = reinterpret_cast<sim::RegisteredInterface*>(reinterpret_cast<unsigned>(self) + 0x758u);
    RegisterListener(listener, registry, CodeAddress(0x004038e0));
    Store(self, 0x758, NFS_AT(rdata_0089098C, 0x174));
    Store(self, 0x758, NFS_AT(rdata_00891990, 0x3b8));
    InitializePursuitFields(*self);
    AdvancePursuitPhase(&s.credit);
    PublishInitialPhase(self);
    s.credit = -1;
}
void PursuitVehicleConstruction::InitializePursuitFields(AIVehiclePursuit& self) {
    Store(&self, 0, NFS_AT(rdata_00891990, 0x530));
    Store(&self, 8, NFS_AT(rdata_00891990, 0x528));
    Store(&self, 0x4c, NFS_AT(rdata_00891990, 0x450));
    Store(&self, 0x54, NFS_AT(rdata_00891990, 0x448));
    self.sirenEligible = 0; Byte(&self, 0x761, 0); Byte(&self, 0x762, 0); Byte(&self, 0x763, 0);
    self.sirenState = -1; self.sirenFresh = 0;
    self.sirenCooldownStamp = 0; self.sirenPhaseStamp = 0; self.sirenSpeechStamp = 0;
    self.sirenSpeechEnabled = 0; Byte(&self, 0x779, 0); Byte(&self, 0x77a, 0);
    CopySeed(&self, 0x77c);
    Store(&self, 0x794, 0); Store(&self, 0x7a0, 0);
}
void PursuitVehicleConstruction::BuildHelicopterBody(void* payload) {
    auto& s = *static_cast<State*>(payload);
    auto* const self = static_cast<AIVehicleHelicopter*>(s.storage);
    void* const owner = reinterpret_cast<void*>(*s.actualOwner);
    Pursuit(&self->base, owner);
    void* const registry = CaptureRegistry(owner, &s.credit);
    auto* const listener = reinterpret_cast<sim::RegisteredInterface*>(reinterpret_cast<unsigned>(self) + 0x7a4u);
    RegisterListener(listener, registry, CodeAddress(0x00404060));
    Store(self, 0x7a4, NFS_AT(rdata_0089098C, 0x20c));
    InstallHelicopterTables(self);
    Store(self, 0x758, dispatch::PursuitVehiclesAndTraffic::At<0x48u>());
    Store(self, 0x7a4, dispatch::PursuitVehiclesAndTraffic::At<>());
    InitializeHelicopterFields(*self);
    void* const body = FindHelicopterBody(self, &s.credit);
    *static_cast<void* volatile*>(&self->field_8b0) = body;
    Byte(self, 0x7d4, 0);
    CopySeed(self, 0x7b8); CopySeed(self, 0x7c4); CopySeed(self, 0x7ac);
    s.credit = -1;
}
void PursuitVehicleConstruction::InitializeHelicopterFields(AIVehicleHelicopter& self) {
    Byte(&self, 0x7d5, 0); Store(&self, 0x7d8, 0x41f00000);
    Store(&self, 0x7dc, 0); Store(&self, 0x7e0, 0); Byte(&self, 0x7f4, 0);
    Store(&self, 0x7f0, 0x447a0000); Store(&self, 0x830, 0x447a0000);
    Byte(&self, 0x834, 0); Store(&self, 0x870, 0x447a0000); Byte(&self, 0x874, 0);
}
void PursuitVehicleConstruction::ReleaseListener(void* payload) {
    auto& s = *static_cast<State*>(payload);
    auto* const node = reinterpret_cast<sim::RegisteredInterface*>(reinterpret_cast<unsigned>(s.storage) + (s.helicopter ? 0x7a4u : 0x758u));
    node->Release();
}
void PursuitVehicleConstruction::Unwind(void* payload) {
    auto& s = *static_cast<State*>(payload);
    if (s.credit == 1) {
        s.credit = 0;
        platform::RunWithRuntimeCleanup(ReleaseListener, Unwind, &s);
    }
    if (s.credit == 0) {
        s.credit = -1;
        if (s.helicopter) AIVehiclePursuit::Destroy(static_cast<AIVehiclePursuit*>(s.storage));
        else static_cast<AIVehiclePid*>(s.storage)->Destroy();
    }
}
}  // namespace nfs::ai

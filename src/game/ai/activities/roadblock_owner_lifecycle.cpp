#include "game/ai/actions/registered_activity_tables.h"
#include "game/sim/registered_interface.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "game/math/vectors/vector_constants.h"
#include "game/ai/legacy/class_008921c4.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/activity.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using Word = unsigned __attribute__((may_alias));
using Plain = void NFS_THISCALL(void*);
using RemoveEntry = void NFS_THISCALL(void*, void*);
volatile Word& Cell(void* self, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(static_cast<unsigned char*>(self) + offset);
}
void* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(self) + offset);
}
void CreditByte(volatile unsigned& credit, unsigned char value) {
    *reinterpret_cast<volatile unsigned char*>(&credit) = value;
}
void ReleaseVector(void* self, unsigned offset, volatile unsigned& credit,
                   unsigned char next) {
    const unsigned first = Cell(self, offset);
    // Native captures first before lowering the credit; capacity is read later.
    CreditByte(credit, next);
    if (first != 0) {
        const unsigned bytes = (Cell(self, offset + 8) - first) & ~3u;
        memory::PoolFree(reinterpret_cast<void*>(first), bytes, nullptr);
    }
    Cell(self, offset) = 0;
    Cell(self, offset + 4) = 0;
    Cell(self, offset + 8) = 0;
}

// The constructor transports four words but reads none. The factory writes
// only three words; leave the fourth outgoing word uninitialized as native.
Class_008921C4* __attribute__((naked, noipa))
ConstructPacket(Class_008921C4*, const volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $16,%%esp\n\t"
        "mov 12(%%ebp),%%edx\n\tmov (%%edx),%%eax\n\tmov %%eax,(%%esp)\n\t"
        "mov 4(%%edx),%%eax\n\tmov %%eax,4(%%esp)\n\t"
        "mov 8(%%edx),%%eax\n\tmov %%eax,8(%%esp)\n\tmov 8(%%ebp),%%ecx\n\t"
        "call %c[target]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret\n\t"
        : : [target] "i"(&Class_008921C4::ConstructEntry) : "memory");
}

// Scalar deletion continues with the ESI value restored by the destructor.
void* __attribute__((naked, noipa)) DestroyScalarReceiver(void*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tpush %%esi\n\t.cfi_offset 6,-12\n\t"
        "and $-16,%%esp\n\tmov 8(%%ebp),%%esi\n\tmov %%esi,%%ecx\n\t"
        "call %c[target]\n\tmov %%esi,%%eax\n\tmov -4(%%ebp),%%esi\n\t.cfi_restore 6\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret\n\t"
        : : [target] "i"(&Class_008921C4::DestroyEntry) : "memory");
}
}  // namespace

struct Class_008921C4::Lifetime {
    Class_008921C4* self;
    volatile unsigned* frame;
    unsigned selfCell;
    unsigned creditCell;
    bool constructing;
    bool completed;
};

struct Class_008921C4::Creation {
    volatile unsigned* frame;
    const volatile unsigned* arguments;
    void* result;
    bool completed;
};

void Class_008921C4::RestoreLifetimeTables() {
    Cell(this, 0) = dispatch::PursuitVehiclesAndTraffic::At<0x2acu>();
    Cell(this, 8) = dispatch::PursuitVehiclesAndTraffic::At<0x2a4u>();
    Cell(this, 0x2c) = dispatch::PursuitVehiclesAndTraffic::At<0x290u>();
    Cell(this, 0x38) = dispatch::PursuitVehiclesAndTraffic::At<0x274u>();
    Cell(this, 0x48) = dispatch::PursuitVehiclesAndTraffic::At<0x218u>();
}

void Class_008921C4::ConstructBody(void* payload) {
    auto& work = *static_cast<Lifetime*>(payload);
    auto* const self = work.self;
    work.frame[work.selfCell] = reinterpret_cast<unsigned>(self);
    sim::SimActivity::Initialize(self, 1);
    work.frame[work.creditCell] = 0;
    void* const owner = self != nullptr ? Bytes(self, 0x10) : nullptr;
    sim::RegisteredInterface::InitializeRoadBlock(
        static_cast<sim::RegisteredInterface*>(Bytes(self, 0x48)), owner);
    self->RestoreLifetimeTables();
    Cell(self, 0x54) = 0;
    Cell(self, 0x58) = 0;
    Cell(self, 0x5c) = 0;
    Cell(self, 0x64) = 0;
    Cell(self, 0x68) = 0;
    Cell(self, 0x6c) = 0;
    static_cast<volatile unsigned&>(self->unk_70) = 0;
    static_cast<volatile unsigned char&>(self->field_74) = 0;
    static_cast<volatile unsigned short&>(self->field_76) = 0;
    static_cast<volatile unsigned short&>(self->field_78) = 0;
    static_cast<volatile unsigned short&>(self->field_7a) = 0;
    Cell(self, 0xa0) = 0;
    *reinterpret_cast<volatile unsigned char*>(Bytes(self, 0xa4)) = 0;
    Cell(self, 0x94) = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    Cell(self, 0x98) = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    Cell(self, 0x9c) = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    // Native returns with credit0, rather than disarming its actual state cell.
    work.completed = true;
}

void Class_008921C4::DestroyBody(void* payload) {
    auto& work = *static_cast<Lifetime*>(payload);
    auto* const self = work.self;
    self->RestoreLifetimeTables();
    auto& credit = work.frame[work.creditCell];
    credit = 3;
    CodeAt<Plain>(0x006e9c40u)(self);
    ReleaseVector(self, 0x64, credit, 2);
    ReleaseVector(self, 0x54, credit, 1);
    CreditByte(credit, 0);
    Cell(self, 0x48) = NFS_AT(registeredAiInterfaceTables);
    CodeAt<Plain>(0x00425850u)(Bytes(self, 0x50));
    Cell(self, 0x48) = NFS_AT(sharedUnitAndBaseInterface, 4);
    void* const registry = reinterpret_cast<void*>(Cell(self, 0x4c));
    CodeAt<RemoveEntry>(0x005d5a50u)(registry, Bytes(self, 0x48));
    credit = ~0u;
    reinterpret_cast<sim::SimActivity*>(self)->Destroy();
}

void Class_008921C4::ReleaseLifetimeCredit(void* payload) {
    auto& work = *static_cast<Lifetime*>(payload);
    const unsigned old = work.frame[work.creditCell];
    work.frame[work.creditCell] = old - 1u;
    // Every native funclet re-reads the actual saved-self cell after transition.
    if (work.constructing) {
        void* const self = reinterpret_cast<void*>(work.frame[work.selfCell]);
        if (old == 2) CodeAt<Plain>(0x0042f970u)(Bytes(self, 0x50));
        else if (old == 1) CodeAt<Plain>(0x0042e260u)(Bytes(self, 0x48));
        else reinterpret_cast<sim::SimActivity*>(self)->Destroy();
    } else if (old == 1) {
        // The native nullable adjustment is stored into the real E-20 scratch.
        work.frame[3] = work.frame[work.selfCell] != 0
                            ? work.frame[work.selfCell] + 0x48u : 0u;
        CodeAt<Plain>(0x0042e260u)(reinterpret_cast<void*>(work.frame[3]));
    } else {
        void* const self = reinterpret_cast<void*>(work.frame[work.selfCell]);
        if (old == 3) CodeAt<Plain>(0x004327e0u)(Bytes(self, 0x60));
        else if (old == 2) CodeAt<Plain>(0x0042f970u)(Bytes(self, 0x50));
        else reinterpret_cast<sim::SimActivity*>(self)->Destroy();
    }
}

void Class_008921C4::UnwindLifetime(void* payload) {
    auto& work = *static_cast<Lifetime*>(payload);
    if (work.completed) return;
    const unsigned credit = work.frame[work.creditCell];
    if (credit > (work.constructing ? 2u : 3u)) return;
    platform::RunWithRuntimeCleanup(&ReleaseLifetimeCredit, &UnwindLifetime, payload);
}

Class_008921C4* Class_008921C4::ConstructIncoming(
    Class_008921C4* self, volatile unsigned* frame) {
    Lifetime work{self, frame, 3, 6, true, false};
    platform::RunWithRuntimeCleanup(&ConstructBody, &UnwindLifetime, &work);
    return self;
}

void Class_008921C4::DestroyIncoming(Class_008921C4* self, volatile unsigned* frame) {
    frame[4] = reinterpret_cast<unsigned>(self);
    Lifetime work{self, frame, 4, 7, false, false};
    platform::RunWithRuntimeCleanup(&DestroyBody, &UnwindLifetime, &work);
}

void Class_008921C4::CreateBody(void* payload) {
    auto& work = *static_cast<Creation*>(payload);
    void* const allocation = memory::PoolAlloc(0xa8, nullptr);
    work.frame[0] = reinterpret_cast<unsigned>(allocation);
    work.frame[4] = 0;
    if (allocation != nullptr) {
        volatile unsigned packet[3];
        packet[0] = work.arguments[0];
        packet[1] = work.arguments[1];
        packet[2] = work.arguments[2];
        Class_008921C4* const built = ConstructPacket(
            static_cast<Class_008921C4*>(allocation), packet);
        work.result = built != nullptr ? Bytes(built, 0x2c) : nullptr;
    } else {
        work.result = nullptr;
    }
    // Keep native state0 intact while suppressing runtime normal cleanup.
    work.completed = true;
}

void Class_008921C4::ReleaseFailedCreation(void* payload) {
    auto& work = *static_cast<Creation*>(payload);
    if (!work.completed && work.frame[4] == 0) {
        work.frame[4] = ~0u;
        memory::FastMem::ReleaseBlock(reinterpret_cast<void*>(work.frame[0]), 0xa8);
    }
}

void* Class_008921C4::CreateIncoming(
    volatile unsigned* frame, const volatile unsigned* arguments) {
    Creation work{frame, arguments, nullptr, false};
    platform::RunWithRuntimeCleanup(&CreateBody, &ReleaseFailedCreation, &work);
    return work.result;
}

Class_008921C4* Class_008921C4::DeleteIncoming(
    void* self, const volatile unsigned* flags) {
    self = DestroyScalarReceiver(self);
    if ((*reinterpret_cast<const volatile unsigned char*>(flags) & 1u) != 0 &&
        self != nullptr) {
        memory::PoolFree(self, 0xa8, nullptr);
    }
    return static_cast<Class_008921C4*>(self);
}

Class_008921C4* Class_008921C4::Construct(Class_008921C4* self) {
    return ConstructEntry(self, 0, 0, 0, 0);
}
void* Class_008921C4::Create(unsigned first, unsigned second, unsigned third) {
    return CreateEntry(first, second, third);
}
void Class_008921C4::Destroy() { DestroyEntry(this); }

Class_008921C4* NFS_THISCALL Class_008921C4::ConstructEntry(
    Class_008921C4*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile(
        "push $-1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "sub $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset 8\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-24\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-28\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-32\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-36\n\t"
        "mov %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "lea 4(%%ebp),%%eax\n\t"
        "and $-16,%%esp\n\t"
        "sub $8,%%esp\n\t"
        "push %%eax\n\t"
        "push %%ecx\n\t"
        "call %c[target]\n\t"
        "mov %%ebp,%%esp\n\t"
        "pop %%ebp\n\t"
        ".cfi_def_cfa 4,32\n\t"
        ".cfi_restore 5\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "pop %%ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        "lea 16(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -16\n\t"
        "ret $16\n\t"
        : : [target] "i"(&Class_008921C4::ConstructIncoming) : "memory");
}

void NFS_THISCALL Class_008921C4::DestroyEntry(void*) {
    asm volatile(
        "push $-1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "sub $16,%%esp\n\t"
        ".cfi_adjust_cfa_offset 16\n\t"
        "push %%ebx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 3,-28\n\t"
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-32\n\t"
        "push %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 7,-36\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-40\n\t"
        "mov %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "lea 4(%%ebp),%%eax\n\t"
        "and $-16,%%esp\n\t"
        "sub $8,%%esp\n\t"
        "push %%eax\n\t"
        "push %%ecx\n\t"
        "call %c[target]\n\t"
        "mov %%ebp,%%esp\n\t"
        "pop %%ebp\n\t"
        ".cfi_def_cfa 4,36\n\t"
        ".cfi_restore 5\n\t"
        "pop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 7\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "pop %%ebx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 3\n\t"
        "lea 20(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -20\n\t"
        "ret\n\t"
        : : [target] "i"(&Class_008921C4::DestroyIncoming) : "memory");
}

void* Class_008921C4::CreateEntry(unsigned, unsigned, unsigned) {
    asm volatile(
        "push $-1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "sub $16,%%esp\n\t"
        ".cfi_adjust_cfa_offset 16\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-28\n\t"
        "mov %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "lea 4(%%ebp),%%eax\n\t"
        "lea 28(%%ebp),%%edx\n\t"
        "and $-16,%%esp\n\t"
        "sub $8,%%esp\n\t"
        "push %%edx\n\t"
        "push %%eax\n\t"
        "call %c[target]\n\t"
        "mov %%ebp,%%esp\n\t"
        "pop %%ebp\n\t"
        ".cfi_def_cfa 4,24\n\t"
        ".cfi_restore 5\n\t"
        "lea 20(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -20\n\t"
        "ret\n\t"
        : : [target] "i"(&Class_008921C4::CreateIncoming) : "memory");
}

Class_008921C4* NFS_THISCALL Class_008921C4::DeleteEntry(void*, unsigned) {
    asm volatile(
        "push %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 6,-8\n\t"
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-12\n\t"
        "mov %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "lea 12(%%ebp),%%eax\n\t"
        "and $-16,%%esp\n\t"
        "sub $8,%%esp\n\t"
        "push %%eax\n\t"
        "push %%ecx\n\t"
        "call %c[target]\n\t"
        "mov %%ebp,%%esp\n\t"
        "pop %%ebp\n\t"
        ".cfi_def_cfa 4,8\n\t"
        ".cfi_restore 5\n\t"
        "pop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        ".cfi_restore 6\n\t"
        "ret $4\n\t"
        : : [target] "i"(&Class_008921C4::DeleteIncoming) : "memory");
}

Class_008921C4* NFS_THISCALL Class_008921C4::DeleteTaskEntry(void*, unsigned) {
    asm volatile(
        "sub $8,%%ecx\n\t"
        "jmp %c[target]\n\t"
        : : [target] "i"(&Class_008921C4::DeleteEntry) : "memory");
}

Class_008921C4* NFS_THISCALL Class_008921C4::DeleteActivityEntry(void*, unsigned) {
    asm volatile(
        "sub $44,%%ecx\n\t"
        "jmp %c[target]\n\t"
        : : [target] "i"(&Class_008921C4::DeleteEntry) : "memory");
}

Class_008921C4* NFS_THISCALL Class_008921C4::DeleteListenerEntry(void*, unsigned) {
    asm volatile(
        "sub $56,%%ecx\n\t"
        "jmp %c[target]\n\t"
        : : [target] "i"(&Class_008921C4::DeleteEntry) : "memory");
}

Class_008921C4* NFS_THISCALL Class_008921C4::DeleteRoadblockEntry(void*, unsigned) {
    asm volatile(
        "sub $72,%%ecx\n\t"
        "jmp %c[target]\n\t"
        : : [target] "i"(&Class_008921C4::DeleteEntry) : "memory");
}

// The AIRoadBlock receiver is the registered interface at owner +0x48.
template <unsigned FieldOffset>
__attribute__((naked, noipa)) unsigned char NFS_THISCALL ReadRoadblockFlag(
    const sim::RegisteredInterface*) {
    asm volatile("movb %c0(%%ecx), %%al\n\tret" :: "i"(FieldOffset - 0x48u) : "eax");
}
constexpr unsigned kRoadblockFlag74Offset = offsetof(Class_008921C4, field_74);
constexpr unsigned kRoadblockFlagA4Offset = offsetof(Class_008921C4, field_a4);

void NFS_THISCALL Class_008921C4::SetRoadblockFlagEntry(void*, unsigned) {
    constexpr auto offset = kRoadblockFlag74Offset - 0x48u;
    asm volatile("movb 4(%%esp), %%al\n\tmovb %%al, %c0(%%ecx)\n\tret $4"
                 :: "i"(offset) : "eax", "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0043dab0, nfs::ai::Class_008921C4::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x0043dab0, nfs::ai::Class_008921C4::ConstructEntry);

NFS_BIND_CODE(0x0043db80, nfs::ai::Class_008921C4::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x0043db80, nfs::ai::Class_008921C4::CreateEntry);

NFS_BIND_CODE(0x00432820, nfs::ai::Class_008921C4::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x00432820, nfs::ai::Class_008921C4::DestroyEntry);

NFS_BIND_CODE(0x00433cc0, nfs::ai::Class_008921C4::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x00433cc0, nfs::ai::Class_008921C4::DeleteEntry);

NFS_BIND_CODE(0x00432a70, nfs::ai::Class_008921C4::DeleteTaskEntry);
NFS_DIAGNOSTIC_CODE(0x00432a70, nfs::ai::Class_008921C4::DeleteTaskEntry);

NFS_BIND_CODE(0x00432a80, nfs::ai::Class_008921C4::DeleteActivityEntry);
NFS_DIAGNOSTIC_CODE(0x00432a80, nfs::ai::Class_008921C4::DeleteActivityEntry);

NFS_BIND_CODE(0x00432a90, nfs::ai::Class_008921C4::DeleteListenerEntry);
NFS_DIAGNOSTIC_CODE(0x00432a90, nfs::ai::Class_008921C4::DeleteListenerEntry);

NFS_BIND_CODE(0x00432aa0, nfs::ai::Class_008921C4::DeleteRoadblockEntry);
NFS_DIAGNOSTIC_CODE(0x00432aa0, nfs::ai::Class_008921C4::DeleteRoadblockEntry);

NFS_BIND_CODE(0x00432980, nfs::ai::ReadRoadblockFlag<nfs::ai::kRoadblockFlag74Offset>);
NFS_DIAGNOSTIC_CODE(0x00432980, nfs::ai::ReadRoadblockFlag<nfs::ai::kRoadblockFlag74Offset>);
NFS_BIND_CODE(0x00432970, nfs::ai::Class_008921C4::SetRoadblockFlagEntry);
NFS_DIAGNOSTIC_CODE(0x00432970, nfs::ai::Class_008921C4::SetRoadblockFlagEntry);

NFS_BIND_CODE(0x00432a60, nfs::ai::ReadRoadblockFlag<nfs::ai::kRoadblockFlagA4Offset>);
NFS_DIAGNOSTIC_CODE(0x00432a60, nfs::ai::ReadRoadblockFlag<nfs::ai::kRoadblockFlagA4Offset>);

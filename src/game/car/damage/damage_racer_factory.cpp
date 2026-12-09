#include "game/car/damage/damage_racer_factory.h"
#include "platform/debug_break.h"
#include "game/car/damage/damageracer.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include <cstddef>

namespace nfs::message { unsigned* DamageParams_TypeName(unsigned*); }
namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) DamageParameterRecordView {
    unsigned name;
    unsigned type;
};
static_assert(offsetof(DamageParameterRecordView, type) == 4);

unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
struct FactoryOperation {
    volatile Word* incoming;
    void* scratch;
    volatile int state = -1;
    DamageRacer* reply = nullptr;
};

void ReleaseFailedConstruction(void* payload) {
    auto& work = *static_cast<FactoryOperation*>(payload);
    if (work.state == 0) {
        work.state = -1;
        // Native action87E070 reads actual caller S1 late, not a block copy.
        void* const block = reinterpret_cast<void*>(*work.incoming);
        using Release = void(void*, unsigned);
        CodeAt<Release>(0x006681b0u)(block, 0xd8u);
    }
}
}  // namespace

void DamageRacerFactory::CreateProtected(void* payload) {
    auto& work = *static_cast<FactoryOperation*>(payload);
    void** const heldSlot = Opaque(reinterpret_cast<void**>(*work.incoming));
    const unsigned record = Read(Address(heldSlot));
    message::DamageParams_TypeName(const_cast<Word*>(work.incoming));
    // A different type proceeds; only a matching type with another name asserts.
    if (Read(record + offsetof(DamageParameterRecordView, type)) == 0xa6b47facu) {
        const unsigned name = Read(record + offsetof(DamageParameterRecordView, name));
        const unsigned expectedName = *work.incoming;
        if (name != expectedName) ::nfs::platform::BreakIntoDebugger();
    }
    void* const block = memory::PoolAlloc(0xd8u, nullptr);
    *work.incoming = Address(block);
    work.state = 0;
    if (block == nullptr) {
        work.state = -1;
        return;
    }
    work.reply = DamageRacer::ConstructEntry(static_cast<DamageRacer*>(block),
                                            heldSlot, work.scratch);
    work.state = -1;
}

DamageRacer* DamageRacerFactory::CreateIncoming(volatile unsigned& incoming,
                                                void* scratch) {
    FactoryOperation work;
    work.incoming = reinterpret_cast<volatile Word*>(&incoming);
    work.scratch = scratch;
    platform::RunWithRuntimeCleanup(CreateProtected, ReleaseFailedConstruction, &work);
    return work.reply;
}

DamageRacer* DamageRacerFactory::CreateEntry(void**) {
    // Native scratch is four untouched words at originalESP-28..-16.
    // Actual S1 at originalESP+4 remains the shared TypeName/allocation/EH home.
    asm volatile("sub $28,%%esp\n\t.cfi_adjust_cfa_offset 28\n\t"
                 "mov %%esp,%%edx\n\tlea 32(%%esp),%%eax\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[body]\n\tadd $36,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -36\n\tret"
        : : [body] "i"(&DamageRacerFactory::CreateIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006bad60, nfs::car::DamageRacerFactory::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006bad60, nfs::car::DamageRacerFactory::CreateEntry);

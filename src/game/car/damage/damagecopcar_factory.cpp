#include "game/car/damage/damagecopcar_factory.h"
#include "platform/debug_break.h"
#include "game/car/damage/damagecopcar.h"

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
    unsigned char unk_08[4];
};
static_assert(offsetof(DamageParameterRecordView, type) == 4);

unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
struct FactoryOperation {
    volatile Word* incoming;
    // The four native scratch words are deliberately uninitialized.
    unsigned scratch[4];
    volatile int state = -1;
    DamageCopCar* reply = nullptr;
};

void ReleaseFailedConstruction(void* payload) {
    auto& work = *static_cast<FactoryOperation*>(payload);
    if (work.state == 0) {
        work.state = -1;
        // The constructor may overwrite the actual incoming word. Native
        // action87E0D0 reads that word, not a private allocated-block snapshot.
        void* const block = reinterpret_cast<void*>(*work.incoming);
        using Release = void(void*, unsigned);
        CodeAt<Release>(0x006681b0u)(block, 0xc0u);
    }
}
}  // namespace

void DamageCopCarFactory::CreateProtected(void* payload) {
    auto& work = *static_cast<FactoryOperation*>(payload);
    void** const heldSlot = Opaque(reinterpret_cast<void**>(*work.incoming));
    const unsigned record = Read(Address(heldSlot));
    message::DamageParams_TypeName(const_cast<Word*>(work.incoming));
    // The type mismatch is not a rejection or a diagnostic here. Only the
    // matching type with a different name reaches the native assert stub.
    if (Read(record + offsetof(DamageParameterRecordView, type)) == 0xa6b47facu) {
        const unsigned name = Read(record + offsetof(DamageParameterRecordView, name));
        const unsigned expectedName = *work.incoming;
        if (name != expectedName) ::nfs::platform::BreakIntoDebugger();
    }
    void* const block = memory::PoolAlloc(0xc0u, nullptr);
    *work.incoming = Address(block);
    work.state = 0;
    if (block == nullptr) {
        work.state = -1;
        return;
    }
    work.reply = DamageCopCar::ConstructEntry(static_cast<DamageCopCar*>(block),
        heldSlot, Address(work.scratch));
    work.state = -1;
}

DamageCopCar* DamageCopCarFactory::CreateIncoming(volatile unsigned& incoming) {
    FactoryOperation work;
    work.incoming = reinterpret_cast<volatile Word*>(&incoming);
    platform::RunWithRuntimeCleanup(CreateProtected, ReleaseFailedConstruction, &work);
    return work.reply;
}

DamageCopCar* DamageCopCarFactory::CreateEntry(void**) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&DamageCopCarFactory::CreateIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006baf40, nfs::car::DamageCopCarFactory::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006baf40, nfs::car::DamageCopCarFactory::CreateEntry);

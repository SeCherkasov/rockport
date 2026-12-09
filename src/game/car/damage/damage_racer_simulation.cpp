#include "game/car/damage/damageracer.h"
#if defined(__x86_64__)
namespace nfs::car {
unsigned DamageRacer::OnTaskSimulate(float elapsed) { SimulateRacerDamage(*this, elapsed); return 0; }
unsigned DamageRacer::GetTireState(unsigned index) const { return index < 4 ? blowoutStates[index] : 0; }
unsigned DamageRacer::CountBlownTires() const {
    unsigned count=0;
    for (unsigned i=0;i<4;++i) if (blowoutStates[i]==2) ++count;
    return count;
}
}
#else

#include "core/hook.h"
#include "core/opaque.h"
#include "game/message/events/event_record_storage.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory { void* BumpAllocate(unsigned); }

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Address(const void* value) { return reinterpret_cast<unsigned>(value); }
unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
void Clear(volatile float& timer) {
    *reinterpret_cast<volatile Word*>(&timer) = 0;
}
const volatile float& Zero() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
}

// FNSTSW writes AX only. Carry the complete physical reply through every
// comparison, including its previous high word from the bound pointer/event.
unsigned CountdownStatus(unsigned reply, const volatile float& timer) {
    asm volatile("flds %[timer]\n\tfcomps %[zero]\n\tfnstsw %%ax"
        : "+a"(reply) : [timer] "m"(timer), [zero] "m"(Zero())
        : "st", "memory");
    return reply;
}
unsigned SubtractElapsed(unsigned reply, volatile float& timer,
                         const volatile float& elapsed) {
    // FST rounds the stored timer to F32, while FCOMP consumes the original
    // extended subtraction. Reloading the stored timer changes this decision.
    asm volatile("flds %[timer]\n\tfsubs %[elapsed]\n\tfsts %[timer]\n\t"
                 "fcomps %[zero]\n\tfnstsw %%ax"
        : "+a"(reply), [timer] "+m"(timer)
        : [elapsed] "m"(elapsed), [zero] "m"(Zero())
        : "st", "memory");
    return reply;
}
unsigned AdvanceNormalized(unsigned reply, volatile float& timer,
                            const volatile float& elapsed,
                            const volatile float& rate) {
    // Keep the quotient in x87 across FCOM, then reload the timer for the
    // subtraction. Odd AH05 means less; even includes equal and unordered.
    asm volatile("flds %[elapsed]\n\tfdivs %[rate]\n\tfcoms %[timer]\n\t"
                 "fnstsw %%ax\n\ttest $5,%%ah\n\tjp .Lspent_%=\n\t"
                 "flds %[timer]\n\tfsub %%st(1),%%st\n\tfstps %[timer]\n\t"
                 "fstp %%st(0)\n\tjmp .Ldone_%=\n\t"
                 ".Lspent_%=:\n\tfstp %%st(0)\n\tmovl $0,%[timer]\n\t"
                 ".Ldone_%=:"
        : "+a"(reply), [timer] "+m"(timer)
        : [elapsed] "m"(elapsed), [rate] "m"(rate)
        : "st", "st(1)", "cc", "memory");
    return reply;
}

struct SimulationOperation {
    DamageRacer* self;
    const volatile float* elapsed;
    volatile Word* allocationCell;
    volatile int state = -1;
    unsigned reply;
};
void DiscardUnfinishedBlowout(void* payload) {
    auto& operation = *static_cast<SimulationOperation*>(payload);
    if (operation.state == 0) {
        operation.state = -1;
        // Native action87C450 reads its saved cell late and removes charge10.
        using Account = void(void*, unsigned);
        CodeAt<Account>(0x00627420u)(
            reinterpret_cast<void*>(*operation.allocationCell), 0x10u);
    }
}
}  // namespace

void DamageRacer::SimulateProtected(void* payload) {
    auto& operation = *static_cast<SimulationOperation*>(payload);
    DamageRacer* const self = Opaque(operation.self);
    unsigned reply = Address(self->boundVehicleInterface);
    if (reply != 0) {
        for (unsigned index = 0; index != 4; ++index) {
            if (self->blowoutStates[index] != 1) continue;
            reply = CountdownStatus(reply, self->blowoutCountdowns[index]);
            if ((reply & 0x4100u) != 0) continue;
            reply = SubtractElapsed(reply, self->blowoutCountdowns[index],
                                    *operation.elapsed);
            if (__builtin_parity((reply >> 8) & 5u) == 0) continue;

            self->blowoutStates[index] = 2;
            Clear(self->blowoutCountdowns[index]);
            void* const event = memory::BumpAllocate(0x10u);
            reply = Address(event);
            *operation.allocationCell = reply;
            operation.state = 0;
            if (event != nullptr) {
                const unsigned owner = Read(Address(self) + 0x34);
                const unsigned ownerToken = Read(owner + 8);
                reply = Address(message::EventRecordStorage::InitializeTwo(event,
                    NFS_AT_INT(rdata_008A7654,
                        __builtin_offsetof(copy::Rdata_008A7654, field_08)),
                    reinterpret_cast<void*>(ownerToken),
                    reinterpret_cast<void*>(index)));
            }
            operation.state = -1;
        }
    }

    reply = CountdownStatus(reply, self->normalizedCountdown);
    if ((reply & 0x4100u) == 0) {
        const unsigned pace = Address(self->countdownRateSource);
        const auto& rate = *reinterpret_cast<const volatile float*>(pace + 0x50);
        reply = CountdownStatus(reply, rate);
        if ((reply & 0x4100u) == 0) {
            operation.reply = AdvanceNormalized(reply, self->normalizedCountdown,
                                                *operation.elapsed, rate);
            return;
        }
    }
    Clear(self->normalizedCountdown);
    operation.reply = reply;
}

unsigned DamageRacer::SimulateIncoming(DamageRacer* self,
                                       const volatile float& elapsed,
                                       volatile unsigned& allocationCell) {
    SimulationOperation operation{self, &elapsed,
        reinterpret_cast<volatile Word*>(&allocationCell)};
    platform::RunWithRuntimeCleanup(SimulateProtected, DiscardUnfinishedBlowout,
                                    &operation);
    return operation.reply;
}

unsigned DamageRacer::OnTaskSimulate(float elapsed) {
    volatile unsigned allocationCell = Address(this);
    return SimulateIncoming(this, elapsed, allocationCell);
}

unsigned NFS_THISCALL DamageRacer::OnTaskSimulateEntry(DamageRacer*, unsigned) {
    // Actual S4 is reread for each subtraction/division. Native's pushed ECX
    // cell at originalESP-16 becomes the unfinished-event home after allocate.
    asm volatile("sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
                 "mov %%ecx,(%%esp)\n\tmov %%esp,%%edx\n\t"
                 "lea 20(%%esp),%%eax\n\tpush %%edx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "add $28,%%esp\n\t.cfi_adjust_cfa_offset -28\n\tret $4"
        : : [body] "i"(&DamageRacer::SimulateIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0069c7d0, nfs::car::DamageRacer::OnTaskSimulateEntry);
NFS_DIAGNOSTIC_CODE(0x0069c7d0, nfs::car::DamageRacer::OnTaskSimulateEntry);
#endif

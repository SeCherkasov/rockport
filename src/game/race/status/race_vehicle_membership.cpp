#include "game/race/status/race_status.h"
#include "game/sim/bound_interface_registry.h"
#include "game/race/status/race_progress_thresholds.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void*, const void*, unsigned);
}

namespace nfs::race {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Address(const volatile void* value) { return reinterpret_cast<unsigned>(value); }
unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
int Count(RaceStatus* status) {
    return static_cast<volatile RaceStatus*>(status)->racerCount;
}
unsigned ByteReply(unsigned physical, unsigned byte) {
    return (physical & 0xffffff00u) | byte;
}
unsigned ResolveRacer(unsigned key) {
    // Native samples count before base; the end pointer is modulo32.
    const unsigned count = ::nfs::sim::ReadBoundInterfaceCount();
    const unsigned first = ::nfs::sim::ReadBoundInterfaceDataWord();
    void* const hit = stl::FindPairByKey_5d51f0(
        reinterpret_cast<void*>(first), reinterpret_cast<void*>(first + count * 8u), key);
    return hit != nullptr ? ReadWord(Address(hit) + 4u) : 0;
}

// These private packets capture the actual EAX of existing virtual entries.
// Their public provider signatures and implementations are left untouched.
unsigned __attribute__((naked, noipa)) EligibilityReply(sim::RegisteredInterface*) {
    asm volatile("movl 4(%esp),%ecx\n\tmovl (%ecx),%eax\n\t"
                 "call *0x88(%eax)\n\tret");
}
unsigned __attribute__((naked, noipa)) FirstThresholdReply(sim::RegisteredInterface*) {
    asm volatile("movl 4(%esp),%ecx\n\tmovl (%ecx),%edx\n\t"
                 "call *0x60(%edx)\n\t"
                 "fcomps " NFS_RACE_VEHICLE_ELIGIBILITY_THRESHOLD "\n\tfnstsw %ax\n\tret");
}
unsigned __attribute__((naked, noipa)) PartThresholdReply(sim::RegisteredInterface*) {
    asm volatile("movl 4(%esp),%ecx\n\tmovl (%ecx),%eax\n\t"
                 "call *0x0c(%eax)\n\t"
                 "pushl %eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call " NFS_ASM_CODE(7263568) "\n\t"
                 "fcomps " NFS_RACE_PROGRESS_SCALE "\n\t"
                 "addl $4,%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "fnstsw %ax\n\tret");
}
} // namespace

unsigned NFS_THISCALL RaceStatus::AllowsRacerVehicle(
        RaceStatus* status, sim::RegisteredInterface* subject) {
    // Native holds the entry subject across callbacks; keep a private snapshot.
    sim::RegisteredInterface* volatile heldSubject = subject;
    const unsigned eligible = EligibilityReply(heldSubject);
    if ((eligible & 0xffu) == 0) return ByteReply(eligible, 1);
    int count = Count(status);
    if (count <= 0) return ByteReply(__builtin_bit_cast(unsigned, count), 1);

    int index = 0;
    unsigned entry = Address(status) + offsetof(RaceStatus, racers);
    do {
        const unsigned key = ReadWord(entry);
        if (key != 0) {
            const unsigned held = ResolveRacer(key);
            if (held != 0) {
                const unsigned registry = ReadWord(held + 4u);
                if (registry == ReadWord(Address(heldSubject) + 4u)) {
                    const unsigned first = FirstThresholdReply(heldSubject);
                    // Native TEST AH,05 / JNP refuses odd parity.
                    if (__builtin_parity(first & 0x0500u) != 0)
                        return ByteReply(first, 0);
                    const unsigned part = PartThresholdReply(heldSubject);
                    return ByteReply(part, __builtin_parity(part & 0x0500u) == 0 ? 1 : 0);
                }
            }
        }
        count = Count(status);
        ++index;
        entry += sizeof(RacerInfo);
    } while (index < count);
    return ByteReply(__builtin_bit_cast(unsigned, count), 1);
}

unsigned RaceStatus::AllowsVehicleIncoming(RaceStatus* status,
                                           const volatile unsigned* actual) {
    auto& fields = *static_cast<volatile RaceStatus*>(status);
    if (fields.racePhase != 1 && fields.field_4548 == 0) {
        auto* const rival = reinterpret_cast<sim::RegisteredInterface*>(actual[1]);
        const unsigned current = ReadWord(NFS_AT(bss_0092C67C));
        bool checkSubject = rival == nullptr && current == 0;
        if (rival != nullptr && current != 0) {
            const unsigned currentRegistry = ReadWord(current + 4u);
            const unsigned rivalRegistry = ReadWord(Address(rival) + 4u);
            checkSubject = rivalRegistry == currentRegistry;
        }
        if (!checkSubject) {
            const void* const peer = reinterpret_cast<void*>(ReadWord(NFS_AT(bss_0092C674)));
            if ((sim::RegisteredInterface::SharesRegistry(rival, peer) & 0xffu) == 0) return 1;
        }
        auto* const subject = reinterpret_cast<sim::RegisteredInterface*>(actual[0]);
        return (AllowsRacerVehicle(status, subject) & 0xffu) != 0 ? 1 : 0;
    }

    int count = Count(status);
    if (count <= 0) return 1;
    // This word is sampled only after the positive-count gate and held across
    // all resolver callbacks; the other branch samples it after its callbacks.
    auto* const subject = reinterpret_cast<sim::RegisteredInterface*>(actual[0]);
    int index = 0;
    unsigned entry = Address(status) + offsetof(RaceStatus, racers);
    do {
        const unsigned key = ReadWord(entry);
        const unsigned held = key != 0 ? ResolveRacer(key) : 0;
        if (held == 0) {
            if (subject == nullptr) return 0;
        } else if (subject != nullptr) {
            unsigned heldRegistry = ReadWord(held + 4u);
            // Preserve the native read order across the emitted comparison.
            asm volatile("" : "+r"(heldRegistry) : : "memory");
            const unsigned subjectRegistry = ReadWord(Address(subject) + 4u);
            if (heldRegistry == subjectRegistry) return 0;
        }
        count = Count(status);
        ++index;
        entry += sizeof(RacerInfo);
    } while (index < count);
    return 1;
}

unsigned NFS_THISCALL RaceStatus::AllowsVehicle(
        RaceStatus*, sim::RegisteredInterface*, sim::RegisteredInterface*) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        :: "i"(&RaceStatus::AllowsVehicleIncoming) : "memory");
}
} // namespace nfs::race

NFS_BIND_CODE(0x005e8960, nfs::race::RaceStatus::AllowsRacerVehicle);
NFS_DIAGNOSTIC_CODE(0x005e8960, nfs::race::RaceStatus::AllowsRacerVehicle);
NFS_BIND_CODE(0x005e8a20, nfs::race::RaceStatus::AllowsVehicle);
NFS_DIAGNOSTIC_CODE(0x005e8a20, nfs::race::RaceStatus::AllowsVehicle);

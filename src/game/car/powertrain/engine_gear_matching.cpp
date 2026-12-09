#include "game/car/powertrain/engineracer.h"
#include "game/car/powertrain/engine_shift_interfaces.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::car {
namespace {
__attribute__((noinline, noipa))
int BorrowSpeed(EngineRacer* self, volatile unsigned* incoming) {
    return self->MatchGear(*incoming);
}
}

int EngineRacer::MatchGear(volatile unsigned& originalSpeed) {
    const float initialSpeed = std::bit_cast<float>(originalSpeed);
    const float zero = *reinterpret_cast<const volatile float*>(
        NFS_AT(sharedFloatZero));
    // Ordered negative only: an unordered speed still enters the gear walk.
    if (initialSpeed < zero) {
        return 0;
    }
    EngineGearbox* const transmission = &gearbox;
    int gear = 2;
    int index = 2;
    if (transmission->Count() <= index) {
        return gear;
    }
    do {
        const int next = std::bit_cast<int>(static_cast<unsigned>(index) + 1u);
        volatile float roundedRatio = static_cast<float>(
            transmission->RatioChange(index, next));
        // The ratio callback may replace original S+4. Do not retain the
        // initial speed or make a private copy of that borrowed word.
        const unsigned speed = originalSpeed;
        using Guess = long double NFS_THISCALL(void*, unsigned, int);
        const long double guess = Named<Guess>(&GuessRPMEntry)(this, speed, index);
        if (!(guess > static_cast<long double>(roundedRatio))) {
            break;
        }
        gear = next;
        index = next;
    } while (index < transmission->Count());
    return gear;
}

// MatchGear's ratio callback precedes a read of the real incoming S+4.
__attribute__((naked, noipa))
int NFS_THISCALL EngineRacer::MatchGearEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" : : "i"(&BorrowSpeed) : "memory");
}
}

NFS_BIND_CODE(0x006a0800, nfs::car::EngineRacer::MatchGearEntry);
NFS_DIAGNOSTIC_CODE(0x006a0800, nfs::car::EngineRacer::MatchGearEntry);

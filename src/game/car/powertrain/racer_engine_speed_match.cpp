#include "game/car/powertrain/engineracer.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {

// Reset's whole-engine virtual slot is shared with EngineDragster. Its C++
// reply is unused here; preserve the physical call's table seed in EAX.
static void ResetForRoadSpeed(EngineRacer* engine, unsigned table)
    __attribute__((naked, noipa));
static void ResetForRoadSpeed(EngineRacer*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov 12(%%ebp),%%eax\n\tcall *8(%%eax)\n\t"
        "mov %%ebp,%%esp\n\t.cfi_def_cfa_register 4\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\tret"
        ::: "memory");
}

}  // namespace

unsigned EngineRacer::MatchRoadSpeed(unsigned speedBits) {
    volatile unsigned originalSpeed = speedBits;
    EngineGearArguments pending;
    const unsigned resetTable = primaryTable;
    return MatchRoadSpeedIncoming(this, &originalSpeed, &pending, resetTable);
}

unsigned EngineRacer::MatchRoadSpeedIncoming(
    EngineRacer* engine, const volatile unsigned* originalSpeed,
    EngineGearArguments* pending, unsigned resetTable) {
    ResetForRoadSpeed(engine, resetTable);
    // Reset may replace original S4. From here speed is held independently of
    // both later providers' writes to their outgoing argument homes.
    const unsigned speed = *originalSpeed;
    pending->second = speed;
    engine->angularAccelerationBits = 0u;
    engine->sportShiftHoldBits = 0u;
    engine->shiftTimerBits = 0u;
    const int gear = engine->MatchGear(pending->second);
    // MatchGear borrows E-20. GuessRPM then reuses that same word as its gear,
    // after which E-24 receives the held speed, before selectedGear is stored.
    pending->second = static_cast<unsigned>(gear);
    pending->first = speed;
    engine->selectedGear = gear;
    // Keep the provider's live ST0 through the three native publications:
    // FST32 retains RPM wide for FMUL; FST32 retains the scaled value for FSTP.
    asm volatile(
        "fsts %0\n\tfmuls %4\n\tfsts %1\n\tfstps %2"
        : "=m"(engine->displayRpmBits), "=m"(engine->angularVelocity),
          "=m"(engine->wheelAngularVelocity)
        : "t"(engine->GuessRPM(*pending)),
          "m"(*reinterpret_cast<const volatile unsigned*>(NFS_AT(rdata_008A9398)))
        : "st", "memory");
    const unsigned mode = engine->simulationClutch.mode;
    if (mode == 2u) {
        engine->simulationClutch.mode = 0u;
        engine->simulationClutch.remainingTime.bits = 0u;
        engine->simulationClutch.duration.bits = 0u;
    }
    return mode;
}

unsigned NFS_THISCALL EngineRacer::MatchRoadSpeedEntry(void*, unsigned) {
    asm volatile(
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-12\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-16\n\t"
        "mov %%ecx,%%esi\n\tmov -0x54(%%esi),%%eax\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-20\n\t"
        "lea -0x54(%%esi),%%edi\n\t"
        "sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "lea 28(%%esp),%%edx\n\tmov %%esp,%%ecx\n\t"
        "sub $4,%%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret $4"
        :: "i"(&EngineRacer::MatchRoadSpeedIncoming) : "memory");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a0890, nfs::car::EngineRacer::MatchRoadSpeedEntry);
NFS_DIAGNOSTIC_CODE(0x006a0890, nfs::car::EngineRacer::MatchRoadSpeedEntry);

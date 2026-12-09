#include "game/attrib/database/attribute_entries.h"
#include "game/car/parts/drawvehicle_part.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using ResetTimerFn = unsigned char NFS_THISCALL(void*);
using FireTimerFn = void NFS_THISCALL(void*);

template<class Fn>
Fn* TimerSlot(void* attached, unsigned offset) {
    void* table = *static_cast<void* volatile*>(attached);
    return *reinterpret_cast<Fn**>(static_cast<unsigned char*>(table) + offset);
}
}

bool DrawVehicle_Part::ReadSimulationLimit(float& limit) {
    const void* value = ::nfs::attrib::GetValuePtr(
        reinterpret_cast<unsigned char*>(this) + 0xa4, 0xc141f7f8u, 0u);
    if (value == nullptr) value = attrib::DefaultValuePtr(4u);
    const auto& input = *static_cast<const volatile float*>(value);
    const auto& zero = *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
    unsigned char positive;
    // Publish the rounded limit with FST while retaining the loaded value
    // for the first compare. Equal/negative/unordered all skip the timer.
    asm volatile("flds %2\n\t"
                 "fsts %0\n\t"
                 "fcomps %3\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x41, %%ah\n\t"
                 "sete %1"
                 : "=m"(limit), "=qm"(positive)
                 : "m"(input), "m"(zero)
                 : "ax", "st", "cc", "memory");
    return positive != 0;
}

void DrawVehicle_Part::AccumulateSimulationStep(volatile unsigned* incoming) {
    const auto& step = *reinterpret_cast<const volatile float*>(incoming);
    auto& elapsed = *reinterpret_cast<volatile float*>(&simulationElapsed);
    // Both operands are fresh after the reset callback: original S+4 first,
    // then the current timer. The sum has precisely one F32 publication.
    asm volatile("flds %1\n\t"
                 "fadds %0\n\t"
                 "fstps %0"
                 : "+m"(elapsed) : "m"(step) : "st", "memory");
}

bool DrawVehicle_Part::SimulationLimitExceeded(const float& limit) {
    const auto& elapsed = *reinterpret_cast<const volatile float*>(&simulationElapsed);
    unsigned char above;
    asm volatile("flds %1\n\t"
                 "fcomps %2\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x41, %%ah\n\t"
                 "sete %0"
                 : "=qm"(above) : "m"(elapsed), "m"(limit)
                 : "ax", "st", "cc", "memory");
    return above != 0;
}

void DrawVehicle_Part::TickSimulationIncoming(volatile unsigned* incoming) {
    if (*reinterpret_cast<volatile unsigned char*>(&simulationTimerEnabled) == 0) return;
    float limit;
    if (!ReadSimulationLimit(limit)) return;
    void* attached = reinterpret_cast<unsigned char*>(this) + 0x34;
    asm volatile("" : "+r"(attached) :: "memory");
    const unsigned char reset = TimerSlot<ResetTimerFn>(attached, 0x2c)(attached);
    if (reset != 0) {
        *reinterpret_cast<volatile unsigned*>(&field_bc) = 0u;
    } else {
        AccumulateSimulationStep(incoming);
    }
    if (SimulationLimitExceeded(limit)) {
        TimerSlot<FireTimerFn>(attached, 0x60)(attached);
    }
}

struct DrawVehiclePartTickEntries {
    __attribute__((used, noipa, force_align_arg_pointer))
    static void Run(void* attached, volatile unsigned* incoming) {
        auto* part = reinterpret_cast<DrawVehicle_Part*>(
            reinterpret_cast<unsigned>(attached) - 0x34u);
        part->TickSimulationIncoming(incoming);
    }
};

void DrawVehicle_Part::TickSimulation(float step) {
    TickSimulationEntry(reinterpret_cast<unsigned char*>(this) + 0x34, step);
}

// Native ECX is the part's +0x34 interface. Borrow the true incoming word,
// preserving late reads when its reset callback changes that original cell.
__attribute__((naked)) void NFS_THISCALL
DrawVehicle_Part::TickSimulationEntry(void*, float) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[run]\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4"
                 : : [run] "i"(&DrawVehiclePartTickEntries::Run) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00693730, nfs::car::DrawVehicle_Part::TickSimulationEntry);
NFS_DIAGNOSTIC_CODE(0x00693730, nfs::car::DrawVehicle_Part::TickSimulationEntry);

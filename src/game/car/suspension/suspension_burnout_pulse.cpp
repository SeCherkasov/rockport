#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "game/car/suspension/suspension_burnout_pulse.h"
#include "core/hook.h"
#include "game/math/curves/parameter_graph.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::car {
namespace {
long double Wide(float value) { return value; }
float Narrow(long double value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
void PublishBits(volatile float& destination, unsigned bits) {
    reinterpret_cast<volatile BurnoutPulseWord*>(&destination)->bits = bits;
}
float Zero() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
}
float Turn() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFullTurnRadians));
}
float SpeedFloor() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(rdata_008AAC18));
}
float StrengthFloor() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(data_008F8D07, 5));
}
float SteeringLimit() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(data_008F8D10));
}
float IdleLimit() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(data_008F8D14));
}
float IdleSpeedLimit() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(data_008F8D18));
}
unsigned PhaseReload() {
    return *reinterpret_cast<const volatile unsigned*>(NFS_AT(data_008F8D1C));
}
float Half() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf));
}
float AmplitudeScale() {
    // Native read-only 008AB698 = 3F36DB6E. That retired literal has no
    // live data label; do not borrow the next address after another object.
    return std::bit_cast<float>(0x3f36db6eu);
}
float CycleBase() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(rdata_008AAC78));
}
int CycleCount() {
    return *reinterpret_cast<const volatile int*>(NFS_AT(data_008F8D20));
}
}

bool SuspensionBurnoutPulse::SteeringCancels(
    BurnoutPulseArguments& incoming) const {
    const long double steering = incoming.steering;
    long double swing = steering * Turn();
    if (swing < Wide(Zero())) {
        swing = -swing;
    }
    return swing > Wide(SteeringLimit());
}

void SuspensionBurnoutPulse::Reset() {
    cycles = 0;
    PublishBits(phaseTimer, 0u);
    PublishBits(idleTimer, 0u);
    PublishBits(amplitude, 0x3f800000u);
}

void SuspensionBurnoutPulse::Advance(int heldCycles,
                                    BurnoutPulseArguments& incoming) {
    const long double strength = incoming.strength.value;
    if (strength < Wide(StrengthFloor())) {
        // Native69EB13 holds the unrounded sum after its FST32 publication.
        const long double elapsed = incoming.elapsed;
        const long double idle = elapsed + idleTimer;
        idleTimer = Narrow(idle);
        if (idle > Wide(IdleLimit())) {
            Reset();
        }
        return;
    }

    const long double phase = phaseTimer;
    PublishBits(idleTimer, 0u);
    const long double left = phase - incoming.elapsed;
    phaseTimer = Narrow(left);
    if (left < Wide(Zero())) {
        cycles = std::bit_cast<int>(static_cast<unsigned>(heldCycles) - 1u);
        PublishBits(phaseTimer, PhaseReload());
    }
}

void SuspensionBurnoutPulse::Start(BurnoutPulseArguments& incoming) {
    const unsigned placeBits = incoming.strength.bits;
    math::EvaluateParameterGraph(
        reinterpret_cast<const math::ParameterGraph*>(NFS_AT(data_008F8FA8)),
        const_cast<float*>(&incoming.strength.value), std::bit_cast<float>(placeBits));

    const long double sample = incoming.strength.value;
    const long double scaled = sample * AmplitudeScale();
    const unsigned parity = incoming.flags & 1u;
    amplitude = Narrow(scaled);

    const long double base = CycleBase();
    const long double demand = base - incoming.strength.value;
    incoming.strength.bits = parity;
    const long double weighted = demand * CycleCount();
    const long double count = weighted + static_cast<int>(incoming.strength.bits);
    // Native _ftol supplies the low DWORD of its truncating int64 result.
    const long long truncated = static_cast<long long>(count);
    cycles = std::bit_cast<int>(static_cast<unsigned>(truncated));
    PublishBits(phaseTimer, PhaseReload());
    PublishBits(idleTimer, 0u);
}

void SuspensionBurnoutPulse::Update(BurnoutPulseArguments& incoming) {
    const long double heldSpeed = incoming.speed;
    const int heldCycles = cycles;
    if (heldCycles != 0) {
        if (heldSpeed > Wide(SpeedFloor()) && SteeringCancels(incoming)) {
            Reset();
            return;
        }
        Advance(heldCycles, incoming);
        return;
    }
    if (!(heldSpeed < Wide(IdleSpeedLimit()))) {
        return;
    }
    const long double strength = incoming.strength.value;
    if (strength > Wide(Half())) {
        Start(incoming);
    }
}

namespace {
__attribute__((noinline, noipa))
void BorrowPulse(SuspensionBurnoutPulse* self, BurnoutPulseArguments* incoming) {
    self->Update(*incoming);
}
}

// The graph output and parity overwrite the original strength word at S+0xC.
__attribute__((naked, noipa))
void NFS_THISCALL SuspensionBurnoutPulse::UpdateEntry(
    void*, float, float, float, unsigned, float) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $20"
                 : : "i"(&BorrowPulse) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0069eac0, nfs::car::SuspensionBurnoutPulse::UpdateEntry);
NFS_DIAGNOSTIC_CODE(0x0069eac0, nfs::car::SuspensionBurnoutPulse::UpdateEntry);

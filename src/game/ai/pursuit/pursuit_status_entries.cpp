#include "game/ai/pursuit/aipursuit.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {

// The IPursuit table passes the address point at AIPursuit + 0x48.
__attribute__((naked, noipa))
float* NFS_THISCALL AIPursuit::LastKnownLocationEntry(IPursuitPrefix*) {
    constexpr unsigned offset =
        offsetof(AIPursuit, lastKnownLocation) - offsetof(AIPursuit, field_48);
    static_assert(offset == 0x118);
    asm volatile("lea %c0(%%ecx),%%eax\n\tret" :: "i"(offset) : "eax");
}

// Cdecl bridges return raw words, including native Boolean residues.
struct PursuitStatusEntries {
    __attribute__((noipa)) static unsigned Lock(AIPursuit* p) { return p->LockPursuitLimits(); }
    __attribute__((noipa)) static unsigned Cost(const AIPursuit* p) { return p->CalculateStateCost(); }
    __attribute__((noipa)) static void Formation(AIPursuit* p) { p->EndFormation(); }
    __attribute__((noipa)) static unsigned Player(AIPursuit* p) { return p->PlayerPursuitReply(); }
    __attribute__((noipa)) static unsigned End(AIPursuit* p) { return p->EndDecisionReply(); }
    __attribute__((noipa)) static unsigned Roadblock(AIPursuit* p, void* block) { return p->AttachRoadblock(block); }
    __attribute__((noipa)) static long double Time(AIPursuit* p) { return p->FinisherTimeRemaining(); }
    __attribute__((noipa)) static void* Level(AIPursuit* p) { return p->FindLevelAttributes(); }
    __attribute__((noipa)) static unsigned Helicopter(AIPursuit* p) { return p->HelicopterMembershipReply(); }
    __attribute__((noipa)) static unsigned Support(void* vehicle) { return AIPursuit::SupportVehicleReply(vehicle); }
    __attribute__((noipa)) static unsigned Bail(AIPursuit* p) { return p->Bail(); }
    __attribute__((noipa)) static void* Nearest(AIPursuit* p, unsigned* distance) { return p->NearestRoadblockCop(distance); }
    __attribute__((noipa)) static int Wave(const AIPursuit* p) { return p->RemainingWaveAllowance(); }
};

// Native 0x0040a9b0, no stack words.
__attribute__((naked)) void NFS_THISCALL LockInPursuitAttribs_40a9b0(void*) {
    asm volatile("sub $0x48,%%ecx\n\t"
                 "push %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret\n\t"
                 :: "i"(&PursuitStatusEntries::Lock));
}

// Native 0x0040aa00, no stack words.
__attribute__((naked)) int NFS_THISCALL AIPursuit_CalcTotalCostToState(void*) {
    asm volatile("sub $0x48,%%ecx\n\t"
                 "push %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret\n\t"
                 :: "i"(&PursuitStatusEntries::Cost));
}

// Native 0x0040aa80, no stack words.
__attribute__((naked)) void NFS_THISCALL EndCurrentFormation_40aa80(void*) {
    asm volatile("push %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "sub $0x48,%%ecx\n\t"
                 "push %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "pop %%edx\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "pop %%ecx\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "pop %%eax\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret\n\t"
                 :: "i"(&PursuitStatusEntries::Formation));
}

// Native 0x0040ad80, no stack words.
__attribute__((naked)) bool NFS_THISCALL IsPlayerPursuit_40ad80(void*) {
    asm volatile("sub $0x48,%%ecx\n\t"
                 "push %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret\n\t"
                 :: "i"(&PursuitStatusEntries::Player));
}

// Native 0x0040adc0, no stack words.
__attribute__((naked)) bool NFS_THISCALL ShouldEnd_40adc0(void*) {
    asm volatile("sub $0x48,%%ecx\n\t"
                 "push %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret\n\t"
                 :: "i"(&PursuitStatusEntries::End));
}

// Native 0x0040ae30, one stack word.
__attribute__((naked)) void NFS_THISCALL AddRoadBlock_40ae30(void*, void*) {
    asm volatile("mov 4(%%esp),%%eax\n\t"
                 "sub $0x48,%%ecx\n\t"
                 "push %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\t"
                 "ret $4\n\t"
                 :: "i"(&PursuitStatusEntries::Roadblock));
}

// Native 0x0040aea0, no stack words.
__attribute__((naked)) long double NFS_THISCALL TimeToFinisherAttempt_40aea0(void*) {
    asm volatile("sub $0x48,%%ecx\n\t"
                 "push %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret\n\t"
                 :: "i"(&PursuitStatusEntries::Time));
}

// Native 0x00418e90, no stack words.
__attribute__((naked)) void* NFS_THISCALL GetPursuitLevelAttrib_418e90(void*) {
    asm volatile("sub $0x48,%%ecx\n\t"
                 "push %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret\n\t"
                 :: "i"(&PursuitStatusEntries::Level));
}

// Native 0x00419200, no stack words.
__attribute__((naked)) bool NFS_THISCALL IsHeliInPursuit_419200(void*) {
    asm volatile("sub $0x48,%%ecx\n\t"
                 "push %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret\n\t"
                 :: "i"(&PursuitStatusEntries::Helicopter));
}

// Native 0x00419890, one stack word.
__attribute__((naked)) bool NFS_THISCALL IsSupportVehicle_419890(void*, void*) {
    asm volatile("mov 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret $4\n\t"
                 :: "i"(&PursuitStatusEntries::Support));
}

// Native 0x004198e0, no stack words.
__attribute__((naked)) void NFS_THISCALL BailPursuit_4198e0(void*) {
    asm volatile("sub $0x48,%%ecx\n\t"
                 "push %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret\n\t"
                 :: "i"(&PursuitStatusEntries::Bail));
}

// Native 0x00433990, one stack word.
__attribute__((naked)) void* NFS_THISCALL GetNearestCopInRoadblock_433990(void*, unsigned*) {
    asm volatile("mov 4(%%esp),%%eax\n\t"
                 "sub $0x48,%%ecx\n\t"
                 "push %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\t"
                 "ret $4\n\t"
                 :: "i"(&PursuitStatusEntries::Nearest));
}

// Native 0x00433ca0, no stack words.
__attribute__((naked)) int NFS_THISCALL GetNumCopsRemainingInWave_433ca0(void*) {
    asm volatile("sub $0x48,%%ecx\n\t"
                 "push %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret\n\t"
                 :: "i"(&PursuitStatusEntries::Wave));
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0040a9b0, nfs::ai::LockInPursuitAttribs_40a9b0);
NFS_DIAGNOSTIC_CODE(0x0040a9b0, nfs::ai::LockInPursuitAttribs_40a9b0);
NFS_BIND_CODE(0x0040aa00, nfs::ai::AIPursuit_CalcTotalCostToState);
NFS_DIAGNOSTIC_CODE(0x0040aa00, nfs::ai::AIPursuit_CalcTotalCostToState);
NFS_BIND_CODE(0x0040aa80, nfs::ai::EndCurrentFormation_40aa80);
NFS_DIAGNOSTIC_CODE(0x0040aa80, nfs::ai::EndCurrentFormation_40aa80);
NFS_BIND_CODE(0x0040ad80, nfs::ai::IsPlayerPursuit_40ad80);
NFS_DIAGNOSTIC_CODE(0x0040ad80, nfs::ai::IsPlayerPursuit_40ad80);
NFS_BIND_CODE(0x0040adc0, nfs::ai::ShouldEnd_40adc0);
NFS_DIAGNOSTIC_CODE(0x0040adc0, nfs::ai::ShouldEnd_40adc0);
NFS_BIND_CODE(0x0040ae30, nfs::ai::AddRoadBlock_40ae30);
NFS_DIAGNOSTIC_CODE(0x0040ae30, nfs::ai::AddRoadBlock_40ae30);
NFS_BIND_CODE(0x0040aea0, nfs::ai::TimeToFinisherAttempt_40aea0);
NFS_DIAGNOSTIC_CODE(0x0040aea0, nfs::ai::TimeToFinisherAttempt_40aea0);
NFS_BIND_CODE(0x00418e90, nfs::ai::GetPursuitLevelAttrib_418e90);
NFS_DIAGNOSTIC_CODE(0x00418e90, nfs::ai::GetPursuitLevelAttrib_418e90);
NFS_BIND_CODE(0x00419200, nfs::ai::IsHeliInPursuit_419200);
NFS_DIAGNOSTIC_CODE(0x00419200, nfs::ai::IsHeliInPursuit_419200);
NFS_BIND_CODE(0x00419890, nfs::ai::IsSupportVehicle_419890);
NFS_DIAGNOSTIC_CODE(0x00419890, nfs::ai::IsSupportVehicle_419890);
NFS_BIND_CODE(0x004198e0, nfs::ai::BailPursuit_4198e0);
NFS_DIAGNOSTIC_CODE(0x004198e0, nfs::ai::BailPursuit_4198e0);
NFS_BIND_CODE(0x00433990, nfs::ai::GetNearestCopInRoadblock_433990);
NFS_DIAGNOSTIC_CODE(0x00433990, nfs::ai::GetNearestCopInRoadblock_433990);
NFS_BIND_CODE(0x00433ca0, nfs::ai::GetNumCopsRemainingInWave_433ca0);
NFS_DIAGNOSTIC_CODE(0x00433ca0, nfs::ai::GetNumCopsRemainingInWave_433ca0);

namespace nfs::ai {
namespace {
constexpr auto kPursuitInterfaceOffset = offsetof(AIPursuit, field_48);
static_assert(kPursuitInterfaceOffset == 0x48);
const AIPursuit& FromPursuitInterface(const IPursuitPrefix* face) {
    return *reinterpret_cast<const AIPursuit*>(
        reinterpret_cast<const unsigned char*>(face) - kPursuitInterfaceOffset);
}
}  // namespace

float NFS_THISCALL ReadCooldownRemaining(const IPursuitPrefix* face) {
    return FromPursuitInterface(face).cooldownRemaining;
}

float NFS_THISCALL ReadPursuitDuration(const IPursuitPrefix* face) {
    return FromPursuitInterface(face).roadblockElapsedTime;
}

__attribute__((naked, noipa))
unsigned char NFS_THISCALL ReadPerpBusted(const IPursuitPrefix*) {
    asm volatile("movb %c0(%%ecx), %%al\n\tret"
                 :: "i"(offsetof(AIPursuit, primaryRoadblockGate) - kPursuitInterfaceOffset));
}

__attribute__((naked, noipa))
unsigned char NFS_THISCALL ReadPendingRoadblock(const IPursuitPrefix*) {
    asm volatile("movb %c0(%%ecx), %%al\n\tret"
                 :: "i"(offsetof(AIPursuit, roadblockChanceReady) - kPursuitInterfaceOffset));
}
int NFS_THISCALL PursuitEndReasonEntry(const IPursuitPrefix* face) {
    static_assert(offsetof(AIPursuit, pursuitEndReason) - offsetof(AIPursuit, field_48) == 0x218);
    const unsigned reason = FromPursuitInterface(face).pursuitEndReason;
    return __builtin_bit_cast(int, reason);
}

int NFS_THISCALL PursuitFormationKindEntry(const IPursuitPrefix* face) {
    static_assert(offsetof(AIPursuit, formationKind) - kPursuitInterfaceOffset == 0xc0);
    return FromPursuitInterface(face).formationKind;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x004338e0, nfs::ai::ReadCooldownRemaining);
NFS_DIAGNOSTIC_CODE(0x004338e0, nfs::ai::ReadCooldownRemaining);
NFS_BIND_CODE(0x00565ef0, nfs::ai::ReadCooldownRemaining);
NFS_DIAGNOSTIC_CODE(0x00565ef0, nfs::ai::ReadCooldownRemaining);
NFS_BIND_CODE(0x004338c0, nfs::ai::ReadPursuitDuration);
NFS_DIAGNOSTIC_CODE(0x004338c0, nfs::ai::ReadPursuitDuration);
NFS_BIND_CODE(0x006bcd30, nfs::ai::ReadPursuitDuration);
NFS_DIAGNOSTIC_CODE(0x006bcd30, nfs::ai::ReadPursuitDuration);
NFS_BIND_CODE(0x00433890, nfs::ai::ReadPerpBusted);
NFS_DIAGNOSTIC_CODE(0x00433890, nfs::ai::ReadPerpBusted);
NFS_BIND_CODE(0x0050e170, nfs::ai::ReadPerpBusted);
NFS_DIAGNOSTIC_CODE(0x0050e170, nfs::ai::ReadPerpBusted);
NFS_BIND_CODE(0x00433b80, nfs::ai::ReadPendingRoadblock);
NFS_DIAGNOSTIC_CODE(0x00433b80, nfs::ai::ReadPendingRoadblock);
NFS_BIND_CODE(0x005db3b0, nfs::ai::ReadPendingRoadblock);
NFS_DIAGNOSTIC_CODE(0x005db3b0, nfs::ai::ReadPendingRoadblock);
NFS_BIND_CODE(0x00433b60, nfs::ai::PursuitEndReasonEntry);
NFS_DIAGNOSTIC_CODE(0x00433b60, nfs::ai::PursuitEndReasonEntry);
NFS_BIND_CODE(0x0040aa70, nfs::ai::PursuitFormationKindEntry);
NFS_DIAGNOSTIC_CODE(0x0040aa70, nfs::ai::PursuitFormationKindEntry);
NFS_BIND_CODE(0x00433970, nfs::ai::AIPursuit::LastKnownLocationEntry);
NFS_DIAGNOSTIC_CODE(0x00433970, nfs::ai::AIPursuit::LastKnownLocationEntry);

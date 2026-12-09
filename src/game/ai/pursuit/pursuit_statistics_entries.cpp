#include "game/ai/pursuit/aipursuit.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {
struct PursuitStatisticsEntries {
    static void Track(AIPursuit* pursuit) { pursuit->TrackVehicleCounts(); }
    static void Destroyed(AIPursuit* pursuit, void* const volatile& source) {
        pursuit->NotifyCopDestroyedArgument(source);
    }
    static unsigned long long Property(AIPursuit* pursuit, unsigned amount) {
        return pursuit->AddPropertyDamage(amount);
    }
    static int Meter(const AIPursuit* pursuit) { return pursuit->CanShowBusted(); }
};

__attribute__((naked)) void NFS_THISCALL TrackVehicleCounts_4190c0(void*) {
    asm volatile("push %%ecx\n\tcall %P0\n\tlea 4(%%esp),%%esp\n\tret"
                 :: "i"(&PursuitStatisticsEntries::Track));
}

// The enabled gate precedes the first read of the real incoming argument.
__attribute__((naked)) void NFS_THISCALL AIPursuit_IncNumCopsDestroyed(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tsub $0x48,%%ecx\n\t"
                 "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&PursuitStatisticsEntries::Destroyed));
}

// Native residual reply is EAX=count, EDX=total; ECX remains the interface.
__attribute__((naked)) void NFS_THISCALL AIPursuit_NotifyPropertyDamaged(void*, int) {
    asm volatile("push %%ecx\n\tmov 8(%%esp),%%eax\n\tsub $0x48,%%ecx\n\t"
                 "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tpop %%ecx\n\tret $4"
                 :: "i"(&PursuitStatisticsEntries::Property));
}

__attribute__((naked)) int NFS_THISCALL AIPursuit_PursuitMeterCanShowBusted(const void*) {
    asm volatile("push %%ecx\n\tpush %%edx\n\tsub $0x48,%%ecx\n\t"
                 "push %%ecx\n\tcall %P0\n\tlea 4(%%esp),%%esp\n\t"
                 "pop %%edx\n\tpop %%ecx\n\tret"
                 :: "i"(&PursuitStatisticsEntries::Meter));
}

namespace {
const AIPursuit& PursuitFromStatisticsInterface(const IPursuitPrefix* face) {
    return *reinterpret_cast<const AIPursuit*>(
        reinterpret_cast<const unsigned char*>(face) - offsetof(AIPursuit, field_48));
}
}  // namespace

unsigned NFS_THISCALL PursuitDestroyedCopCountEntry(const IPursuitPrefix* face) {
    static_assert(offsetof(AIPursuit, destroyedVehicleCount) - offsetof(AIPursuit, field_48) == 0x13c);
    return static_cast<unsigned>(PursuitFromStatisticsInterface(face).destroyedVehicleCount);
}

unsigned NFS_THISCALL PursuitEngagedCopCountEntry(const IPursuitPrefix* face) {
    static_assert(offsetof(AIPursuit, engagedVehicleCount) - offsetof(AIPursuit, field_48) == 0x10c);
    return static_cast<unsigned>(PursuitFromStatisticsInterface(face).engagedVehicleCount);
}

unsigned NFS_THISCALL PursuitDeployedSupportCountEntry(const IPursuitPrefix* face) {
    static_assert(offsetof(AIPursuit, specialVehicleCount) - offsetof(AIPursuit, field_48) == 0x188);
    return static_cast<unsigned>(PursuitFromStatisticsInterface(face).specialVehicleCount);
}

unsigned NFS_THISCALL PursuitHelicopterSpawnCountEntry(const IPursuitPrefix* face) {
    static_assert(offsetof(AIPursuit, localVehicleCount) - offsetof(AIPursuit, field_48) == 0x150);
    return static_cast<unsigned>(PursuitFromStatisticsInterface(face).localVehicleCount);
}

unsigned NFS_THISCALL PursuitPropertyDamageTotalEntry(const IPursuitPrefix* face) {
    static_assert(offsetof(AIPursuit, propertyDamageTotal) - offsetof(AIPursuit, field_48) == 0x174);
    return PursuitFromStatisticsInterface(face).propertyDamageTotal;
}

unsigned NFS_THISCALL PursuitDestructionStreakEntry(const IPursuitPrefix* face) {
    static_assert(offsetof(AIPursuit, destructionStreak) - offsetof(AIPursuit, field_48) == 0xf0);
    return PursuitFromStatisticsInterface(face).destructionStreak;
}

unsigned NFS_THISCALL PursuitDestructionMultiplierEntry(const IPursuitPrefix* face) {
    static_assert(offsetof(AIPursuit, destructionMultiplier) - offsetof(AIPursuit, field_48) == 0xf4);
    return PursuitFromStatisticsInterface(face).destructionMultiplier;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x004190c0, nfs::ai::TrackVehicleCounts_4190c0);
NFS_DIAGNOSTIC_CODE(0x004190c0, nfs::ai::TrackVehicleCounts_4190c0);
NFS_BIND_CODE(0x00418f30, nfs::ai::AIPursuit_IncNumCopsDestroyed);
NFS_DIAGNOSTIC_CODE(0x00418f30, nfs::ai::AIPursuit_IncNumCopsDestroyed);
NFS_BIND_CODE(0x00433a10, nfs::ai::AIPursuit_NotifyPropertyDamaged);
NFS_DIAGNOSTIC_CODE(0x00433a10, nfs::ai::AIPursuit_NotifyPropertyDamaged);
NFS_BIND_CODE(0x00433be0, nfs::ai::AIPursuit_PursuitMeterCanShowBusted);
NFS_DIAGNOSTIC_CODE(0x00433be0, nfs::ai::AIPursuit_PursuitMeterCanShowBusted);

NFS_BIND_CODE(0x004339b0, nfs::ai::PursuitDestroyedCopCountEntry);
NFS_DIAGNOSTIC_CODE(0x004339b0, nfs::ai::PursuitDestroyedCopCountEntry);
NFS_BIND_CODE(0x004339e0, nfs::ai::PursuitEngagedCopCountEntry);
NFS_DIAGNOSTIC_CODE(0x004339e0, nfs::ai::PursuitEngagedCopCountEntry);
NFS_BIND_CODE(0x00433b50, nfs::ai::PursuitDeployedSupportCountEntry);
NFS_DIAGNOSTIC_CODE(0x00433b50, nfs::ai::PursuitDeployedSupportCountEntry);
NFS_BIND_CODE(0x00433b90, nfs::ai::PursuitHelicopterSpawnCountEntry);
NFS_DIAGNOSTIC_CODE(0x00433b90, nfs::ai::PursuitHelicopterSpawnCountEntry);
NFS_BIND_CODE(0x00433ae0, nfs::ai::PursuitPropertyDamageTotalEntry);
NFS_DIAGNOSTIC_CODE(0x00433ae0, nfs::ai::PursuitPropertyDamageTotalEntry);
NFS_BIND_CODE(0x00433ba0, nfs::ai::PursuitDestructionStreakEntry);
NFS_DIAGNOSTIC_CODE(0x00433ba0, nfs::ai::PursuitDestructionStreakEntry);
NFS_BIND_CODE(0x00433bb0, nfs::ai::PursuitDestructionMultiplierEntry);
NFS_DIAGNOSTIC_CODE(0x00433bb0, nfs::ai::PursuitDestructionMultiplierEntry);

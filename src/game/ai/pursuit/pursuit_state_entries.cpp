#include "game/ai/pursuit/aipursuit.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {
struct PursuitStateEntries {
    static int Roadblock(AIPursuit* pursuit, unsigned& savedEcx) {
        return pursuit->RequestRoadblockArgument(savedEcx);
    }
    static int Reacquire(const AIPursuit* pursuit) { return pursuit->IsAttemptingToReacquire(); }
    static unsigned Contingent(const AIPursuit* pursuit, unsigned& end, unsigned& weight) {
        return pursuit->FindActiveContingent(end, weight);
    }
    static void Safehouse(AIPursuit* pursuit) { pursuit->EndPursuitEnteringSafehouse(); }
    static long double Cooldown(const AIPursuit* pursuit) { return pursuit->GetCooldownTimeRequired(); }
    static unsigned* Destroyed(const AIPursuit* pursuit,
                               unsigned* const volatile& output, unsigned& key) {
        return pursuit->WriteDestroyedVehicleType(output, key);
    }
};

__attribute__((naked)) int NFS_THISCALL RequestRoadBlock_4194b0(void*) {
    asm volatile("push %%ecx\n\tmov %%esp,%%eax\n\tsub $0x48,%%ecx\n\t"
                 "push %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tpop %%ecx\n\tret"
                 :: "i"(&PursuitStateEntries::Roadblock));
}

__attribute__((naked)) int NFS_THISCALL AIPursuit_AttemptingToReAquire(const void*) {
    asm volatile("push %%ecx\n\tpush %%edx\n\tsub $0x48,%%ecx\n\t"
                 "push %%ecx\n\tcall %P0\n\tlea 4(%%esp),%%esp\n\t"
                 "pop %%edx\n\tpop %%ecx\n\tret"
                 :: "i"(&PursuitStateEntries::Reacquire));
}

// Native AL is Boolean; the remaining reply retains cursor/end/weight words.
__attribute__((naked)) bool NFS_THISCALL AIPursuit_ContingentHasActiveCops(const void*) {
    asm volatile("push %%edx\n\tpush %%ecx\n\tmov %%esp,%%eax\n\t"
                 "lea 4(%%esp),%%edx\n\tsub $0x48,%%ecx\n\t"
                 "push %%edx\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 12(%%esp),%%esp\n\tpop %%ecx\n\tpop %%edx\n\tret"
                 :: "i"(&PursuitStateEntries::Contingent));
}

__attribute__((naked)) void NFS_THISCALL AIPursuit_EndPursuitEnteringSafehouse(void*) {
    asm volatile("push %%eax\n\tpush %%ecx\n\tpush %%edx\n\tsub $0x48,%%ecx\n\t"
                 "push %%ecx\n\tcall %P0\n\tlea 4(%%esp),%%esp\n\t"
                 "pop %%edx\n\tpop %%ecx\n\tpop %%eax\n\tret"
                 :: "i"(&PursuitStateEntries::Safehouse));
}

__attribute__((naked)) long double NFS_THISCALL GetCoolDownTimeRequired_4338f0(void*) {
    asm volatile("push %%eax\n\tpush %%ecx\n\tpush %%edx\n\tsub $0x48,%%ecx\n\t"
                 "push %%ecx\n\tcall %P0\n\tlea 4(%%esp),%%esp\n\t"
                 "pop %%edx\n\tpop %%ecx\n\tpop %%eax\n\tret"
                 :: "i"(&PursuitStateEntries::Cooldown));
}

__attribute__((naked)) unsigned* NFS_THISCALL GetMostRecentCopDestroyedType_433bc0(void*, unsigned*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%edx\n\tpush %%ecx\n\t"
                 "mov %%esp,%%edx\n\tsub $0x48,%%ecx\n\t"
                 "push %%edx\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 12(%%esp),%%esp\n\tpop %%ecx\n\tpop %%edx\n\tret $4"
                 :: "i"(&PursuitStateEntries::Destroyed));
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x004194b0, nfs::ai::RequestRoadBlock_4194b0);
NFS_DIAGNOSTIC_CODE(0x004194b0, nfs::ai::RequestRoadBlock_4194b0);
NFS_BIND_CODE(0x00433940, nfs::ai::AIPursuit_AttemptingToReAquire);
NFS_DIAGNOSTIC_CODE(0x00433940, nfs::ai::AIPursuit_AttemptingToReAquire);
NFS_BIND_CODE(0x004240e0, nfs::ai::AIPursuit_ContingentHasActiveCops);
NFS_DIAGNOSTIC_CODE(0x004240e0, nfs::ai::AIPursuit_ContingentHasActiveCops);
NFS_BIND_CODE(0x0040b040, nfs::ai::AIPursuit_EndPursuitEnteringSafehouse);
NFS_DIAGNOSTIC_CODE(0x0040b040, nfs::ai::AIPursuit_EndPursuitEnteringSafehouse);
NFS_BIND_CODE(0x004338f0, nfs::ai::GetCoolDownTimeRequired_4338f0);
NFS_DIAGNOSTIC_CODE(0x004338f0, nfs::ai::GetCoolDownTimeRequired_4338f0);
NFS_BIND_CODE(0x00433bc0, nfs::ai::GetMostRecentCopDestroyedType_433bc0);
NFS_DIAGNOSTIC_CODE(0x00433bc0, nfs::ai::GetMostRecentCopDestroyedType_433bc0);

#include "game/ai/spawn/spawn_candidates.h"
#include "core/hook.h"

namespace nfs::ai {
struct SpawnCandidateEntries {
    __attribute__((noipa)) static unsigned Find(AISpawnManager* self,
        spawn::LocationArguments& arguments, unsigned reply) {
        return spawn::CandidateSelection::Find(self, arguments, reply);
    }
    __attribute__((noipa)) static unsigned Refresh(unsigned reply) {
        return spawn::CandidateCache::Refresh(reply);
    }
};
__attribute__((naked, noipa)) unsigned NFS_THISCALL GetSpawnLocation_42fa40(
    void*, volatile void*, volatile void*, volatile void*) {
    asm volatile(
        "lea 4(%%esp),%%edx\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $12"
        : : [body] "i"(&SpawnCandidateEntries::Find) : "memory");
}
__attribute__((naked, noipa)) unsigned AISpawnManager_RefreshSpawnData() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&SpawnCandidateEntries::Refresh) : "memory");
}
}
NFS_BIND_CODE(0x0042fa40, nfs::ai::GetSpawnLocation_42fa40);
NFS_DIAGNOSTIC_CODE(0x0042fa40, nfs::ai::GetSpawnLocation_42fa40);
NFS_BIND_CODE(0x0042bfe0, nfs::ai::AISpawnManager_RefreshSpawnData);
NFS_DIAGNOSTIC_CODE(0x0042bfe0, nfs::ai::AISpawnManager_RefreshSpawnData);

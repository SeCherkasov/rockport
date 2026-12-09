#include "game/anim/banks/bank.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
// Shared entry helpers are defined with the bank's resource entry points.
CNFSAnimBank* ConstructChunkBank(CNFSAnimBank*, void* const volatile*);
CNFSAnimBank* DeleteChunkBank(CNFSAnimBank*, const volatile unsigned*);
CAnimBank* NFS_THISCALL Construct_448d70(CAnimBank* bank) { return bank->Construct(); }
void NFS_THISCALL ChunkBank_Destroy(CNFSAnimBank* bank) { bank->Destroy(); }
#define BANK_ENTRY(result, name, argument, helper) \
    __attribute__((naked)) result NFS_THISCALL name(void*, argument) { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\tadd $8,%%esp\n\tret $4" :: "i"(&helper)); \
    }
BANK_ENTRY(CNFSAnimBank*, CNFSAnimBank_CNFSAnimBank, void*, ConstructChunkBank)
BANK_ENTRY(CNFSAnimBank*, Delete_44c490, unsigned, DeleteChunkBank)
#undef BANK_ENTRY
int LoadAnimations_449130(void* chunk) { return AnimationBanks::Load(chunk); }
int UnloadAnimations_44c4b0(void* chunk) { return AnimationBanks::Unload(chunk); }
}  // namespace nfs::anim
NFS_BIND_CODE(0x00448d70, nfs::anim::Construct_448d70);
NFS_DIAGNOSTIC_CODE(0x00448d70, nfs::anim::Construct_448d70);
NFS_BIND_CODE(0x00448e50, nfs::anim::CNFSAnimBank_CNFSAnimBank);
NFS_DIAGNOSTIC_CODE(0x00448e50, nfs::anim::CNFSAnimBank_CNFSAnimBank);
NFS_BIND_CODE(0x00448e90, nfs::anim::ChunkBank_Destroy);
NFS_DIAGNOSTIC_CODE(0x00448e90, nfs::anim::ChunkBank_Destroy);
NFS_BIND_CODE(0x0044c490, nfs::anim::Delete_44c490);
NFS_DIAGNOSTIC_CODE(0x0044c490, nfs::anim::Delete_44c490);
NFS_BIND_CODE(0x00449130, nfs::anim::LoadAnimations_449130);
NFS_DIAGNOSTIC_CODE(0x00449130, nfs::anim::LoadAnimations_449130);
NFS_BIND_CODE(0x0044c4b0, nfs::anim::UnloadAnimations_44c4b0);
NFS_DIAGNOSTIC_CODE(0x0044c4b0, nfs::anim::UnloadAnimations_44c4b0);

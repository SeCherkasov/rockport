#include "game/anim/banks/bank.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct BankEntries {
    static CNFSAnimBank* Construct(CNFSAnimBank* bank, void* const volatile* words) { return bank->ConstructArgument(words[0]); }
    static CAnimBank* DeleteBase(CAnimBank* bank, const volatile unsigned* words) {
        return bank->DeleteArgument(words[0]);
    }
    __attribute__((naked, noipa))
    static CAnimBank* NFS_THISCALL DeleteBaseFromStack(CAnimBank*, unsigned) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                     "call %P0\n\tadd $8,%%esp\n\tret $4" :: "i"(&DeleteBase));
    }
    static CNFSAnimBank* Delete(CNFSAnimBank* bank, const volatile unsigned* words) { return bank->DeleteArgument(words[0]); }
    static int Initialize(CAnimBank* bank, volatile unsigned* words) { return bank->InitializeArguments(words); }
};
CNFSAnimBank* ConstructChunkBank(CNFSAnimBank* bank, void* const volatile* words) { return BankEntries::Construct(bank, words); }
CNFSAnimBank* DeleteChunkBank(CNFSAnimBank* bank, const volatile unsigned* words) { return BankEntries::Delete(bank, words); }
__attribute__((naked)) int NFS_THISCALL Bank_Initialize(void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\tadd $8,%%esp\n\tret $8" :: "i"(&BankEntries::Initialize));
}
void NFS_THISCALL Bank_Cleanup(CAnimBank* bank) { bank->Cleanup(); }
}  // namespace nfs::anim
NFS_BIND_CODE(0x00448db0, nfs::anim::Bank_Initialize);
NFS_DIAGNOSTIC_CODE(0x00448db0, nfs::anim::Bank_Initialize);
NFS_BIND_CODE(0x0044c430, nfs::anim::Bank_Cleanup);
NFS_DIAGNOSTIC_CODE(0x0044c430, nfs::anim::Bank_Cleanup);
NFS_BIND_CODE(0x0044c410, nfs::anim::BankEntries::DeleteBaseFromStack);
NFS_DIAGNOSTIC_CODE(0x0044c410, nfs::anim::BankEntries::DeleteBaseFromStack);

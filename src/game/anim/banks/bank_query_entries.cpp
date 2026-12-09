#include "game/anim/banks/bank.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct BankQueryEntries {
    static bool IsLoaded(const volatile unsigned* word) { return AnimationBanks::IsLoadedArgument(*word); }
};
__attribute__((naked)) bool IsAnimLoaded_449080(unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; call %P0; add $4,%%esp; ret" :: "i"(&BankQueryEntries::IsLoaded));
}
}  // namespace nfs::anim
NFS_BIND_CODE(0x00449080, nfs::anim::IsAnimLoaded_449080);
NFS_DIAGNOSTIC_CODE(0x00449080, nfs::anim::IsAnimLoaded_449080);

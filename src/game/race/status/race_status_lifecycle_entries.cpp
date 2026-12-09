#include "game/race/status/race_status.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::race::race_status_lifecycle {
RaceStatus* NFS_THISCALL Initialize(void* storage) {
    return static_cast<RaceStatus*>(storage)->Initialize();
}
void NFS_THISCALL Destroy(void* storage) {
    static_cast<RaceStatus*>(storage)->Destroy();
}
RaceStatus* DeleteBorrowed(RaceStatus* owner, const volatile unsigned* flags) {
    return owner->Delete(*flags);
}
__attribute__((naked, noipa)) RaceStatus* NFS_THISCALL Delete(void*, unsigned) {
    // 5EF438 tests the original flag BYTE only after Destroy completes.
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteBorrowed) : "memory");
}
RaceStatus* Create() { return RaceStatus::Create(); }
} // namespace nfs::race::race_status_lifecycle

#define RACE_STATUS_LIFETIME(address, entry) \
    NFS_BIND_CODE(address, nfs::race::race_status_lifecycle::entry); \
    NFS_DIAGNOSTIC_CODE(address, nfs::race::race_status_lifecycle::entry)
RACE_STATUS_LIFETIME(0x00603720, Initialize);
RACE_STATUS_LIFETIME(0x005ee920, Destroy);
RACE_STATUS_LIFETIME(0x005ef430, Delete);
RACE_STATUS_LIFETIME(0x00603900, Create);
#undef RACE_STATUS_LIFETIME

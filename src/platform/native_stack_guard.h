#pragma once

#include "core/preserve.h"
#define NFS_PROBE_STACK_PAGES_SYMBOL "nfs_probe_native_stack_pages"
#define NFS_RESTORE_STACK_GUARD_PAGE_SYMBOL "nfs_restore_native_stack_guard_page"

namespace nfs::platform {

// Assembly entry only: EAX is the allocation size, and ESP is the result.
// The probe moves the return address to the new stack top before returning.
NFS_TAKES_EAX_CDECL void ProbeStackPages() __asm__(NFS_PROBE_STACK_PAGES_SYMBOL);
// Call from native stack-overflow recovery before resuming the saved frame.
int RestoreStackGuardPage() __asm__(NFS_RESTORE_STACK_GUARD_PAGE_SYMBOL);

}  // namespace nfs::platform

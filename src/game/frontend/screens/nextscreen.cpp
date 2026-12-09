#include "game/frontend/screens/onlineloginscreenmanager.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
// 0x535080: keep the physical holder reload after the marker store, then tail
// dispatch with that fresh manager in ECX. No caller argument is introduced.
__attribute__((naked, noipa)) void NextScreen_535080() {
    asm volatile(
        "movl " NFS_ASM_AT(bss_0091CA68, +0x0, 0x0091ca68) ", %%eax\n\t" // 0x91CA68
        "movb $1, 0x11(%%eax)\n\t"
        "movl " NFS_ASM_AT(bss_0091CA68, +0x0, 0x0091ca68) ", %%ecx\n\t"
        "jmp %P[body]"
        : : [body] "i"(&OnlineLoginScreenManager::MoveNext) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00535080, nfs::frontend::NextScreen_535080);
NFS_DIAGNOSTIC_CODE(0x00535080, nfs::frontend::NextScreen_535080);

#include "game/frontend/career/milestone_icons.h"
#include "core/hook.h"

namespace nfs::frontend {
unsigned NFS_STDCALL MilestoneIconHash(unsigned key, int flag) {
    switch (key) {
        // The only case that looks at the second argument, and it looks at one
        // byte of it: `neg al; sbb eax,eax` turns "not zero" into all ones and
        // the mask is added on top of the base answer.
        case 0x033fa23au:
            return 0x8c76cd0fu + (static_cast<unsigned char>(flag) != 0
                                      ? 0x089901adu
                                      : 0u);
        case 0x2377e50du: return 0xb4e6456bu;
        case 0x3fd1884du: return 0x0fe608e6u;
        case 0x4fc942cau: return 0x0fe608e6u;
        case 0x5392e4fdu: return 0x831b7ebeu;
        case 0x850a64bcu: return 0x88e8de9eu;
        case 0x9e3ebb78u: return 0x3ffe9ec9u;
        case 0xa61cac24u: return 0x6784a80eu;
        case 0xcdf36fc2u: return 0xe621b2efu;
        case 0xeb45f99du: return 0xc43959d2u;
        case 0xfd989a3au: return 0x87807869u;
        default: return 0;
    }
}

#if defined(__i386__)
// Native 0x56DEA0 has two stack words and preserves both ECX and EDX.
// Internal C++ callers use the algorithm directly.
__attribute__((naked)) unsigned NFS_STDCALL MilestoneIconHashNative(unsigned, int) {
    // After the two pushes of our own the caller's second argument stands at
    // 0x10, and once it has been pushed the first stands at 0x10 as well.
    // The body takes its own two words off, so only ours are put back.
    __asm__ volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2,-8\n\t"
                     "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1,-12\n\t"
                     "push 0x10(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push 0x10(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\t.cfi_adjust_cfa_offset -8\n\t"
                     "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\t"
                     "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\t"
                     "ret $0x8"
                     :: "i"(&MilestoneIconHash));
    __builtin_unreachable();
}
#endif
}  // namespace nfs::frontend
#if defined(__i386__)

NFS_BIND_CODE(0x0056dea0, nfs::frontend::MilestoneIconHashNative);
NFS_DIAGNOSTIC_CODE(0x0056dea0, nfs::frontend::MilestoneIconHashNative);

#endif

#include "game/net/sessions/channel_classification.h"
#include "core/hook.h"

namespace nfs::net {
int ClassifySessionChannel(int channel, int kind) {
    switch (kind) {
        case 0:
            if (channel >= 1 && channel <= 4)   { return 5; }
            if (channel >= 5 && channel <= 8)   { return 6; }
            if (channel >= 9 && channel <= 13)  { return 7; }
            if (channel >= 14 && channel <= 17) { return 11; }
            if (channel >= 18 && channel <= 21) { return 12; }
            if (channel >= 22 && channel <= 26) { return 13; }
            // Not a band of its own: the compare chain runs on into the block
            // that kind 4 uses, and these three answers come out of it.
            if (channel >= 27 && channel <= 30) { return 17; }
            if (channel >= 31 && channel <= 34) { return 18; }
            if (channel >= 35 && channel <= 39) { return 19; }
            return -1;
        case 1:
            if (channel >= 1 && channel <= 4)   { return 8; }
            if (channel >= 5 && channel <= 8)   { return 9; }
            if (channel >= 9 && channel <= 13)  { return 10; }
            if (channel >= 14 && channel <= 17) { return 14; }
            if (channel >= 18 && channel <= 21) { return 15; }
            if (channel >= 22 && channel <= 26) { return 16; }
            if (channel >= 27 && channel <= 30) { return 20; }
            if (channel >= 31 && channel <= 34) { return 21; }
            if (channel >= 35 && channel <= 39) { return 22; }
            return -1;
        case 2:
            if (channel >= 14 && channel <= 17) { return 11; }
            if (channel >= 18 && channel <= 21) { return 12; }
            if (channel >= 22 && channel <= 26) { return 13; }
            return -1;
        case 4:
            if (channel >= 27 && channel <= 30) { return 17; }
            if (channel >= 31 && channel <= 34) { return 18; }
            if (channel >= 35 && channel <= 39) { return 19; }
            return -1;
        default:
            return -1;
    }
}

// Native 0x78B8C0 is cdecl2 and leaves EDX untouched; ECX is scratch.
__attribute__((naked)) int ClassifySessionChannelNative(int, int) {
    __asm__ volatile("push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2,-8\n\t"
                     "push 0xc(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "push 0xc(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\t"
                     "lea 0x8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                     "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\t"
                     "ret"
                     :: "i"(&ClassifySessionChannel));
    __builtin_unreachable();
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0078b8c0, nfs::net::ClassifySessionChannelNative);
NFS_DIAGNOSTIC_CODE(0x0078b8c0, nfs::net::ClassifySessionChannelNative);

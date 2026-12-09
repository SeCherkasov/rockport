#include "core/hook.h"

// The second SSE2 probe of the movie decoder, next to 0x00816752
// (video/cpufeatures.cpp): it does not ask CPUID, it executes an SSE2
// instruction and answers whether that faulted.

namespace nfs::video {

// 0x008167E3, 58 bytes. Referenced nowhere in the image. Executes
// `xorpd xmm0,xmm0` and answers 1.
//
// THE SEH FRAME IS NOT REPRODUCED. The original wraps the instruction in
// __try (`__SEH_prolog` 0x0085EB3C with the scope table 0x008C5A78,
// filter at 0x00816800 answering 1, handler at 0x0081680E answering 0,
// `__SEH_epilog` 0x0085EB77): the only thing it can catch is the #UD of
// `xorpd` on a processor without SSE2, whose answer would be 0. Such a
// processor would take this path only if something called the probe, and
// nothing does. As at 0x00816752, we build without exceptions and put no
// record on fs:0. xmm0 is cleared, as there.
//
// Cdecl, no words, bare `ret`.
__attribute__((target("sse2"))) int ProbeSse2Instruction_8167e3() {
    __asm__ volatile("xorpd %%xmm0,%%xmm0" ::: "xmm0");
    return 1;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008167e3, nfs::video::ProbeSse2Instruction_8167e3);
NFS_DIAGNOSTIC_CODE(0x008167e3, nfs::video::ProbeSse2Instruction_8167e3);

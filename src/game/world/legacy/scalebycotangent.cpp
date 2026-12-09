#include "core/original_data/shared/shared_float_operands.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::world {

long double ScaleByCotangent_46d5e0([[maybe_unused]] unsigned angle) {
    // The rounded sine replaces the true incoming word before the second
    // nested call; the cosine and quotient remain wide on the x87 stack.
    asm volatile(
        "pushl %%esi\n\t"
        "xorl %%esi, %%esi\n\t"
        "movw 8(%%esp), %%si\n\t"
        "shrw $1, %%si\n\t"
        "pushl %%esi\n\t"
        "call " NFS_ASM_CODE(4578096) "\n\t"
        "fstps 12(%%esp)\n\t"
        "pushl %%esi\n\t"
        "call " NFS_ASM_CODE(4578288) "\n\t"
        "fdivrs 16(%%esp)\n\t"
        "addl $8, %%esp\n\t"
        "popl %%esi\n\t"
        "fcoms " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jp 1f\n\t"
        "fstp %%st(0)\n\t"
        "flds " NFS_ASM_AT(sharedGeometryEpsilon, +0x0, 0x00891218) "\n\t"
        "1: fdivrs " NFS_ASM_AT(rdata_00894B54, +0x0, 0x00894b54) "\n\t"
        "ret"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0046d5e0, nfs::world::ScaleByCotangent_46d5e0);
NFS_DIAGNOSTIC_CODE(0x0046d5e0, nfs::world::ScaleByCotangent_46d5e0);

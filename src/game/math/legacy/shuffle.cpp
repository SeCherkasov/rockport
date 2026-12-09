#include "core/hook.h"
#include "core/original.h"
namespace nfs::sweep06 {

// 0x0045ECF0, cdecl, three arguments, bare ret: reads its three stack
// arguments into eax/ecx/edx, then pushes them back as (arg1, arg3, arg2) --
// the second and third are swapped. The caller's incoming words remain
// untouched; this is a real call followed by the original twelve-byte cleanup.
void Shuffle_45ecf0(void* a, void* b, void* c) {
    asm volatile(
        "movl %[b], %%eax\n\t"
        "movl %[c], %%ecx\n\t"
        "movl %[a], %%edx\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "pushl %%edx\n\t"
        "call " NFS_ASM_CODE(7067904) "\n\t"
        "addl $12, %%esp"
        :
        : [a] "m"(a), [b] "m"(b), [c] "m"(c)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

}  // namespace nfs::sweep06

NFS_BIND_CODE(0x0045ecf0, nfs::sweep06::Shuffle_45ecf0);
NFS_DIAGNOSTIC_CODE(0x0045ecf0, nfs::sweep06::Shuffle_45ecf0);

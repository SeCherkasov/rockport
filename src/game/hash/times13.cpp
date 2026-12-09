#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// A times-13 hash over `count` bytes. No reference to it is left in the
// image; placed with the hashes by content.

namespace nfs::hash {

// 0x00857030: ECX = bytes, ESI = caller's word, EDX = signed count;
// no stack arguments, EAX = unsigned hash, bare ret. A positive count
// advances ECX and leaves EDX zero; a nonpositive count leaves both intact.
// MOVZX SI keeps the incoming high half in every added word, then POP ESI
// restores the full incoming register. TEST/DEC supply the final flags.
// Keep this physical entry: a C++ helper preserves the numeric hash but
// changes ECX/EDX and flags. No runtime consumer of those outputs is claimed.
NFS_TAKES_ECX_ESI_EDX_CDECL __attribute__((naked)) unsigned Hash13_857030(
    [[maybe_unused]] const unsigned char* bytes,
    [[maybe_unused]] unsigned caller_esi,
    [[maybe_unused]] int count) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "xor eax,eax\n\t"
        "test edx,edx\n\t"
        "jle 2f\n\t"
        "push esi\n\t"
        "1:\n\t"
        "movzx si,BYTE PTR [ecx]\n\t"
        "imul eax,eax,0xd\n\t"
        "add eax,esi\n\t"
        "inc ecx\n\t"
        "dec edx\n\t"
        "jne 1b\n\t"
        "pop esi\n\t"
        "2:\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

}  // namespace nfs::hash

NFS_BIND_CODE(0x00857030, nfs::hash::Hash13_857030);
NFS_DIAGNOSTIC_CODE(0x00857030, nfs::hash::Hash13_857030);

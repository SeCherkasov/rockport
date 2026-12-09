#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {

namespace pure {

// -------------------------------------------------------- filling memory ---

// The body of 0x00822050. Kept apart from the address it is registered at
// because of the thunk below.
__attribute__((optimize("no-tree-loop-distribute-patterns")))
void ZeroFillBody(void* destination, int size) {
    if (size <= 0) {
        return;
    }
    unsigned char* out = static_cast<unsigned char*>(destination);
    for (int done = 0; done < size; ++done) {
        out[done] = 0;
    }
}

}  // namespace pure

// 0x00822050, 42 callers. Write `size` zero bytes, nothing at all when the
// size is not positive. The original aligns the pointer to eight and then goes
// in 0x20-byte steps through a zero it keeps on the x87 stack; what comes out
// the other end is a plain fill, so that is what stands here.
//
// The thunk is not decoration. Between `push ebp` and `leave` the original
// touches eax, ebx and edx only through the stack and never touches ecx at
// all: it gives every one of them back. That is exactly the shape that let
// MSVC 7.1 carry a live pointer through the call, and it is what `make regs`
// looks for. Our body is free to use all three, so the three are saved around
// it -- ebx and ebp GCC keeps on its own.
__attribute__((naked)) void ZeroFill_822050(void*, int) {
    // After three pushes of our own the caller's arguments have moved up by
    // twelve, so the second is at 0x14 and -- once it has been pushed -- the
    // first is at 0x14 again.
    __asm__ volatile("push %%eax\n\t"
                     "push %%ecx\n\t"
                     "push %%edx\n\t"
                     "push 0x14(%%esp)\n\t"
                     "push 0x14(%%esp)\n\t"
                     "call %P0\n\t"
                     "lea 0x8(%%esp), %%esp\n\t"
                     "pop %%edx\n\t"
                     "pop %%ecx\n\t"
                     "pop %%eax\n\t"
                     "ret"
                     :: "i"(&pure::ZeroFillBody));
    __builtin_unreachable();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00822050, nfs::audio::ZeroFill_822050);
NFS_DIAGNOSTIC_CODE(0x00822050, nfs::audio::ZeroFill_822050);

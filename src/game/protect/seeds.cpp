#include "core/hook.h"
#include "core/preserve.h"

// Seed providers used by the protected-integer code. Several originals expose
// physical register inputs or stack side effects, so preserve those details
// where the entry bytes establish them. Caller coverage is not fully closed.

namespace nfs::protect {

// The cycle counter, low half.
unsigned SeedFromCounter() {
    unsigned slot = 0;
    slot = static_cast<unsigned>(__builtin_ia32_rdtsc());
    return slot;
}

// The stack pointer. What stands in for it is the address of the slot itself,
// which is what the original stores.
unsigned SeedFromStack() {
    unsigned slot = 0;
    slot = reinterpret_cast<unsigned>(&slot);
    return slot;
}

// The frame pointer of whoever called.
NFS_TAKES_EBP_CDECL __attribute__((naked)) unsigned SeedFromFrame() {
    __asm__ volatile("push %ecx\n\t"
                     "movl $0, (%esp)\n\t"
                     "movl %ebp, (%esp)\n\t"
                     "movl (%esp), %eax\n\t"
                     "pop %ecx\n\t"
                     "ret");
}

// The flags word.
unsigned SeedFromFlags() {
    unsigned slot = 0;
    unsigned flags;
    __asm__("pushfl\n\tpopl %0" : "=r"(flags));
    slot = flags;
    return slot;
}

// The original reads the high byte of incoming ecx through a temporary stack
// copy, while preserving the rest of eax, all other registers, and flags.
NFS_TAKES_ECX_CDECL __attribute__((naked)) unsigned char SeedByte() {
    __asm__ volatile("push %ecx\n\t"
                     "movb 3(%esp), %al\n\t"
                     "pop %ecx\n\t"
                     "ret");
}

}  // namespace nfs::protect

// SeedFromCounter: 29 копий.
NFS_BIND_CODE(0x00578f60, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x00578f60, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x00578fc0, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x00578fc0, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x00579020, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x00579020, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x0058b840, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x0058b840, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x0058b860, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x0058b860, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x005e1540, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x005e1540, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x005e15a0, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x005e15a0, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x005e1600, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x005e1600, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x005e1660, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x005e1660, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x005e71d0, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x005e71d0, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x005e71f0, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x005e71f0, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x006576c0, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x006576c0, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x00657720, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x00657720, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x00657780, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x00657780, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x006577e0, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x006577e0, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x00657840, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x00657840, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x006578a0, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x006578a0, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x00657900, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x00657900, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x0065d1c0, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x0065d1c0, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x0065d1f0, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x0065d1f0, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x0065d230, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x0065d230, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x006ce7e0, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x006ce7e0, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x006ce840, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x006ce840, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x006ce8a0, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x006ce8a0, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x006ce900, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x006ce900, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x006ce960, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x006ce960, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x006ce9c0, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x006ce9c0, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x006d9ed0, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x006d9ed0, nfs::protect::SeedFromCounter);
NFS_BIND_CODE(0x007a8c10, nfs::protect::SeedFromCounter);
NFS_DIAGNOSTIC_CODE(0x007a8c10, nfs::protect::SeedFromCounter);

// SeedFromStack: 29 копий.
NFS_BIND_CODE(0x00578f80, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x00578f80, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x00578fe0, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x00578fe0, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x00579040, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x00579040, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x005e1560, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x005e1560, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x005e15c0, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x005e15c0, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x005e1620, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x005e1620, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x005e1680, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x005e1680, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x005e7100, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x005e7100, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x005e71c0, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x005e71c0, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x006576e0, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x006576e0, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x00657740, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x00657740, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x006577a0, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x006577a0, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x00657800, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x00657800, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x00657860, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x00657860, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x006578c0, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x006578c0, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x00657920, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x00657920, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x0065d1e0, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x0065d1e0, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x0065d220, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x0065d220, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x006ce800, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x006ce800, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x006ce860, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x006ce860, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x006ce8c0, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x006ce8c0, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x006ce920, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x006ce920, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x006ce980, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x006ce980, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x006ce9e0, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x006ce9e0, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x006d9ef0, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x006d9ef0, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x006d9f00, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x006d9f00, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x006d9f20, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x006d9f20, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x007a8c30, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x007a8c30, nfs::protect::SeedFromStack);
NFS_BIND_CODE(0x007b40b0, nfs::protect::SeedFromStack);
NFS_DIAGNOSTIC_CODE(0x007b40b0, nfs::protect::SeedFromStack);

// SeedFromFrame: 26 копий.
NFS_BIND_CODE(0x00578f90, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x00578f90, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x00578ff0, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x00578ff0, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x00579050, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x00579050, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x0058b830, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x0058b830, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x005e1570, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x005e1570, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x005e15d0, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x005e15d0, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x005e1630, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x005e1630, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x005e1690, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x005e1690, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x006576f0, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x006576f0, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x00657750, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x00657750, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x006577b0, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x006577b0, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x00657810, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x00657810, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x00657870, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x00657870, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x006578d0, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x006578d0, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x00657930, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x00657930, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x0065d210, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x0065d210, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x0065d250, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x0065d250, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x006ce810, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x006ce810, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x006ce870, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x006ce870, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x006ce8d0, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x006ce8d0, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x006ce930, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x006ce930, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x006ce990, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x006ce990, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x006ce9f0, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x006ce9f0, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x006d9ec0, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x006d9ec0, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x006d9f10, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x006d9f10, nfs::protect::SeedFromFrame);
NFS_BIND_CODE(0x007a8c40, nfs::protect::SeedFromFrame);
NFS_DIAGNOSTIC_CODE(0x007a8c40, nfs::protect::SeedFromFrame);

// SeedFromFlags: 21 копий.
NFS_BIND_CODE(0x00578fa0, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x00578fa0, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x00579000, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x00579000, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x00579060, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x00579060, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x005e1580, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x005e1580, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x005e15e0, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x005e15e0, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x005e1640, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x005e1640, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x005e16a0, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x005e16a0, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x00657700, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x00657700, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x00657760, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x00657760, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x006577c0, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x006577c0, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x00657820, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x00657820, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x00657880, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x00657880, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x006578e0, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x006578e0, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x00657940, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x00657940, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x006ce820, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x006ce820, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x006ce880, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x006ce880, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x006ce8e0, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x006ce8e0, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x006ce940, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x006ce940, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x006ce9a0, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x006ce9a0, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x006cea00, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x006cea00, nfs::protect::SeedFromFlags);
NFS_BIND_CODE(0x007a8c50, nfs::protect::SeedFromFlags);
NFS_DIAGNOSTIC_CODE(0x007a8c50, nfs::protect::SeedFromFlags);

// SeedByte: 78 копий.
NFS_BIND_CODE(0x00401f00, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00401f00, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040ee30, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040ee30, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040ee70, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040ee70, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040ee80, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040ee80, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040eeb0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040eeb0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040eec0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040eec0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040eee0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040eee0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040ef00, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040ef00, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040ef10, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040ef10, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040ef40, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040ef40, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040ef80, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040ef80, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040efd0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040efd0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040f480, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040f480, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040f490, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040f490, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040f4a0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040f4a0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040f4b0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040f4b0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040f4c0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040f4c0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040f4d0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040f4d0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040f4e0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040f4e0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040f4f0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040f4f0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040f500, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040f500, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040f510, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040f510, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0040f520, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0040f520, nfs::protect::SeedByte);
NFS_BIND_CODE(0x004aa7d0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x004aa7d0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x004b7e90, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x004b7e90, nfs::protect::SeedByte);
NFS_BIND_CODE(0x004b7ed0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x004b7ed0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x004b7f20, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x004b7f20, nfs::protect::SeedByte);
NFS_BIND_CODE(0x004b7f70, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x004b7f70, nfs::protect::SeedByte);
NFS_BIND_CODE(0x004b7f90, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x004b7f90, nfs::protect::SeedByte);
NFS_BIND_CODE(0x004b8160, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x004b8160, nfs::protect::SeedByte);
NFS_BIND_CODE(0x004b8170, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x004b8170, nfs::protect::SeedByte);
NFS_BIND_CODE(0x004e4be0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x004e4be0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x004e4c30, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x004e4c30, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00500860, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00500860, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00500900, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00500900, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005792f0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005792f0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005cdb00, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005cdb00, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005cdb40, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005cdb40, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005cdb50, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005cdb50, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005cdb60, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005cdb60, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005cdc90, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005cdc90, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005cdca0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005cdca0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005cdcb0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005cdcb0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005e1dd0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005e1dd0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005e1e10, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005e1e10, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005e1e70, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005e1e70, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005e1e90, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005e1e90, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005e1ea0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005e1ea0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005e1fe0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005e1fe0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005e1ff0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005e1ff0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005e2000, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005e2000, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005e2010, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005e2010, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005e2020, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005e2020, nfs::protect::SeedByte);
NFS_BIND_CODE(0x005e2030, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x005e2030, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00609d40, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00609d40, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00609da0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00609da0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00609e00, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00609e00, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00609e10, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00609e10, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00609e20, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00609e20, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0062a2b0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0062a2b0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00657ac0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00657ac0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00657bd0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00657bd0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0066f450, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0066f450, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0066f550, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0066f550, nfs::protect::SeedByte);
NFS_BIND_CODE(0x006ceb10, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x006ceb10, nfs::protect::SeedByte);
NFS_BIND_CODE(0x006ceb20, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x006ceb20, nfs::protect::SeedByte);
NFS_BIND_CODE(0x006ceb30, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x006ceb30, nfs::protect::SeedByte);
NFS_BIND_CODE(0x006cebd0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x006cebd0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x006cebe0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x006cebe0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x006ec0c0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x006ec0c0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x006ec100, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x006ec100, nfs::protect::SeedByte);
NFS_BIND_CODE(0x006ec140, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x006ec140, nfs::protect::SeedByte);
NFS_BIND_CODE(0x006ec330, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x006ec330, nfs::protect::SeedByte);
NFS_BIND_CODE(0x006ec340, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x006ec340, nfs::protect::SeedByte);
NFS_BIND_CODE(0x006ec350, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x006ec350, nfs::protect::SeedByte);
NFS_BIND_CODE(0x006ec360, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x006ec360, nfs::protect::SeedByte);
NFS_BIND_CODE(0x006fd690, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x006fd690, nfs::protect::SeedByte);
NFS_BIND_CODE(0x007037c0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x007037c0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00703830, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00703830, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00703870, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00703870, nfs::protect::SeedByte);
NFS_BIND_CODE(0x007038f0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x007038f0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00703a80, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00703a80, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00703a90, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00703a90, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00703aa0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00703aa0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00703ab0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00703ab0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00703ac0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00703ac0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00703ad0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00703ad0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00703ae0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00703ae0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x00740030, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x00740030, nfs::protect::SeedByte);
NFS_BIND_CODE(0x007400c0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x007400c0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x007400d0, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x007400d0, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0076be30, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0076be30, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0076be40, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0076be40, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0076be60, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0076be60, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0076be70, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0076be70, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0076be90, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0076be90, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0076c110, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0076c110, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0076c120, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0076c120, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0076c130, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0076c130, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0076c140, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0076c140, nfs::protect::SeedByte);
NFS_BIND_CODE(0x0076c150, nfs::protect::SeedByte);
NFS_DIAGNOSTIC_CODE(0x0076c150, nfs::protect::SeedByte);

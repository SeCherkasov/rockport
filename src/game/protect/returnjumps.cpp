#include "core/hook.h"
#include "core/original.h"

// Two trampolines that jump through a word found at a fixed distance from
// their own return address, and the two stubs that call them. The shape is
// `mov eax,K; pop ecx; lea eax,[eax+ecx]; mov eax,[eax]; jmp eax`: the
// return address is taken off the stack and never returned to. The stubs
// sit in the zAI/UMath band between ordinary leaves (0x00401289 after
// 0x00401270, 0x004017A9 after 0x00401770), `push ecx; push eax; call`, and
// the call's return address is the start of the next leaf -- 0x00401290 and
// 0x004017B0, byte twins of Larger and Add3. The words the trampolines
// would load, 0x0040150B and 0x0040174B, hold zero and the junk after
// MakeIdentity4x4, and nothing in the image references either stub; the
// code is dead, and it is placed here by its content alone.
//
// All four are naked: a trampoline's argument is its own return address
// and a stub's answer is where that address points, neither of which C++
// can say. Each is the original's instructions one for one, except that a
// stub's `call` becomes a push of the original return address and a jump
// through eax -- eax is pushed before and overwritten by the trampoline's
// first instruction, and the trampoline sees the same stack either way.
namespace nfs::protect {

// 0x004015C3, 13 bytes. Jumps through the word at return address + 0x27B.
// No convention: pops its return address, bare `jmp eax`.
__attribute__((naked)) void JumpThroughReturn_4015c3() {
    __asm__ volatile(
        "mov $0x27b, %%eax\n\t"
        "pop %%ecx\n\t"
        "lea (%%eax,%%ecx,1), %%eax\n\t"
        "mov (%%eax), %%eax\n\t"
        "jmp *%%eax" ::: "memory");
}

// 0x00401623, 13 bytes. The same through return address - 0x65.
__attribute__((naked)) void JumpThroughReturn_401623() {
    __asm__ volatile(
        "mov $0xffffff9b, %%eax\n\t"
        "pop %%ecx\n\t"
        "lea (%%eax,%%ecx,1), %%eax\n\t"
        "mov (%%eax), %%eax\n\t"
        "jmp *%%eax" ::: "memory");
}

// 0x00401289, 7 bytes. `push ecx; push eax; call 0x4015c3` with the return
// address 0x00401290.
__attribute__((naked)) void CallThroughReturn_401289() {
    __asm__ volatile(
        "push %%ecx\n\t"
        "push %%eax\n\t"
        "push $" NFS_ASM_CODE(4199056) "\n\t"  // 0x00401290
        "mov $" NFS_ASM_CODE(4199875) ", %%eax\n\t"  // 0x004015C3
        "jmp *%%eax" ::: "memory");
}

// 0x004017A9, 7 bytes. `push ecx; push eax; call 0x401623` with the return
// address 0x004017B0.
__attribute__((naked)) void CallThroughReturn_4017a9() {
    __asm__ volatile(
        "push %%ecx\n\t"
        "push %%eax\n\t"
        "push $" NFS_ASM_CODE(4200368) "\n\t"  // 0x004017B0
        "mov $" NFS_ASM_CODE(4199971) ", %%eax\n\t"  // 0x00401623
        "jmp *%%eax" ::: "memory");
}

}  // namespace nfs::protect

NFS_BIND_CODE(0x004015c3, nfs::protect::JumpThroughReturn_4015c3);
NFS_DIAGNOSTIC_CODE(0x004015c3, nfs::protect::JumpThroughReturn_4015c3);
NFS_BIND_CODE(0x00401623, nfs::protect::JumpThroughReturn_401623);
NFS_DIAGNOSTIC_CODE(0x00401623, nfs::protect::JumpThroughReturn_401623);
NFS_BIND_CODE(0x00401289, nfs::protect::CallThroughReturn_401289);
NFS_DIAGNOSTIC_CODE(0x00401289, nfs::protect::CallThroughReturn_401289);
NFS_BIND_CODE(0x004017a9, nfs::protect::CallThroughReturn_4017a9);
NFS_DIAGNOSTIC_CODE(0x004017a9, nfs::protect::CallThroughReturn_4017a9);

#include "game/camera/motion/camera_impact_shake.h"
#include "game/camera/motion/camera_shaker_playback.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::camera {

// 64C2EA/331 publish F32 without popping the wide operand used by both
// comparisons. FNSTSW changes AX only; the first bank's count can supply
// EAX while the second bank's count goes to EDX. Keep those physical replies.
__attribute__((noipa))
unsigned CameraShakerPlayback::Advance(unsigned tickWord, unsigned eaxSeed) {
    asm volatile(
        "movl %c[slots]+0x10,%%edx\n\t"
        "testl %%edx,%%edx\n\tje 3f\n\t"
        "flds %[tick]\n\tfdivs %c[slots]+0x18\n\t"
        "fadds %c[slots]+0x14\n\t"
        "fsts %c[slots]+0x14\n\t"
        "movl (%%edx),%%ecx\n\tfcoms (%%ecx)\n\t"
        "fnstsw %%ax\n\ttestb $5,%%ah\n\tjnp 1f\n\t"
        "movl 4(%%edx),%%eax\n\tfcomps -8(%%ecx,%%eax,8)\n\t"
        "fnstsw %%ax\n\ttestb $1,%%ah\n\tjne 3f\n\tjmp 2f\n\t"
        "1: fstp %%st(0)\n\t"
        "2: movl $0,%c[slots]+0x10\n\t"
        "3: movl %c[slots]+0x30,%%edx\n\t"
        "testl %%edx,%%edx\n\tje 6f\n\t"
        "flds %[tick]\n\tfdivs %c[slots]+0x38\n\t"
        "fadds %c[slots]+0x34\n\t"
        "fsts %c[slots]+0x34\n\t"
        "movl (%%edx),%%ecx\n\tfcoms (%%ecx)\n\t"
        "fnstsw %%ax\n\ttestb $5,%%ah\n\tjnp 4f\n\t"
        "movl 4(%%edx),%%edx\n\tfcomps -8(%%ecx,%%edx,8)\n\t"
        "fnstsw %%ax\n\ttestb $1,%%ah\n\tjne 6f\n\tjmp 5f\n\t"
        "4: fstp %%st(0)\n\t"
        "5: movl $0,%c[slots]+0x30\n\t"
        "6:"
        : "+a"(eaxSeed)
        : [tick] "m"(tickWord), [slots] "i"(detail::kImpactShakeSlotsOperand)
        : "ecx", "edx", "cc", "memory", "st");
    return eaxSeed;
}

// Original cdecl1 entry keeps the incoming EAX when both cursors are absent.
// The helper consumes the raw DWORD as an x87 memory operand, not as an int.
__attribute__((naked, noipa))
unsigned CameraShakerPlayback::AdvanceEntry(unsigned) {
    asm volatile(
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[advance]\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [advance] "i"(&CameraShakerPlayback::Advance) : "memory");
}

} // namespace nfs::camera

NFS_BIND_CODE(0x0064c2d0, nfs::camera::CameraShakerPlayback::AdvanceEntry);
NFS_DIAGNOSTIC_CODE(0x0064c2d0, nfs::camera::CameraShakerPlayback::AdvanceEntry);

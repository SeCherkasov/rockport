#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// 0x0046D800: aim EAX, result ESI, eye EDI and one raw cdecl turn word.
// Keep this register adapter. The body retains the original eighteen
// outgoing words until its ADD ESP,48 and copies matrix fields as raw bits.
namespace nfs::camera {
namespace {
void BuildViewFrameBody(const float* aim, float* result, const float* eye,
                        unsigned turn) {
    // Original local data: right +00, up +10, forward +20, unused vector
    // +30 and shift matrix +40. This is not the original private frame.
    alignas(16) unsigned scratch[32];
    unsigned* slots = scratch;
    __asm__ volatile(
        "flds (%%eax)\n\t"
        "movl $0, 0x2c(%%ebx)\n\t"
        "fsubs (%%edi)\n\t"
        "fstps 0x20(%%ebx)\n\t"
        "flds 4(%%eax)\n\t"
        "fsubs 4(%%edi)\n\t"
        "fstps 0x24(%%ebx)\n\t"
        "flds 8(%%eax)\n\t"
        "leal 0x20(%%ebx), %%eax\n\t"
        "fsubs 8(%%edi)\n\t"
        "pushl %%eax\n\t"
        "movl %%eax, %%ecx\n\t"
        "pushl %%ecx\n\t"
        "fstps 0x28(%%ebx)\n\t"
        "call " NFS_ASM_CODE(4584592) "\n\t"
        "leal 0x20(%%ebx), %%edx\n\t"
        "pushl %%edx\n\t"
        "leal 0x10(%%ebx), %%eax\n\t"
        "pushl %%eax\n\t"
        "movl %%ebx, %%ecx\n\t"
        "pushl %%ecx\n\t"
        "movl $0x0, 0x30(%%ebx)\n\t"
        "movl $0x0, 0x34(%%ebx)\n\t"
        "movl $0x3f800000, 0x38(%%ebx)\n\t"
        "movl $0x0, 0x3c(%%ebx)\n\t"
        "movl $0x0, 0x10(%%ebx)\n\t"
        "movl $0x0, 0x14(%%ebx)\n\t"
        "movl $0xbf800000, 0x18(%%ebx)\n\t"
        "movl $0x0, 0x1c(%%ebx)\n\t"
        "movl $0x0, 0x0(%%ebx)\n\t"
        "movl $0x0, 0x4(%%ebx)\n\t"
        "movl $0x0, 0x8(%%ebx)\n\t"
        "movl $0x0, 0xc(%%ebx)\n\t"
        "call " NFS_ASM_CODE(4585408) "\n\t"
        "movl %%ebx, %%edx\n\t"
        "pushl %%edx\n\t"
        "leal 0x20(%%ebx), %%eax\n\t"
        "pushl %%eax\n\t"
        "leal 0x10(%%ebx), %%ecx\n\t"
        "pushl %%ecx\n\t"
        "call " NFS_ASM_CODE(4585408) "\n\t"
        "movl %%ebx, %%edx\n\t"
        "pushl %%edx\n\t"
        "movl %%edx, %%eax\n\t"
        "pushl %%eax\n\t"
        "call " NFS_ASM_CODE(4584592) "\n\t"
        "leal 0x10(%%ebx), %%ecx\n\t"
        "pushl %%ecx\n\t"
        "movl %%ecx, %%edx\n\t"
        "pushl %%edx\n\t"
        "call " NFS_ASM_CODE(4584592) "\n\t"
        "movl (%%ebx), %%eax\n\t"
        "movl 0x10(%%ebx), %%ecx\n\t"
        "movl 0x20(%%ebx), %%edx\n\t"
        "movl %%eax, (%%esi)\n\t"
        "xorl %%eax, %%eax\n\t"
        "movl %%ecx, 4(%%esi)\n\t"
        "movl 4(%%ebx), %%ecx\n\t"
        "movl %%edx, 8(%%esi)\n\t"
        "movl 0x14(%%ebx), %%edx\n\t"
        "movl %%eax, 12(%%esi)\n\t"
        "movl %%ecx, 0x10(%%esi)\n\t"
        "movl 0x24(%%ebx), %%ecx\n\t"
        "movl %%edx, 0x14(%%esi)\n\t"
        "movl 8(%%ebx), %%edx\n\t"
        "movl %%eax, 0x1c(%%esi)\n\t"
        "movl %%eax, 0x2c(%%esi)\n\t"
        "movl %%eax, 0x30(%%esi)\n\t"
        "movl %%eax, 0x34(%%esi)\n\t"
        "movl %%eax, 0x38(%%esi)\n\t"
        "movl %[turn], %%eax\n\t"
        "pushl %%eax\n\t"
        "movl %%ecx, 0x18(%%esi)\n\t"
        "movl 0x18(%%ebx), %%ecx\n\t"
        "movl %%edx, 0x20(%%esi)\n\t"
        "movl 0x28(%%ebx), %%edx\n\t"
        "pushl %%esi\n\t"
        "movl %%ecx, 0x24(%%esi)\n\t"
        "movl %%edx, 0x28(%%esi)\n\t"
        "movl $0x3f800000, 0x3c(%%esi)\n\t"
        "pushl %%esi\n\t"
        "call " NFS_ASM_CODE(7068960) "\n\t"
        "flds (%%edi)\n\t"
        "fchs\n\t"
        "leal 0x40(%%ebx), %%ecx\n\t"
        "fstps 0x70(%%ebx)\n\t"
        "pushl %%ecx\n\t"
        "flds 4(%%edi)\n\t"
        "pushl %%esi\n\t"
        "fchs\n\t"
        "pushl %%esi\n\t"
        "fstps 0x74(%%ebx)\n\t"
        "movl $0x3f800000, 0x40(%%ebx)\n\t"
        "flds 8(%%edi)\n\t"
        "movl $0, 0x44(%%ebx)\n\t"
        "fchs\n\t"
        "movl $0, 0x48(%%ebx)\n\t"
        "fstps 0x78(%%ebx)\n\t"
        "movl $0x0, 0x4c(%%ebx)\n\t"
        "movl $0x0, 0x50(%%ebx)\n\t"
        "movl $0x3f800000, 0x54(%%ebx)\n\t"
        "movl $0x0, 0x58(%%ebx)\n\t"
        "movl $0x0, 0x5c(%%ebx)\n\t"
        "movl $0x0, 0x60(%%ebx)\n\t"
        "movl $0x0, 0x64(%%ebx)\n\t"
        "movl $0x3f800000, 0x68(%%ebx)\n\t"
        "movl $0x0, 0x6c(%%ebx)\n\t"
        "movl $0x3f800000, 0x7c(%%ebx)\n\t"
        "call " NFS_ASM_CODE(4582640) "\n\t"
        "addl $0x48, %%esp\n\t"
        : "+a"(aim), "+b"(slots), "+S"(result), "+D"(eye),
          "+m"(scratch)
        : [turn] "m"(turn)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace

NFS_TAKE_EAX_ESI_EDI_CDECL_R(1, void, BuildViewFrame_46d800,
                             (const float*, float*, const float*, unsigned),
                             BuildViewFrameBody)
}  // namespace nfs::camera

NFS_BIND_CODE(0x0046d800, nfs::camera::BuildViewFrame_46d800);
NFS_DIAGNOSTIC_CODE(0x0046d800, nfs::camera::BuildViewFrame_46d800);

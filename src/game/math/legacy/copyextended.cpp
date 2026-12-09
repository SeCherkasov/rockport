#include "core/hook.h"
#include "core/original.h"

// CopyExtended, zWorld2.obj.

namespace nfs::sweep04 {

// 0x007632B0. Copies a fixed-layout record; bytes 0x10..0x18 come from
// CrossProduct_444dc0(self+0x20, self, dest+0x10) when bit 0x3 of self[0x12]
// is set, otherwise from the constant (0, 1.0f, 0); bytes 0x30..0x38 come
// from self when the caller's flag is set, otherwise zero; the fields at
// 0xc, 0x1c, 0x2c are always zeroed and 0x3c is always 1.0f.
void NFS_THISCALL CopyExtended_7632b0(void* self, [[maybe_unused]] void* dest,
                                      [[maybe_unused]] unsigned char flag) {
    // Keep the per-use raw publications, late incoming flag-byte read,
    // physical reply words and original three-pointer cross-call boundary.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebx\n\t"
        "push esi\n\t"
        "mov esi,DWORD PTR [esp+0xc]\n\t"
        "push edi\n\t"
        "mov edi,ecx\n\t"
        "mov eax,DWORD PTR [edi]\n\t"
        "mov DWORD PTR [esi],eax\n\t"
        "mov ecx,DWORD PTR [edi+0x4]\n\t"
        "mov DWORD PTR [esi+0x4],ecx\n\t"
        "mov edx,DWORD PTR [edi+0x8]\n\t"
        "xor ebx,ebx\n\t"
        "mov DWORD PTR [esi+0x8],edx\n\t"
        "mov DWORD PTR [esi+0xc],ebx\n\t"
        "test BYTE PTR [edi+0x12],0x3\n\t"
        "je L_007632e7_%=\n\t"
        "lea eax,[esi+0x10]\n\t"
        "push eax\n\t"
        "lea ecx,[edi+0x20]\n\t"
        "push edi\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4476352) "\n\t"  // 0x444dc0
        "add esp,0xc\n\t"
        "jmp L_007632f4_%=\n\t"
        "L_007632e7_%=:\n\t"
        "mov DWORD PTR [esi+0x10],ebx\n\t"
        "mov DWORD PTR [esi+0x14],0x3f800000\n\t"
        "mov DWORD PTR [esi+0x18],ebx\n\t"
        "L_007632f4_%=:\n\t"
        "mov DWORD PTR [esi+0x1c],ebx\n\t"
        "mov edx,DWORD PTR [edi+0x20]\n\t"
        "mov DWORD PTR [esi+0x20],edx\n\t"
        "mov eax,DWORD PTR [edi+0x24]\n\t"
        "mov DWORD PTR [esi+0x24],eax\n\t"
        "mov ecx,DWORD PTR [edi+0x28]\n\t"
        "cmp BYTE PTR [esp+0x14],bl\n\t"
        "mov DWORD PTR [esi+0x28],ecx\n\t"
        "mov DWORD PTR [esi+0x2c],ebx\n\t"
        "je L_00763331_%=\n\t"
        "mov edx,DWORD PTR [edi+0x30]\n\t"
        "mov DWORD PTR [esi+0x30],edx\n\t"
        "mov eax,DWORD PTR [edi+0x34]\n\t"
        "mov DWORD PTR [esi+0x34],eax\n\t"
        "mov ecx,DWORD PTR [edi+0x38]\n\t"
        "mov DWORD PTR [esi+0x38],ecx\n\t"
        "pop edi\n\t"
        "mov DWORD PTR [esi+0x3c],0x3f800000\n\t"
        "pop esi\n\t"
        "pop ebx\n\t"
        "ret 0x8\n\t"
        "L_00763331_%=:\n\t"
        "mov DWORD PTR [esi+0x30],ebx\n\t"
        "mov DWORD PTR [esi+0x34],ebx\n\t"
        "mov DWORD PTR [esi+0x38],ebx\n\t"
        "pop edi\n\t"
        "mov DWORD PTR [esi+0x3c],0x3f800000\n\t"
        "pop esi\n\t"
        "pop ebx\n\t"
        "ret 0x8\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::sweep04

NFS_BIND_CODE(0x007632b0, nfs::sweep04::CopyExtended_7632b0);
NFS_DIAGNOSTIC_CODE(0x007632b0, nfs::sweep04::CopyExtended_7632b0);

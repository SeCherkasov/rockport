#include "core/hook.h"
#include "core/original.h"

// ShiftAndSample, zWorld2.obj.

namespace nfs::leaf18 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// --------------------------------------------------------------- 0x00762640

// Shift the raw history words, then unpack the next signed-word triple.
// Each coordinate reads the image scale again; the incoming destination
// word is the original integer scratch and final metadata pair.
void NFS_THISCALL ShiftAndSample_762640(void* self, [[maybe_unused]] int index,
                                        [[maybe_unused]] const float* base, [[maybe_unused]] void* dest) {
    // Preserve the original true argument words, ordered x87 operations,
    // raw publications and physical reply registers in one ordinary body.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax,DWORD PTR [esp+0xc]\n\t"
        "push ebx\n\t"
        "push esi\n\t"
        "push edi\n\t"
        "lea edx,[eax+0x10]\n\t"
        "mov esi,edx\n\t"
        "mov ebx,DWORD PTR [esi]\n\t"
        "mov edi,eax\n\t"
        "mov DWORD PTR [edi],ebx\n\t"
        "mov ebx,DWORD PTR [esi+0x4]\n\t"
        "mov esi,DWORD PTR [esi+0x8]\n\t"
        "mov DWORD PTR [edi+0x4],ebx\n\t"
        "mov DWORD PTR [edi+0x8],esi\n\t"
        "lea esi,[eax+0x20]\n\t"
        "mov edi,esi\n\t"
        "mov ebx,DWORD PTR [edi]\n\t"
        "mov DWORD PTR [edx],ebx\n\t"
        "mov ebx,DWORD PTR [edi+0x4]\n\t"
        "mov edi,DWORD PTR [edi+0x8]\n\t"
        "mov DWORD PTR [edx+0x4],ebx\n\t"
        "mov DWORD PTR [edx+0x8],edi\n\t"
        "mov edx,DWORD PTR [esp+0x10]\n\t"
        "movsx edi,WORD PTR [ecx+edx*8+0x10]\n\t"
        "mov DWORD PTR [esp+0x18],edi\n\t"
        "mov edi,DWORD PTR [esp+0x14]\n\t"
        "fild DWORD PTR [esp+0x18]\n\t"
        "fmul DWORD PTR " NFS_ASM_AT(data_00905CF4, +0x0, 0x00905cf4) "\n\t"  // 0x00905cf4
        "fadd DWORD PTR [edi]\n\t"
        "fstp DWORD PTR [esi]\n\t"
        "movsx esi,WORD PTR [ecx+edx*8+0x12]\n\t"
        "mov DWORD PTR [esp+0x18],esi\n\t"
        "fild DWORD PTR [esp+0x18]\n\t"
        "fmul DWORD PTR " NFS_ASM_AT(data_00905CF4, +0x0, 0x00905cf4) "\n\t"  // 0x00905cf4
        "fadd DWORD PTR [edi+0x4]\n\t"
        "fstp DWORD PTR [eax+0x24]\n\t"
        "movsx esi,WORD PTR [ecx+edx*8+0x14]\n\t"
        "mov DWORD PTR [esp+0x18],esi\n\t"
        "lea ecx,[ecx+edx*8+0x16]\n\t"
        "fild DWORD PTR [esp+0x18]\n\t"
        "fmul DWORD PTR " NFS_ASM_AT(data_00905CF4, +0x0, 0x00905cf4) "\n\t"  // 0x00905cf4
        "fadd DWORD PTR [edi+0x8]\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "pop ebx\n\t"
        "fstp DWORD PTR [eax+0x28]\n\t"
        "mov dl,BYTE PTR [ecx]\n\t"
        "mov cl,BYTE PTR [ecx+0x1]\n\t"
        "mov BYTE PTR [esp+0xc],dl\n\t"
        "mov BYTE PTR [esp+0xd],cl\n\t"
        "mov dx,WORD PTR [esp+0xc]\n\t"
        "mov WORD PTR [eax+0x2c],dx\n\t"
        "ret 0xc\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::leaf18

NFS_BIND_CODE(0x00762640, nfs::leaf18::ShiftAndSample_762640);
NFS_DIAGNOSTIC_CODE(0x00762640, nfs::leaf18::ShiftAndSample_762640);

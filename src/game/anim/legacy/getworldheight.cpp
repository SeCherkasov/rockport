#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/hook.h"
#include "core/original.h"

// GetWorldHeight, zAnim.obj.

namespace nfs::anim {

// 0x0044A3C0: three raw pointer words, cdecl, partial AL answer and bare RET.
// Preserve the original C4-byte frame, per-use pointer reads and ordered stores.
// The world-position constructor receives raw 0x3CCCCCCD (0.025f); the plane
// reply stays wide until the caller's single FSTP32. The fallback normal reads
// retain the original offsets on both sides of POP ESI.
bool GetWorldHeight_44a3c0([[maybe_unused]] const float* position,
                         [[maybe_unused]] float* height,
                         [[maybe_unused]] float* normal) {
    // Keep the actual frame slots and physical A/C/D replies on all three tails.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0xc4\n\t"
        "push esi\n\t"
        "push 0x3ccccccd\n\t"
        "lea ecx,[esp+0x38]\n\t"
        "call " NFS_ASM_CODE(4494112) "\n\t"  // 0x00449320
        "mov esi,DWORD PTR [esp+0xcc]\n\t"
        "push 0x1\n\t"
        "push esi\n\t"
        "lea ecx,[esp+0x3c]\n\t"
        "call " NFS_ASM_CODE(7901584) "\n\t"  // 0x00789190
        "mov al,BYTE PTR [esp+0x64]\n\t"
        "test al,0x1\n\t"
        "je L_0044a425_%=\n\t"
        "push edi\n\t"
        "mov edi,DWORD PTR [esp+0xd8]\n\t"
        "push edi\n\t"
        "lea ecx,[esp+0x3c]\n\t"
        "call " NFS_ASM_CODE(4204176) "\n\t"  // 0x00402690
        "push esi\n\t"
        "lea eax,[esp+0x3c]\n\t"
        "push eax\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(7763856) "\n\t"  // 0x00767790
        "mov ecx,DWORD PTR [esp+0xe0]\n\t"
        "add esp,0xc\n\t"
        "fstp DWORD PTR [ecx]\n\t"
        "pop edi\n\t"
        "mov al,0x1\n\t"
        "pop esi\n\t"
        "add esp,0xc4\n\t"
        "ret\n\t"
        "L_0044a425_%=:\n\t"
        "mov eax,DWORD PTR [esi+0x4]\n\t"
        "mov ecx,DWORD PTR [esi+0x8]\n\t"
        "mov edx,DWORD PTR [esi]\n\t"
        "mov DWORD PTR [esp+0xc],ecx\n\t"
        "mov DWORD PTR [esp+0x8],eax\n\t"
        "mov ecx,DWORD PTR [esp+0x8]\n\t"
        "mov DWORD PTR [esp+0x28],ecx\n\t"
        "fld DWORD PTR [esp+0x28]\n\t"
        "fadd DWORD PTR [" NFS_ASM_AT(sharedFloat4000, +0x0, 0x00893718) "]\n\t"
        "mov eax,edx\n\t"
        "mov DWORD PTR [esp+0x4],edx\n\t"
        "mov edx,DWORD PTR [esp+0xc]\n\t"
        "mov DWORD PTR [esp+0x10],0x3f800000\n\t"
        "fstp DWORD PTR [esp+0x28]\n\t"
        "mov esi,DWORD PTR [esp+0x10]\n\t"
        "mov DWORD PTR [esp+0x18],ecx\n\t"
        "lea ecx,[esp+0x70]\n\t"
        "mov DWORD PTR [esp+0x24],eax\n\t"
        "mov DWORD PTR [esp+0x2c],edx\n\t"
        "mov DWORD PTR [esp+0x30],esi\n\t"
        "mov DWORD PTR [esp+0x14],eax\n\t"
        "mov DWORD PTR [esp+0x1c],edx\n\t"
        "mov DWORD PTR [esp+0x20],esi\n\t"
        "call " NFS_ASM_CODE(4212928) "\n\t"  // 0x004048C0
        "push 0x1\n\t"
        "lea edx,[esp+0x74]\n\t"
        "push edx\n\t"
        "lea eax,[esp+0x1c]\n\t"
        "push eax\n\t"
        "lea ecx,[esp+0x10]\n\t"
        "mov DWORD PTR [esp+0x10],0x0\n\t"
        "mov DWORD PTR [esp+0x14],0x3\n\t"
        "call %P[worldQuery]" "\n\t"  // 0x007854B0
        "mov al,BYTE PTR [esp+0xc1]\n\t"
        "test al,al\n\t"
        "je L_0044a4fb_%=\n\t"
        "cmp al,0x1\n\t"
        "jne L_0044a4fb_%=\n\t"
        "fld DWORD PTR [esp+0x74]\n\t"
        "mov ecx,DWORD PTR [esp+0xd0]\n\t"
        "mov eax,DWORD PTR [esp+0xd4]\n\t"
        "fstp DWORD PTR [ecx]\n\t"
        "fld DWORD PTR [esp+0x80]\n\t"
        "pop esi\n\t"
        "fchs\n\t"
        "fstp DWORD PTR [eax]\n\t"
        "fld DWORD PTR [esp+0x80]\n\t"
        "fchs\n\t"
        "fstp DWORD PTR [eax+0x4]\n\t"
        "fld DWORD PTR [esp+0x84]\n\t"
        "fchs\n\t"
        "fstp DWORD PTR [eax+0x8]\n\t"
        "mov al,0x1\n\t"
        "add esp,0xc4\n\t"
        "ret\n\t"
        "L_0044a4fb_%=:\n\t"
        "xor al,al\n\t"
        "pop esi\n\t"
        "add esp,0xc4\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [worldQuery] "i"(&::nfs::world::WCollisionMgr::CheckSegment)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0044a3c0, nfs::anim::GetWorldHeight_44a3c0);
NFS_DIAGNOSTIC_CODE(0x0044a3c0, nfs::anim::GetWorldHeight_44a3c0);

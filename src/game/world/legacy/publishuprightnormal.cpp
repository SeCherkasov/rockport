#if defined(__i386__)
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/world/legacy/wworldpos.h"

// PublishUprightNormal, zAI.obj.

namespace nfs::world {
// 0x00402690, fourteen callers. The object holds three points at +0x00, +0x10
// and +0x20 with a sixteen-byte stride. The normal is the cross product of
// (second - first) and (first - third); when all three of its components come
// out exactly zero the answer is straight up instead.
//
// Two things happen to it afterwards that are not normalisation. The whole
// vector is flipped when its second component is negative, so the answer
// always points up rather than down; and that same component alone is pulled
// back to 0.9999 when it reaches it, which leaves the vector slightly off unit
// length on purpose -- a perfectly flat surface still has a horizontal part to
// slide along.
//
// The three differences of the first pair stay on the register stack; the
// X/Y of the second pair are rounded to their private words; Z remains wide
// until the original cross products consume it. The six-slot peak and
// ordered status gates must be retained.
void NFS_THISCALL PublishUprightNormal_402690(void* self, [[maybe_unused]] float* result) {
    // Preserve the original frame, true incoming scratch words, x87 order,
    // status masks and direct wide CRT/callee boundaries.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x18\n\t"
        "fld DWORD PTR [ecx+0x10]\n\t"
        "push esi\n\t"
        "fsub DWORD PTR [ecx]\n\t"
        "fld DWORD PTR [ecx+0x14]\n\t"
        "fsub DWORD PTR [ecx+0x4]\n\t"
        "fld DWORD PTR [ecx+0x18]\n\t"
        "fsub DWORD PTR [ecx+0x8]\n\t"
        "fld DWORD PTR [ecx]\n\t"
        "fsub DWORD PTR [ecx+0x20]\n\t"
        "fstp DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [ecx+0x4]\n\t"
        "fsub DWORD PTR [ecx+0x24]\n\t"
        "fstp DWORD PTR [esp+0x8]\n\t"
        "fld DWORD PTR [ecx+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x28]\n\t"
        "fld st(0)\n\t"
        "fmul st,st(3)\n\t"
        "fld DWORD PTR [esp+0x8]\n\t"
        "fmul st,st(3)\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [esp+0x10]\n\t"
        "mov eax,DWORD PTR [esp+0x10]\n\t"
        "fld DWORD PTR [esp+0x4]\n\t"
        "fmul st,st(2)\n\t"
        "fxch st(1)\n\t"
        "fmul st,st(4)\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [esp+0x14]\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "fstp st(0)\n\t"
        "fld DWORD PTR [esp+0x8]\n\t"
        "mov DWORD PTR [esp+0x8],ecx\n\t"
        "fmul st,st(2)\n\t"
        "fld DWORD PTR [esp+0x4]\n\t"
        "mov DWORD PTR [esp+0x4],eax\n\t"
        "fmul st,st(2)\n\t"
        "fsubp st(1),st\n\t"
        "fstp DWORD PTR [esp+0x18]\n\t"
        "mov edx,DWORD PTR [esp+0x18]\n\t"
        "mov DWORD PTR [esp+0xc],edx\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fld DWORD PTR [esp+0x4]\n\t"
        "fucompp\n\t"
        "fnstsw ax\n\t"
        "test ah,0x44\n\t"
        "jp L_00402761_%=\n\t"
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fld DWORD PTR [esp+0x8]\n\t"
        "fucompp\n\t"
        "fnstsw ax\n\t"
        "test ah,0x44\n\t"
        "jp L_00402761_%=\n\t"
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fld DWORD PTR [esp+0xc]\n\t"
        "fucompp\n\t"
        "fnstsw ax\n\t"
        "test ah,0x44\n\t"
        "jp L_00402761_%=\n\t"
        "mov esi,DWORD PTR [esp+0x20]\n\t"
        "mov DWORD PTR [esi],0x0\n\t"
        "mov DWORD PTR [esi+0x4],0x3f800000\n\t"
        "mov DWORD PTR [esi+0x8],0x0\n\t"
        "jmp L_00402773_%=\n\t"
        "L_00402761_%=:\n\t"
        "mov esi,DWORD PTR [esp+0x20]\n\t"
        "lea eax,[esp+0x4]\n\t"
        "push esi\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(6055920) "\n\t"  // 0x005C67F0
        "add esp,0x8\n\t"
        "L_00402773_%=:\n\t"
        "fld DWORD PTR [esi+0x4]\n\t"
        "fcomp DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x5\n\t"
        "jp L_00402799_%=\n\t"
        "fld DWORD PTR [esi]\n\t"
        "fchs\n\t"
        "fstp DWORD PTR [esi]\n\t"
        "fld DWORD PTR [esi+0x4]\n\t"
        "fchs\n\t"
        "fstp DWORD PTR [esi+0x4]\n\t"
        "fld DWORD PTR [esi+0x8]\n\t"
        "fchs\n\t"
        "fstp DWORD PTR [esi+0x8]\n\t"
        "L_00402799_%=:\n\t"
        "fld DWORD PTR [esi+0x4]\n\t"
        "fcomp DWORD PTR [" NFS_ASM_AT(rdata_0089097C, +0x0, 0x0089097c) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x1\n\t"
        "jne L_004027b0_%=\n\t"
        "mov DWORD PTR [esi+0x4],0x3f7ff972\n\t"
        "L_004027b0_%=:\n\t"
        "pop esi\n\t"
        "add esp,0x18\n\t"
        "ret 0x4\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00402690, nfs::world::PublishUprightNormal_402690);
NFS_DIAGNOSTIC_CODE(0x00402690, nfs::world::PublishUprightNormal_402690);

#else
#include "game/world/collision/collision_computations.h"
namespace nfs::world {
void PublishUprightNormal_402690(void* self,float* output) {
    PublishUprightNormal(self,output);
}
}
#endif

#include "core/hook.h"
#include "core/original.h"
#include "game/math/vectors/cross.h"
#include "game/math/vectors/normalisethreeorcopy.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"




// The unit normal of a collision face, zWorld2.obj (see TriangleNormal_7676c0
// in math/trianglenormal.cpp for the twelve-byte-stride sibling).

namespace nfs::world {

// 0x00763D40: corners in incoming EAX, destination in preserved ESI.
// The original private 0x24-byte frame and outgoing words must stay live.
// AH44 gates choose the raw upward vector only when all products equal zero;
// AH5 flips a negative Y, then AH1 caps it. FNSTSW AX publishes the final
// status in the low half of EAX while preserving the last reply's high half.
void FaceNormal_763d40() {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x24\n\t"
        "fld DWORD PTR [eax+0x10]\n\t"
        "lea ecx,[esp+0xc]\n\t"
        "fsub DWORD PTR [eax]\n\t"
        "lea edx,[esp+0x18]\n\t"
        "fstp DWORD PTR [esp+0x18]\n\t"
        "fld DWORD PTR [eax+0x14]\n\t"
        "fsub DWORD PTR [eax+0x4]\n\t"
        "fstp DWORD PTR [esp+0x1c]\n\t"
        "fld DWORD PTR [eax+0x18]\n\t"
        "fsub DWORD PTR [eax+0x8]\n\t"
        "fstp DWORD PTR [esp+0x20]\n\t"
        "fld DWORD PTR [eax]\n\t"
        "fsub DWORD PTR [eax+0x20]\n\t"
        "fstp DWORD PTR [esp+0xc]\n\t"
        "fld DWORD PTR [eax+0x4]\n\t"
        "fsub DWORD PTR [eax+0x24]\n\t"
        "fstp DWORD PTR [esp+0x10]\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "fsub DWORD PTR [eax+0x28]\n\t"
        "lea eax,[esp]\n\t"
        "push eax\n\t"
        "push ecx\n\t"
        "push edx\n\t"
        "fstp DWORD PTR [esp+0x20]\n\t"
        "call " NFS_ASM_CODE(6054944) "\n\t"  // 0x5c6420
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fld DWORD PTR [esp+0xc]\n\t"
        "add esp,0xc\n\t"
        "fucompp\n\t"
        "fnstsw ax\n\t"
        "test ah,0x44\n\t"
        "jp L_00763de2_%=\n\t"
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fld DWORD PTR [esp+0x4]\n\t"
        "fucompp\n\t"
        "fnstsw ax\n\t"
        "test ah,0x44\n\t"
        "jp L_00763de2_%=\n\t"
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fld DWORD PTR [esp+0x8]\n\t"
        "fucompp\n\t"
        "fnstsw ax\n\t"
        "test ah,0x44\n\t"
        "jp L_00763de2_%=\n\t"
        "mov DWORD PTR [esi],0x0\n\t"
        "mov DWORD PTR [esi+0x4],0x3f800000\n\t"
        "mov DWORD PTR [esi+0x8],0x0\n\t"
        "jmp L_00763def_%=\n\t"
        "L_00763de2_%=:\n\t"
        "lea eax,[esp]\n\t"
        "push esi\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(6055920) "\n\t"  // 0x5c67f0
        "add esp,0x8\n\t"
        "L_00763def_%=:\n\t"
        "fld DWORD PTR [esi+0x4]\n\t"
        "fcomp DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x5\n\t"
        "jp L_00763e15_%=\n\t"
        "fld DWORD PTR [esi]\n\t"
        "fchs\n\t"
        "fstp DWORD PTR [esi]\n\t"
        "fld DWORD PTR [esi+0x4]\n\t"
        "fchs\n\t"
        "fstp DWORD PTR [esi+0x4]\n\t"
        "fld DWORD PTR [esi+0x8]\n\t"
        "fchs\n\t"
        "fstp DWORD PTR [esi+0x8]\n\t"
        "L_00763e15_%=:\n\t"
        "fld DWORD PTR [esi+0x4]\n\t"
        "fcomp DWORD PTR [" NFS_ASM_AT(rdata_0089097C, +0x0, 0x0089097c) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x1\n\t"
        "jne L_00763e2c_%=\n\t"
        "mov DWORD PTR [esi+0x4],0x3f7ff972\n\t"
        "L_00763e2c_%=:\n\t"
        "add esp,0x24\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : : : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                  "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00763d40, nfs::world::FaceNormal_763d40);
NFS_DIAGNOSTIC_CODE(0x00763d40, nfs::world::FaceNormal_763d40);

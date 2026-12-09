#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

// NearPoint, zWorld2.obj.

namespace nfs::world {
// 0x00763E80, 131 bytes. Nearest point on a line: the parameter is the dot
// product of (point - origin) with the direction, z term first, times the
// scale. The product is kept rounded in a slot (`fst` at 0x00763EAC), but
// the upper clamp compares the WIDE value against 1.0 (mask 0x5 with `jp`
// at 0x00763EBB: not-less and unordered take 1.0); the lower clamp keeps
// the rounded value only when strictly greater than 0.0 (mask 0x41, `je`
// at 0x00763ED0), else 0.0. Each output component is origin + t * dir,
// written as a float. Cdecl, bare `ret`; eax is left on out.
float* NearPoint_763e80([[maybe_unused]] const float* point,
                        [[maybe_unused]] const float* origin,
                        [[maybe_unused]] float scale,
                        [[maybe_unused]] const float* direction,
                        [[maybe_unused]] float* out) {
    // Keep the dot rounding in the true incoming origin word, then retain
    // the original status gates and per-use source reads during publication.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax,DWORD PTR [esp+0x4]\n\t"
        "mov ecx,DWORD PTR [esp+0x8]\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "fsub DWORD PTR [ecx+0x8]\n\t"
        "mov edx,DWORD PTR [esp+0x10]\n\t"
        "fmul DWORD PTR [edx+0x8]\n\t"
        "fld DWORD PTR [eax+0x4]\n\t"
        "fsub DWORD PTR [ecx+0x4]\n\t"
        "fmul DWORD PTR [edx+0x4]\n\t"
        "faddp st(1),st\n\t"
        "fld DWORD PTR [eax]\n\t"
        "fsub DWORD PTR [ecx]\n\t"
        "fmul DWORD PTR [edx]\n\t"
        "faddp st(1),st\n\t"
        "fmul DWORD PTR [esp+0xc]\n\t"
        "fst DWORD PTR [esp+0x8]\n\t"
        "fcomp DWORD PTR " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"  // 0x0089096c
        "fnstsw ax\n\t"
        "test ah,0x5\n\t"
        "jp L_00763efb_%=\n\t"
        "fld DWORD PTR [esp+0x8]\n\t"
        "fld DWORD PTR [esp+0x8]\n\t"
        "fcomp DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "je L_00763eda_%=\n\t"
        "fstp st(0)\n\t"
        "fld DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "L_00763eda_%=:\n\t"
        "mov eax,DWORD PTR [esp+0x14]\n\t"
        "fld st(0)\n\t"
        "fmul DWORD PTR [edx]\n\t"
        "fadd DWORD PTR [ecx]\n\t"
        "fstp DWORD PTR [eax]\n\t"
        "fld st(0)\n\t"
        "fmul DWORD PTR [edx+0x4]\n\t"
        "fadd DWORD PTR [ecx+0x4]\n\t"
        "fstp DWORD PTR [eax+0x4]\n\t"
        "fmul DWORD PTR [edx+0x8]\n\t"
        "fadd DWORD PTR [ecx+0x8]\n\t"
        "fstp DWORD PTR [eax+0x8]\n\t"
        "ret\n\t"
        "L_00763efb_%=:\n\t"
        "fld DWORD PTR " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"  // 0x0089096c
        "jmp L_00763eda_%=\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00763e80, nfs::world::NearPoint_763e80);
NFS_DIAGNOSTIC_CODE(0x00763e80, nfs::world::NearPoint_763e80);

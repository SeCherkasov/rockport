#include "core/original_data/shared/shared_float_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/vectors/cross.h"
#if defined(__x86_64__)
#include "game/math/vectors/vector_arithmetic.h"
#include <bit>
#include <cmath>
#include <cstring>
#endif



// TriangleNormal, zWorld2.obj.

namespace nfs::math {


// 0x007676C0. The unit normal of the triangle whose three corners are the
// first, second and third vec3 of the block, with its vertical component held
// below 0.9999.
//
// The cross product is taken of (v1 - v0) and (v0 - v2), which is the same
// direction as the usual pair with the sign the original wanted. A degenerate
// triangle -- a cross product shorter than 1e-4 -- is not normalised at all:
// x and z are left as the raw cross product and only y is forced, which is odd
// enough to be worth saying out loud, but it is what the code does.
float* TriangleNormal_7676c0([[maybe_unused]] float* out, [[maybe_unused]] const float* points) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float* {
    float first[3], second[3], cross[3];
    for (unsigned i = 0; i < 3; ++i) first[i] = float(Real(points[i + 3]) - points[i]);
    for (unsigned i = 0; i < 3; ++i) second[i] = float(Real(points[i]) - points[i + 6]);
    // 0x005C6420 computes Y and Z before X, then stores X/Y/Z.
    const Real crossY = Real(second[0]) * first[2] - Real(second[2]) * first[0];
    const Real crossZ = Real(first[0]) * second[1] - Real(first[1]) * second[0];
    cross[0] = float(Real(second[2]) * first[1] - Real(second[1]) * first[2]);
    cross[1] = float(crossY);
    cross[2] = float(crossZ);
    const Real length = std::sqrt((Real(cross[0]) * cross[0] + Real(cross[1]) * cross[1]) + Real(cross[2]) * cross[2]);
    if (!(length < Real(std::bit_cast<float>(0x38d1b717u)))) {
        const Real scale = Real(1) / length;
        cross[0] = float(Real(cross[0]) * scale);
        const Real y = Real(cross[1]) * scale;
        cross[1] = float(y);
        cross[2] = float(Real(cross[2]) * scale);
        if (y >= Real(std::bit_cast<float>(0x3f7ff972u)))
            cross[1] = std::bit_cast<float>(0x3f7ff972u);
    } else {
        cross[1] = std::bit_cast<float>(0x3f7ff972u);
    }
    std::memcpy(out, cross, sizeof cross);
    return out;
    });
#else
    // Preserve the original frame, true incoming scratch words, x87 order,
    // status masks and direct wide CRT/callee boundaries.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x24\n\t"
        "mov eax,DWORD PTR [esp+0x2c]\n\t"
        "fld DWORD PTR [eax+0xc]\n\t"
        "lea ecx,[esp+0xc]\n\t"
        "fsub DWORD PTR [eax]\n\t"
        "lea edx,[esp+0x18]\n\t"
        "fstp DWORD PTR [esp+0x18]\n\t"
        "fld DWORD PTR [eax+0x10]\n\t"
        "fsub DWORD PTR [eax+0x4]\n\t"
        "fstp DWORD PTR [esp+0x1c]\n\t"
        "fld DWORD PTR [eax+0x14]\n\t"
        "fsub DWORD PTR [eax+0x8]\n\t"
        "fstp DWORD PTR [esp+0x20]\n\t"
        "fld DWORD PTR [eax]\n\t"
        "fsub DWORD PTR [eax+0x18]\n\t"
        "fstp DWORD PTR [esp+0xc]\n\t"
        "fld DWORD PTR [eax+0x4]\n\t"
        "fsub DWORD PTR [eax+0x1c]\n\t"
        "fstp DWORD PTR [esp+0x10]\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "fsub DWORD PTR [eax+0x20]\n\t"
        "lea eax,[esp]\n\t"
        "push eax\n\t"
        "push ecx\n\t"
        "push edx\n\t"
        "fstp DWORD PTR [esp+0x20]\n\t"
        "call " NFS_ASM_CODE(6054944) "\n\t"  // 0x005C6420
        "lea eax,[esp+0xc]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(6053520) "\n\t"  // 0x005C5E90
        "fcom DWORD PTR [" NFS_ASM_AT(sharedGeometryEpsilon, +0x0, 0x00891218) "]\n\t"
        "add esp,0x10\n\t"
        "fnstsw ax\n\t"
        "test ah,0x5\n\t"
        "jnp L_00767761_%=\n\t"
        "fdivr DWORD PTR [" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "]\n\t"
        "fld DWORD PTR [esp]\n\t"
        "fmul st,st(1)\n\t"
        "fstp DWORD PTR [esp]\n\t"
        "fld DWORD PTR [esp+0x4]\n\t"
        "fmul st,st(1)\n\t"
        "fst DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [esp+0x8]\n\t"
        "fmul st,st(2)\n\t"
        "fstp DWORD PTR [esp+0x8]\n\t"
        "fcomp DWORD PTR [" NFS_ASM_AT(rdata_0089097C, +0x0, 0x0089097c) "]\n\t"
        "fnstsw ax\n\t"
        "fstp st(0)\n\t"
        "test ah,0x1\n\t"
        "jne L_0076776b_%=\n\t"
        "jmp L_00767763_%=\n\t"
        "L_00767761_%=:\n\t"
        "fstp st(0)\n\t"
        "L_00767763_%=:\n\t"
        "mov DWORD PTR [esp+0x4],0x3f7ff972\n\t"
        "L_0076776b_%=:\n\t"
        "mov eax,DWORD PTR [esp+0x28]\n\t"
        "mov edx,DWORD PTR [esp]\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [ecx],edx\n\t"
        "mov edx,DWORD PTR [esp+0x4]\n\t"
        "mov DWORD PTR [ecx+0x4],edx\n\t"
        "mov edx,DWORD PTR [esp+0x8]\n\t"
        "mov DWORD PTR [ecx+0x8],edx\n\t"
        "add esp,0x24\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
#endif
}

}  // namespace nfs::math

NFS_BIND_CODE(0x007676c0, nfs::math::TriangleNormal_7676c0);
NFS_DIAGNOSTIC_CODE(0x007676c0, nfs::math::TriangleNormal_7676c0);

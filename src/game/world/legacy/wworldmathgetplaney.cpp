#if defined(__i386__)
#include "core/hook.h"
#include "core/original.h"
#include "game/world/legacy/planey.h"

// WWorldMath_GetPlaneY, zWorld2.obj.

namespace nfs::sweep04 {

// 0x00767790: wide ST(0), cdecl three raw pointers, inherited control word.
// Preserve the ordered/unordered status test, per-use memory reads and GPR replies.
long double WWorldMath_GetPlaneY([[maybe_unused]] const float* current,
                               [[maybe_unused]] const void* next,
                               [[maybe_unused]] const float* other) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov ecx,DWORD PTR [esp+0x4]\n\t"
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fld DWORD PTR [ecx+0x4]\n\t"
        "fucompp\n\t"
        "fnstsw ax\n\t"
        "test ah,0x44\n\t"
        "mov eax,DWORD PTR [esp+0x8]\n\t"
        "jp L_007677ae_%=\n\t"
        "fld DWORD PTR [eax+0x4]\n\t"
        "ret\n\t"
        "L_007677ae_%=:\n\t"
        "mov edx,DWORD PTR [esp+0xc]\n\t"
        "fld DWORD PTR [edx+0x8]\n\t"
        "fsub DWORD PTR [eax+0x8]\n\t"
        "fmul DWORD PTR [ecx+0x8]\n\t"
        "fld DWORD PTR [edx]\n\t"
        "fsub DWORD PTR [eax]\n\t"
        "fmul DWORD PTR [ecx]\n\t"
        "faddp st(1),st\n\t"
        "fdiv DWORD PTR [ecx+0x4]\n\t"
        "fsubr DWORD PTR [eax+0x4]\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::sweep04

NFS_BIND_CODE(0x00767790, nfs::sweep04::WWorldMath_GetPlaneY);
NFS_DIAGNOSTIC_CODE(0x00767790, nfs::sweep04::WWorldMath_GetPlaneY);

#else
#include "game/world/collision/collision_computations.h"
#include "game/world/legacy/planey.h"
namespace nfs::sweep04 {
nfs::math::Calculation WWorldMath_GetPlaneY(const float* normal,const void* point,const float* query) {
    return nfs::world::PlaneHeight(normal,static_cast<const float*>(point),query);
}
}
#endif

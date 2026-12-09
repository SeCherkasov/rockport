#if defined(__i386__)
#include "core/original_data/shared/shared_float_operands.h"
#include "core/hook.h"
#include "core/original.h"

// WWorldMath_MakeSegSpaceMatrix, zWorld2.obj.

namespace nfs::world {
// 0x00767A80 -- build a 4x4 frame that stands at `at` and whose second row
// points from `from` towards it.
//
// cdecl, `ret 0`, three arguments; the answer is a byte in al and both callers
// (0x00778F80 and 0x00779310) test it as one.
//
// The layout it fills, sixteen floats:
//
//   +0x00  row 0  the side row: at first the seed axis, finally
//                 cross(row 1, row 2)
//   +0x10  row 1  normalize(at - from), w = 0
//   +0x20  row 2  normalize(cross(row 0 seed, row 1)), w = 0
//   +0x30  row 3  at, w = 1
//
// The early answer is the interesting half. The original tests the three
// components of `at - from` one at a time and gives up -- answering 0 and
// writing nothing at all -- only when all three are within 1e-4 of nought. Any
// one component being further out, or being incomparable, is enough to build
// the frame; that is why each test here reads as the negation of "within".
//
// The first difference is computed once, kept, and stored into row 1 on the
// building path. The other two are recomputed there, exactly as the original
// recomputes them.
unsigned char WWorldMath_MakeSegSpaceMatrix([[maybe_unused]] const void*,
                                       [[maybe_unused]] const void*,
                                       [[maybe_unused]] void*) {
    // Keep the wide x87 intermediates and their original status branches.
    // Length scratch and row-three output also overwrite the true incoming
    // argument words; all four nonvolatile saves belong to this raw frame.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov ecx,DWORD PTR [esp+0x8]\n\t"  // 0x00767A80
        "sub esp,0x10\n\t"  // 0x00767A84
        "push ebp\n\t"  // 0x00767A87
        "mov ebp,DWORD PTR [esp+0x18]\n\t"  // 0x00767A88
        "fld DWORD PTR [ebp+0x0]\n\t"  // 0x00767A8C
        "fsub DWORD PTR [ecx]\n\t"  // 0x00767A8F
        "fld st(0)\n\t"  // 0x00767A91
        "fabs\n\t"  // 0x00767A93
        "fcomp DWORD PTR [" NFS_ASM_AT(sharedGeometryEpsilon, +0x0, 0x00891218) "]\n\t"  // 0x00767A95
        "fnstsw ax\n\t"  // 0x00767A9B
        "test ah,0x5\n\t"  // 0x00767A9D
        "jp L_matrix767a80_00767ad5_%=\n\t"  // 0x00767AA0
        "fld DWORD PTR [ebp+0x4]\n\t"  // 0x00767AA2
        "fsub DWORD PTR [ecx+0x4]\n\t"  // 0x00767AA5
        "fabs\n\t"  // 0x00767AA8
        "fcomp DWORD PTR [" NFS_ASM_AT(sharedGeometryEpsilon, +0x0, 0x00891218) "]\n\t"  // 0x00767AAA
        "fnstsw ax\n\t"  // 0x00767AB0
        "test ah,0x5\n\t"  // 0x00767AB2
        "jp L_matrix767a80_00767ad5_%=\n\t"  // 0x00767AB5
        "fld DWORD PTR [ebp+0x8]\n\t"  // 0x00767AB7
        "fsub DWORD PTR [ecx+0x8]\n\t"  // 0x00767ABA
        "fabs\n\t"  // 0x00767ABD
        "fcomp DWORD PTR [" NFS_ASM_AT(sharedGeometryEpsilon, +0x0, 0x00891218) "]\n\t"  // 0x00767ABF
        "fnstsw ax\n\t"  // 0x00767AC5
        "test ah,0x5\n\t"  // 0x00767AC7
        "jp L_matrix767a80_00767ad5_%=\n\t"  // 0x00767ACA
        "fstp st(0)\n\t"  // 0x00767ACC
        "xor al,al\n\t"  // 0x00767ACE
        "pop ebp\n\t"  // 0x00767AD0
        "add esp,0x10\n\t"  // 0x00767AD1
        "ret\n\t"  // 0x00767AD4
        "L_matrix767a80_00767ad5_%=:\n\t"
        "push ebx\n\t"  // 0x00767AD5
        "mov ebx,DWORD PTR [esp+0x24]\n\t"  // 0x00767AD6
        "fstp DWORD PTR [ebx+0x10]\n\t"  // 0x00767ADA
        "push esi\n\t"  // 0x00767ADD
        "fld DWORD PTR [ebp+0x4]\n\t"  // 0x00767ADE
        "lea esi,[ebx+0x10]\n\t"  // 0x00767AE1
        "fsub DWORD PTR [ecx+0x4]\n\t"  // 0x00767AE4
        "push edi\n\t"  // 0x00767AE7
        "lea eax,[ebx+0x30]\n\t"  // 0x00767AE8
        "lea edi,[ebx+0x20]\n\t"  // 0x00767AEB
        "fstp DWORD PTR [esi+0x4]\n\t"  // 0x00767AEE
        "mov DWORD PTR [esp+0x28],eax\n\t"  // 0x00767AF1
        "fld DWORD PTR [ebp+0x8]\n\t"  // 0x00767AF5
        "fsub DWORD PTR [ecx+0x8]\n\t"  // 0x00767AF8
        "mov DWORD PTR [esi+0xc],0x0\n\t"  // 0x00767AFB
        "fstp DWORD PTR [esi+0x8]\n\t"  // 0x00767B02
        "fld DWORD PTR [esi+0x8]\n\t"  // 0x00767B05
        "fld DWORD PTR [esi+0x4]\n\t"  // 0x00767B08
        "fld DWORD PTR [esi]\n\t"  // 0x00767B0B
        "fld st(0)\n\t"  // 0x00767B0D
        "fmul st,st(1)\n\t"  // 0x00767B0F
        "fld st(2)\n\t"  // 0x00767B11
        "fmul st,st(3)\n\t"  // 0x00767B13
        "faddp st(1),st\n\t"  // 0x00767B15
        "fld st(3)\n\t"  // 0x00767B17
        "fmul st,st(4)\n\t"  // 0x00767B19
        "faddp st(1),st\n\t"  // 0x00767B1B
        "fstp DWORD PTR [esp+0x24]\n\t"  // 0x00767B1D
        "mov ecx,DWORD PTR [esp+0x24]\n\t"  // 0x00767B21
        "fstp st(0)\n\t"  // 0x00767B25
        "push ecx\n\t"  // 0x00767B27
        "fstp st(0)\n\t"  // 0x00767B28
        "fstp st(0)\n\t"  // 0x00767B2A
        "call " NFS_ASM_CODE(6053504) "\n\t"  // 0x00767B2C
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"  // 0x00767B31
        "add esp,0x4\n\t"  // 0x00767B37
        "fld st(1)\n\t"  // 0x00767B3A
        "fucompp\n\t"  // 0x00767B3C
        "fnstsw ax\n\t"  // 0x00767B3E
        "test ah,0x44\n\t"  // 0x00767B40
        "jnp L_matrix767a80_00767b4d_%=\n\t"  // 0x00767B43
        "fdivr DWORD PTR [" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "]\n\t"  // 0x00767B45
        "jmp L_matrix767a80_00767b55_%=\n\t"  // 0x00767B4B
        "L_matrix767a80_00767b4d_%=:\n\t"
        "fstp st(0)\n\t"  // 0x00767B4D
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"  // 0x00767B4F
        "L_matrix767a80_00767b55_%=:\n\t"
        "fld st(0)\n\t"  // 0x00767B55
        "fmul DWORD PTR [esi]\n\t"  // 0x00767B57
        "fstp DWORD PTR [esi]\n\t"  // 0x00767B59
        "fld st(0)\n\t"  // 0x00767B5B
        "fmul DWORD PTR [esi+0x4]\n\t"  // 0x00767B5D
        "fst DWORD PTR [esi+0x4]\n\t"  // 0x00767B60
        "fxch st(1)\n\t"  // 0x00767B63
        "fmul DWORD PTR [esi+0x8]\n\t"  // 0x00767B65
        "fstp DWORD PTR [esi+0x8]\n\t"  // 0x00767B68
        "fabs\n\t"  // 0x00767B6B
        "fcomp DWORD PTR [" NFS_ASM_AT(sharedFloat0p707, +0x0, 0x00891058) "]\n\t"  // 0x00767B6D
        "fnstsw ax\n\t"  // 0x00767B73
        "test ah,0x41\n\t"  // 0x00767B75
        "jne L_matrix767a80_00767b87_%=\n\t"  // 0x00767B78
        "xor eax,eax\n\t"  // 0x00767B7A
        "mov DWORD PTR [ebx],0x3f800000\n\t"  // 0x00767B7C
        "mov DWORD PTR [ebx+0x4],eax\n\t"  // 0x00767B82
        "jmp L_matrix767a80_00767b92_%=\n\t"  // 0x00767B85
        "L_matrix767a80_00767b87_%=:\n\t"
        "xor eax,eax\n\t"  // 0x00767B87
        "mov DWORD PTR [ebx],eax\n\t"  // 0x00767B89
        "mov DWORD PTR [ebx+0x4],0x3f800000\n\t"  // 0x00767B8B
        "L_matrix767a80_00767b92_%=:\n\t"
        "push edi\n\t"  // 0x00767B92
        "push esi\n\t"  // 0x00767B93
        "push ebx\n\t"  // 0x00767B94
        "mov DWORD PTR [ebx+0x8],eax\n\t"  // 0x00767B95
        "mov DWORD PTR [ebx+0xc],eax\n\t"  // 0x00767B98
        "call " NFS_ASM_CODE(4476352) "\n\t"  // 0x00767B9B
        "fld DWORD PTR [edi+0x8]\n\t"  // 0x00767BA0
        "fld DWORD PTR [edi+0x4]\n\t"  // 0x00767BA3
        "add esp,0xc\n\t"  // 0x00767BA6
        "fld DWORD PTR [edi]\n\t"  // 0x00767BA9
        "mov DWORD PTR [edi+0xc],0x0\n\t"  // 0x00767BAB
        "fld st(0)\n\t"  // 0x00767BB2
        "fmul st,st(1)\n\t"  // 0x00767BB4
        "fld st(2)\n\t"  // 0x00767BB6
        "fmul st,st(3)\n\t"  // 0x00767BB8
        "faddp st(1),st\n\t"  // 0x00767BBA
        "fld st(3)\n\t"  // 0x00767BBC
        "fmul st,st(4)\n\t"  // 0x00767BBE
        "faddp st(1),st\n\t"  // 0x00767BC0
        "fstp DWORD PTR [esp+0x24]\n\t"  // 0x00767BC2
        "fstp st(0)\n\t"  // 0x00767BC6
        "fstp st(0)\n\t"  // 0x00767BC8
        "fstp st(0)\n\t"  // 0x00767BCA
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"  // 0x00767BCC
        "fld DWORD PTR [esp+0x24]\n\t"  // 0x00767BD2
        "fucompp\n\t"  // 0x00767BD6
        "fnstsw ax\n\t"  // 0x00767BD8
        "test ah,0x44\n\t"  // 0x00767BDA
        "jnp L_matrix767a80_00767c07_%=\n\t"  // 0x00767BDD
        "mov edx,DWORD PTR [esp+0x24]\n\t"  // 0x00767BDF
        "push edx\n\t"  // 0x00767BE3
        "call " NFS_ASM_CODE(6053504) "\n\t"  // 0x00767BE4
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"  // 0x00767BE9
        "fld st(1)\n\t"  // 0x00767BEF
        "add esp,0x4\n\t"  // 0x00767BF1
        "fucompp\n\t"  // 0x00767BF4
        "fnstsw ax\n\t"  // 0x00767BF6
        "test ah,0x44\n\t"  // 0x00767BF8
        "jnp L_matrix767a80_00767c05_%=\n\t"  // 0x00767BFB
        "fdivr DWORD PTR [" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "]\n\t"  // 0x00767BFD
        "jmp L_matrix767a80_00767c0d_%=\n\t"  // 0x00767C03
        "L_matrix767a80_00767c05_%=:\n\t"
        "fstp st(0)\n\t"  // 0x00767C05
        "L_matrix767a80_00767c07_%=:\n\t"
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"  // 0x00767C07
        "L_matrix767a80_00767c0d_%=:\n\t"
        "fld st(0)\n\t"  // 0x00767C0D
        "push ebx\n\t"  // 0x00767C0F
        "fmul DWORD PTR [edi]\n\t"  // 0x00767C10
        "push edi\n\t"  // 0x00767C12
        "push esi\n\t"  // 0x00767C13
        "fstp DWORD PTR [edi]\n\t"  // 0x00767C14
        "fld st(0)\n\t"  // 0x00767C16
        "fmul DWORD PTR [edi+0x4]\n\t"  // 0x00767C18
        "fstp DWORD PTR [edi+0x4]\n\t"  // 0x00767C1B
        "fmul DWORD PTR [edi+0x8]\n\t"  // 0x00767C1E
        "fstp DWORD PTR [edi+0x8]\n\t"  // 0x00767C21
        "call " NFS_ASM_CODE(4476352) "\n\t"  // 0x00767C24
        "mov eax,DWORD PTR [ebp+0x0]\n\t"  // 0x00767C29
        "mov ecx,DWORD PTR [ebp+0x4]\n\t"  // 0x00767C2C
        "mov edx,DWORD PTR [ebp+0x8]\n\t"  // 0x00767C2F
        "add esp,0xc\n\t"  // 0x00767C32
        "mov DWORD PTR [esp+0x14],ecx\n\t"  // 0x00767C35
        "mov ecx,eax\n\t"  // 0x00767C39
        "mov DWORD PTR [esp+0x10],eax\n\t"  // 0x00767C3B
        "mov eax,DWORD PTR [esp+0x28]\n\t"  // 0x00767C3F
        "mov DWORD PTR [esp+0x18],edx\n\t"  // 0x00767C43
        "mov edx,DWORD PTR [esp+0x14]\n\t"  // 0x00767C47
        "mov DWORD PTR [eax],ecx\n\t"  // 0x00767C4B
        "mov ecx,DWORD PTR [esp+0x18]\n\t"  // 0x00767C4D
        "pop edi\n\t"  // 0x00767C51
        "mov DWORD PTR [eax+0x4],edx\n\t"  // 0x00767C52
        "pop esi\n\t"  // 0x00767C55
        "mov DWORD PTR [esp+0x14],0x3f800000\n\t"  // 0x00767C56
        "mov edx,DWORD PTR [esp+0x14]\n\t"  // 0x00767C5E
        "mov DWORD PTR [eax+0x8],ecx\n\t"  // 0x00767C62
        "pop ebx\n\t"  // 0x00767C65
        "mov DWORD PTR [eax+0xc],edx\n\t"  // 0x00767C66
        "mov al,0x1\n\t"  // 0x00767C69
        "pop ebp\n\t"  // 0x00767C6B
        "add esp,0x10\n\t"  // 0x00767C6C
        "ret\n\t"  // 0x00767C6F
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00767a80, nfs::world::WWorldMath_MakeSegSpaceMatrix);
NFS_DIAGNOSTIC_CODE(0x00767a80, nfs::world::WWorldMath_MakeSegSpaceMatrix);

#else
#include "game/world/collision/collision_computations.h"
namespace nfs::world {
unsigned char WWorldMath_MakeSegSpaceMatrix(const void* at,const void* from,void* matrix) {return MakeSegmentSpace(at,from,matrix);}
}
#endif

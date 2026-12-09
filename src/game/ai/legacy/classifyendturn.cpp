#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/field.h"
#include "game/ai/navigation/wroadsegment.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// ClassifyEndTurn, zWorld2.obj.

namespace nfs::ai {
namespace {
inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The x87 keeps everything at stack width until a store rounds it.
inline long double Wide(float value) { return value; }

}  // namespace


// 0x00765B20. The heading of one end of a piece of road against the heading of
// its other end, answered as -1, 0 or 1.
//
// 0x00764AD0 hands back a pair of floats for the end it is asked about -- two
// signed bytes out of the object, scaled -- so the body holds two planar
// vectors: `here` for the end named by the argument and `there` for the other,
// which is the same argument with its low bit flipped. For end nought both
// vectors are negated, because the bytes for that end are stored pointing the
// other way.
//
// What is then computed is the dot of the two and their cross. The dot decides
// which of two questions is asked of the cross, and the flag byte, when the
// caller wants one, marks a dot below -0.2 -- that is, the two ends nearly
// facing each other. Thresholds and the negation all come out of .rdata by
// address, not as literals, so `make consts` still sees them.
__attribute__((naked)) int ClassifyEndTurn_765b20(void* self, int end, unsigned char* opposed) {
    asm volatile(
        ".intel_syntax noprefix\n"
        "    sub esp,0x10\n"
        "    push esi\n"
        "    mov esi,DWORD PTR [esp+0x1c]\n"
        "    push edi\n"
        "    mov edi,DWORD PTR [esp+0x1c]\n"
        "    lea eax,[esp+0x10]\n"
        "    push eax\n"
        "    push esi\n"
        "    mov ecx,edi\n"
        "    call %P[forward]\n"
        "    lea ecx,[esp+0x8]\n"
        "    push ecx\n"
        "    mov edx,esi\n"
        "    xor edx,0x1\n"
        "    push edx\n"
        "    mov ecx,edi\n"
        "    call %P[forward]\n"
        "    pop edi\n"
        "    test esi,esi\n"
        "    pop esi\n"
        "    jne .Lclassify_765b86\n"
        "    fld DWORD PTR [esp]\n"
        "    fmul DWORD PTR " NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "\n"
        "    fstp DWORD PTR [esp]\n"
        "    fld DWORD PTR [esp+0x4]\n"
        "    fmul DWORD PTR " NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "\n"
        "    fstp DWORD PTR [esp+0x4]\n"
        "    fld DWORD PTR [esp+0x8]\n"
        "    fmul DWORD PTR " NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "\n"
        "    fstp DWORD PTR [esp+0x8]\n"
        "    fld DWORD PTR [esp+0xc]\n"
        "    fmul DWORD PTR " NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "\n"
        "    jmp .Lclassify_765b8a\n"
        ".Lclassify_765b86:\n"
        "    fld DWORD PTR [esp+0xc]\n"
        ".Lclassify_765b8a:\n"
        "    mov ecx,DWORD PTR [esp+0x1c]\n"
        "    test ecx,ecx\n"
        "    je .Lclassify_765b95\n"
        "    mov BYTE PTR [ecx],0x0\n"
        ".Lclassify_765b95:\n"
        "    fld DWORD PTR [esp+0x8]\n"
        "    fmul DWORD PTR [esp]\n"
        "    fld st(1)\n"
        "    fmul DWORD PTR [esp+0x4]\n"
        "    faddp st(1),st(0)\n"
        "    fstp DWORD PTR [esp+0x18]\n"
        "    fmul DWORD PTR [esp]\n"
        "    fld DWORD PTR [esp+0x8]\n"
        "    fmul DWORD PTR [esp+0x4]\n"
        "    fsubp st(1),st(0)\n"
        "    fld DWORD PTR [esp+0x18]\n"
        "    fcomp DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n"
        "    fnstsw ax\n"
        "    test ah,0x5\n"
        "    jp .Lclassify_765bf9\n"
        "    test ecx,ecx\n"
        "    je .Lclassify_765bde\n"
        "    fld DWORD PTR [esp+0x18]\n"
        "    fcomp DWORD PTR " NFS_ASM_AT(earlySharedFloatNegative0p2, +0x0, 0x00890dcc) "\n"
        "    fnstsw ax\n"
        "    test ah,0x5\n"
        "    jp .Lclassify_765bde\n"
        "    mov BYTE PTR [ecx],0x1\n"
        ".Lclassify_765bde:\n"
        "    fcomp DWORD PTR " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n"
        "    fnstsw ax\n"
        "    test ah,0x41\n"
        "    mov eax,0xffffffff\n"
        "    je .Lclassify_765c20\n"
        ".Lclassify_765bf0:\n"
        "    mov eax,0x1\n"
        "    add esp,0x10\n"
        "    ret\n"
        ".Lclassify_765bf9:\n"
        "    fcom DWORD PTR " NFS_ASM_AT(sharedGeneralHalf, +0x0, 0x008933d4) "\n"
        "    fnstsw ax\n"
        "    test ah,0x41\n"
        "    jne .Lclassify_765c11\n"
        "    fstp st(0)\n"
        "    mov eax,0xffffffff\n"
        "    add esp,0x10\n"
        "    ret\n"
        ".Lclassify_765c11:\n"
        "    fcomp DWORD PTR " NFS_ASM_AT(sharedFloatNegativeHalf, +0x0, 0x00891068) "\n"
        "    fnstsw ax\n"
        "    test ah,0x5\n"
        "    jnp .Lclassify_765bf0\n"
        "    xor eax,eax\n"
        ".Lclassify_765c20:\n"
        "    add esp,0x10\n"
        "    ret\n"
        ".att_syntax prefix\n" :: [forward] "i"(&WRoadSegment::ForwardVector) : "memory");
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00765b20, nfs::ai::ClassifyEndTurn_765b20);
NFS_DIAGNOSTIC_CODE(0x00765b20, nfs::ai::ClassifyEndTurn_765b20);

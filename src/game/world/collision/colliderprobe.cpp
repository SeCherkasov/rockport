#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"





// The probe point and radius WCollider::Refresh (0x00789EC0) asks for at
// 0x00789F8D, next to world/wcollider.cpp. Its only caller passes four
// vectors of the collider in registers: the position (+0x00) in esi, the
// probe (+0x20) in edi, the last position (+0x30) in eax and the previous
// one (+0x10) in ebx.

namespace nfs::world {
// Preserve the original register-entry frame, true E+4 step publication,
// x87 load/store/status order and peak depth under the caller's control word.
// The four register pointers plus three stack words are the physical ABI;
// the seven unused C++ parameters retain this existing diagnostic symbol.
NFS_TAKES_ESI_EDI_EAX_EBX_CDECL
__attribute__((naked)) void Probe_76c500(
    [[maybe_unused]] const float* position, [[maybe_unused]] float* probe,
    [[maybe_unused]] const float* last, [[maybe_unused]] const float* previous,
    [[maybe_unused]] unsigned char moving, [[maybe_unused]] float radius,
    [[maybe_unused]] float* out) {
    asm volatile(
        ".byte 0x8a,0x4c,0x24,0x04\n\t" // 0x0076C500: mov cl, byte ptr [esp + 4]
        ".byte 0x83,0xec,0x0c\n\t" // 0x0076C504: sub esp, 0xc
        ".byte 0x84,0xc9\n\t" // 0x0076C507: test cl, cl
        ".byte 0x55\n\t" // 0x0076C509: push ebp
        ".byte 0x8b,0x6c,0x24,0x1c\n\t" // 0x0076C50A: mov ebp, dword ptr [esp + 0x1c]
        ".byte 0x74,0x43\n\t" // 0x0076C50E: je 0x76c553
        ".byte 0xd9,0x06\n\t" // 0x0076C510: fld dword ptr [esi]
        ".byte 0x51\n\t" // 0x0076C512: push ecx
        ".byte 0xd8,0x20\n\t" // 0x0076C513: fsub dword ptr [eax]
        ".byte 0xd9,0x46,0x04\n\t" // 0x0076C515: fld dword ptr [esi + 4]
        ".byte 0xd8,0x60,0x04\n\t" // 0x0076C518: fsub dword ptr [eax + 4]
        ".byte 0xd9,0x46,0x08\n\t" // 0x0076C51B: fld dword ptr [esi + 8]
        ".byte 0xd8,0x60,0x08\n\t" // 0x0076C51E: fsub dword ptr [eax + 8]
        ".byte 0xd9,0xc2\n\t" // 0x0076C521: fld st(2)
        ".byte 0xd8,0xcb\n\t" // 0x0076C523: fmul st(3)
        ".byte 0xd9,0xc1\n\t" // 0x0076C525: fld st(1)
        ".byte 0xd8,0xca\n\t" // 0x0076C527: fmul st(2)
        ".byte 0xde,0xc1\n\t" // 0x0076C529: faddp st(1)
        ".byte 0xd9,0xc2\n\t" // 0x0076C52B: fld st(2)
        ".byte 0xd8,0xcb\n\t" // 0x0076C52D: fmul st(3)
        ".byte 0xde,0xc1\n\t" // 0x0076C52F: faddp st(1)
        ".byte 0xd9,0x1c,0x24\n\t" // 0x0076C531: fstp dword ptr [esp]
        ".byte 0xdd,0xd8\n\t" // 0x0076C534: fstp st(0)
        ".byte 0xdd,0xd8\n\t" // 0x0076C536: fstp st(0)
        ".byte 0xdd,0xd8\n\t" // 0x0076C538: fstp st(0)
        ".byte 0xe8\n\t" // 0x0076C53A: call 0x5c5e80
        ".long " NFS_ASM_CODE(6053504) " - . - 4\n\t"
        ".byte 0xd9,0x54,0x24,0x18\n\t" // 0x0076C53F: fst dword ptr [esp + 0x18]
        ".byte 0x83,0xc4,0x04\n\t" // 0x0076C543: add esp, 4
        ".byte 0xd8,0x1d\n\t" // 0x0076C546: fcomp dword ptr [0x890da4]
        ".long " NFS_ASM_AT(earlySharedFloatFive, +0x0, 0x00890da4) "\n\t"
        ".byte 0xdf,0xe0\n\t" // 0x0076C54C: fnstsw ax
        ".byte 0xf6,0xc4,0x41\n\t" // 0x0076C54E: test ah, 0x41
        ".byte 0x75,0x22\n\t" // 0x0076C551: jne 0x76c575
        ".byte 0x8b,0x06\n\t" // 0x0076C553: mov eax, dword ptr [esi]
        ".byte 0xd9,0x44,0x24,0x18\n\t" // 0x0076C555: fld dword ptr [esp + 0x18]
        ".byte 0xd8,0x0d\n\t" // 0x0076C559: fmul dword ptr [0x8910c4]
        ".long " NFS_ASM_AT(sharedFloat1p1, +0x0, 0x008910c4) "\n\t"
        ".byte 0x89,0x07\n\t" // 0x0076C55F: mov dword ptr [edi], eax
        ".byte 0x8b,0x4e,0x04\n\t" // 0x0076C561: mov ecx, dword ptr [esi + 4]
        ".byte 0x89,0x4f,0x04\n\t" // 0x0076C564: mov dword ptr [edi + 4], ecx
        ".byte 0x8b,0x56,0x08\n\t" // 0x0076C567: mov edx, dword ptr [esi + 8]
        ".byte 0x89,0x57,0x08\n\t" // 0x0076C56A: mov dword ptr [edi + 8], edx
        ".byte 0xd9,0x5d,0x00\n\t" // 0x0076C56D: fstp dword ptr [ebp]
        ".byte 0x5d\n\t" // 0x0076C570: pop ebp
        ".byte 0x83,0xc4,0x0c\n\t" // 0x0076C571: add esp, 0xc
        ".byte 0xc3\n\t" // 0x0076C574: ret
        ".byte 0xd9,0x06\n\t" // 0x0076C575: fld dword ptr [esi]
        ".byte 0x8d,0x44,0x24,0x04\n\t" // 0x0076C577: lea eax, [esp + 4]
        ".byte 0xd8,0x23\n\t" // 0x0076C57B: fsub dword ptr [ebx]
        ".byte 0x50\n\t" // 0x0076C57D: push eax
        ".byte 0x8b,0xc8\n\t" // 0x0076C57E: mov ecx, eax
        ".byte 0x51\n\t" // 0x0076C580: push ecx
        ".byte 0xd9,0x5c,0x24,0x0c\n\t" // 0x0076C581: fstp dword ptr [esp + 0xc]
        ".byte 0xd9,0x46,0x04\n\t" // 0x0076C585: fld dword ptr [esi + 4]
        ".byte 0xd8,0x63,0x04\n\t" // 0x0076C588: fsub dword ptr [ebx + 4]
        ".byte 0xd9,0x5c,0x24,0x10\n\t" // 0x0076C58B: fstp dword ptr [esp + 0x10]
        ".byte 0xd9,0x46,0x08\n\t" // 0x0076C58F: fld dword ptr [esi + 8]
        ".byte 0xd8,0x63,0x08\n\t" // 0x0076C592: fsub dword ptr [ebx + 8]
        ".byte 0xd9,0x5c,0x24,0x14\n\t" // 0x0076C595: fstp dword ptr [esp + 0x14]
        ".byte 0xe8\n\t" // 0x0076C599: call 0x40fe20
        ".long " NFS_ASM_CODE(4259360) " - . - 4\n\t"
        ".byte 0xd9,0x44,0x24,0x1c\n\t" // 0x0076C59E: fld dword ptr [esp + 0x1c]
        ".byte 0x83,0xc4,0x04\n\t" // 0x0076C5A2: add esp, 4
        ".byte 0xd8,0x0d\n\t" // 0x0076C5A5: fmul dword ptr [0x890d34]
        ".long " NFS_ASM_AT(earlySharedFloat2p5, +0x0, 0x00890d34) "\n\t"
        ".byte 0xd9,0x44,0x24,0x08\n\t" // 0x0076C5AB: fld dword ptr [esp + 8]
        ".byte 0xd8,0xc9\n\t" // 0x0076C5AF: fmul st(1)
        ".byte 0xd9,0x44,0x24,0x0c\n\t" // 0x0076C5B1: fld dword ptr [esp + 0xc]
        ".byte 0xd8,0xca\n\t" // 0x0076C5B5: fmul st(2)
        ".byte 0xd9,0x44,0x24,0x10\n\t" // 0x0076C5B7: fld dword ptr [esp + 0x10]
        ".byte 0xd8,0xcb\n\t" // 0x0076C5BB: fmul st(3)
        ".byte 0xd9,0xc2\n\t" // 0x0076C5BD: fld st(2)
        ".byte 0xd8,0x06\n\t" // 0x0076C5BF: fadd dword ptr [esi]
        ".byte 0xd9,0x1f\n\t" // 0x0076C5C1: fstp dword ptr [edi]
        ".byte 0xd9,0xc1\n\t" // 0x0076C5C3: fld st(1)
        ".byte 0xd8,0x46,0x04\n\t" // 0x0076C5C5: fadd dword ptr [esi + 4]
        ".byte 0xd9,0x5f,0x04\n\t" // 0x0076C5C8: fstp dword ptr [edi + 4]
        ".byte 0xd9,0xc0\n\t" // 0x0076C5CB: fld st(0)
        ".byte 0xd8,0x46,0x08\n\t" // 0x0076C5CD: fadd dword ptr [esi + 8]
        ".byte 0xd9,0x5f,0x08\n\t" // 0x0076C5D0: fstp dword ptr [edi + 8]
        ".byte 0xd9,0xc0\n\t" // 0x0076C5D3: fld st(0)
        ".byte 0xd8,0xc9\n\t" // 0x0076C5D5: fmul st(1)
        ".byte 0xd9,0xc2\n\t" // 0x0076C5D7: fld st(2)
        ".byte 0xd8,0xcb\n\t" // 0x0076C5D9: fmul st(3)
        ".byte 0xde,0xc1\n\t" // 0x0076C5DB: faddp st(1)
        ".byte 0xd9,0xc3\n\t" // 0x0076C5DD: fld st(3)
        ".byte 0xd8,0xcc\n\t" // 0x0076C5DF: fmul st(4)
        ".byte 0xde,0xc1\n\t" // 0x0076C5E1: faddp st(1)
        ".byte 0xd9,0x1c,0x24\n\t" // 0x0076C5E3: fstp dword ptr [esp]
        ".byte 0xdd,0xd8\n\t" // 0x0076C5E6: fstp st(0)
        ".byte 0xdd,0xd8\n\t" // 0x0076C5E8: fstp st(0)
        ".byte 0xdd,0xd8\n\t" // 0x0076C5EA: fstp st(0)
        ".byte 0xdd,0xd8\n\t" // 0x0076C5EC: fstp st(0)
        ".byte 0xe8\n\t" // 0x0076C5EE: call 0x5c5e80
        ".long " NFS_ASM_CODE(6053504) " - . - 4\n\t"
        ".byte 0xd8,0x44,0x24,0x1c\n\t" // 0x0076C5F3: fadd dword ptr [esp + 0x1c]
        ".byte 0x83,0xc4,0x04\n\t" // 0x0076C5F7: add esp, 4
        ".byte 0xd8,0x05\n\t" // 0x0076C5FA: fadd dword ptr [0x890cd4]
        ".long " NFS_ASM_AT(earlySharedFloat0p1, +0x0, 0x00890cd4) "\n\t"
        ".byte 0xd8,0x15\n\t" // 0x0076C600: fcom dword ptr [0x890dc0]
        ".long " NFS_ASM_AT(earlySharedFloatTwentyFive, +0x0, 0x00890dc0) "\n\t"
        ".byte 0xd9,0x55,0x00\n\t" // 0x0076C606: fst dword ptr [ebp]
        ".byte 0xdf,0xe0\n\t" // 0x0076C609: fnstsw ax
        ".byte 0xf6,0xc4,0x41\n\t" // 0x0076C60B: test ah, 0x41
        ".byte 0x75,0x08\n\t" // 0x0076C60E: jne 0x76c618
        ".byte 0xdd,0xd8\n\t" // 0x0076C610: fstp st(0)
        ".byte 0xd9,0x05\n\t" // 0x0076C612: fld dword ptr [0x890dc0]
        ".long " NFS_ASM_AT(earlySharedFloatTwentyFive, +0x0, 0x00890dc0) "\n\t"
        ".byte 0xd9,0x5d,0x00\n\t" // 0x0076C618: fstp dword ptr [ebp]
        ".byte 0x5d\n\t" // 0x0076C61B: pop ebp
        ".byte 0x83,0xc4,0x0c\n\t" // 0x0076C61C: add esp, 0xc
        ".byte 0xc3\n\t" // 0x0076C61F: ret
        : : : "eax", "ecx", "edx", "cc", "memory",
                "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0076c500, nfs::world::Probe_76c500);
NFS_DIAGNOSTIC_CODE(0x0076c500, nfs::world::Probe_76c500);

#else
#include "game/world/collision/collision_computations.h"
namespace nfs::world {
void Probe_76c500(const float* position,float* probe,const float* last,const float* previous,unsigned char moving,float radius,float* out) {
    SweepColliderBounds(position,probe,last,previous,moving!=0,radius,out);
}
}
#endif

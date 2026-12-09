#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/object_index_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Existing EBX boundary, 0x00410F90: one raw radius word at incoming ESP+4.
// The ordered x87 body keeps the original comparison, scratch-word alias,
// and partial-AL replies. The virtual targets remain address-specific OPEN.
namespace nfs::ai {

NFS_TAKES_EBX_CDECL bool DoesSpotOverlapCar_410f90(
    [[maybe_unused]] const float* spot, [[maybe_unused]] float radius) {
    asm volatile(
        ".byte 0x51\n\t"  // 0x00410f90: push ecx
        ".byte 0xa1\n\t"  // 0x00410f91: mov eax, dword ptr [0x92cd24]
        ".long " NFS_ASM_AT(nfs_sim_object_indices, +0x0, 0x0092cd18) " +12\n\t"
        ".byte 0x56\n\t"  // 0x00410f96: push esi
        ".byte 0x57\n\t"  // 0x00410f97: push edi
        ".byte 0x8b,0x3d\n\t"  // 0x00410f98: mov edi, dword ptr [0x92cd1c]
        ".long " NFS_ASM_AT(nfs_sim_object_indices, +0x0, 0x0092cd18) " +4\n\t"
        ".byte 0x8d,0x0c,0x87\n\t"  // 0x00410f9e: lea ecx, [edi + eax*4]
        ".byte 0x3b,0xf9\n\t"  // 0x00410fa1: cmp edi, ecx
        ".byte 0x0f,0x84,0xa7,0x00,0x00,0x00\n\t"  // 0x00410fa3: je 0x411050
        ".byte 0x8d,0xa4,0x24,0x00,0x00,0x00,0x00\n\t"  // 0x00410fa9: lea esp, [esp]
        ".byte 0x8b,0x37\n\t"  // 0x00410fb0: mov esi, dword ptr [edi]
        ".byte 0x8b,0x16\n\t"  // 0x00410fb2: mov edx, dword ptr [esi]
        ".byte 0x8b,0xce\n\t"  // 0x00410fb4: mov ecx, esi
        ".byte 0xff,0x52,0x38\n\t"  // 0x00410fb6: call dword ptr [edx + 0x38]
        ".byte 0x83,0xf8,0x01\n\t"  // 0x00410fb9: cmp eax, 1
        ".byte 0x75,0x79\n\t"  // 0x00410fbc: jne 0x411037
        ".byte 0x8b,0x06\n\t"  // 0x00410fbe: mov eax, dword ptr [esi]
        ".byte 0x8b,0xce\n\t"  // 0x00410fc0: mov ecx, esi
        ".byte 0xff,0x50,0x04\n\t"  // 0x00410fc2: call dword ptr [eax + 4]
        ".byte 0x8b,0xf0\n\t"  // 0x00410fc5: mov esi, eax
        ".byte 0x85,0xf6\n\t"  // 0x00410fc7: test esi, esi
        ".byte 0x74,0x6c\n\t"  // 0x00410fc9: je 0x411037
        ".byte 0x8b,0x16\n\t"  // 0x00410fcb: mov edx, dword ptr [esi]
        ".byte 0x8b,0xce\n\t"  // 0x00410fcd: mov ecx, esi
        ".byte 0xff,0x52,0x54\n\t"  // 0x00410fcf: call dword ptr [edx + 0x54]
        ".byte 0x85,0xc0\n\t"  // 0x00410fd2: test eax, eax
        ".byte 0x74,0x61\n\t"  // 0x00410fd4: je 0x411037
        ".byte 0x8b,0x06\n\t"  // 0x00410fd6: mov eax, dword ptr [esi]
        ".byte 0x8b,0xce\n\t"  // 0x00410fd8: mov ecx, esi
        ".byte 0xff,0x50,0x54\n\t"  // 0x00410fda: call dword ptr [eax + 0x54]
        ".byte 0x8b,0x10\n\t"  // 0x00410fdd: mov edx, dword ptr [eax]
        ".byte 0x8b,0xc8\n\t"  // 0x00410fdf: mov ecx, eax
        ".byte 0xff,0x52,0x14\n\t"  // 0x00410fe1: call dword ptr [edx + 0x14]
        ".byte 0xd8,0x44,0x24,0x10\n\t"  // 0x00410fe4: fadd dword ptr [esp + 0x10]
        ".byte 0x8b,0x06\n\t"  // 0x00410fe8: mov eax, dword ptr [esi]
        ".byte 0x8b,0xce\n\t"  // 0x00410fea: mov ecx, esi
        ".byte 0xd8,0x05\n\t"  // 0x00410fec: fadd dword ptr [0x890d3c]
        ".long " NFS_ASM_AT(earlySharedFloatTwo, +0x0, 0x00890d3c) "\n\t"
        ".byte 0xd9,0x5c,0x24,0x08\n\t"  // 0x00410ff2: fstp dword ptr [esp + 8]
        ".byte 0xff,0x50,0x54\n\t"  // 0x00410ff6: call dword ptr [eax + 0x54]
        ".byte 0x8b,0x10\n\t"  // 0x00410ff9: mov edx, dword ptr [eax]
        ".byte 0x8b,0xc8\n\t"  // 0x00410ffb: mov ecx, eax
        ".byte 0xff,0x52,0x20\n\t"  // 0x00410ffd: call dword ptr [edx + 0x20]
        ".byte 0xd9,0x43,0x08\n\t"  // 0x00411000: fld dword ptr [ebx + 8]
        ".byte 0xd8,0x60,0x08\n\t"  // 0x00411003: fsub dword ptr [eax + 8]
        ".byte 0xd9,0x43,0x04\n\t"  // 0x00411006: fld dword ptr [ebx + 4]
        ".byte 0xd8,0x60,0x04\n\t"  // 0x00411009: fsub dword ptr [eax + 4]
        ".byte 0xd9,0x03\n\t"  // 0x0041100c: fld dword ptr [ebx]
        ".byte 0xd8,0x20\n\t"  // 0x0041100e: fsub dword ptr [eax]
        ".byte 0xd9,0xc0\n\t"  // 0x00411010: fld st(0)
        ".byte 0xd8,0xc9\n\t"  // 0x00411012: fmul st(1)
        ".byte 0xd9,0xc2\n\t"  // 0x00411014: fld st(2)
        ".byte 0xd8,0xcb\n\t"  // 0x00411016: fmul st(3)
        ".byte 0xde,0xc1\n\t"  // 0x00411018: faddp st(1)
        ".byte 0xd9,0xc3\n\t"  // 0x0041101a: fld st(3)
        ".byte 0xd8,0xcc\n\t"  // 0x0041101c: fmul st(4)
        ".byte 0xde,0xc1\n\t"  // 0x0041101e: faddp st(1)
        ".byte 0xd9,0x44,0x24,0x08\n\t"  // 0x00411020: fld dword ptr [esp + 8]
        ".byte 0xd8,0x4c,0x24,0x08\n\t"  // 0x00411024: fmul dword ptr [esp + 8]
        ".byte 0xde,0xd9\n\t"  // 0x00411028: fcompp
        ".byte 0xdd,0xd8\n\t"  // 0x0041102a: fstp st(0)
        ".byte 0xdf,0xe0\n\t"  // 0x0041102c: fnstsw ax
        ".byte 0xdd,0xd8\n\t"  // 0x0041102e: fstp st(0)
        ".byte 0xf6,0xc4,0x41\n\t"  // 0x00411030: test ah, 0x41
        ".byte 0xdd,0xd8\n\t"  // 0x00411033: fstp st(0)
        ".byte 0x74,0x1f\n\t"  // 0x00411035: je 0x411056
        ".byte 0xa1\n\t"  // 0x00411037: mov eax, dword ptr [0x92cd1c]
        ".long " NFS_ASM_AT(nfs_sim_object_indices, +0x0, 0x0092cd18) " +4\n\t"
        ".byte 0x8b,0x0d\n\t"  // 0x0041103c: mov ecx, dword ptr [0x92cd24]
        ".long " NFS_ASM_AT(nfs_sim_object_indices, +0x0, 0x0092cd18) " +12\n\t"
        ".byte 0x83,0xc7,0x04\n\t"  // 0x00411042: add edi, 4
        ".byte 0x8d,0x14,0x88\n\t"  // 0x00411045: lea edx, [eax + ecx*4]
        ".byte 0x3b,0xfa\n\t"  // 0x00411048: cmp edi, edx
        ".byte 0x0f,0x85,0x60,0xff,0xff,0xff\n\t"  // 0x0041104a: jne 0x410fb0
        ".byte 0x5f\n\t"  // 0x00411050: pop edi
        ".byte 0x32,0xc0\n\t"  // 0x00411051: xor al, al
        ".byte 0x5e\n\t"  // 0x00411053: pop esi
        ".byte 0x59\n\t"  // 0x00411054: pop ecx
        ".byte 0xc3\n\t"  // 0x00411055: ret
        ".byte 0x5f\n\t"  // 0x00411056: pop edi
        ".byte 0xb0,0x01\n\t"  // 0x00411057: mov al, 1
        ".byte 0x5e\n\t"  // 0x00411059: pop esi
        ".byte 0x59\n\t"  // 0x0041105a: pop ecx
        ".byte 0xc3\n\t"  // 0x0041105b: ret
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00410f90, nfs::ai::DoesSpotOverlapCar_410f90);
NFS_DIAGNOSTIC_CODE(0x00410f90, nfs::ai::DoesSpotOverlapCar_410f90);

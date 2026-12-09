#include "game/world/spatial/managed_grid_updates.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::world {

// 0x007839B0: thiscall, three words / RET12, full allocation-pointer reply.
// The true second argument is overwritten with the rounded square and then
// the registration id; the registration receives its actual incoming slot.
// Preserve allocation-null fill guard, REP widths/DF, raw anchor copies,
// ordered FP14/peak4 and the announcement's unwritten sixteen bytes.
void* NFS_THISCALL CreateTrackedEntry_7839b0(
    [[maybe_unused]] void* self, [[maybe_unused]] const float* anchor,
    [[maybe_unused]] void* source, [[maybe_unused]] unsigned char announce) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x54\n\t"  // 0x007839B0
        "push ebx\n\t"  // 0x007839B3
        "push ebp\n\t"  // 0x007839B4
        "push esi\n\t"  // 0x007839B5
        "push edi\n\t"  // 0x007839B6
        "push 0x70\n\t"  // 0x007839B7
        "mov DWORD PTR [esp+0x14],ecx\n\t"  // 0x007839B9
        "call " NFS_ASM_CODE(6630096) "\n\t"  // 0x007839BD
        "mov ebp,eax\n\t"  // 0x007839C2
        "xor ebx,ebx\n\t"  // 0x007839C4
        "add esp,0x4\n\t"  // 0x007839C6
        "cmp ebp,ebx\n\t"  // 0x007839C9
        "je L_tracked_007839da_%=" "\n\t"  // 0x007839CB
        "mov ecx,0x1c\n\t"  // 0x007839CD
        "xor eax,eax\n\t"  // 0x007839D2
        "mov edi,ebp\n\t"  // 0x007839D4
        "rep stosd\n\t"  // 0x007839D6
        "jmp L_tracked_007839dc_%=" "\n\t"  // 0x007839D8
        "L_tracked_007839da_%=:\n\t"
        "xor ebp,ebp\n\t"  // 0x007839DA
        "L_tracked_007839dc_%=:\n\t"
        "mov edx,DWORD PTR [esp+0x6c]\n\t"  // 0x007839DC
        "cmp BYTE PTR [esp+0x70],bl\n\t"  // 0x007839E0
        "lea edi,[ebp+0x30]\n\t"  // 0x007839E4
        "mov ecx,0x10\n\t"  // 0x007839E7
        "mov esi,edx\n\t"  // 0x007839EC
        "mov WORD PTR [ebp+0x22],bx\n\t"  // 0x007839EE
        "rep movsd\n\t"  // 0x007839F2
        "je L_tracked_007839fc_%=" "\n\t"  // 0x007839F4
        "mov WORD PTR [ebp+0x22],0x1\n\t"  // 0x007839F6
        "L_tracked_007839fc_%=:\n\t"
        "or BYTE PTR [ebp+0x22],0x40\n\t"  // 0x007839FC
        "lea esi,[edx+0x30]\n\t"  // 0x00783A00
        "mov WORD PTR [ebp+0x24],bx\n\t"  // 0x00783A03
        "mov BYTE PTR [ebp+0x20],bl\n\t"  // 0x00783A07
        "mov eax,DWORD PTR [esi]\n\t"  // 0x00783A0A
        "mov DWORD PTR [ebp+0x0],eax\n\t"  // 0x00783A0C
        "fld DWORD PTR [edx+0x34]\n\t"  // 0x00783A0F
        "mov eax,DWORD PTR [esp+0x68]\n\t"  // 0x00783A12
        "fsub DWORD PTR [eax+0x4]\n\t"  // 0x00783A16
        "mov DWORD PTR [esp+0x20],0x3f800000\n\t"  // 0x00783A19
        "fstp DWORD PTR [ebp+0x4]\n\t"  // 0x00783A21
        "mov ecx,DWORD PTR [edx+0x38]\n\t"  // 0x00783A24
        "mov DWORD PTR [ebp+0x8],ecx\n\t"  // 0x00783A27
        "mov edx,DWORD PTR [eax]\n\t"  // 0x00783A2A
        "mov ecx,DWORD PTR [eax+0x4]\n\t"  // 0x00783A2C
        "mov DWORD PTR [esp+0x14],edx\n\t"  // 0x00783A2F
        "mov edx,DWORD PTR [eax+0x8]\n\t"  // 0x00783A33
        "mov DWORD PTR [esp+0x18],ecx\n\t"  // 0x00783A36
        "mov DWORD PTR [esp+0x1c],edx\n\t"  // 0x00783A3A
        "mov edx,DWORD PTR [esp+0x14]\n\t"  // 0x00783A3E
        "lea eax,[ebp+0x10]\n\t"  // 0x00783A42
        "mov ecx,eax\n\t"  // 0x00783A45
        "mov DWORD PTR [ecx],edx\n\t"  // 0x00783A47
        "mov edx,DWORD PTR [esp+0x18]\n\t"  // 0x00783A49
        "mov DWORD PTR [ecx+0x4],edx\n\t"  // 0x00783A4D
        "mov edx,DWORD PTR [esp+0x1c]\n\t"  // 0x00783A50
        "mov DWORD PTR [ecx+0x8],edx\n\t"  // 0x00783A54
        "mov edx,DWORD PTR [esp+0x20]\n\t"  // 0x00783A57
        "mov DWORD PTR [ecx+0xc],edx\n\t"  // 0x00783A5B
        "fld DWORD PTR [ebp+0x18]\n\t"  // 0x00783A5E
        "fld DWORD PTR [eax]\n\t"  // 0x00783A61
        "mov DWORD PTR [ebp+0x1c],0x3f800000\n\t"  // 0x00783A63
        "fld st(0)\n\t"  // 0x00783A6A
        "fmul st,st(1)\n\t"  // 0x00783A6C
        "fld st(2)\n\t"  // 0x00783A6E
        "fmul st,st(3)\n\t"  // 0x00783A70
        "faddp st(1),st\n\t"  // 0x00783A72
        "fstp DWORD PTR [esp+0x6c]\n\t"  // 0x00783A74
        "mov eax,DWORD PTR [esp+0x6c]\n\t"  // 0x00783A78
        "push eax\n\t"  // 0x00783A7C
        "fstp st(0)\n\t"  // 0x00783A7D
        "fstp st(0)\n\t"  // 0x00783A7F
        "call " NFS_ASM_CODE(6053504) "\n\t"  // 0x00783A81
        "mov ecx,DWORD PTR [esp+0x14]\n\t"  // 0x00783A86
        "fstp DWORD PTR [ebp+0xc]\n\t"  // 0x00783A8A
        "mov BYTE PTR [ebp+0x27],bl\n\t"  // 0x00783A8D
        "mov BYTE PTR [ebp+0x26],bl\n\t"  // 0x00783A90
        "mov eax,DWORD PTR [ecx+0x1c]\n\t"  // 0x00783A93
        "add esp,0x4\n\t"  // 0x00783A96
        "mov edi,eax\n\t"  // 0x00783A99
        "inc eax\n\t"  // 0x00783A9B
        "lea edx,[esp+0x6c]\n\t"  // 0x00783A9C
        "mov DWORD PTR [ecx+0x1c],eax\n\t"  // 0x00783AA0
        "mov ecx,DWORD PTR [ecx+0x18]\n\t"  // 0x00783AA3
        "push edx\n\t"  // 0x00783AA6
        "mov DWORD PTR [esp+0x70],edi\n\t"  // 0x00783AA7
        "call " NFS_ASM_CODE(7877776) "\n\t"  // 0x00783AAB
        "push edi\n\t"  // 0x00783AB0
        "push 0x2\n\t"  // 0x00783AB1
        "push ebp\n\t"  // 0x00783AB3
        "push ebx\n\t"  // 0x00783AB4
        "mov DWORD PTR [eax],ebp\n\t"  // 0x00783AB5
        "call %P[relocateElement]\n\t"  // 0x00783AB7
        "mov al,BYTE PTR [esp+0x80]\n\t"  // 0x00783ABC
        "add esp,0x10\n\t"  // 0x00783AC3
        "cmp al,bl\n\t"  // 0x00783AC6
        "je L_tracked_00783b4f_%=" "\n\t"  // 0x00783AC8
        "mov ecx,DWORD PTR ds:" NFS_ASM_AT(nfs_math_vector_constants, +0x1c, 0x008a2fd0) "\n\t"  // 0x00783ACE
        "mov edx,DWORD PTR ds:" NFS_ASM_AT(nfs_math_vector_constants, +0x20, 0x008a2fd4) "\n\t"  // 0x00783AD4
        "mov DWORD PTR [esp+0x3c],ecx\n\t"  // 0x00783ADA
        "mov ecx,DWORD PTR ds:" NFS_ASM_AT(nfs_math_vector_constants, +0x24, 0x008a2fd8) "\n\t"  // 0x00783ADE
        "mov eax,0x2\n\t"  // 0x00783AE4
        "mov DWORD PTR [esp+0x50],eax\n\t"  // 0x00783AE9
        "mov DWORD PTR [esp+0x54],esi\n\t"  // 0x00783AED
        "mov DWORD PTR [esp+0x28],esi\n\t"  // 0x00783AF1
        "mov esi,DWORD PTR ds:" NFS_ASM_AT(nfs_world_collision_grid_nodes, +0x4, 0x009b3934) "\n\t"  // 0x00783AF5
        "mov DWORD PTR [esp+0x44],ecx\n\t"  // 0x00783AFB
        "mov ecx,DWORD PTR [esi+0x4]\n\t"  // 0x00783AFF
        "lea eax,[esp+0x24]\n\t"  // 0x00783B02
        "push eax\n\t"  // 0x00783B06
        "push ecx\n\t"  // 0x00783B07
        "mov DWORD PTR [esp+0x48],edx\n\t"  // 0x00783B08
        "mov edx,DWORD PTR ds:" NFS_ASM_AT(nfs_math_vector_constants, +0x28, 0x008a2fdc) "\n\t"  // 0x00783B0C
        "push esi\n\t"  // 0x00783B12
        "mov ecx,offset " NFS_ASM_AT(nfs_world_collision_grid_nodes, +0x0, 0x009b3930) "\n\t"  // 0x00783B13
        "mov DWORD PTR [esp+0x30],0x1\n\t"  // 0x00783B18
        "mov DWORD PTR [esp+0x54],edx\n\t"  // 0x00783B20
        "mov DWORD PTR [esp+0x58],edi\n\t"  // 0x00783B24
        "mov DWORD PTR [esp+0x64],ebp\n\t"  // 0x00783B28
        "mov DWORD PTR [esp+0x68],ebx\n\t"  // 0x00783B2C
        "mov DWORD PTR [esp+0x6c],ebx\n\t"  // 0x00783B30
        "call " NFS_ASM_CODE(7805248) "\n\t"  // 0x00783B34
        "push 0x1\n\t"  // 0x00783B39
        "mov ecx,offset " NFS_ASM_AT(nfs_world_collision_grid_nodes, +0x0, 0x009b3930) "\n\t"  // 0x00783B3B
        "mov edi,eax\n\t"  // 0x00783B40
        "call " NFS_ASM_CODE(7857312) "\n\t"  // 0x00783B42
        "mov DWORD PTR [esi+0x4],edi\n\t"  // 0x00783B47
        "mov edx,DWORD PTR [edi+0x4]\n\t"  // 0x00783B4A
        "mov DWORD PTR [edx],edi\n\t"  // 0x00783B4D
        "L_tracked_00783b4f_%=:\n\t"
        "pop edi\n\t"  // 0x00783B4F
        "pop esi\n\t"  // 0x00783B50
        "mov eax,ebp\n\t"  // 0x00783B51
        "pop ebp\n\t"  // 0x00783B53
        "pop ebx\n\t"  // 0x00783B54
        "add esp,0x54\n\t"  // 0x00783B55
        "ret 0xc\n\t"  // 0x00783B58
        ".att_syntax prefix\n\t"
        :
        : [relocateElement] "i"(&::nfs::world::ManagedGridUpdates::RelocateElement)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007839b0, nfs::world::CreateTrackedEntry_7839b0);
NFS_DIAGNOSTIC_CODE(0x007839b0, nfs::world::CreateTrackedEntry_7839b0);

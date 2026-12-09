#include "core/hook.h"
#include "game/world/spatial/wgrid_publication.h"
#include "game/world/collision/collision_world_publication.h"
#include "core/original.h"
#include "game/world/collision/wcollisioninstance.h"

// 0x00783B80: thiscall with five stack words, RET 0x14.
// Origin XYZ are copied as raw words before the empty-list gate. The true
// origin argument becomes the grid cache, and the true cells argument becomes
// the candidate slot passed by address to the collector. Per-use reads and
// word/byte publications retain their original order.
// The empty path has no own x87 operations. The radius branch uses the original
// FCOMP/FCOM and FNSTSW masks; flags zero bypass all three radius comparisons.
// The range expression has peak five x87 values, no rounding store, and drains
// before the collector call. Callback providers and outer lifetimes need their
// own evidence beyond this body's ordinary void signature.

namespace nfs::world {


void NFS_THISCALL VisitCellPieces_783b80([[maybe_unused]] void* self,
                                         [[maybe_unused]] void* cells,
                                         [[maybe_unused]] void* sink,
                                         [[maybe_unused]] void* origin,
                                         [[maybe_unused]] float slack,
                                         [[maybe_unused]] unsigned unused) {
    // Keep the original true argument words, physical frame, per-use reads,
    // publication order and natural register replies at every existing call.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x34\n\t"  // 0x00783B80
        "mov eax,DWORD PTR [esp+0x40]\n\t"  // 0x00783B83
        "mov DWORD PTR [esp],ecx\n\t"  // 0x00783B87
        "mov ecx,DWORD PTR [eax]\n\t"  // 0x00783B8A
        "mov edx,DWORD PTR [eax+0x4]\n\t"  // 0x00783B8C
        "mov eax,DWORD PTR [eax+0x8]\n\t"  // 0x00783B8F
        "inc WORD PTR [" NFS_ASM_AT(nfs_world_collision_publication, +0x14, 0x009b38a4) "]\n\t"  // 0x00783B92
        "push ebp\n\t"  // 0x00783B99
        "mov ebp,DWORD PTR [esp+0x3c]\n\t"  // 0x00783B9A
        "push edi\n\t"  // 0x00783B9E
        "mov edi,DWORD PTR [ebp+0x4]\n\t"  // 0x00783B9F
        "mov DWORD PTR [esp+0x10],edx\n\t"  // 0x00783BA2
        "mov edx,DWORD PTR [ebp+0xc]\n\t"  // 0x00783BA6
        "mov DWORD PTR [esp+0x14],eax\n\t"  // 0x00783BA9
        "mov DWORD PTR [esp+0xc],ecx\n\t"  // 0x00783BAD
        "mov ecx,DWORD PTR [" NFS_ASM_AT(nfs_world_grid_publication, +0x00, 0x009b38a8) "]\n\t"  // 0x00783BB1
        "lea eax,[edi+edx*4]\n\t"  // 0x00783BB7
        "cmp edi,eax\n\t"  // 0x00783BBA
        "mov DWORD PTR [esp+0x48],ecx\n\t"  // 0x00783BBC
        "je L_provider_00783d67_%=\n\t"  // 0x00783BC0
        "push ebx\n\t"  // 0x00783BC6
        "push esi\n\t"  // 0x00783BC7
        "xor ebx,ebx\n\t"  // 0x00783BC8
        "lea ebx,[ebx+0x0]\n\t"  // 0x00783BCA
        "L_provider_00783bd0_%=:\n\t"
        "mov edx,DWORD PTR [esp+0x50]\n\t"  // 0x00783BD0
        "mov ecx,DWORD PTR [edi]\n\t"  // 0x00783BD4
        "mov eax,DWORD PTR [edx+0x20]\n\t"  // 0x00783BD6
        "mov eax,DWORD PTR [eax+ecx*4]\n\t"  // 0x00783BD9
        "cmp eax,ebx\n\t"  // 0x00783BDC
        "je L_provider_00783d51_%=\n\t"  // 0x00783BDE
        "movzx ecx,BYTE PTR [eax+0x8]\n\t"  // 0x00783BE4
        "cmp ecx,ebx\n\t"  // 0x00783BE8
        "mov DWORD PTR [esp+0x2c],ebx\n\t"  // 0x00783BEA
        "mov DWORD PTR [esp+0x30],eax\n\t"  // 0x00783BEE
        "mov DWORD PTR [esp+0x38],ebx\n\t"  // 0x00783BF2
        "mov BYTE PTR [esp+0x3c],bl\n\t"  // 0x00783BF6
        "mov BYTE PTR [esp+0x3d],bl\n\t"  // 0x00783BFA
        "mov DWORD PTR [esp+0x40],ebx\n\t"  // 0x00783BFE
        "mov DWORD PTR [esp+0x34],ecx\n\t"  // 0x00783C02
        "jle L_provider_00783c19_%=\n\t"  // 0x00783C06
        "movzx ecx,WORD PTR [eax+0xc]\n\t"  // 0x00783C08
        "lea edx,[ecx+eax*1+0x14]\n\t"  // 0x00783C0C
        "mov BYTE PTR [esp+0x3c],0x1\n\t"  // 0x00783C10
        "mov DWORD PTR [esp+0x38],edx\n\t"  // 0x00783C15
        "L_provider_00783c19_%=:\n\t"
        "mov eax,DWORD PTR [eax]\n\t"  // 0x00783C19
        "cmp eax,ebx\n\t"  // 0x00783C1B
        "je L_provider_00783c2d_%=\n\t"  // 0x00783C1D
        "mov eax,DWORD PTR [eax+0x4]\n\t"  // 0x00783C1F
        "mov ecx,DWORD PTR [eax]\n\t"  // 0x00783C22
        "mov DWORD PTR [esp+0x40],ecx\n\t"  // 0x00783C24
        "mov BYTE PTR [esp+0x3c],0x1\n\t"  // 0x00783C28
        "L_provider_00783c2d_%=:\n\t"
        "lea ecx,[esp+0x2c]\n\t"  // 0x00783C2D
        "call " NFS_ASM_CODE(7841600) "\n\t"  // 0x00783C31
        "cmp eax,ebx\n\t"  // 0x00783C36
        "je L_provider_00783d51_%=\n\t"  // 0x00783C38
        "mov edi,edi\n\t"  // 0x00783C3E
        "L_provider_00783c40_%=:\n\t"
        "mov ecx,DWORD PTR [eax]\n\t"  // 0x00783C40
        "mov eax,ecx\n\t"  // 0x00783C42
        "shr eax,0x10\n\t"  // 0x00783C44
        "cmp ax,0xa8c\n\t"  // 0x00783C47
        "jae L_provider_00783c69_%=\n\t"  // 0x00783C4B
        "movzx edx,ax\n\t"  // 0x00783C4D
        "mov eax,[" NFS_ASM_AT(nfs_world_collision_publication, +0x10, 0x009b38a0) "]\n\t"  // 0x00783C50
        "mov eax,DWORD PTR [eax+edx*4]\n\t"  // 0x00783C55
        "cmp eax,ebx\n\t"  // 0x00783C58
        "je L_provider_00783c69_%=\n\t"  // 0x00783C5A
        "movzx esi,cx\n\t"  // 0x00783C5C
        "mov ecx,DWORD PTR [eax+0x8]\n\t"  // 0x00783C5F
        "shl esi,0x6\n\t"  // 0x00783C62
        "add esi,ecx\n\t"  // 0x00783C65
        "jmp L_provider_00783c6b_%=\n\t"  // 0x00783C67
        "L_provider_00783c69_%=:\n\t"
        "xor esi,esi\n\t"  // 0x00783C69
        "L_provider_00783c6b_%=:\n\t"
        "cmp esi,ebx\n\t"  // 0x00783C6B
        "mov DWORD PTR [esp+0x48],esi\n\t"  // 0x00783C6D
        "je L_provider_00783d40_%=\n\t"  // 0x00783C71
        "mov ax,WORD PTR [esi+0x18]\n\t"  // 0x00783C77
        "cmp ax,bx\n\t"  // 0x00783C7B
        "je L_provider_00783c8f_%=\n\t"  // 0x00783C7E
        "movzx ecx,ax\n\t"  // 0x00783C80
        "cmp BYTE PTR [ecx+" NFS_ASM_AT(data_00902160, +0x0, 0x00902160) "],bl\n\t"  // 0x00783C83
        "je L_provider_00783d40_%=\n\t"  // 0x00783C89
        "L_provider_00783c8f_%=:\n\t"
        "cmp DWORD PTR [esi+0x1c],ebx\n\t"  // 0x00783C8F
        "je L_provider_00783d40_%=\n\t"  // 0x00783C92
        "movzx edx,WORD PTR [esi+0x12]\n\t"  // 0x00783C98
        "mov eax,DWORD PTR [esp+0x10]\n\t"  // 0x00783C9C
        "test DWORD PTR [eax],edx\n\t"  // 0x00783CA0
        "jne L_provider_00783d40_%=\n\t"  // 0x00783CA2
        "mov ax,[" NFS_ASM_AT(nfs_world_collision_publication, +0x14, 0x009b38a4) "]\n\t"  // 0x00783CA8
        "cmp WORD PTR [esi+0x10],ax\n\t"  // 0x00783CAE
        "je L_provider_00783d40_%=\n\t"  // 0x00783CB2
        "lea ecx,[esp+0x20]\n\t"  // 0x00783CB8
        "push ecx\n\t"  // 0x00783CBC
        "mov ecx,esi\n\t"  // 0x00783CBD
        "mov WORD PTR [esi+0x10],ax\n\t"  // 0x00783CBF
        "call %P0\n\t"  // 0x00783CC3: WCollisionInstance::CalculatePosition
        "fld DWORD PTR [esi+0x3c]\n\t"  // 0x00783CC8
        "test BYTE PTR [esi+0x12],0x3\n\t"  // 0x00783CCB
        "je L_provider_00783d01_%=\n\t"  // 0x00783CCF
        "fcomp DWORD PTR [esi+0x2c]\n\t"  // 0x00783CD1
        "fnstsw ax\n\t"  // 0x00783CD4
        "test ah,0x41\n\t"  // 0x00783CD6
        "jne L_provider_00783ce0_%=\n\t"  // 0x00783CD9
        "fld DWORD PTR [esi+0x3c]\n\t"  // 0x00783CDB
        "jmp L_provider_00783ce3_%=\n\t"  // 0x00783CDE
        "L_provider_00783ce0_%=:\n\t"
        "fld DWORD PTR [esi+0x2c]\n\t"  // 0x00783CE0
        "L_provider_00783ce3_%=:\n\t"
        "fcom DWORD PTR [esi+0x14]\n\t"  // 0x00783CE3
        "fnstsw ax\n\t"  // 0x00783CE6
        "test ah,0x41\n\t"  // 0x00783CE8
        "je L_provider_00783cf2_%=\n\t"  // 0x00783CEB
        "fstp st(0)\n\t"  // 0x00783CED
        "fld DWORD PTR [esi+0x14]\n\t"  // 0x00783CEF
        "L_provider_00783cf2_%=:\n\t"
        "fcom DWORD PTR [esi+0xc]\n\t"  // 0x00783CF2
        "fnstsw ax\n\t"  // 0x00783CF5
        "test ah,0x41\n\t"  // 0x00783CF7
        "je L_provider_00783d01_%=\n\t"  // 0x00783CFA
        "fstp st(0)\n\t"  // 0x00783CFC
        "fld DWORD PTR [esi+0xc]\n\t"  // 0x00783CFE
        "L_provider_00783d01_%=:\n\t"
        "fadd DWORD PTR [esp+0x54]\n\t"  // 0x00783D01
        "fld DWORD PTR [esp+0x28]\n\t"  // 0x00783D05
        "fsub DWORD PTR [esp+0x1c]\n\t"  // 0x00783D09
        "fld DWORD PTR [esp+0x20]\n\t"  // 0x00783D0D
        "fsub DWORD PTR [esp+0x14]\n\t"  // 0x00783D11
        "fld st(0)\n\t"  // 0x00783D15
        "fmul st,st(1)\n\t"  // 0x00783D17
        "fld st(2)\n\t"  // 0x00783D19
        "fmul st,st(3)\n\t"  // 0x00783D1B
        "faddp st(1),st\n\t"  // 0x00783D1D
        "fld st(3)\n\t"  // 0x00783D1F
        "fmul st,st(4)\n\t"  // 0x00783D21
        "fcompp\n\t"  // 0x00783D23
        "fstp st(0)\n\t"  // 0x00783D25
        "fnstsw ax\n\t"  // 0x00783D27
        "fstp st(0)\n\t"  // 0x00783D29
        "test ah,0x41\n\t"  // 0x00783D2B
        "fstp st(0)\n\t"  // 0x00783D2E
        "jne L_provider_00783d40_%=\n\t"  // 0x00783D30
        "mov ecx,DWORD PTR [esp+0x4c]\n\t"  // 0x00783D32
        "lea edx,[esp+0x48]\n\t"  // 0x00783D36
        "push edx\n\t"  // 0x00783D3A
        "call " NFS_ASM_CODE(7873216) "\n\t"  // 0x00783D3B
        "L_provider_00783d40_%=:\n\t"
        "lea ecx,[esp+0x2c]\n\t"  // 0x00783D40
        "call " NFS_ASM_CODE(7841600) "\n\t"  // 0x00783D44
        "cmp eax,ebx\n\t"  // 0x00783D49
        "jne L_provider_00783c40_%=\n\t"  // 0x00783D4B
        "L_provider_00783d51_%=:\n\t"
        "mov eax,DWORD PTR [ebp+0xc]\n\t"  // 0x00783D51
        "mov ecx,DWORD PTR [ebp+0x4]\n\t"  // 0x00783D54
        "add edi,0x4\n\t"  // 0x00783D57
        "lea edx,[ecx+eax*4]\n\t"  // 0x00783D5A
        "cmp edi,edx\n\t"  // 0x00783D5D
        "jne L_provider_00783bd0_%=\n\t"  // 0x00783D5F
        "pop esi\n\t"  // 0x00783D65
        "pop ebx\n\t"  // 0x00783D66
        "L_provider_00783d67_%=:\n\t"
        "pop edi\n\t"  // 0x00783D67
        "pop ebp\n\t"  // 0x00783D68
        "add esp,0x34\n\t"  // 0x00783D69
        "ret 0x14\n\t"  // 0x00783D6C
        ".att_syntax prefix"
        :
        : "i"(&WCollisionInstance::CalculatePosition)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00783b80, nfs::world::VisitCellPieces_783b80);
NFS_DIAGNOSTIC_CODE(0x00783b80, nfs::world::VisitCellPieces_783b80);

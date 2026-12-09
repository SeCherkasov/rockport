#if defined(__i386__)
#include "core/hook.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/original.h"

// WGrid_GetRowCol, zWorld2.obj.

namespace nfs::sweep04 {


// 0x00763690. Maps a world-space point to a clamped grid cell: (point.x -
// self.x) * self.scale -> *outB, (point.z - self.z) * self.scale -> *outA,
// each then clamped below self[0x1c]/self[0x18] respectively. Keep both
// original wide-ST0 _ftol calls and their interleaved raw output stores.
// The destination words and grid fields are read at their original times.
void NFS_THISCALL WGrid_GetRowCol([[maybe_unused]] void* self,
                               [[maybe_unused]] const float* point,
                               [[maybe_unused]] int* out_a,
                               [[maybe_unused]] int* out_b) {
    // Keep the original true argument words, physical frame, per-use reads,
    // publication order and natural register replies at every existing call.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebx\n\t"  // 0x00763690
        "mov ebx,DWORD PTR [esp+0x8]\n\t"  // 0x00763691
        "fld DWORD PTR [ebx]\n\t"  // 0x00763695
        "push esi\n\t"  // 0x00763697
        "mov esi,ecx\n\t"  // 0x00763698
        "fsub DWORD PTR [esi]\n\t"  // 0x0076369A
        "push edi\n\t"  // 0x0076369C
        "fmul DWORD PTR [esi+0x14]\n\t"  // 0x0076369D
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"  // 0x007636A0
        "mov edi,DWORD PTR [esp+0x18]\n\t"  // 0x007636A5
        "mov DWORD PTR [edi],eax\n\t"  // 0x007636A9
        "fld DWORD PTR [ebx+0x8]\n\t"  // 0x007636AB
        "fsub DWORD PTR [esi+0x8]\n\t"  // 0x007636AE
        "fmul DWORD PTR [esi+0x14]\n\t"  // 0x007636B1
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"  // 0x007636B4
        "mov edx,DWORD PTR [esp+0x14]\n\t"  // 0x007636B9
        "mov DWORD PTR [edx],eax\n\t"  // 0x007636BD
        "mov eax,DWORD PTR [edi]\n\t"  // 0x007636BF
        "mov ecx,DWORD PTR [esi+0x1c]\n\t"  // 0x007636C1
        "cmp eax,ecx\n\t"  // 0x007636C4
        "jb L_provider_007636da_%=\n\t"  // 0x007636C6
        "cmp eax,0x7fffffff\n\t"  // 0x007636C8
        "jb L_provider_007636d7_%=\n\t"  // 0x007636CD
        "mov DWORD PTR [edi],0x0\n\t"  // 0x007636CF
        "jmp L_provider_007636da_%=\n\t"  // 0x007636D5
        "L_provider_007636d7_%=:\n\t"
        "dec ecx\n\t"  // 0x007636D7
        "mov DWORD PTR [edi],ecx\n\t"  // 0x007636D8
        "L_provider_007636da_%=:\n\t"
        "mov eax,DWORD PTR [edx]\n\t"  // 0x007636DA
        "mov esi,DWORD PTR [esi+0x18]\n\t"  // 0x007636DC
        "cmp eax,esi\n\t"  // 0x007636DF
        "jb L_provider_007636f9_%=\n\t"  // 0x007636E1
        "cmp eax,0x7fffffff\n\t"  // 0x007636E3
        "jb L_provider_007636f6_%=\n\t"  // 0x007636E8
        "pop edi\n\t"  // 0x007636EA
        "pop esi\n\t"  // 0x007636EB
        "mov DWORD PTR [edx],0x0\n\t"  // 0x007636EC
        "pop ebx\n\t"  // 0x007636F2
        "ret 0xc\n\t"  // 0x007636F3
        "L_provider_007636f6_%=:\n\t"
        "dec esi\n\t"  // 0x007636F6
        "mov DWORD PTR [edx],esi\n\t"  // 0x007636F7
        "L_provider_007636f9_%=:\n\t"
        "pop edi\n\t"  // 0x007636F9
        "pop esi\n\t"  // 0x007636FA
        "pop ebx\n\t"  // 0x007636FB
        "ret 0xc\n\t"  // 0x007636FC
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::sweep04

NFS_BIND_CODE(0x00763690, nfs::sweep04::WGrid_GetRowCol);
NFS_DIAGNOSTIC_CODE(0x00763690, nfs::sweep04::WGrid_GetRowCol);

#else
#include "game/world/spatial/grid_queries.h"
namespace nfs::sweep04 {
void WGrid_GetRowCol(void* grid,const float* point,int* row,int* column) {
    nfs::world::GridRowColumn(grid,point,row,column);
}
}
#endif

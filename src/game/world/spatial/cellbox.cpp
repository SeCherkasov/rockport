#if defined(__i386__)
#include "core/hook.h"
#include "core/original.h"

// 0x007736E0, 367 bytes. thiscall, `ret 0x8` at 0x0077384C: `this` in ecx
// (`mov esi,ecx` at 0x007736EB) and two stack arguments -- a pair of points
// and the array to fill. The ordinary signature is void; physical replies
// remain intact for callers that need separate evidence.
//
// The same grid and the same array as 0x007738B0 (world/cellannulus.cpp):
// 0x00763690 turns a point into a row and a column, the grid keeps the number
// of rows at +0x18 and of columns at +0x1C, and the array keeps its table at
// +0x00, its words at +0x04, its room at +0x08 and its count at +0x0C.
//
// Here the two corners of a box are turned into two cells and every cell of
// the rectangle between them is appended. Three things happen to the two spans
// before they are walked.
//
// They are put in order, low end first -- and the original swaps through the
// same two slots it read them into, so the column pair keeps only its high end
// while the row pair keeps both.
//
// A span longer than 0x14 collapses onto its low end: the box is too big to
// be worth walking, and one cell is taken instead of hundreds.
//
// Each of the four ends is then brought inside the grid, and the test is the
// unsigned one the original makes: an end at or past the far edge becomes the
// last cell, unless it is 0x7FFFFFFF or more -- which is how an end that came
// out negative lands on nought rather than on the far edge.
//
// The walk itself is unsigned in both directions (`ja` at 0x007737E1 and
// 0x007737F4, `jbe` at 0x0077383A and 0x00773843), so a span still out of
// order after all that is not walked at all.
//
// The index is the grid's own: the number of columns, re-read from the grid
// every cell, times the row, plus the column.

namespace nfs::world {


void NFS_THISCALL CollectCellsInBox_7736e0([[maybe_unused]] void* self,
                                           [[maybe_unused]] const float* corners,
                                           [[maybe_unused]] void* sink) {
    // Keep the original true argument words, physical frame, per-use reads,
    // publication order and natural register replies at every existing call.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x10\n\t"  // 0x007736E0
        "push ebx\n\t"  // 0x007736E3
        "push ebp\n\t"  // 0x007736E4
        "push esi\n\t"  // 0x007736E5
        "push edi\n\t"  // 0x007736E6
        "mov edi,DWORD PTR [esp+0x24]\n\t"  // 0x007736E7
        "mov esi,ecx\n\t"  // 0x007736EB
        "lea eax,[esp+0x1c]\n\t"  // 0x007736ED
        "push eax\n\t"  // 0x007736F1
        "lea ecx,[esp+0x14]\n\t"  // 0x007736F2
        "push ecx\n\t"  // 0x007736F6
        "push edi\n\t"  // 0x007736F7
        "mov ecx,esi\n\t"  // 0x007736F8
        "mov DWORD PTR [esp+0x24],esi\n\t"  // 0x007736FA
        "call " NFS_ASM_CODE(7747216) "\n\t"  // 0x007736FE
        "lea edx,[esp+0x14]\n\t"  // 0x00773703
        "push edx\n\t"  // 0x00773707
        "lea eax,[esp+0x28]\n\t"  // 0x00773708
        "push eax\n\t"  // 0x0077370C
        "add edi,0x10\n\t"  // 0x0077370D
        "push edi\n\t"  // 0x00773710
        "mov ecx,esi\n\t"  // 0x00773711
        "call " NFS_ASM_CODE(7747216) "\n\t"  // 0x00773713
        "mov edx,DWORD PTR [esp+0x24]\n\t"  // 0x00773718
        "mov ebx,DWORD PTR [esp+0x10]\n\t"  // 0x0077371C
        "cmp ebx,edx\n\t"  // 0x00773720
        "jbe L_provider_00773734_%=\n\t"  // 0x00773722
        "mov eax,ebx\n\t"  // 0x00773724
        "mov DWORD PTR [esp+0x10],edx\n\t"  // 0x00773726
        "mov edx,ebx\n\t"  // 0x0077372A
        "mov ebx,DWORD PTR [esp+0x10]\n\t"  // 0x0077372C
        "mov DWORD PTR [esp+0x24],eax\n\t"  // 0x00773730
        "L_provider_00773734_%=:\n\t"
        "mov eax,DWORD PTR [esp+0x1c]\n\t"  // 0x00773734
        "mov ebp,DWORD PTR [esp+0x14]\n\t"  // 0x00773738
        "cmp eax,ebp\n\t"  // 0x0077373C
        "jbe L_provider_0077374a_%=\n\t"  // 0x0077373E
        "mov ecx,eax\n\t"  // 0x00773740
        "mov eax,ebp\n\t"  // 0x00773742
        "mov DWORD PTR [esp+0x14],ecx\n\t"  // 0x00773744
        "mov ebp,ecx\n\t"  // 0x00773748
        "L_provider_0077374a_%=:\n\t"
        "mov ecx,edx\n\t"  // 0x0077374A
        "sub ecx,ebx\n\t"  // 0x0077374C
        "cmp ecx,0x14\n\t"  // 0x0077374E
        "jbe L_provider_00773759_%=\n\t"  // 0x00773751
        "mov DWORD PTR [esp+0x24],ebx\n\t"  // 0x00773753
        "mov edx,ebx\n\t"  // 0x00773757
        "L_provider_00773759_%=:\n\t"
        "mov ecx,ebp\n\t"  // 0x00773759
        "sub ecx,eax\n\t"  // 0x0077375B
        "cmp ecx,0x14\n\t"  // 0x0077375D
        "jbe L_provider_00773768_%=\n\t"  // 0x00773760
        "mov DWORD PTR [esp+0x14],eax\n\t"  // 0x00773762
        "mov ebp,eax\n\t"  // 0x00773766
        "L_provider_00773768_%=:\n\t"
        "mov ecx,DWORD PTR [esi+0x1c]\n\t"  // 0x00773768
        "cmp eax,ecx\n\t"  // 0x0077376B
        "jb L_provider_0077377d_%=\n\t"  // 0x0077376D
        "cmp eax,0x7fffffff\n\t"  // 0x0077376F
        "jb L_provider_0077377a_%=\n\t"  // 0x00773774
        "xor eax,eax\n\t"  // 0x00773776
        "jmp L_provider_0077377d_%=\n\t"  // 0x00773778
        "L_provider_0077377a_%=:\n\t"
        "lea eax,[ecx-0x1]\n\t"  // 0x0077377A
        "L_provider_0077377d_%=:\n\t"
        "mov edi,DWORD PTR [esi+0x18]\n\t"  // 0x0077377D
        "cmp ebx,edi\n\t"  // 0x00773780
        "jb L_provider_007737a1_%=\n\t"  // 0x00773782
        "cmp ebx,0x7fffffff\n\t"  // 0x00773784
        "jb L_provider_00773796_%=\n\t"  // 0x0077378A
        "mov DWORD PTR [esp+0x10],0x0\n\t"  // 0x0077378C
        "jmp L_provider_0077379d_%=\n\t"  // 0x00773794
        "L_provider_00773796_%=:\n\t"
        "lea ebx,[edi-0x1]\n\t"  // 0x00773796
        "mov DWORD PTR [esp+0x10],ebx\n\t"  // 0x00773799
        "L_provider_0077379d_%=:\n\t"
        "mov ebx,DWORD PTR [esp+0x10]\n\t"  // 0x0077379D
        "L_provider_007737a1_%=:\n\t"
        "cmp ebp,ecx\n\t"  // 0x007737A1
        "jb L_provider_007737bc_%=\n\t"  // 0x007737A3
        "cmp ebp,0x7fffffff\n\t"  // 0x007737A5
        "jb L_provider_007737b7_%=\n\t"  // 0x007737AB
        "mov DWORD PTR [esp+0x14],0x0\n\t"  // 0x007737AD
        "jmp L_provider_007737bc_%=\n\t"  // 0x007737B5
        "L_provider_007737b7_%=:\n\t"
        "dec ecx\n\t"  // 0x007737B7
        "mov DWORD PTR [esp+0x14],ecx\n\t"  // 0x007737B8
        "L_provider_007737bc_%=:\n\t"
        "cmp edx,edi\n\t"  // 0x007737BC
        "jb L_provider_007737db_%=\n\t"  // 0x007737BE
        "cmp edx,0x7fffffff\n\t"  // 0x007737C0
        "jb L_provider_007737d2_%=\n\t"  // 0x007737C6
        "mov DWORD PTR [esp+0x24],0x0\n\t"  // 0x007737C8
        "jmp L_provider_007737d7_%=\n\t"  // 0x007737D0
        "L_provider_007737d2_%=:\n\t"
        "dec edi\n\t"  // 0x007737D2
        "mov DWORD PTR [esp+0x24],edi\n\t"  // 0x007737D3
        "L_provider_007737d7_%=:\n\t"
        "mov edx,DWORD PTR [esp+0x24]\n\t"  // 0x007737D7
        "L_provider_007737db_%=:\n\t"
        "cmp eax,DWORD PTR [esp+0x14]\n\t"  // 0x007737DB
        "mov ebp,eax\n\t"  // 0x007737DF
        "ja L_provider_00773845_%=\n\t"  // 0x007737E1
        "mov edi,DWORD PTR [esp+0x28]\n\t"  // 0x007737E3
        "jmp L_provider_007737f0_%=\n\t"  // 0x007737E7
        "L_provider_007737e9_%=:\n\t"
        "mov ebx,DWORD PTR [esp+0x10]\n\t"  // 0x007737E9
        "lea ecx,[ecx+0x0]\n\t"  // 0x007737ED
        "L_provider_007737f0_%=:\n\t"
        "cmp DWORD PTR [esp+0x10],edx\n\t"  // 0x007737F0
        "ja L_provider_0077383c_%=\n\t"  // 0x007737F4
        "L_provider_007737f6_%=:\n\t"
        "mov esi,DWORD PTR [esi+0x1c]\n\t"  // 0x007737F6
        "mov eax,DWORD PTR [edi+0xc]\n\t"  // 0x007737F9
        "imul esi,ebx\n\t"  // 0x007737FC
        "mov ecx,DWORD PTR [edi+0x8]\n\t"  // 0x007737FF
        "add esi,ebp\n\t"  // 0x00773802
        "cmp eax,ecx\n\t"  // 0x00773804
        "jb L_provider_0077381d_%=\n\t"  // 0x00773806
        "mov edx,DWORD PTR [edi]\n\t"  // 0x00773808
        "inc eax\n\t"  // 0x0077380A
        "push eax\n\t"  // 0x0077380B
        "mov ecx,edi\n\t"  // 0x0077380C
        "call DWORD PTR [edx+0xc]\n\t"  // 0x0077380E
        "push eax\n\t"  // 0x00773811
        "mov ecx,edi\n\t"  // 0x00773812
        "call " NFS_ASM_CODE(4305488) "\n\t"  // 0x00773814
        "mov edx,DWORD PTR [esp+0x24]\n\t"  // 0x00773819
        "L_provider_0077381d_%=:\n\t"
        "mov eax,DWORD PTR [edi+0xc]\n\t"  // 0x0077381D
        "mov ecx,DWORD PTR [edi+0x4]\n\t"  // 0x00773820
        "lea eax,[ecx+eax*4]\n\t"  // 0x00773823
        "test eax,eax\n\t"  // 0x00773826
        "je L_provider_0077382c_%=\n\t"  // 0x00773828
        "mov DWORD PTR [eax],esi\n\t"  // 0x0077382A
        "L_provider_0077382c_%=:\n\t"
        "mov esi,DWORD PTR [edi+0xc]\n\t"  // 0x0077382C
        "inc esi\n\t"  // 0x0077382F
        "inc ebx\n\t"  // 0x00773830
        "cmp ebx,edx\n\t"  // 0x00773831
        "mov DWORD PTR [edi+0xc],esi\n\t"  // 0x00773833
        "mov esi,DWORD PTR [esp+0x18]\n\t"  // 0x00773836
        "jbe L_provider_007737f6_%=\n\t"  // 0x0077383A
        "L_provider_0077383c_%=:\n\t"
        "mov eax,DWORD PTR [esp+0x14]\n\t"  // 0x0077383C
        "inc ebp\n\t"  // 0x00773840
        "cmp ebp,eax\n\t"  // 0x00773841
        "jbe L_provider_007737e9_%=\n\t"  // 0x00773843
        "L_provider_00773845_%=:\n\t"
        "pop edi\n\t"  // 0x00773845
        "pop esi\n\t"  // 0x00773846
        "pop ebp\n\t"  // 0x00773847
        "pop ebx\n\t"  // 0x00773848
        "add esp,0x10\n\t"  // 0x00773849
        "ret 0x8\n\t"  // 0x0077384C
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x007736e0, nfs::world::CollectCellsInBox_7736e0);
NFS_DIAGNOSTIC_CODE(0x007736e0, nfs::world::CollectCellsInBox_7736e0);

#else
#include "game/world/spatial/grid_traversal.h"
namespace nfs::world {
void CollectCellsInBox_7736e0(const void* grid,const float* corners,GridCellList& cells) {
    CollectGridBox(grid,corners,cells);
}
}
#endif

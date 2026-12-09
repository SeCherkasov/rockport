#include "core/hook.h"
#include "core/original.h"

namespace nfs::stl {

// 0x0047BE50, 110 bytes. Resizes the word vector at `self` (data +0x4,
// capacity +0x8, size +0xC) to `count`: shrinking just lowers the size;
// growing reserves `count` (0x00478DB0, thiscall, `ret 0x4`) and then
// appends zero words one by one, reserving the slot +0xC answer for
// size+1 whenever size reaches capacity, and skipping the store when the
// element address is null (`test eax,eax` at 0x0047BEA2). Unsigned
// compares throughout. Thiscall, `ret 0x4`.

void NFS_THISCALL Resize_47be50(void* self, [[maybe_unused]] unsigned count) {
    // Keep the original raw formal slot, publication order and physical replies.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "push esi\n\t"
        "mov esi,ecx\n\t"
        "mov eax,DWORD PTR [esi+0xc]\n\t"
        "push edi\n\t"
        "mov edi,DWORD PTR [esp+0xc]\n\t"
        "cmp edi,eax\n\t"
        "jae .Lfilldep_47be6d_%=\n\t"
        "nop\n\t"
        ".Lfilldep_47be60_%=:\n\t"
        "dec eax\n\t"
        "cmp edi,eax\n\t"
        "jb .Lfilldep_47be60_%=\n\t"
        "pop edi\n\t"
        "mov DWORD PTR [esi+0xc],eax\n\t"
        "pop esi\n\t"
        "ret 0x4\n\t"
        ".Lfilldep_47be6d_%=:\n\t"
        "jbe .Lfilldep_47beb9_%=\n\t"
        "push edi\n\t"
        "mov ecx,esi\n\t"
        "call " NFS_ASM_CODE(4689328) "\n\t"
        "cmp edi,DWORD PTR [esi+0xc]\n\t"
        "jbe .Lfilldep_47beb9_%=\n\t"
        "lea esp,[esp+0x0]\n\t"
        ".Lfilldep_47be80_%=:\n\t"
        "mov eax,DWORD PTR [esi+0xc]\n\t"
        "cmp eax,DWORD PTR [esi+0x8]\n\t"
        "jb .Lfilldep_47be99_%=\n\t"
        "mov edx,DWORD PTR [esi]\n\t"
        "inc eax\n\t"
        "push eax\n\t"
        "mov ecx,esi\n\t"
        "call DWORD PTR [edx+0xc]\n\t"
        "push eax\n\t"
        "mov ecx,esi\n\t"
        "call " NFS_ASM_CODE(4689328) "\n\t"
        ".Lfilldep_47be99_%=:\n\t"
        "mov eax,DWORD PTR [esi+0xc]\n\t"
        "mov ecx,DWORD PTR [esi+0x4]\n\t"
        "lea eax,[ecx+eax*4]\n\t"
        "test eax,eax\n\t"
        "je .Lfilldep_47beac_%=\n\t"
        "mov DWORD PTR [eax],0x0\n\t"
        ".Lfilldep_47beac_%=:\n\t"
        "mov ecx,DWORD PTR [esi+0xc]\n\t"
        "inc ecx\n\t"
        "mov eax,ecx\n\t"
        "cmp edi,eax\n\t"
        "mov DWORD PTR [esi+0xc],ecx\n\t"
        "ja .Lfilldep_47be80_%=\n\t"
        ".Lfilldep_47beb9_%=:\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "ret 0x4\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0047be50, nfs::stl::Resize_47be50);
NFS_DIAGNOSTIC_CODE(0x0047be50, nfs::stl::Resize_47be50);

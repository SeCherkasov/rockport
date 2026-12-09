#include "core/hook.h"
#include "core/original.h"
#include "platform/native_frame_unwind.h"

// VisitFields, zMain.obj. Both registered packs retain their own native
// exception frame, computed-field null gates and true incoming argument slots.
namespace nfs::message {
template <unsigned... Offsets>
void VisitFields(void* self, void* argument);

template <>
void VisitFields<0x4u, 0xcu, 0x14u, 0x1cu>(
    [[maybe_unused]] void* self, [[maybe_unused]] void* argument) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push -1\n\t"
        "push offset " NFS_ASM_CODE(8875856) "\n\t"
        "mov eax,DWORD PTR fs:[0]\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:[0],esp\n\t"
        "push ecx\n\t"
        "push esi\n\t"
        "mov esi,DWORD PTR [esp+0x18]\n\t"
        "lea ecx,[esi+4]\n\t"
        "push edi\n\t"
        "mov DWORD PTR [esp+0x1c],esi\n\t"
        "mov DWORD PTR [esp+8],ecx\n\t"
        "test ecx,ecx\n\t"
        "mov edi,DWORD PTR [esp+0x20]\n\t"
        "mov DWORD PTR [esp+0x14],0\n\t"
        "je .Lvisit876f50_next0_%=\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(6098416) "\n\t"
        ".Lvisit876f50_next0_%=:\n\t"
        "lea ecx,[esi+0xc]\n\t"
        "mov DWORD PTR [esp+8],ecx\n\t"
        "test ecx,ecx\n\t"
        "mov DWORD PTR [esp+0x14],1\n\t"
        "je .Lvisit876f50_next1_%=\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(6098416) "\n\t"
        ".Lvisit876f50_next1_%=:\n\t"
        "lea ecx,[esi+0x14]\n\t"
        "mov DWORD PTR [esp+8],ecx\n\t"
        "test ecx,ecx\n\t"
        "mov DWORD PTR [esp+0x14],2\n\t"
        "je .Lvisit876f50_next2_%=\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(6098416) "\n\t"
        ".Lvisit876f50_next2_%=:\n\t"
        "lea ecx,[esi+0x1c]\n\t"
        "mov DWORD PTR [esp+8],ecx\n\t"
        "test ecx,ecx\n\t"
        "mov DWORD PTR [esp+0x14],3\n\t"
        "je .Lvisit876f50_next3_%=\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(6098416) "\n\t"
        ".Lvisit876f50_next3_%=:\n\t"
        "mov ecx,DWORD PTR [esp+0xc]\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:[0],ecx\n\t"
        "add esp,0x10\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8875776)
        "mov eax,DWORD PTR [ebp+4]\n\t"
        "add eax,0x4\n\t"
        "push eax\n\t"
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4198496) "\n\t"
        "add esp,8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8875796)
        "mov eax,DWORD PTR [ebp+4]\n\t"
        "add eax,0xc\n\t"
        "push eax\n\t"
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4198496) "\n\t"
        "add esp,8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8875816)
        "mov eax,DWORD PTR [ebp+4]\n\t"
        "add eax,0x14\n\t"
        "push eax\n\t"
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4198496) "\n\t"
        "add esp,8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8875836)
        "mov eax,DWORD PTR [ebp+4]\n\t"
        "add eax,0x1c\n\t"
        "push eax\n\t"
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4198496) "\n\t"
        "add esp,8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8875856)
        "mov eax,offset " NFS_ASM_AT(rdata_008D9D3C, +0x0, 0x008d9d3c) "\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix\n\t"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

template <>
void VisitFields<0x4u, 0x8u, 0xcu, 0x18u, 0x1cu>(
    [[maybe_unused]] void* self, [[maybe_unused]] void* argument) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push -1\n\t"
        "push offset " NFS_ASM_CODE(8876708) "\n\t"
        "mov eax,DWORD PTR fs:[0]\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:[0],esp\n\t"
        "push ecx\n\t"
        "push esi\n\t"
        "mov esi,DWORD PTR [esp+0x18]\n\t"
        "lea ecx,[esi+4]\n\t"
        "push edi\n\t"
        "mov DWORD PTR [esp+0x1c],esi\n\t"
        "mov DWORD PTR [esp+8],ecx\n\t"
        "test ecx,ecx\n\t"
        "mov edi,DWORD PTR [esp+0x20]\n\t"
        "mov DWORD PTR [esp+0x14],0\n\t"
        "je .Lvisit8772a4_next0_%=\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(6098416) "\n\t"
        ".Lvisit8772a4_next0_%=:\n\t"
        "lea ecx,[esi+0x8]\n\t"
        "mov DWORD PTR [esp+8],ecx\n\t"
        "test ecx,ecx\n\t"
        "mov DWORD PTR [esp+0x14],1\n\t"
        "je .Lvisit8772a4_next1_%=\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(6098416) "\n\t"
        ".Lvisit8772a4_next1_%=:\n\t"
        "lea ecx,[esi+0xc]\n\t"
        "mov DWORD PTR [esp+8],ecx\n\t"
        "test ecx,ecx\n\t"
        "mov DWORD PTR [esp+0x14],2\n\t"
        "je .Lvisit8772a4_next2_%=\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(6098416) "\n\t"
        ".Lvisit8772a4_next2_%=:\n\t"
        "lea ecx,[esi+0x18]\n\t"
        "mov DWORD PTR [esp+8],ecx\n\t"
        "test ecx,ecx\n\t"
        "mov DWORD PTR [esp+0x14],3\n\t"
        "je .Lvisit8772a4_next3_%=\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(6098416) "\n\t"
        ".Lvisit8772a4_next3_%=:\n\t"
        "lea ecx,[esi+0x1c]\n\t"
        "mov DWORD PTR [esp+8],ecx\n\t"
        "test ecx,ecx\n\t"
        "mov DWORD PTR [esp+0x14],4\n\t"
        "je .Lvisit8772a4_next4_%=\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(6098416) "\n\t"
        ".Lvisit8772a4_next4_%=:\n\t"
        "mov ecx,DWORD PTR [esp+0xc]\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:[0],ecx\n\t"
        "add esp,0x10\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8876608)
        "mov eax,DWORD PTR [ebp+4]\n\t"
        "add eax,0x4\n\t"
        "push eax\n\t"
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4198496) "\n\t"
        "add esp,8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8876628)
        "mov eax,DWORD PTR [ebp+4]\n\t"
        "add eax,0x8\n\t"
        "push eax\n\t"
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4198496) "\n\t"
        "add esp,8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8876648)
        "mov eax,DWORD PTR [ebp+4]\n\t"
        "add eax,0xc\n\t"
        "push eax\n\t"
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4198496) "\n\t"
        "add esp,8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8876668)
        "mov eax,DWORD PTR [ebp+4]\n\t"
        "add eax,0x18\n\t"
        "push eax\n\t"
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4198496) "\n\t"
        "add esp,8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8876688)
        "mov eax,DWORD PTR [ebp+4]\n\t"
        "add eax,0x1c\n\t"
        "push eax\n\t"
        "mov ecx,DWORD PTR [ebp-0x10]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4198496) "\n\t"
        "add esp,8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8876708)
        "mov eax,offset " NFS_ASM_AT(rdata_008DA0A0, +0x0, 0x008da0a0) "\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix\n\t"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::message

NFS_BIND_CODE(0x00622170, (nfs::message::VisitFields<0x04u, 0x0cu, 0x14u, 0x1cu>));
NFS_DIAGNOSTIC_CODE(0x00622170, (nfs::message::VisitFields<0x04u, 0x0cu, 0x14u, 0x1cu>));
NFS_BIND_CODE(0x00623db0,
            (nfs::message::VisitFields<0x04u, 0x08u, 0x0cu, 0x18u, 0x1cu>));
NFS_DIAGNOSTIC_CODE(0x00623db0,
            (nfs::message::VisitFields<0x04u, 0x08u, 0x0cu, 0x18u, 0x1cu>));

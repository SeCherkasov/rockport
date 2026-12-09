#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// AssignHeliGoal, zAI.obj.

namespace nfs::ai {

// Preserve the actual incoming E+4 hash slot, cached vehicle pointer, and
// dynamic-call register/frame protocol; a private C++ hash local differs.
void NFS_THISCALL AssignHeliGoal_419160([[maybe_unused]] void* self,
                                     [[maybe_unused]] void* vehicle) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax,DWORD PTR [ecx+0xcc]\n\t"  // 0x00419160
        "test eax,eax\n\t"  // 0x00419166
        "jne L_assign_00419160_004191ee_%=\n\t"  // 0x00419168
        "push esi\n\t"  // 0x0041916E
        "mov esi,DWORD PTR [esp+0x8]\n\t"  // 0x0041916F
        "mov ecx,DWORD PTR [esi+0x4]\n\t"  // 0x00419173
        "push edi\n\t"  // 0x00419176
        "push offset " NFS_ASM_CODE(4208384) "\n\t"  // 0x00419177
        "call " NFS_ASM_CODE(6117872) "\n\t"  // 0x0041917C
        "push offset " NFS_ASM_AT(rdata_00891174, +0x0, 0x00891174) "\n\t"  // 0x00419181
        "mov edi,eax\n\t"  // 0x00419186
        "call " NFS_ASM_CODE(6079040) "\n\t"  // 0x00419188
        "add esp,0x4\n\t"  // 0x0041918D
        "lea ecx,[esp+0xc]\n\t"  // 0x00419190
        "mov DWORD PTR [esp+0xc],eax\n\t"  // 0x00419194
        "mov eax,DWORD PTR [edi]\n\t"  // 0x00419198
        "push ecx\n\t"  // 0x0041919A
        "mov ecx,edi\n\t"  // 0x0041919B
        "call DWORD PTR [eax+0xbc]\n\t"  // 0x0041919D
        "test al,al\n\t"  // 0x004191A3
        "jne L_assign_00419160_004191ec_%=\n\t"  // 0x004191A5
        "push ebx\n\t"  // 0x004191A7
        "push offset " NFS_ASM_AT(rdata_00891160, +0x0, 0x00891160) "\n\t"  // 0x004191A8
        "call " NFS_ASM_CODE(6079040) "\n\t"  // 0x004191AD
        "mov edx,DWORD PTR [esi]\n\t"  // 0x004191B2
        "mov DWORD PTR [esp+0x14],eax\n\t"  // 0x004191B4
        "add esp,0x4\n\t"  // 0x004191B8
        "lea eax,[esp+0x10]\n\t"  // 0x004191BB
        "push eax\n\t"  // 0x004191BF
        "mov ecx,esi\n\t"  // 0x004191C0
        "call DWORD PTR [edx+0x48]\n\t"  // 0x004191C2
        "mov edx,DWORD PTR [esi]\n\t"  // 0x004191C5
        "push 0x1\n\t"  // 0x004191C7
        "mov ecx,esi\n\t"  // 0x004191C9
        "call DWORD PTR [edx+0x30]\n\t"  // 0x004191CB
        "mov eax,DWORD PTR [esi]\n\t"  // 0x004191CE
        "mov ebx,DWORD PTR [edi]\n\t"  // 0x004191D0
        "mov ecx,esi\n\t"  // 0x004191D2
        "call DWORD PTR [eax+0x4c]\n\t"  // 0x004191D4
        "push eax\n\t"  // 0x004191D7
        "mov ecx,edi\n\t"  // 0x004191D8
        "call DWORD PTR [ebx+0xbc]\n\t"  // 0x004191DA
        "test al,al\n\t"  // 0x004191E0
        "pop ebx\n\t"  // 0x004191E2
        "jne L_assign_00419160_004191ec_%=\n\t"  // 0x004191E3
        "mov edx,DWORD PTR [esi]\n\t"  // 0x004191E5
        "mov ecx,esi\n\t"  // 0x004191E7
        "call DWORD PTR [edx+0x1c]\n\t"  // 0x004191E9
        "L_assign_00419160_004191ec_%=:\n\t"
        "pop edi\n\t"  // 0x004191EC
        "pop esi\n\t"  // 0x004191ED
        "L_assign_00419160_004191ee_%=:\n\t"
        "ret 0x4\n\t"  // 0x004191EE
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00419160, nfs::ai::AssignHeliGoal_419160);
NFS_DIAGNOSTIC_CODE(0x00419160, nfs::ai::AssignHeliGoal_419160);

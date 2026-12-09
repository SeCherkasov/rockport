#include "game/race/status/race_publication.h"
#include "game/memory/allocation/attribute_allocator.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/native_frame_unwind.h"

namespace nfs::attrib {

extern void ReleaseHeatHandleState0() __asm__(NFS_ASM_CODE(8812928));
extern void ReleaseHeatHandleState1() __asm__(NFS_ASM_CODE(8812943));
extern void ReleaseHeatHandleState2() __asm__(NFS_ASM_CODE(8812958));
extern void ReleaseHeatHandleState3() __asm__(NFS_ASM_CODE(8812973));

namespace {
constexpr platform::NativeCleanupStep kHeatCleanupSteps[] = {
    {-1, &ReleaseHeatHandleState0},
    {-1, &ReleaseHeatHandleState1},
    {-1, &ReleaseHeatHandleState2},
    {-1, &ReleaseHeatHandleState3},
};
constexpr platform::NativeCleanupPlan kHeatCleanupPlan(kHeatCleanupSteps);
}  // namespace

// Preserve the native FS/state frame: an unfinished twenty-byte handle is
// released by its own unwind entry if construction exits through EH.
// The incoming binary32 word is read from its true formal and published raw.
void NFS_THISCALL AIPerpVehicle_SetHeat(void* self, [[maybe_unused]] float level) {
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"  // 0x00409060
        "push offset %c[handler]\n\t"  // native EH handler
        "mov eax,fs:0x0\n\t"  // 0x00409067
        "push eax\n\t"  // 0x0040906D
        "mov DWORD PTR fs:0x0,esp\n\t"  // 0x0040906E
        "push ecx\n\t"  // 0x00409075
        "push ebx\n\t"  // 0x00409076
        "push ebp\n\t"  // 0x00409077
        "push esi\n\t"  // 0x00409078
        "mov esi,ecx\n\t"  // 0x00409079
        "fld DWORD PTR [esi+0x1c]\n\t"  // 0x0040907B
        "push edi\n\t"  // 0x0040907E
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"  // 0x0040907F
        "fld DWORD PTR [esp+0x24]\n\t"  // 0x00409084
        "mov edi,eax\n\t"  // 0x00409088
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"  // 0x0040908A
        "mov ebp,eax\n\t"  // 0x0040908F
        "mov eax,[" NFS_ASM_AT(nfs_race_publication, +0x0, 0x0091e000) "]\n\t"  // 0x00409091
        "test eax,eax\n\t"  // 0x00409096
        "je .Lheat_004090bc_%=\n\t"  // 0x00409098
        "cmp DWORD PTR [eax+0x1960],0x1\n\t"  // 0x0040909A
        "jne .Lheat_004090bc_%=\n\t"  // 0x004090A1
        "mov eax,DWORD PTR [eax+0x1968]\n\t"  // 0x004090A3
        "test eax,eax\n\t"  // 0x004090A9
        "je .Lheat_004090b8_%=\n\t"  // 0x004090AB
        "mov ecx,eax\n\t"  // 0x004090AD
        "call " NFS_ASM_CODE(6274672) "\n\t"  // 0x004090AF
        "test al,al\n\t"  // 0x004090B4
        "jne .Lheat_004090bc_%=\n\t"  // 0x004090B6
        ".Lheat_004090b8_%=:\n\t"
        "mov bl,0x1\n\t"  // 0x004090B8
        "jmp .Lheat_004090be_%=\n\t"  // 0x004090BA
        ".Lheat_004090bc_%=:\n\t"
        "xor bl,bl\n\t"  // 0x004090BC
        ".Lheat_004090be_%=:\n\t"
        "cmp bl,BYTE PTR [esi+0x2e]\n\t"  // 0x004090BE
        "setne al\n\t"  // 0x004090C1
        "cmp ebp,edi\n\t"  // 0x004090C4
        "mov BYTE PTR [esi+0x2e],bl\n\t"  // 0x004090C6
        "jne .Lheat_004090cf_%=\n\t"  // 0x004090C9
        "test al,al\n\t"  // 0x004090CB
        "je .Lheat_00409131_%=\n\t"  // 0x004090CD
        ".Lheat_004090cf_%=:\n\t"
        "mov edi,DWORD PTR [esi+0x40]\n\t"  // 0x004090CF
        "test edi,edi\n\t"  // 0x004090D2
        "je .Lheat_004090f9_%=\n\t"  // 0x004090D4
        "mov ecx,edi\n\t"  // 0x004090D6
        "call " NFS_ASM_CODE(4564016) "\n\t"  // 0x004090D8
        "push 0x0\n\t"  // 0x004090DD
        "push 0x14\n\t"  // 0x004090DF
        "call %P[account]\n\t"  // 0x004090E1
        "mov ecx,DWORD PTR [" NFS_ASM_AT(currentAttributeAllocator, +0x0, 0x008f7ea8) "]\n\t"  // 0x004090E6
        "mov eax,DWORD PTR [ecx]\n\t"  // 0x004090EC
        "add esp,0x8\n\t"  // 0x004090EE
        "push 0x0\n\t"  // 0x004090F1
        "push 0x14\n\t"  // 0x004090F3
        "push edi\n\t"  // 0x004090F5
        "call DWORD PTR [eax+0x4]\n\t"  // 0x004090F6
        ".Lheat_004090f9_%=:\n\t"
        "mov edi,DWORD PTR [esi+0x44]\n\t"  // 0x004090F9
        "test edi,edi\n\t"  // 0x004090FC
        "mov DWORD PTR [esi+0x40],0x0\n\t"  // 0x004090FE
        "je .Lheat_0040912a_%=\n\t"  // 0x00409105
        "mov ecx,edi\n\t"  // 0x00409107
        "call " NFS_ASM_CODE(4564016) "\n\t"  // 0x00409109
        "push 0x0\n\t"  // 0x0040910E
        "push 0x14\n\t"  // 0x00409110
        "call %P[account]\n\t"  // 0x00409112
        "mov ecx,DWORD PTR [" NFS_ASM_AT(currentAttributeAllocator, +0x0, 0x008f7ea8) "]\n\t"  // 0x00409117
        "mov edx,DWORD PTR [ecx]\n\t"  // 0x0040911D
        "add esp,0x8\n\t"  // 0x0040911F
        "push 0x0\n\t"  // 0x00409122
        "push 0x14\n\t"  // 0x00409124
        "push edi\n\t"  // 0x00409126
        "call DWORD PTR [edx+0x4]\n\t"  // 0x00409127
        ".Lheat_0040912a_%=:\n\t"
        "mov DWORD PTR [esi+0x44],0x0\n\t"  // 0x0040912A
        ".Lheat_00409131_%=:\n\t"
        "mov eax,DWORD PTR [esi+0x40]\n\t"  // 0x00409131
        "test eax,eax\n\t"  // 0x00409134
        "jne .Lheat_0040931d_%=\n\t"  // 0x00409136
        "push 0x1\n\t"  // 0x0040913C
        "push 0x14\n\t"  // 0x0040913E
        "dec ebp\n\t"  // 0x00409140
        "call %P[account]\n\t"  // 0x00409141
        "mov ecx,DWORD PTR [" NFS_ASM_AT(currentAttributeAllocator, +0x0, 0x008f7ea8) "]\n\t"  // 0x00409146
        "add esp,0x8\n\t"  // 0x0040914C
        "test bl,bl\n\t"  // 0x0040914F
        "push 0x0\n\t"  // 0x00409151
        "push 0x14\n\t"  // 0x00409153
        "je .Lheat_0040923c_%=\n\t"  // 0x00409155
        "mov eax,DWORD PTR [ecx]\n\t"  // 0x0040915B
        "call DWORD PTR [eax]\n\t"  // 0x0040915D
        "mov edi,eax\n\t"  // 0x0040915F
        "mov DWORD PTR [esp+0x10],edi\n\t"  // 0x00409161
        "test edi,edi\n\t"  // 0x00409165
        "mov DWORD PTR [esp+0x1c],0x0\n\t"  // 0x00409167
        "je .Lheat_0040919b_%=\n\t"  // 0x0040916F
        "mov ecx,DWORD PTR [esi+0x48]\n\t"  // 0x00409171
        "push ebp\n\t"  // 0x00409174
        "push 0x2283ecaf\n\t"  // 0x00409175
        "call " NFS_ASM_CODE(4540432) "\n\t"  // 0x0040917A
        "test eax,eax\n\t"  // 0x0040917F
        "jne .Lheat_0040918d_%=\n\t"  // 0x00409181
        "push 0xc\n\t"  // 0x00409183
        "call " NFS_ASM_CODE(6449584) "\n\t"  // 0x00409185
        "add esp,0x4\n\t"  // 0x0040918A
        ".Lheat_0040918d_%=:\n\t"
        "push 0x0\n\t"  // 0x0040918D
        "push 0x0\n\t"  // 0x0040918F
        "push eax\n\t"  // 0x00409191
        "mov ecx,edi\n\t"  // 0x00409192
        "call " NFS_ASM_CODE(4206096) "\n\t"  // 0x00409194
        "jmp .Lheat_0040919d_%=\n\t"  // 0x00409199
        ".Lheat_0040919b_%=:\n\t"
        "xor eax,eax\n\t"  // 0x0040919B
        ".Lheat_0040919d_%=:\n\t"
        "push 0x1\n\t"  // 0x0040919D
        "push 0x14\n\t"  // 0x0040919F
        "mov DWORD PTR [esp+0x24],0xffffffff\n\t"  // 0x004091A1
        "mov DWORD PTR [esi+0x40],eax\n\t"  // 0x004091A9
        "call %P[account]\n\t"  // 0x004091AC
        "mov ecx,DWORD PTR [" NFS_ASM_AT(currentAttributeAllocator, +0x0, 0x008f7ea8) "]\n\t"  // 0x004091B1
        "mov edx,DWORD PTR [ecx]\n\t"  // 0x004091B7
        "add esp,0x8\n\t"  // 0x004091B9
        "push 0x0\n\t"  // 0x004091BC
        "push 0x14\n\t"  // 0x004091BE
        "call DWORD PTR [edx]\n\t"  // 0x004091C0
        "mov edi,eax\n\t"  // 0x004091C2
        "mov DWORD PTR [esp+0x10],edi\n\t"  // 0x004091C4
        "test edi,edi\n\t"  // 0x004091C8
        "mov DWORD PTR [esp+0x1c],0x1\n\t"  // 0x004091CA
        "je .Lheat_0040921b_%=\n\t"  // 0x004091D2
        "mov ecx,DWORD PTR [esi+0x48]\n\t"  // 0x004091D4
        "push ebp\n\t"  // 0x004091D7
        "push 0xe5332008\n\t"  // 0x004091D8
        "call " NFS_ASM_CODE(4540432) "\n\t"  // 0x004091DD
        "test eax,eax\n\t"  // 0x004091E2
        "jne .Lheat_004091f0_%=\n\t"  // 0x004091E4
        "push 0xc\n\t"  // 0x004091E6
        "call " NFS_ASM_CODE(6449584) "\n\t"  // 0x004091E8
        "add esp,0x4\n\t"  // 0x004091ED
        ".Lheat_004091f0_%=:\n\t"
        "push 0x0\n\t"  // 0x004091F0
        "push 0x0\n\t"  // 0x004091F2
        "push eax\n\t"  // 0x004091F4
        "mov ecx,edi\n\t"  // 0x004091F5
        "call " NFS_ASM_CODE(4549808) "\n\t"  // 0x004091F7
        "mov eax,DWORD PTR [esp+0x24]\n\t"  // 0x004091FC
        "mov DWORD PTR [esi+0x44],edi\n\t"  // 0x00409200
        "pop edi\n\t"  // 0x00409203
        "mov DWORD PTR [esi+0x1c],eax\n\t"  // 0x00409204
        "pop esi\n\t"  // 0x00409207
        "pop ebp\n\t"  // 0x00409208
        "pop ebx\n\t"  // 0x00409209
        "mov ecx,DWORD PTR [esp+0x4]\n\t"  // 0x0040920A
        "mov DWORD PTR fs:0x0,ecx\n\t"  // 0x0040920E
        "add esp,0x10\n\t"  // 0x00409215
        "ret 0x4\n\t"  // 0x00409218
        ".Lheat_0040921b_%=:\n\t"
        "mov eax,DWORD PTR [esp+0x24]\n\t"  // 0x0040921B
        "xor edi,edi\n\t"  // 0x0040921F
        "mov DWORD PTR [esi+0x44],edi\n\t"  // 0x00409221
        "pop edi\n\t"  // 0x00409224
        "mov DWORD PTR [esi+0x1c],eax\n\t"  // 0x00409225
        "pop esi\n\t"  // 0x00409228
        "pop ebp\n\t"  // 0x00409229
        "pop ebx\n\t"  // 0x0040922A
        "mov ecx,DWORD PTR [esp+0x4]\n\t"  // 0x0040922B
        "mov DWORD PTR fs:0x0,ecx\n\t"  // 0x0040922F
        "add esp,0x10\n\t"  // 0x00409236
        "ret 0x4\n\t"  // 0x00409239
        ".Lheat_0040923c_%=:\n\t"
        "mov edx,DWORD PTR [ecx]\n\t"  // 0x0040923C
        "call DWORD PTR [edx]\n\t"  // 0x0040923E
        "mov edi,eax\n\t"  // 0x00409240
        "mov DWORD PTR [esp+0x10],edi\n\t"  // 0x00409242
        "test edi,edi\n\t"  // 0x00409246
        "mov DWORD PTR [esp+0x1c],0x2\n\t"  // 0x00409248
        "je .Lheat_0040927c_%=\n\t"  // 0x00409250
        "mov ecx,DWORD PTR [esi+0x48]\n\t"  // 0x00409252
        "push ebp\n\t"  // 0x00409255
        "push 0xd4b0cc11\n\t"  // 0x00409256
        "call " NFS_ASM_CODE(4540432) "\n\t"  // 0x0040925B
        "test eax,eax\n\t"  // 0x00409260
        "jne .Lheat_0040926e_%=\n\t"  // 0x00409262
        "push 0xc\n\t"  // 0x00409264
        "call " NFS_ASM_CODE(6449584) "\n\t"  // 0x00409266
        "add esp,0x4\n\t"  // 0x0040926B
        ".Lheat_0040926e_%=:\n\t"
        "push 0x0\n\t"  // 0x0040926E
        "push 0x0\n\t"  // 0x00409270
        "push eax\n\t"  // 0x00409272
        "mov ecx,edi\n\t"  // 0x00409273
        "call " NFS_ASM_CODE(4206096) "\n\t"  // 0x00409275
        "jmp .Lheat_0040927e_%=\n\t"  // 0x0040927A
        ".Lheat_0040927c_%=:\n\t"
        "xor eax,eax\n\t"  // 0x0040927C
        ".Lheat_0040927e_%=:\n\t"
        "push 0x1\n\t"  // 0x0040927E
        "push 0x14\n\t"  // 0x00409280
        "mov DWORD PTR [esp+0x24],0xffffffff\n\t"  // 0x00409282
        "mov DWORD PTR [esi+0x40],eax\n\t"  // 0x0040928A
        "call %P[account]\n\t"  // 0x0040928D
        "mov ecx,DWORD PTR [" NFS_ASM_AT(currentAttributeAllocator, +0x0, 0x008f7ea8) "]\n\t"  // 0x00409292
        "mov eax,DWORD PTR [ecx]\n\t"  // 0x00409298
        "add esp,0x8\n\t"  // 0x0040929A
        "push 0x0\n\t"  // 0x0040929D
        "push 0x14\n\t"  // 0x0040929F
        "call DWORD PTR [eax]\n\t"  // 0x004092A1
        "mov edi,eax\n\t"  // 0x004092A3
        "mov DWORD PTR [esp+0x10],edi\n\t"  // 0x004092A5
        "test edi,edi\n\t"  // 0x004092A9
        "mov DWORD PTR [esp+0x1c],0x3\n\t"  // 0x004092AB
        "je .Lheat_004092fc_%=\n\t"  // 0x004092B3
        "mov ecx,DWORD PTR [esi+0x48]\n\t"  // 0x004092B5
        "push ebp\n\t"  // 0x004092B8
        "push 0xf3918f68\n\t"  // 0x004092B9
        "call " NFS_ASM_CODE(4540432) "\n\t"  // 0x004092BE
        "test eax,eax\n\t"  // 0x004092C3
        "jne .Lheat_004092d1_%=\n\t"  // 0x004092C5
        "push 0xc\n\t"  // 0x004092C7
        "call " NFS_ASM_CODE(6449584) "\n\t"  // 0x004092C9
        "add esp,0x4\n\t"  // 0x004092CE
        ".Lheat_004092d1_%=:\n\t"
        "push 0x0\n\t"  // 0x004092D1
        "push 0x0\n\t"  // 0x004092D3
        "push eax\n\t"  // 0x004092D5
        "mov ecx,edi\n\t"  // 0x004092D6
        "call " NFS_ASM_CODE(4549808) "\n\t"  // 0x004092D8
        "mov ecx,DWORD PTR [esp+0x24]\n\t"  // 0x004092DD
        "mov DWORD PTR [esi+0x44],edi\n\t"  // 0x004092E1
        "pop edi\n\t"  // 0x004092E4
        "mov DWORD PTR [esi+0x1c],ecx\n\t"  // 0x004092E5
        "pop esi\n\t"  // 0x004092E8
        "pop ebp\n\t"  // 0x004092E9
        "pop ebx\n\t"  // 0x004092EA
        "mov ecx,DWORD PTR [esp+0x4]\n\t"  // 0x004092EB
        "mov DWORD PTR fs:0x0,ecx\n\t"  // 0x004092EF
        "add esp,0x10\n\t"  // 0x004092F6
        "ret 0x4\n\t"  // 0x004092F9
        ".Lheat_004092fc_%=:\n\t"
        "mov ecx,DWORD PTR [esp+0x24]\n\t"  // 0x004092FC
        "xor edi,edi\n\t"  // 0x00409300
        "mov DWORD PTR [esi+0x44],edi\n\t"  // 0x00409302
        "pop edi\n\t"  // 0x00409305
        "mov DWORD PTR [esi+0x1c],ecx\n\t"  // 0x00409306
        "pop esi\n\t"  // 0x00409309
        "pop ebp\n\t"  // 0x0040930A
        "pop ebx\n\t"  // 0x0040930B
        "mov ecx,DWORD PTR [esp+0x4]\n\t"  // 0x0040930C
        "mov DWORD PTR fs:0x0,ecx\n\t"  // 0x00409310
        "add esp,0x10\n\t"  // 0x00409317
        "ret 0x4\n\t"  // 0x0040931A
        ".Lheat_0040931d_%=:\n\t"
        "mov edx,DWORD PTR [esp+0x24]\n\t"  // 0x0040931D
        "mov ecx,DWORD PTR [esp+0x14]\n\t"  // 0x00409321
        "pop edi\n\t"  // 0x00409325
        "mov DWORD PTR [esi+0x1c],edx\n\t"  // 0x00409326
        "pop esi\n\t"  // 0x00409329
        "pop ebp\n\t"  // 0x0040932A
        "pop ebx\n\t"  // 0x0040932B
        "mov DWORD PTR fs:0x0,ecx\n\t"  // 0x0040932C
        "add esp,0x10\n\t"  // 0x00409333
        "ret 0x4\n\t"  // 0x00409336
        NFS_ASM_ENTRY(8812928)  // own unwind state cleanup
        "push 0x14\n\t"
        "mov eax,DWORD PTR [ebp-0x10]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4205952) "\n\t"
        "add esp,0x8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8812943)  // own unwind state cleanup
        "push 0x14\n\t"
        "mov eax,DWORD PTR [ebp-0x10]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4207872) "\n\t"
        "add esp,0x8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8812958)  // own unwind state cleanup
        "push 0x14\n\t"
        "mov eax,DWORD PTR [ebp-0x10]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4205952) "\n\t"
        "add esp,0x8\n\t"
        "ret\n\t"
        NFS_ASM_ENTRY(8812973)  // own unwind state cleanup
        "push 0x14\n\t"
        "mov eax,DWORD PTR [ebp-0x10]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4207872) "\n\t"
        "add esp,0x8\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        : [handler] "i"(&platform::NativeCleanupHandler<kHeatCleanupPlan>),
          [account] "i" (&::nfs::memory::AttributeAllocation::AdjustAccountedBytes)
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00409060, nfs::attrib::AIPerpVehicle_SetHeat);
NFS_DIAGNOSTIC_CODE(0x00409060, nfs::attrib::AIPerpVehicle_SetHeat);

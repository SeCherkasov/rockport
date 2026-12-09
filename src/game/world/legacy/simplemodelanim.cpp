#include "game/time/published_clock_ticks.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "core/field.h"
#include "game/world/legacy/simple_model_animation_axes.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// SimpleModelAnim, zWorld.obj.

// zWorld.obj bodies from 0x00730000 to 0x0074FFFF.

namespace nfs::world {

constinit SimpleModelAnimationAxisTable simpleModelAnimationAxisTable = {
    {0u, 0x2u, {}, 50.0f, 0.0f, 0.0f},
    {0u, 0x4u, {}, 50.0f, 0.0f, 0.0f},
};

void PublishSimpleModelAnimationTimes() {
    auto& [first, second] = SimpleModelAnimationAxes();
    // Both stores consume the same wide product; the first leaves ST0 live.
    asm volatile(
        "fildl " NFS_ASM_AT(publishedWorldClockTicks, +0x0, 0x00925ae8) "\n\t"
        "fmuls " NFS_ASM_AT(sharedQuarterMillisecond, +0x0, 0x00890984) "\n\t"
        "fsts %[first]\n\t"
        "fstps %[second]"
        : [first] "=m"(first.previousTime), [second] "=m"(second.previousTime)
        :
        : "st", "memory");
}

// 0x0073D3C0, 286 bytes. Spins the parts of a model: for each of the two
// 0x14-byte entries of the table whose speed float sits at 0x00904B50 (id
// at -0xC, axis bits at -0x8), when the id equals the part's +0x10 (second
// stack word) the model's pivot matrix (0x004FB7D0 on the first stack word)
// is brought into the frame of the third (copy 0x00444FE0, invert
// 0x0045E300, multiply 0x006BD900), turned about X, Y and/or Z (bits 1, 2,
// 4; 0x006BDBB0, 0x006BDC60, 0x006BDD20) by the speed times [0x00893348]
// truncated through _ftol and divided by 360, and carried back (0x006BD900
// with the third word as both product and first factor). Cdecl, three stack
// words, bare `ret`.
void Spin_73d3c0([[maybe_unused]] void* model, [[maybe_unused]] void* part, [[maybe_unused]] void* frame) {
    // Preserve the original frame, true incoming scratch words, x87 order,
    // status masks and direct wide CRT/callee boundaries.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ebp\n\t"
        "mov ebp,esp\n\t"
        "and esp,0xfffffff0\n\t"
        "sub esp,0x44\n\t"
        "push ebx\n\t"
        "mov ebx,DWORD PTR [ebp+0x10]\n\t"
        "push esi\n\t"
        "push edi\n\t"
        "mov edi, OFFSET FLAT:" NFS_ASM_AT(simple_model_animation_axes, +0xc, 0x00904b50) "\n\t"  // 0x00904B50
        "mov DWORD PTR [esp+0xc],0x2\n\t"
        "lea esp,[esp+0x0]\n\t"
        "L_0073d3e0_%=:\n\t"
        "mov eax,DWORD PTR [ebp+0xc]\n\t"
        "mov ecx,DWORD PTR [eax+0x10]\n\t"
        "cmp ecx,DWORD PTR [edi-0xc]\n\t"
        "jne L_0073d4c5_%=\n\t"
        "mov ecx,DWORD PTR [ebp+0x8]\n\t"
        "call " NFS_ASM_CODE(5224400) "\n\t"  // 0x004FB7D0
        "lea edx,[esp+0x10]\n\t"
        "push ebx\n\t"
        "push edx\n\t"
        "mov esi,eax\n\t"
        "call " NFS_ASM_CODE(4476896) "\n\t"  // 0x00444FE0
        "lea eax,[esp+0x18]\n\t"
        "push eax\n\t"
        "mov ecx,eax\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4580096) "\n\t"  // 0x0045E300
        "lea edx,[esp+0x20]\n\t"
        "push edx\n\t"
        "push ebx\n\t"
        "push esi\n\t"
        "call " NFS_ASM_CODE(7067904) "\n\t"  // 0x006BD900
        "mov al,BYTE PTR [edi-0x8]\n\t"
        "add esp,0x1c\n\t"
        "test al,0x1\n\t"
        "je L_0073d454_%=\n\t"
        "fld DWORD PTR [edi]\n\t"
        "fmul DWORD PTR [" NFS_FIXED_POINT16_SCALE_ASM "]\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"  // 0x007C4B80
        "mov ecx,eax\n\t"
        "mov eax,0xb60b60b7\n\t"
        "imul ecx\n\t"
        "add edx,ecx\n\t"
        "sar edx,0x8\n\t"
        "mov eax,edx\n\t"
        "shr eax,0x1f\n\t"
        "add eax,edx\n\t"
        "push eax\n\t"
        "push esi\n\t"
        "push esi\n\t"
        "call " NFS_ASM_CODE(7068592) "\n\t"  // 0x006BDBB0
        "add esp,0xc\n\t"
        "L_0073d454_%=:\n\t"
        "test BYTE PTR [edi-0x8],0x2\n\t"
        "je L_0073d487_%=\n\t"
        "fld DWORD PTR [edi]\n\t"
        "fmul DWORD PTR [" NFS_FIXED_POINT16_SCALE_ASM "]\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"  // 0x007C4B80
        "mov ecx,eax\n\t"
        "mov eax,0xb60b60b7\n\t"
        "imul ecx\n\t"
        "add edx,ecx\n\t"
        "sar edx,0x8\n\t"
        "mov ecx,edx\n\t"
        "shr ecx,0x1f\n\t"
        "add ecx,edx\n\t"
        "push ecx\n\t"
        "push esi\n\t"
        "push esi\n\t"
        "call " NFS_ASM_CODE(7068768) "\n\t"  // 0x006BDC60
        "add esp,0xc\n\t"
        "L_0073d487_%=:\n\t"
        "test BYTE PTR [edi-0x8],0x4\n\t"
        "je L_0073d4ba_%=\n\t"
        "fld DWORD PTR [edi]\n\t"
        "fmul DWORD PTR [" NFS_FIXED_POINT16_SCALE_ASM "]\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"  // 0x007C4B80
        "mov ecx,eax\n\t"
        "mov eax,0xb60b60b7\n\t"
        "imul ecx\n\t"
        "add edx,ecx\n\t"
        "sar edx,0x8\n\t"
        "mov eax,edx\n\t"
        "shr eax,0x1f\n\t"
        "add eax,edx\n\t"
        "push eax\n\t"
        "push esi\n\t"
        "push esi\n\t"
        "call " NFS_ASM_CODE(7068960) "\n\t"  // 0x006BDD20
        "add esp,0xc\n\t"
        "L_0073d4ba_%=:\n\t"
        "push ebx\n\t"
        "push esi\n\t"
        "push ebx\n\t"
        "call " NFS_ASM_CODE(7067904) "\n\t"  // 0x006BD900
        "add esp,0xc\n\t"
        "L_0073d4c5_%=:\n\t"
        "mov eax,DWORD PTR [esp+0xc]\n\t"
        "add edi,0x14\n\t"
        "dec eax\n\t"
        "mov DWORD PTR [esp+0xc],eax\n\t"
        "jne L_0073d3e0_%=\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "pop ebx\n\t"
        "mov esp,ebp\n\t"
        "pop ebp\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0073d300, nfs::world::PublishSimpleModelAnimationTimes);
NFS_DIAGNOSTIC_CODE(0x0073d300, nfs::world::PublishSimpleModelAnimationTimes);
NFS_BIND_CODE(0x0073d3c0, nfs::world::Spin_73d3c0);
NFS_DIAGNOSTIC_CODE(0x0073d3c0, nfs::world::Spin_73d3c0);

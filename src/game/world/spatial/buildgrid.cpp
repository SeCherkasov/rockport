#include "game/memory/runtime_memory.h"
#include "game/world/collision/collision_world_publication.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/collision/navigation_cleanup_metadata.h"

namespace nfs::world {

void ReleaseBuildGridFirstAllocation() __asm__("nfs_code_8922368");
void ReleaseBuildGridSecondAllocation() __asm__("nfs_code_8922388");

namespace {
constexpr platform::NativeCleanupStep kBuildGridUnwindSteps[] = {
    {-1, &ReleaseBuildGridFirstAllocation},
    {-1, &ReleaseBuildGridSecondAllocation},
};
[[gnu::used]] constinit const detail::NavigationCleanupMetadata kBuildGridCleanup
    __asm__("nfs_build_grid_cleanup") = {platform::NativeCleanupPlan(kBuildGridUnwindSteps)};
}  // namespace

// 0x00789650: cdecl two words, bare RET. Cache the original first word
// before allocation; both constructor branches use its true stack slot
// for ownership cleanup. The allocation-null branches remain unchanged.
// Native FS/state, REP16, ordered FP11 and all publications stay together.

void BuildGrid_789650([[maybe_unused]] int first, [[maybe_unused]] int second) {
    // The true first argument is the allocation-owner slot for both unwind states.
    // Keep the original allocation-null branch and all publication/FP ordering.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"  // 0x00789650
        "push offset " NFS_ASM_CODE(8922408) "\n\t"  // 0x00789652
        "mov eax,fs:0x0\n\t"  // 0x00789657
        "push eax\n\t"  // 0x0078965D
        "mov DWORD PTR fs:0x0,esp\n\t"  // 0x0078965E
        "sub esp,0x4c\n\t"  // 0x00789665
        "push esi\n\t"  // 0x00789668
        "push edi\n\t"  // 0x00789669
        "mov edi,DWORD PTR [esp+0x64]\n\t"  // 0x0078966A
        "push 0x3c\n\t"  // 0x0078966E
        "xor esi,esi\n\t"  // 0x00789670
        "call " NFS_ASM_CODE(6630096) "\n\t"  // 0x00789672
        "add esp,0x4\n\t"  // 0x00789677
        "cmp edi,esi\n\t"  // 0x0078967A
        "mov DWORD PTR [esp+0x64],eax\n\t"  // 0x0078967C
        "jne L_grid_007896cb_%=" "\n\t"  // 0x00789680
        "cmp eax,esi\n\t"  // 0x00789682
        "mov DWORD PTR [esp+0x5c],esi\n\t"  // 0x00789684
        "je L_grid_00789693_%=" "\n\t"  // 0x00789688
        "mov ecx,eax\n\t"  // 0x0078968A
        "call " NFS_ASM_CODE(7902240) "\n\t"  // 0x0078968C
        "jmp L_grid_00789695_%=" "\n\t"  // 0x00789691
        "L_grid_00789693_%=:\n\t"
        "xor eax,eax\n\t"  // 0x00789693
        "L_grid_00789695_%=:\n\t"
        "mov DWORD PTR [esp+0x5c],0xffffffff\n\t"  // 0x00789695
        "mov DWORD PTR ds:" NFS_ASM_AT(nfs_world_collision_publication, +0x00, 0x009b3890) ",eax\n\t"  // 0x0078969D
        "call " NFS_ASM_CODE(7901376) "\n\t"  // 0x007896A2
        "push esi\n\t"  // 0x007896A7
        "call " NFS_ASM_CODE(7786160) "\n\t"  // 0x007896A8
        "add esp,0x4\n\t"  // 0x007896AD
        "mov ecx,offset " NFS_ASM_AT(nfs_world_collision_grid_nodes, +0x0, 0x009b3930) "\n\t"  // 0x007896B0
        "call " NFS_ASM_CODE(7803168) "\n\t"  // 0x007896B5
        "pop edi\n\t"  // 0x007896BA
        "pop esi\n\t"  // 0x007896BB
        "mov ecx,DWORD PTR [esp+0x4c]\n\t"  // 0x007896BC
        "mov DWORD PTR fs:0x0,ecx\n\t"  // 0x007896C0
        "add esp,0x58\n\t"  // 0x007896C7
        "ret\n\t"  // 0x007896CA
        "L_grid_007896cb_%=:\n\t"
        "cmp eax,esi\n\t"  // 0x007896CB
        "mov DWORD PTR [esp+0x5c],0x1\n\t"  // 0x007896CD
        "je L_grid_007896e0_%=" "\n\t"  // 0x007896D5
        "mov ecx,eax\n\t"  // 0x007896D7
        "call " NFS_ASM_CODE(7902240) "\n\t"  // 0x007896D9
        "jmp L_grid_007896e2_%=" "\n\t"  // 0x007896DE
        "L_grid_007896e0_%=:\n\t"
        "xor eax,eax\n\t"  // 0x007896E0
        "L_grid_007896e2_%=:\n\t"
        "cmp DWORD PTR [esp+0x68],esi\n\t"  // 0x007896E2
        "mov DWORD PTR [esp+0x5c],0xffffffff\n\t"  // 0x007896E6
        "mov DWORD PTR ds:" NFS_ASM_AT(nfs_world_collision_publication, +0x00, 0x009b3890) ",eax\n\t"  // 0x007896EE
        "jne L_grid_00789704_%=" "\n\t"  // 0x007896F3
        "mov DWORD PTR [eax+0x34],esi\n\t"  // 0x007896F5
        "mov DWORD PTR ds:" NFS_ASM_AT(nfs_world_collision_publication, +0x0c, 0x009b389c) ",esi\n\t"  // 0x007896F8
        "mov DWORD PTR ds:" NFS_ASM_AT(nfs_world_collision_publication, +0x08, 0x009b3898) ",esi\n\t"  // 0x007896FE
        "L_grid_00789704_%=:\n\t"
        "push ebp\n\t"  // 0x00789704
        "call " NFS_ASM_CODE(7901376) "\n\t"  // 0x00789705
        "push edi\n\t"  // 0x0078970A
        "call " NFS_ASM_CODE(7786160) "\n\t"  // 0x0078970B
        "add esp,0x4\n\t"  // 0x00789710
        "mov eax,DWORD PTR ds:" NFS_ASM_AT(bss_009A3A04, +0x0, 0x009a3a04) "\n\t"  // 0x00722450, region count
        "mov ebp,eax\n\t"  // 0x00789718
        "cmp ebp,esi\n\t"  // 0x0078971A
        "je L_grid_0078978a_%=" "\n\t"  // 0x0078971C
        "push ebx\n\t"  // 0x0078971E
        "nop\n\t"  // 0x0078971F
        "L_grid_00789720_%=:\n\t"
        "dec ebp\n\t"  // 0x00789720
        "push ebp\n\t"  // 0x00789721
        "call " NFS_ASM_CODE(7480416) "\n\t"  // 0x00789722
        "mov ebx,eax\n\t"  // 0x00789727
        "lea eax,[ebx+0x10]\n\t"  // 0x00789729
        "mov esi,eax\n\t"  // 0x0078972C
        "push eax\n\t"  // 0x0078972E
        "lea eax,[esp+0x24]\n\t"  // 0x0078972F
        "mov ecx,0x10\n\t"  // 0x00789733
        "lea edi,[esp+0x24]\n\t"  // 0x00789738
        "push eax\n\t"  // 0x0078973C
        "rep movsd\n\t"  // 0x0078973D
        "call " NFS_ASM_CODE(4579744) "\n\t"  // 0x0078973F
        "mov ecx,DWORD PTR [ebx+0x50]\n\t"  // 0x00789744
        "fld DWORD PTR [ebx+0x54]\n\t"  // 0x00789747
        "add esp,0xc\n\t"  // 0x0078974A
        "fchs\n\t"  // 0x0078974D
        "mov DWORD PTR [esp+0x18],ecx\n\t"  // 0x0078974F
        "fld DWORD PTR [ebx+0x58]\n\t"  // 0x00789753
        "mov ecx,DWORD PTR ds:" NFS_ASM_AT(nfs_world_collision_publication, +0x00, 0x009b3890) "\n\t"  // 0x00789756
        "fxch st(1)\n\t"  // 0x0078975C
        "push 0x0\n\t"  // 0x0078975E
        "fabs\n\t"  // 0x00789760
        "fstp DWORD PTR [esp+0x14]\n\t"  // 0x00789762
        "lea edx,[esp+0x20]\n\t"  // 0x00789766
        "push edx\n\t"  // 0x0078976A
        "fabs\n\t"  // 0x0078976B
        "lea eax,[esp+0x18]\n\t"  // 0x0078976D
        "fstp DWORD PTR [esp+0x1c]\n\t"  // 0x00789771
        "fld DWORD PTR [esp+0x20]\n\t"  // 0x00789775
        "push eax\n\t"  // 0x00789779
        "fabs\n\t"  // 0x0078977A
        "fstp DWORD PTR [esp+0x24]\n\t"  // 0x0078977C
        "call " NFS_ASM_CODE(7879088) "\n\t"  // 0x00789780
        "test ebp,ebp\n\t"  // 0x00789785
        "jne L_grid_00789720_%=" "\n\t"  // 0x00789787
        "pop ebx\n\t"  // 0x00789789
        "L_grid_0078978a_%=:\n\t"
        "mov ecx,DWORD PTR [esp+0x58]\n\t"  // 0x0078978A
        "pop ebp\n\t"  // 0x0078978E
        "pop edi\n\t"  // 0x0078978F
        "pop esi\n\t"  // 0x00789790
        "mov DWORD PTR fs:0x0,ecx\n\t"  // 0x00789791
        "add esp,0x58\n\t"  // 0x00789798
        "ret\n\t"  // 0x0078979B
        NFS_ASM_ENTRY(8922368)  // 0x00882500
        "push 0x0\n\t"  // 0x00882500
        "push offset " NFS_ASM_AT(rdata_008B5DDC, +0x0, 0x008b5ddc) "\n\t"  // 0x00882502
        "mov eax,DWORD PTR [ebp+0x4]\n\t"  // 0x00882507
        "push eax\n\t"  // 0x0088250A
        "call %P[releaseRuntime]\n\t"  // 0x0088250B
        "add esp,0xc\n\t"  // 0x00882510
        "ret\n\t"  // 0x00882513
        NFS_ASM_ENTRY(8922388)  // 0x00882514
        "push 0x0\n\t"  // 0x00882514
        "push offset " NFS_ASM_AT(rdata_008B5DDC, +0x0, 0x008b5ddc) "\n\t"  // 0x00882516
        "mov eax,DWORD PTR [ebp+0x4]\n\t"  // 0x0088251B
        "push eax\n\t"  // 0x0088251E
        "call %P[releaseRuntime]\n\t"  // 0x0088251F
        "add esp,0xc\n\t"  // 0x00882524
        "ret\n\t"  // 0x00882527
        NFS_ASM_ENTRY(8922408)  // 0x00882528
        "mov eax,offset " NFS_ASM_AT(nfs_build_grid_cleanup, +0x0, 0x008e65bc) "\n\t"  // 0x00882528
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"  // 0x0088252D
        ".att_syntax prefix\n\t"
        :
        : [releaseRuntime] "i"(&::nfs::memory::runtime::Release)
        : "eax", "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00789650, nfs::world::BuildGrid_789650);
NFS_DIAGNOSTIC_CODE(0x00789650, nfs::world::BuildGrid_789650);

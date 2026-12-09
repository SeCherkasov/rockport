#include "game/memory/pools/fast_memory.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/world/collision/collision_world_publication.h"
#include "game/memory/runtime_memory.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/collision/navigation_cleanup_metadata.h"

namespace nfs::world {

void ReleaseConstructGridSearchFirstAllocation() __asm__("nfs_code_8922304");
void ReleaseConstructGridSearchSecondAllocation() __asm__("nfs_code_8922324");

namespace {
constexpr platform::NativeCleanupStep kConstructGridSearchUnwindSteps[] = {
    {-1, &ReleaseConstructGridSearchFirstAllocation},
    {-1, &ReleaseConstructGridSearchSecondAllocation},
};
[[gnu::used]] constinit const detail::NavigationCleanupMetadata kConstructGridSearchCleanup
    __asm__("nfs_grid_search_constructor_cleanup") = {platform::NativeCleanupPlan(kConstructGridSearchUnwindSteps)};
}  // namespace

// 0x00786750 (WWorldPos::FindClosestFaceInternal in the reference map).
// Thiscall (self, instances, point, keep), `ret 0xC`, answers a byte. The
// probe counter +0x32 steps; the point is copied with y raised by +0x34
// (narrowed as the original stores it). While the face is valid (bit 0
// of +0x30), the point lies in it (0x00762D00) and `keep` is set, the
// answer is 0 and nothing else happens. With a list of instances given,
// the closest face is searched in them (0x00778F80); without, a list is
// gathered by a stack collision manager {0, 3} (0x00783D70, room for
// 0x10 reserved first by 0x0077FDF0), searched, and its storage handed
// back to gFastMem by capacity. Either way the answer is 1. The EH frame
// only unwinds the list.

unsigned char NFS_THISCALL FindClosestFace_786750(
    [[maybe_unused]] void* self, [[maybe_unused]] void* instances,
    [[maybe_unused]] const float* point, [[maybe_unused]] unsigned char keep) {
    // Preserve the complete MSVC frame, ordered probe publication and
    // partial AL reply together with the original cleanup and handler entries.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"  // 0x00786750
        "push offset " NFS_ASM_CODE(8921608) "\n\t"  // 0x00786752
        "mov eax,fs:0x0\n\t"  // 0x00786757
        "push eax\n\t"  // 0x0078675D
        "mov DWORD PTR fs:0x0,esp\n\t"  // 0x0078675E
        "sub esp,0x24\n\t"  // 0x00786765
        "mov eax,DWORD PTR [esp+0x38]\n\t"  // 0x00786768
        "push ebx\n\t"  // 0x0078676C
        "push esi\n\t"  // 0x0078676D
        "mov esi,ecx\n\t"  // 0x0078676E
        "inc WORD PTR [esi+0x32]\n\t"  // 0x00786770
        "mov ecx,DWORD PTR [eax]\n\t"  // 0x00786774
        "mov edx,DWORD PTR [eax+0x4]\n\t"  // 0x00786776
        "mov eax,DWORD PTR [eax+0x8]\n\t"  // 0x00786779
        "mov DWORD PTR [esp+0x14],edx\n\t"  // 0x0078677C
        "fld DWORD PTR [esp+0x14]\n\t"  // 0x00786780
        "fadd DWORD PTR [esi+0x34]\n\t"  // 0x00786784
        "mov DWORD PTR [esp+0x18],eax\n\t"  // 0x00786787
        "mov al,BYTE PTR [esi+0x30]\n\t"  // 0x0078678B
        "xor ebx,ebx\n\t"  // 0x0078678E
        "test al,0x1\n\t"  // 0x00786790
        "fstp DWORD PTR [esp+0x14]\n\t"  // 0x00786792
        "mov DWORD PTR [esp+0x10],ecx\n\t"  // 0x00786796
        "je L_closest_007867c9_%=\n\t"  // 0x0078679A
        "lea ecx,[esp+0x10]\n\t"  // 0x0078679C
        "push esi\n\t"  // 0x007867A0
        "push ecx\n\t"  // 0x007867A1
        "call " NFS_ASM_CODE(7744768) "\n\t"  // 0x007867A2
        "add esp,0x8\n\t"  // 0x007867A7
        "test al,al\n\t"  // 0x007867AA
        "je L_closest_007867c9_%=\n\t"  // 0x007867AC
        "cmp BYTE PTR [esp+0x44],bl\n\t"  // 0x007867AE
        "je L_closest_007867c9_%=\n\t"  // 0x007867B2
        "pop esi\n\t"  // 0x007867B4
        "xor al,al\n\t"  // 0x007867B5
        "pop ebx\n\t"  // 0x007867B7
        "mov ecx,DWORD PTR [esp+0x24]\n\t"  // 0x007867B8
        "mov DWORD PTR fs:0x0,ecx\n\t"  // 0x007867BC
        "add esp,0x30\n\t"  // 0x007867C3
        "ret 0xc\n\t"  // 0x007867C6
        "L_closest_007867c9_%=:\n\t"
        "mov eax,DWORD PTR [esp+0x3c]\n\t"  // 0x007867C9
        "cmp eax,ebx\n\t"  // 0x007867CD
        "je L_closest_007867f3_%=\n\t"  // 0x007867CF
        "lea edx,[esp+0x10]\n\t"  // 0x007867D1
        "push edx\n\t"  // 0x007867D5
        "push eax\n\t"  // 0x007867D6
        "mov ecx,esi\n\t"  // 0x007867D7
        "call " NFS_ASM_CODE(7835520) "\n\t"  // 0x007867D9
        "pop esi\n\t"  // 0x007867DE
        "mov al,0x1\n\t"  // 0x007867DF
        "pop ebx\n\t"  // 0x007867E1
        "mov ecx,DWORD PTR [esp+0x24]\n\t"  // 0x007867E2
        "mov DWORD PTR fs:0x0,ecx\n\t"  // 0x007867E6
        "add esp,0x30\n\t"  // 0x007867ED
        "ret 0xc\n\t"  // 0x007867F0
        "L_closest_007867f3_%=:\n\t"
        "mov DWORD PTR [esp+0x20],ebx\n\t"  // 0x007867F3
        "mov DWORD PTR [esp+0x24],ebx\n\t"  // 0x007867F7
        "mov DWORD PTR [esp+0x28],ebx\n\t"  // 0x007867FB
        "push 0x10\n\t"  // 0x007867FF
        "lea ecx,[esp+0x20]\n\t"  // 0x00786801
        "mov DWORD PTR [esp+0x38],ebx\n\t"  // 0x00786805
        "call " NFS_ASM_CODE(7863792) "\n\t"  // 0x00786809
        "push 0x1\n\t"  // 0x0078680E
        "push ebx\n\t"  // 0x00786810
        "lea eax,[esp+0x18]\n\t"  // 0x00786811
        "push eax\n\t"  // 0x00786815
        "lea ecx,[esp+0x28]\n\t"  // 0x00786816
        "push ecx\n\t"  // 0x0078681A
        "lea ecx,[esp+0x18]\n\t"  // 0x0078681B
        "mov DWORD PTR [esp+0x18],ebx\n\t"  // 0x0078681F
        "mov DWORD PTR [esp+0x1c],0x3\n\t"  // 0x00786823
        "call %P[gatherInstances]\n\t"  // 0x0078682B
        "lea edx,[esp+0x10]\n\t"  // 0x00786830
        "push edx\n\t"  // 0x00786834
        "lea eax,[esp+0x20]\n\t"  // 0x00786835
        "push eax\n\t"  // 0x00786839
        "mov ecx,esi\n\t"  // 0x0078683A
        "call " NFS_ASM_CODE(7835520) "\n\t"  // 0x0078683C
        "mov eax,DWORD PTR [esp+0x20]\n\t"  // 0x00786841
        "cmp eax,ebx\n\t"  // 0x00786845
        "mov DWORD PTR [esp+0x34],0xffffffff\n\t"  // 0x00786847
        "je L_closest_0078686a_%=\n\t"  // 0x0078684F
        "mov ecx,DWORD PTR [esp+0x28]\n\t"  // 0x00786851
        "sub ecx,eax\n\t"  // 0x00786855
        "sar ecx,0x2\n\t"  // 0x00786857
        "push ebx\n\t"  // 0x0078685A
        "shl ecx,0x2\n\t"  // 0x0078685B
        "push ecx\n\t"  // 0x0078685E
        "push eax\n\t"  // 0x0078685F
        "mov ecx,offset " NFS_ASM_AT(fastMemoryPool, +0x0, 0x00925b30) "\n\t"  // 0x00786860
        "call " NFS_ASM_CODE(6095728) "\n\t"  // 0x00786865
        "L_closest_0078686a_%=:\n\t"
        "mov ecx,DWORD PTR [esp+0x2c]\n\t"  // 0x0078686A
        "pop esi\n\t"  // 0x0078686E
        "mov al,0x1\n\t"  // 0x0078686F
        "pop ebx\n\t"  // 0x00786871
        "mov DWORD PTR fs:0x0,ecx\n\t"  // 0x00786872
        "add esp,0x30\n\t"  // 0x00786879
        "ret 0xc\n\t"  // 0x0078687C
        NFS_ASM_ENTRY(8921600)  // 0x00882200: list cleanup; EBP = registration + 12.
        "lea ecx,[ebp-0x1c]\n\t"
        "jmp " NFS_ASM_CODE(7852992) "\n\t"  // 0x0077D3C0
        NFS_ASM_ENTRY(8921608)  // 0x00882208: per-function MSVC EH handler.
        "mov eax,offset " NFS_ASM_AT(rdata_008E6298, +0x8, 0x008e62a0) "\n\t"  // 0x008E62A0: object + 8
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"  // 0x007C4CD0
        ".att_syntax prefix"
        :
        : [gatherInstances] "i"(&::nfs::world::WCollisionMgr::GatherInstancesInSquare)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}
// 0x00789420. Constructor, thiscall, no stack words, `ret`, answers self.
// Two 12-byte trees are made (0x00652AD0), each with a head node from
// 0x00771E00 or 0x00771EB0 marked at +0x15 and linked to itself, and size
// 0; the first goes to +8 and the second to +0x18, each followed by the
// word 0x8000. A 0x2A30-byte block is stored at 0x009B38A0 and cleared a
// word at a time.
void* NFS_THISCALL Construct_789420([[maybe_unused]] void*) {
    // Preserve both allocation-unwind states, fresh head/grid reads and the
    // original publication order without adding a direction-flag dependency.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"  // 0x00789420
        "push offset " NFS_ASM_CODE(8922344) "\n\t"  // 0x00789422
        "mov eax,fs:0x0\n\t"  // 0x00789427
        "push eax\n\t"  // 0x0078942D
        "mov DWORD PTR fs:0x0,esp\n\t"  // 0x0078942E
        "push ecx\n\t"  // 0x00789435
        "push ebp\n\t"  // 0x00789436
        "push esi\n\t"  // 0x00789437
        "mov esi,ecx\n\t"  // 0x00789438
        "push edi\n\t"  // 0x0078943A
        "xor ebp,ebp\n\t"  // 0x0078943B
        "push 0xc\n\t"  // 0x0078943D
        "mov DWORD PTR [esi],ebp\n\t"  // 0x0078943F
        "mov DWORD PTR [esi+0x4],ebp\n\t"  // 0x00789441
        "call " NFS_ASM_CODE(6630096) "\n\t"  // 0x00789444
        "mov edi,eax\n\t"  // 0x00789449
        "add esp,0x4\n\t"  // 0x0078944B
        "mov DWORD PTR [esp+0xc],edi\n\t"  // 0x0078944E
        "cmp edi,ebp\n\t"  // 0x00789452
        "mov DWORD PTR [esp+0x18],ebp\n\t"  // 0x00789454
        "je L_grid_ctor_0078947e_%=\n\t"  // 0x00789458
        "mov ecx,edi\n\t"  // 0x0078945A
        "call %P[allocate_first]\n\t"  // 0x0078945C
        "mov DWORD PTR [edi+0x4],eax\n\t"  // 0x00789461
        "mov BYTE PTR [eax+0x15],0x1\n\t"  // 0x00789464
        "mov eax,DWORD PTR [edi+0x4]\n\t"  // 0x00789468
        "mov DWORD PTR [eax+0x4],eax\n\t"  // 0x0078946B
        "mov eax,DWORD PTR [edi+0x4]\n\t"  // 0x0078946E
        "mov DWORD PTR [eax],eax\n\t"  // 0x00789471
        "mov eax,DWORD PTR [edi+0x4]\n\t"  // 0x00789473
        "mov DWORD PTR [eax+0x8],eax\n\t"  // 0x00789476
        "mov DWORD PTR [edi+0x8],ebp\n\t"  // 0x00789479
        "jmp L_grid_ctor_00789480_%=\n\t"  // 0x0078947C
        "L_grid_ctor_0078947e_%=:\n\t"
        "xor edi,edi\n\t"  // 0x0078947E
        "L_grid_ctor_00789480_%=:\n\t"
        "push 0xc\n\t"  // 0x00789480
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"  // 0x00789482
        "mov DWORD PTR [esi+0x8],edi\n\t"  // 0x0078948A
        "mov DWORD PTR [esi+0xc],0x8000\n\t"  // 0x0078948D
        "mov DWORD PTR [esi+0x10],ebp\n\t"  // 0x00789494
        "mov DWORD PTR [esi+0x14],ebp\n\t"  // 0x00789497
        "call " NFS_ASM_CODE(6630096) "\n\t"  // 0x0078949A
        "mov edi,eax\n\t"  // 0x0078949F
        "add esp,0x4\n\t"  // 0x007894A1
        "mov DWORD PTR [esp+0xc],edi\n\t"  // 0x007894A4
        "cmp edi,ebp\n\t"  // 0x007894A8
        "mov DWORD PTR [esp+0x18],0x1\n\t"  // 0x007894AA
        "je L_grid_ctor_007894d8_%=\n\t"  // 0x007894B2
        "mov ecx,edi\n\t"  // 0x007894B4
        "call %P[allocate_second]\n\t"  // 0x007894B6
        "mov DWORD PTR [edi+0x4],eax\n\t"  // 0x007894BB
        "mov BYTE PTR [eax+0x15],0x1\n\t"  // 0x007894BE
        "mov eax,DWORD PTR [edi+0x4]\n\t"  // 0x007894C2
        "mov DWORD PTR [eax+0x4],eax\n\t"  // 0x007894C5
        "mov eax,DWORD PTR [edi+0x4]\n\t"  // 0x007894C8
        "mov DWORD PTR [eax],eax\n\t"  // 0x007894CB
        "mov eax,DWORD PTR [edi+0x4]\n\t"  // 0x007894CD
        "mov DWORD PTR [eax+0x8],eax\n\t"  // 0x007894D0
        "mov DWORD PTR [edi+0x8],ebp\n\t"  // 0x007894D3
        "jmp L_grid_ctor_007894da_%=\n\t"  // 0x007894D6
        "L_grid_ctor_007894d8_%=:\n\t"
        "xor edi,edi\n\t"  // 0x007894D8
        "L_grid_ctor_007894da_%=:\n\t"
        "mov DWORD PTR [esi+0x18],edi\n\t"  // 0x007894DA
        "mov DWORD PTR [esi+0x1c],0x8000\n\t"  // 0x007894DD
        "mov DWORD PTR [esi+0x20],ebp\n\t"  // 0x007894E4
        "mov DWORD PTR [esi+0x24],ebp\n\t"  // 0x007894E7
        "mov DWORD PTR [esi+0x28],ebp\n\t"  // 0x007894EA
        "mov DWORD PTR [esi+0x2c],ebp\n\t"  // 0x007894ED
        "mov DWORD PTR [esi+0x30],ebp\n\t"  // 0x007894F0
        "push 0x2a30\n\t"  // 0x007894F3
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"  // 0x007894F8
        "mov DWORD PTR [esi+0x34],ebp\n\t"  // 0x00789500
        "mov DWORD PTR [esi+0x38],ebp\n\t"  // 0x00789503
        "mov DWORD PTR [esi+0x10],ebp\n\t"  // 0x00789506
        "call " NFS_ASM_CODE(6630096) "\n\t"  // 0x00789509
        "add esp,0x4\n\t"  // 0x0078950E
        "mov ds:" NFS_ASM_AT(nfs_world_collision_publication, +0x10, 0x009b38a0) ",eax\n\t"  // 0x00789511
        "xor eax,eax\n\t"  // 0x00789516
        "jmp L_grid_ctor_00789520_%=\n\t"  // 0x00789518
        "lea ebx,[ebx+0x0]\n\t"  // 0x0078951A
        "L_grid_ctor_00789520_%=:\n\t"
        "mov ecx,DWORD PTR ds:" NFS_ASM_AT(nfs_world_collision_publication, +0x10, 0x009b38a0) "\n\t"  // 0x00789520
        "mov DWORD PTR [eax+ecx*1],ebp\n\t"  // 0x00789526
        "add eax,0x4\n\t"  // 0x00789529
        "cmp eax,0x2a30\n\t"  // 0x0078952C
        "jl L_grid_ctor_00789520_%=\n\t"  // 0x00789531
        "mov ecx,DWORD PTR [esp+0x10]\n\t"  // 0x00789533
        "pop edi\n\t"  // 0x00789537
        "mov eax,esi\n\t"  // 0x00789538
        "pop esi\n\t"  // 0x0078953A
        "pop ebp\n\t"  // 0x0078953B
        "mov DWORD PTR fs:0x0,ecx\n\t"  // 0x0078953C
        "add esp,0x10\n\t"  // 0x00789543
        "ret \n\t"  // 0x00789546
        NFS_ASM_ENTRY(8922304)  // 0x008824C0
        "push 0x0\n\t"  // 0x008824C0
        "push offset " NFS_ASM_AT(rdata_008B5DC4, +0x0, 0x008b5dc4) "\n\t"  // 0x008824C2
        "mov eax,DWORD PTR [ebp-0x10]\n\t"  // 0x008824C7
        "push eax\n\t"  // 0x008824CA
        "call %P[releaseRuntime]\n\t"  // 0x008824CB
        "add esp,0xc\n\t"  // 0x008824D0
        "ret \n\t"  // 0x008824D3
        NFS_ASM_ENTRY(8922324)  // 0x008824D4
        "push 0x0\n\t"  // 0x008824D4
        "push offset " NFS_ASM_AT(rdata_008B5DB0, +0x0, 0x008b5db0) "\n\t"  // 0x008824D6
        "mov eax,DWORD PTR [ebp-0x10]\n\t"  // 0x008824DB
        "push eax\n\t"  // 0x008824DE
        "call %P[releaseRuntime]\n\t"  // 0x008824DF
        "add esp,0xc\n\t"  // 0x008824E4
        "ret \n\t"  // 0x008824E7
        NFS_ASM_ENTRY(8922344)  // 0x008824E8
        "mov eax,offset " NFS_ASM_AT(nfs_grid_search_constructor_cleanup, +0x0, 0x008e6590) "\n\t"  // 0x008824E8
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"  // 0x008824ED
        ".att_syntax prefix"
        :
        : [releaseRuntime] "i"(&::nfs::memory::runtime::Release),
          [allocate_first] "i"(&::nfs::containers::AllocateSentinel_771e00),
          [allocate_second] "i"(&::nfs::containers::AllocateSentinel_771eb0)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00786750, nfs::world::FindClosestFace_786750);
NFS_DIAGNOSTIC_CODE(0x00786750, nfs::world::FindClosestFace_786750);
NFS_BIND_CODE(0x00789420, nfs::world::Construct_789420);
NFS_DIAGNOSTIC_CODE(0x00789420, nfs::world::Construct_789420);

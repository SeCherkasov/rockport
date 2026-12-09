#include "game/sim/world_update_name.h"
#include "game/sim/player/scheduled_local_player.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {

// 6FCC90: retain all four actual words; the first becomes the task key cell.
__attribute__((naked)) ScheduledLocalPlayer* NFS_THISCALL ConstructScheduledPlayer(
    [[maybe_unused]] void* storage, [[maybe_unused]] unsigned first,
    [[maybe_unused]] unsigned second, [[maybe_unused]] unsigned third,
    [[maybe_unused]] unsigned fourth) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[initialize]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $16"
                 :: [initialize] "i"(&ScheduledLocalPlayer::Initialize));
}

// 6FD310: three live original inputs, caller cleanup, entity-face answer.
__attribute__((naked)) void* CreateScheduledPlayer(
    [[maybe_unused]] unsigned first, [[maybe_unused]] unsigned second,
    [[maybe_unused]] unsigned third) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[create]\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: [create] "i"(&ScheduledLocalPlayer::Create));
}

__attribute__((naked, noipa)) void ScheduledLocalPlayer::InitializeBase(
    [[maybe_unused]] ScheduledLocalPlayer* player,
    [[maybe_unused]] volatile unsigned* arguments) {
    // 6FCCA8..6FCCD0: second, first, then third; reserve16/store3. The
    // accepted LocalPlayer physical entry consumes the four-word block.
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_offset 6,-8\n\t"
                 "mov 12(%%esp),%%esi\n\tmov 8(%%esp),%%ecx\n\t"
                 "mov 4(%%esi),%%edx\n\tmov (%%esi),%%eax\n\t"
                 "sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\t"
                 "mov %%eax,(%%esp)\n\tmov 8(%%esi),%%eax\n\t"
                 "mov %%edx,4(%%esp)\n\tmov %%eax,8(%%esp)\n\t"
                 "call " NFS_ASM_CODE(7326256) "\n\t"
                 ".cfi_adjust_cfa_offset -16\n\tpop %%esi\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret" ::: "memory");
}

__attribute__((naked, noipa)) ScheduledLocalPlayer*
ScheduledLocalPlayer::ConstructReserved(
    [[maybe_unused]] void* storage,
    [[maybe_unused]] const volatile unsigned* arguments) {
    // 6FD348..6FD367: late inputs after allocation, unwritten fourth word.
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_offset 6,-8\n\t"
                 "mov 12(%%esp),%%esi\n\tmov 8(%%esp),%%ecx\n\t"
                 "mov (%%esi),%%edx\n\tsub $16,%%esp\n\t"
                 ".cfi_adjust_cfa_offset 16\n\tmov %%edx,(%%esp)\n\t"
                 "mov 4(%%esi),%%edx\n\tmov %%edx,4(%%esp)\n\t"
                 "mov 8(%%esi),%%edx\n\tmov %%edx,8(%%esp)\n\t"
                 "call %P[construct]\n\t.cfi_adjust_cfa_offset -16\n\t"
                 "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t"
                 ".cfi_restore 6\n\tret"
                 :: [construct] "i"(&ConstructScheduledPlayer) : "memory");
}

__attribute__((naked, noipa)) void ScheduledLocalPlayer::InitializeWorldInterface(
    [[maybe_unused]] ScheduledLocalPlayer* player) {
    // 6FCCD5..6FCD02: both Insert words are pending before link publication.
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_offset 6,-8\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 ".cfi_offset 7,-12\n\t"
                 "mov 12(%%esp),%%esi\n\txor %%ecx,%%ecx\n\t"
                 "test %%esi,%%esi\n\tjz 1f\n\tlea 0x10(%%esi),%%ecx\n\t"
                 "1:\n\tlea 0x8c(%%esi),%%edi\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $" NFS_ASM_CODE(4204608) "\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "movl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "+4,(%%edi)\n\t"
                 "mov %%ecx,4(%%edi)\n\t"
                 "call " NFS_ASM_CODE(6125872) "\n\t"
                 ".cfi_adjust_cfa_offset -8\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B03CC, +0x0, 0x008b03cc) ",(%%edi)\n\t"
                 "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
                 "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
                 ::: "memory");
}

__attribute__((naked, noipa)) unsigned ScheduledLocalPlayer::RegisterWorldTask(
    [[maybe_unused]] ScheduledLocalPlayer* player,
    [[maybe_unused]] volatile unsigned* arguments,
    [[maybe_unused]] volatile int* stage) {
    // 6FCD08..6FCD6E: keep the name pending across arm/table publications,
    // then publish the hash into actual incoming S+4 after the task pushes.
    asm volatile("push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
                 "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-16\n\t"
                 "mov 16(%%esp),%%esi\n\tmov 20(%%esp),%%edi\n\t"
                 "mov 24(%%esp),%%eax\n\tlea 8(%%esi),%%ebx\n\t"
                 "push $" NFS_ASM_AT(worldUpdateName, +0x0, 0x008911a8) "\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tmovb $1,(%%eax)\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B0B10, +0x0, 0x008b0b10) "+0x160,(%%esi)\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B0B10, +0x0, 0x008b0b10) "+0x158,(%%ebx)\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B0B10, +0x0, 0x008b0b10) "+0x130,0x2c(%%esi)\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B0B10, +0x0, 0x008b0b10) "+0x114,0x38(%%esi)\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B0B10, +0x0, 0x008b0b10) "+0xc0,0x4c(%%esi)\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B0B10, +0x0, 0x008b0b10) "+0xbc,0x54(%%esi)\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B0B10, +0x0, 0x008b0b10) "+0xac,0x8c(%%esi)\n\t"
                 "movl $0,0x94(%%esi)\n\t"
                 "call " NFS_ASM_CODE(6079040) "\n\t"
                 "mov " NFS_ASM_AT(bss_009885E0, +0x0, 0x009885e0) ",%%ecx\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $0x3f800000\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov %%eax,(%%edi)\n\t"
                 "call " NFS_ASM_CODE(7262448) "\n\t"
                 ".cfi_adjust_cfa_offset -20\n\tpop %%edi\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\tpop %%esi\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tpop %%ebx\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret" ::: "memory");
}

// Retained 8E2C20 map surfaces use the original MSVC frame, not a C++ frame.
// 87F6B0/B8 both read self at [EBP-14]; neither bridge changes the stack.
__attribute__((naked)) void ScheduledPlayerBaseCleanup() {
    asm volatile("mov -0x14(%%ebp),%%ecx\n\t"
                 "jmp " NFS_ASM_CODE(7310768) ::: "memory");
}

__attribute__((naked)) void ScheduledPlayerInterfaceCleanup() {
    asm volatile("mov -0x14(%%ebp),%%ecx\n\tadd $0x8c,%%ecx\n\t"
                 "jmp " NFS_ASM_CODE(7241984) ::: "memory");
}


__attribute__((noipa))
void* NFS_THISCALL ReadScheduledPlayerPhaseTarget(const RegisteredInterface* face) {
    static_assert(offsetof(ScheduledLocalPlayer, phaseTarget) - offsetof(ScheduledLocalPlayer, worldInterface) == 0x8);
    const auto* player = reinterpret_cast<const ScheduledLocalPlayer*>(
        reinterpret_cast<const unsigned char*>(face) - offsetof(ScheduledLocalPlayer, worldInterface));
    return player->phaseTarget;
}
} // namespace nfs::sim

NFS_BIND_CODE(0x006fcc90, nfs::sim::ConstructScheduledPlayer);
NFS_DIAGNOSTIC_CODE(0x006fcc90, nfs::sim::ConstructScheduledPlayer);
NFS_BIND_CODE(0x006fd310, nfs::sim::CreateScheduledPlayer);
NFS_DIAGNOSTIC_CODE(0x006fd310, nfs::sim::CreateScheduledPlayer);
NFS_BIND_CODE(0x0087f6b0, nfs::sim::ScheduledPlayerBaseCleanup);
NFS_DIAGNOSTIC_CODE(0x0087f6b0, nfs::sim::ScheduledPlayerBaseCleanup);
NFS_BIND_CODE(0x0087f6b8, nfs::sim::ScheduledPlayerInterfaceCleanup);
NFS_DIAGNOSTIC_CODE(0x0087f6b8, nfs::sim::ScheduledPlayerInterfaceCleanup);

NFS_BIND_CODE(0x006f9150, nfs::sim::ReadScheduledPlayerPhaseTarget);
NFS_DIAGNOSTIC_CODE(0x006f9150, nfs::sim::ReadScheduledPlayerPhaseTarget);

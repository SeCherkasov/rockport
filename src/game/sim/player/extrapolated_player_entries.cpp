#include "game/sim/cinematic_storage.h"
#include "game/sim/world_update_name.h"
#include "game/sim/player/extrapolated_player.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {

// The original controls table has distinct entries for the four full-word replies.
template <unsigned Slot>
__attribute__((naked, noipa)) unsigned NFS_THISCALL ExtrapolatedControlDefaultWord(const PlayerControls*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

// Extrapolated player controls keep their inherited byte-reply slots.
__attribute__((naked, noipa)) bool NFS_THISCALL ExtrapolatedControlSlot2(PlayerControls*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa)) bool NFS_THISCALL ExtrapolatedControlSlot16(PlayerControls*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa)) bool NFS_THISCALL ExtrapolatedControlSlot17(PlayerControls*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

__attribute__((naked, noipa)) bool NFS_THISCALL ExtrapolatedControlSlot20(PlayerControls*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

__attribute__((naked)) ExtrapolatedPlayer* NFS_THISCALL ConstructExtrapolatedPlayer(
    [[maybe_unused]] void* storage, [[maybe_unused]] unsigned first,
    [[maybe_unused]] unsigned second, [[maybe_unused]] unsigned third,
    [[maybe_unused]] unsigned fourth) {
    // All four incoming constructor words are unused by 6FAC70.
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[initialize]\n\tadd $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret $16"
                 :: [initialize] "i"(&ExtrapolatedPlayer::Initialize));
}
__attribute__((naked)) void* CreateExtrapolatedPlayer(
    [[maybe_unused]] unsigned first, [[maybe_unused]] unsigned second,
    [[maybe_unused]] unsigned third) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P[create]\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: [create] "i"(&ExtrapolatedPlayer::Create));
}

struct ExtrapolatedPlayerEntries {
    static void Destroy(ExtrapolatedPlayer* player) { player->Destroy(); }
    static void Attach(ExtrapolatedPlayer* player, const volatile unsigned* words) {
        player->AttachCar(words[0]);
    }
    static unsigned OnTask(ExtrapolatedPlayer* player,
                            const volatile unsigned* words) {
        return player->OnTask(words);
    }
};
__attribute__((naked)) void NFS_THISCALL DestroyExtrapolatedPlayer(
    [[maybe_unused]] void* storage) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[destroy]\n\tadd $4,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
                 :: [destroy] "i"(&ExtrapolatedPlayerEntries::Destroy));
}
__attribute__((naked)) void NFS_THISCALL AttachExtrapolatedCar(
    [[maybe_unused]] void* worldFace, [[maybe_unused]] unsigned car) {
    asm volatile("lea 4(%%esp),%%eax\n\tsub $0x4c,%%ecx\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[attach]\n\tadd $8,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\tret $4"
                 :: [attach] "i"(&ExtrapolatedPlayerEntries::Attach));
}
__attribute__((naked)) unsigned NFS_THISCALL ImportExtrapolatedCarTask(
    [[maybe_unused]] void* taskFace, [[maybe_unused]] unsigned task,
    [[maybe_unused]] unsigned elapsed) {
    asm volatile("lea 4(%%esp),%%eax\n\tsub $8,%%ecx\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[task]\n\tadd $8,%%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\tret $8"
                 :: [task] "i"(&ExtrapolatedPlayerEntries::OnTask));
}

__attribute__((naked, noipa)) ExtrapolatedPlayer*
ExtrapolatedPlayer::ConstructReserved(
    [[maybe_unused]] void* storage,
    [[maybe_unused]] const volatile unsigned* arguments) {
    // 6FB8E5..6FB904: late input reads, reserve16/store3, fourth untouched.
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
                 "mov 12(%%esp),%%esi\n\tmov 8(%%esp),%%ecx\n\t"
                 "mov (%%esi),%%edx\n\tsub $16,%%esp\n\t"
                 ".cfi_adjust_cfa_offset 16\n\tmov %%edx,(%%esp)\n\t"
                 "mov 4(%%esi),%%edx\n\tmov %%edx,4(%%esp)\n\t"
                 "mov 8(%%esi),%%edx\n\tmov %%edx,8(%%esp)\n\t"
                 "call %P[construct]\n\t.cfi_adjust_cfa_offset -16\n\t"
                 "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
                 :: [construct] "i"(&ConstructExtrapolatedPlayer) : "memory");
}

__attribute__((naked, noipa)) void ExtrapolatedPlayer::InitializeWorldInterface(
    [[maybe_unused]] ExtrapolatedPlayer* player) {
    // Both insertion words precede the link stores, 6FACAC..6FACC0.
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
                 "mov 12(%%esp),%%esi\n\txor %%ecx,%%ecx\n\t"
                 "test %%esi,%%esi\n\tjz 1f\n\tlea 0x10(%%esi),%%ecx\n\t"
                 "1:\n\tlea 0x4c(%%esi),%%edi\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $" NFS_ASM_CODE(4204608) "\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "+4,(%%edi)\n\t"
                 "mov %%ecx,4(%%edi)\n\tcall " NFS_ASM_CODE(6125872) "\n\t"
                 ".cfi_adjust_cfa_offset -8\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B03CC, +0x0, 0x008b03cc) ",(%%edi)\n\t"
                 "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
                 "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
                 ::: "memory");
}
__attribute__((naked, noipa)) void ExtrapolatedPlayer::InitializeControls(
    [[maybe_unused]] ExtrapolatedPlayer* player) {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
                 "mov 12(%%esp),%%esi\n\txor %%ecx,%%ecx\n\t"
                 "test %%esi,%%esi\n\tjz 1f\n\tlea 0x10(%%esi),%%ecx\n\t"
                 "1:\n\tlea 0x54(%%esi),%%edi\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $" NFS_ASM_CODE(6422736) "\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "+4,(%%edi)\n\t"
                 "mov %%ecx,4(%%edi)\n\tcall " NFS_ASM_CODE(6125872) "\n\t"
                 ".cfi_adjust_cfa_offset -8\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B0798, +0x0, 0x008b0798) ",(%%edi)\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B0C80, +0x0, 0x008b0c80) "+0x54,0x4c(%%esi)\n\t"
                 "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
                 "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
                 ::: "memory");
}

__attribute__((naked, noipa)) unsigned ExtrapolatedPlayer::RegisterWorldTask(
    [[maybe_unused]] ExtrapolatedPlayer* player,
    [[maybe_unused]] volatile int* stage) {
    // Private hash storage, not an incoming argument. At 6FAD3E it is
    // written with three task words pending, before scale/key pushes.
    asm volatile("push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
                 "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-16\n\t"
                 "sub $4,%%esp\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov 20(%%esp),%%esi\n\tmov 24(%%esp),%%edi\n\t"
                 "lea 8(%%esi),%%ebx\n\t"
                 "push $" NFS_ASM_AT(worldUpdateName, +0x0, 0x008911a8) "\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movb $2,(%%edi)\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B0C80, +0x0, 0x008b0c80) "+0xb0,(%%esi)\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B0C80, +0x0, 0x008b0c80) "+0xa8,(%%ebx)\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B0C80, +0x0, 0x008b0c80) "+0x80,0x2c(%%esi)\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B0C80, +0x0, 0x008b0c80) "+0x64,0x38(%%esi)\n\t"
                 "movl $" NFS_ASM_AT(rdata_008B0C80, +0x0, 0x008b0c80) ",0x54(%%esi)\n\t"
                 "movl $0,0x60(%%esi)\n\tcall " NFS_ASM_CODE(6079040) "\n\t"
                 "mov " NFS_ASM_AT(bss_009885E0, +0x0, 0x009885e0) ",%%ecx\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov %%eax,12(%%esp)\n\t"
                 "push $0x3f800000\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "lea 16(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call " NFS_ASM_CODE(7262448) "\n\t.cfi_adjust_cfa_offset -20\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
                 "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
                 "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
                 ::: "memory");
}

__attribute__((naked, noipa)) void ExtrapolatedPlayer::ReleaseWorldInterface(
    [[maybe_unused]] ExtrapolatedPlayer* player,
    [[maybe_unused]] volatile int* stage) {
    // 6F924F..6F925E: fresh registry, then pending entry, then state0.
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
                 "mov 12(%%esp),%%esi\n\tmov 16(%%esp),%%edx\n\t"
                 "lea 0x4c(%%esi),%%edi\n\t"
                 "movl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "+4,(%%edi)\n\t"
                 "mov 4(%%edi),%%ecx\n\tpush %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movb $0,(%%edx)\n\tcall " NFS_ASM_CODE(6117968) "\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
                 "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
                 ::: "memory");
}

__attribute__((naked, noipa)) unsigned ExtrapolatedPlayer::ImportCar(
    [[maybe_unused]] ExtrapolatedPlayer* player,
    [[maybe_unused]] const volatile unsigned* arguments) {
    // 6E9C13..6E9C31: live tick precedes the actual second word; tick and
    // elapsed stay pending across identity query, then the fresh car imports.
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
                 "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
                 "mov 12(%%esp),%%esi\n\tmov 16(%%esp),%%edi\n\t"
                 "mov " NFS_ASM_AT(cinematicClockSeconds, +0x0, 0x009885d8) ",%%edx\n\tmov 4(%%edi),%%eax\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov 0x2c(%%esi),%%edx\n\tlea 0x2c(%%esi),%%ecx\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall *12(%%edx)\n\t"
                 "mov 0x60(%%esi),%%ecx\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call " NFS_ASM_CODE(7725584) "\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "mov $1,%%al\n\t"
                 "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
                 "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret"
                 ::: "memory");
}

__attribute__((naked, noipa)) unsigned ExtrapolatedPlayer::GrowEnrollment(
    [[maybe_unused]] InterfaceIndex* index, [[maybe_unused]] unsigned count) {
    // 6FAD77/6FADCA/6FAE20: policy snapshot before increment/push;
    // the actual grow slot is fetched with the requested count pending.
    asm volatile("mov 4(%%esp),%%ecx\n\tmov 8(%%esp),%%eax\n\t"
                 "mov (%%ecx),%%edx\n\tinc %%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall *12(%%edx)\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret" ::: "memory");
}

// Compatibility actions retain the original MSVC frame cells for live native
// metadata. New construction/destruction use the typed credits above.
__attribute__((naked)) void ExtrapolatedConstructBaseCleanup() {
    asm volatile("mov -0x10(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(7308336) ::: "memory");
}
__attribute__((naked)) void ExtrapolatedConstructWorldCleanup() {
    asm volatile("mov -0x10(%%ebp),%%ecx\n\tadd $0x4c,%%ecx\n\t"
                 "jmp " NFS_ASM_CODE(7241984) ::: "memory");
}
__attribute__((naked)) void ExtrapolatedConstructControlsCleanup() {
    asm volatile("mov -0x10(%%ebp),%%ecx\n\tadd $0x54,%%ecx\n\t"
                 "jmp " NFS_ASM_CODE(7306368) ::: "memory");
}
__attribute__((naked)) void ExtrapolatedDestroyBaseCleanup() {
    asm volatile("mov -0x10(%%ebp),%%ecx\n\tjmp " NFS_ASM_CODE(7308336) ::: "memory");
}
__attribute__((naked)) void ExtrapolatedDestroyWorldCleanup() {
    asm volatile("cmpl $0,-0x10(%%ebp)\n\tje 1f\n\t"
                 "mov -0x10(%%ebp),%%eax\n\tadd $0x4c,%%eax\n\t"
                 "mov %%eax,-0x14(%%ebp)\n\tjmp 2f\n\t"
                 "1:\n\tmovl $0,-0x14(%%ebp)\n\t"
                 "2:\n\tmov -0x14(%%ebp),%%ecx\n\t"
                 "jmp " NFS_ASM_CODE(7241984) ::: "memory");
}
__attribute__((naked)) void ExtrapolatedAllocationCleanup() {
    asm volatile("push $0x68\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov -0x14(%%ebp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall " NFS_ASM_CODE(7248864) "\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret" ::: "memory");
}


template <unsigned Offset>
void* NFS_THISCALL DeleteExtrapolatedPlayerFromInterface(void* face, unsigned flags) {
    return ExtrapolatedPlayer::Delete(static_cast<char*>(face) - Offset, flags);
}

__attribute__((noipa))
void* NFS_THISCALL ReadExtrapolatedPlayerCar(const RegisteredInterface* face) {
    static_assert(offsetof(ExtrapolatedPlayer, car) - offsetof(ExtrapolatedPlayer, worldInterface) == 0x14);
    const auto* player = reinterpret_cast<const ExtrapolatedPlayer*>(
        reinterpret_cast<const unsigned char*>(face) - offsetof(ExtrapolatedPlayer, worldInterface));
    return player->car;
}

__attribute__((noipa))
void* NFS_THISCALL ReadExtrapolatedPlayerSimable(const EntityInterface* face) {
    static_assert(offsetof(ExtrapolatedPlayer, entity.held) - offsetof(ExtrapolatedPlayer, entity.interface) == 0x18);
    const auto* player = reinterpret_cast<const ExtrapolatedPlayer*>(
        reinterpret_cast<const unsigned char*>(face) - offsetof(ExtrapolatedPlayer, entity.interface));
    return player->entity.held;
}

__attribute__((noipa))
unsigned NFS_THISCALL ReadExtrapolatedPlayerControlWord(const PlayerControls* face) {
    static_assert(offsetof(ExtrapolatedPlayer, unknown5c) - offsetof(ExtrapolatedPlayer, controls) == 0x8);
    const auto* player = reinterpret_cast<const ExtrapolatedPlayer*>(
        reinterpret_cast<const unsigned char*>(face) - offsetof(ExtrapolatedPlayer, controls));
    return player->unknown5c;
}

__attribute__((noipa))
unsigned NFS_THISCALL StoreExtrapolatedPlayerControlWord(PlayerControls* face,
                                                        unsigned word) {
    static_assert(offsetof(ExtrapolatedPlayer, unknown5c) -
                  offsetof(ExtrapolatedPlayer, controls) == 8);
    auto* player = reinterpret_cast<ExtrapolatedPlayer*>(
        reinterpret_cast<unsigned char*>(face) - offsetof(ExtrapolatedPlayer, controls));
    player->unknown5c = word;
    return word;
}
} // namespace nfs::sim

NFS_BIND_CODE(0x006fac70, nfs::sim::ConstructExtrapolatedPlayer);
NFS_DIAGNOSTIC_CODE(0x006fac70, nfs::sim::ConstructExtrapolatedPlayer);
NFS_BIND_CODE(0x006fb8b0, nfs::sim::CreateExtrapolatedPlayer);
NFS_DIAGNOSTIC_CODE(0x006fb8b0, nfs::sim::CreateExtrapolatedPlayer);
NFS_BIND_CODE(0x006f91d0, nfs::sim::DestroyExtrapolatedPlayer);
NFS_DIAGNOSTIC_CODE(0x006f91d0, nfs::sim::DestroyExtrapolatedPlayer);
NFS_BIND_CODE(0x006f9290, nfs::sim::AttachExtrapolatedCar);
NFS_DIAGNOSTIC_CODE(0x006f9290, nfs::sim::AttachExtrapolatedCar);
NFS_BIND_CODE(0x006e9c00, nfs::sim::ImportExtrapolatedCarTask);
NFS_DIAGNOSTIC_CODE(0x006e9c00, nfs::sim::ImportExtrapolatedCarTask);
NFS_BIND_CODE(0x0087f4a0, nfs::sim::ExtrapolatedConstructBaseCleanup);
NFS_DIAGNOSTIC_CODE(0x0087f4a0, nfs::sim::ExtrapolatedConstructBaseCleanup);
NFS_BIND_CODE(0x0087f4a8, nfs::sim::ExtrapolatedConstructWorldCleanup);
NFS_DIAGNOSTIC_CODE(0x0087f4a8, nfs::sim::ExtrapolatedConstructWorldCleanup);
NFS_BIND_CODE(0x0087f4b3, nfs::sim::ExtrapolatedConstructControlsCleanup);
NFS_DIAGNOSTIC_CODE(0x0087f4b3, nfs::sim::ExtrapolatedConstructControlsCleanup);
NFS_BIND_CODE(0x0087f1f0, nfs::sim::ExtrapolatedDestroyBaseCleanup);
NFS_DIAGNOSTIC_CODE(0x0087f1f0, nfs::sim::ExtrapolatedDestroyBaseCleanup);
NFS_BIND_CODE(0x0087f1f8, nfs::sim::ExtrapolatedDestroyWorldCleanup);
NFS_DIAGNOSTIC_CODE(0x0087f1f8, nfs::sim::ExtrapolatedDestroyWorldCleanup);
NFS_BIND_CODE(0x0087f540, nfs::sim::ExtrapolatedAllocationCleanup);
NFS_DIAGNOSTIC_CODE(0x0087f540, nfs::sim::ExtrapolatedAllocationCleanup);

NFS_BIND_CODE(0x006f9400, nfs::sim::DeleteExtrapolatedPlayerFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x006f9400, nfs::sim::DeleteExtrapolatedPlayerFromInterface<0x08u>);
NFS_BIND_CODE(0x006f9410, nfs::sim::DeleteExtrapolatedPlayerFromInterface<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x006f9410, nfs::sim::DeleteExtrapolatedPlayerFromInterface<0x2cu>);
NFS_BIND_CODE(0x006f9420, nfs::sim::DeleteExtrapolatedPlayerFromInterface<0x38u>);
NFS_DIAGNOSTIC_CODE(0x006f9420, nfs::sim::DeleteExtrapolatedPlayerFromInterface<0x38u>);
NFS_BIND_CODE(0x006f9430, nfs::sim::DeleteExtrapolatedPlayerFromInterface<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006f9430, nfs::sim::DeleteExtrapolatedPlayerFromInterface<0x4cu>);
NFS_BIND_CODE(0x006f9440, nfs::sim::DeleteExtrapolatedPlayerFromInterface<0x54u>);
NFS_DIAGNOSTIC_CODE(0x006f9440, nfs::sim::DeleteExtrapolatedPlayerFromInterface<0x54u>);

NFS_BIND_CODE(0x006f92c0, nfs::sim::ReadExtrapolatedPlayerCar);
NFS_DIAGNOSTIC_CODE(0x006f92c0, nfs::sim::ReadExtrapolatedPlayerCar);
NFS_BIND_CODE(0x006f92e0, nfs::sim::ReadExtrapolatedPlayerSimable);
NFS_DIAGNOSTIC_CODE(0x006f92e0, nfs::sim::ReadExtrapolatedPlayerSimable);
NFS_BIND_CODE(0x006f9330, nfs::sim::ReadExtrapolatedPlayerControlWord);
NFS_DIAGNOSTIC_CODE(0x006f9330, nfs::sim::ReadExtrapolatedPlayerControlWord);
NFS_BIND_CODE(0x006f9320, nfs::sim::StoreExtrapolatedPlayerControlWord);
NFS_DIAGNOSTIC_CODE(0x006f9320, nfs::sim::StoreExtrapolatedPlayerControlWord);

NFS_BIND_CODE(0x006f93a0, nfs::sim::ExtrapolatedControlSlot2);
NFS_DIAGNOSTIC_CODE(0x006f93a0, nfs::sim::ExtrapolatedControlSlot2);

NFS_BIND_CODE(0x006f93b0, nfs::sim::ExtrapolatedControlSlot16);
NFS_DIAGNOSTIC_CODE(0x006f93b0, nfs::sim::ExtrapolatedControlSlot16);

NFS_BIND_CODE(0x006f93c0, nfs::sim::ExtrapolatedControlSlot17);
NFS_DIAGNOSTIC_CODE(0x006f93c0, nfs::sim::ExtrapolatedControlSlot17);

NFS_BIND_CODE(0x006f93f0, nfs::sim::ExtrapolatedControlSlot20);
NFS_DIAGNOSTIC_CODE(0x006f93f0, nfs::sim::ExtrapolatedControlSlot20);

NFS_BIND_CODE(0x006f9310, nfs::sim::ExtrapolatedControlDefaultWord<5>);
NFS_DIAGNOSTIC_CODE(0x006f9310, nfs::sim::ExtrapolatedControlDefaultWord<5>);

NFS_BIND_CODE(0x006f9340, nfs::sim::ExtrapolatedControlDefaultWord<8>);
NFS_DIAGNOSTIC_CODE(0x006f9340, nfs::sim::ExtrapolatedControlDefaultWord<8>);

NFS_BIND_CODE(0x006f9380, nfs::sim::ExtrapolatedControlDefaultWord<14>);
NFS_DIAGNOSTIC_CODE(0x006f9380, nfs::sim::ExtrapolatedControlDefaultWord<14>);

NFS_BIND_CODE(0x006f9390, nfs::sim::ExtrapolatedControlDefaultWord<15>);
NFS_DIAGNOSTIC_CODE(0x006f9390, nfs::sim::ExtrapolatedControlDefaultWord<15>);

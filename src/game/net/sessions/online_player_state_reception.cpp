#include "game/net/sessions/online_manager_storage.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/frontend/online/onlineracer.h"
#include "game/race/racers/racerslot.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep03 {
void NFS_THISCALL IncrementSaturatingCounter(void*, unsigned);
}
namespace nfs::net {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned Read(const void* object, unsigned offset = 0) {
    return *reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(object) + offset);
}
unsigned char ReadByte(const void* object, unsigned offset = 0) {
    return *reinterpret_cast<const volatile unsigned char*>(
        reinterpret_cast<unsigned>(object) + offset);
}
void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }

// The outgoing count/output words exist before their actual output is zeroed.
void ReadPlayerStateField(BitStreamRecord*, volatile unsigned*, unsigned)
    __attribute__((naked, noipa));
void ReadPlayerStateField(BitStreamRecord*, volatile unsigned*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $4,%%esp\n\t"
        "push 16(%%ebp)\n\tmov 12(%%ebp),%%eax\n\tpush %%eax\n\tmovl $0,(%%eax)\n\t"
        "push 8(%%ebp)\n\tcall %P[read]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [read] "i"(&BitStreamRecord::Read) : "eax", "ecx", "edx", "cc", "memory");
}

// The native 0x00741D40 entry propagates the counter provider's physical EAX.
unsigned CountPlayerStateChangeReply(void*, unsigned) __attribute__((naked, noipa));
unsigned CountPlayerStateChangeReply(void*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "push 12(%%ebp)\n\tmov 8(%%ebp),%%ecx\n\tcall %P[count]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t"
        : : [count] "i"(&sweep03::IncrementSaturatingCounter)
        : "eax", "ecx", "edx", "cc", "memory");
}
}

unsigned OnlineManager::ReceivePlayerStateBorrowed(OnlineManager* self,
        BitStreamRecord* stream, volatile unsigned* index, volatile unsigned* value) {
    ReadPlayerStateField(stream, index, 8);
    ReadPlayerStateField(stream, value, 32);
    const unsigned rawIndex = Read(const_cast<const unsigned*>(index));
    // Inherited port policy: read both fields, then reject outside four slots.
    // The current PE/ELF guard also leaves this full raw word in physical EAX.
    if (rawIndex >= 4u) return rawIndex;
    const int slot = static_cast<signed char>(rawIndex);
    void* const player = race::RacerSlotAtIndex(self, static_cast<unsigned>(slot));
    if (player == nullptr) return static_cast<unsigned>(slot);
    void* const profile = Pointer(Read(Pointer(NFS_AT(bss_0091CF90))));
    const unsigned char feGate = ReadByte(profile, 0x141);
    // This load is unconditional once the slot exists, even if the FE gate fails.
    const unsigned state = Read(player, offsetof(frontend::OnlineRacer, field_1228));
    if (feGate == 0 && Read(Pointer(NFS_AT(bss_00926064))) == 0)
        return reinterpret_cast<unsigned>(player);
    if (ReadByte(Pointer(NFS_AT(onlineManagerStorage)), 0x105) != 0)
        return reinterpret_cast<unsigned>(player);
    if (Read(const_cast<const unsigned*>(value)) != state)
        return CountPlayerStateChangeReply(player, 5);
    return reinterpret_cast<unsigned>(player);
}

void OnlineManager::ReceivePlayerState(BitStreamRecord* stream) {
    unsigned index;
    unsigned value;
    (void)ReceivePlayerStateBorrowed(this, stream, &index, &value);
}

void NFS_THISCALL OnlineManager::ReceivePlayerStateEntry(OnlineManager*, BitStreamRecord*) {
    // Actual index is E-4; the second read overwrites actual S4. Hold the stream
    // before either output is zeroed. Private EBP stays below native saved cells.
    asm volatile(
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-16\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-20\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tmov 20(%%ebp),%%edi\n\t"
        "lea 20(%%ebp),%%eax\n\tand $-16,%%esp\n\tpush %%eax\n\t"
        "lea 12(%%ebp),%%eax\n\tpush %%eax\n\tpush %%edi\n\tpush %%ecx\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,16\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret $4\n\t"
        : : [body] "i"(&OnlineManager::ReceivePlayerStateBorrowed) : "memory");
}
}
NFS_BIND_CODE(0x00741d40, nfs::net::OnlineManager::ReceivePlayerStateEntry);
NFS_DIAGNOSTIC_CODE(0x00741d40, nfs::net::OnlineManager::ReceivePlayerStateEntry);

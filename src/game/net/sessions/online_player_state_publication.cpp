#include "game/net/sessions/online_manager_storage.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/frontend/online/onlineracer.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep03 {
void NFS_THISCALL IncrementSaturatingCounter(void*, unsigned);
}
namespace nfs::net {
// Accepted packet publication boundaries; no provider algorithms move here.
unsigned AnyPending_78eba0();
template <unsigned SessionAt, unsigned BrowserAt>
void Post_7a1090(const void* payload);

namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned Read(const void* object, unsigned offset = 0) {
    return *reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(object) + offset);
}
unsigned char ReadByte(const void* object, unsigned offset = 0) {
    return *reinterpret_cast<const volatile unsigned char*>(
        reinterpret_cast<unsigned>(object) + offset);
}
void* Pointer(unsigned address) { return reinterpret_cast<void*>(address); }
}

void OnlineManager::SendPlayerStateBorrowed(OnlineManager* self, BitStreamRecord* packet) {
    if (Read(self, offsetof(OnlineManager, preferredParticipant)) == 0) return;
    BitStreamRecord::Reset(packet);
    // Reset and each write may change the preferred participant. Read it anew.
    void* participant = Pointer(Read(self, offsetof(OnlineManager, preferredParticipant)));
    BitStreamRecord::Write(packet,
        ReadByte(participant, offsetof(frontend::OnlineRacer, field_1148)), 8);
    participant = Pointer(Read(self, offsetof(OnlineManager, preferredParticipant)));
    BitStreamRecord::Write(packet,
        Read(participant, offsetof(frontend::OnlineRacer, field_1228)), 32);
    if ((AnyPending_78eba0() & 0xffu) != 0)
        Post_7a1090<0x007a0b50u, 0x00794020u>(packet);

    // These globals are observed only after the optional publication callback.
    void* const profile = Pointer(Read(Pointer(NFS_AT(bss_0091CF90))));
    if (ReadByte(profile, 0x141) == 0 && Read(Pointer(NFS_AT(bss_00926064))) == 0)
        return;
    if (ReadByte(Pointer(NFS_AT(onlineManagerStorage)), 0x105) != 0) return;
    participant = Pointer(Read(self, offsetof(OnlineManager, preferredParticipant)));
    const unsigned state = Read(participant, offsetof(frontend::OnlineRacer, field_1228));
    const unsigned previous = Read(self, offsetof(OnlineManager, field_d0));
    if (state != previous)
        sweep03::IncrementSaturatingCounter(participant, 5);
}

void OnlineManager::SendPlayerState() {
    BitStreamRecord packet;
    SendPlayerStateBorrowed(this, &packet);
}

void NFS_THISCALL OnlineManager::SendPlayerStateEntry(OnlineManager*) {
    // Native exports its packet at E-40C. Keep the saved ESI seat immediately
    // below it; private EBP and the generated aligned host call stay below both.
    asm volatile(
        "sub $1036,%%esp\n\t.cfi_adjust_cfa_offset 1036\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-1044\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-1048\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "lea 8(%%ebp),%%eax\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,1044\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "add $1036,%%esp\n\t.cfi_adjust_cfa_offset -1036\n\tret\n\t"
        : : [body] "i"(&OnlineManager::SendPlayerStateBorrowed) : "memory");
}
}
NFS_BIND_CODE(0x00741ca0, nfs::net::OnlineManager::SendPlayerStateEntry);
NFS_DIAGNOSTIC_CODE(0x00741ca0, nfs::net::OnlineManager::SendPlayerStateEntry);

#include "game/net/sessions/online_manager_storage.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/net/transport/session_packet_dispatcher.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/frontend/online/onlineracer.h"
#include "game/race/racers/racerslot.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {

frontend::OnlineRacer* OnlineManager::ActivateParticipant(unsigned index) {
    auto* const participant = static_cast<frontend::OnlineRacer*>(
        race::RacerSlotAtIndex(this, index));
    if (participant != nullptr) {
        volatile int& mode = participant->sessionMode;
        if (mode != 1) mode = 1;
    }
    return participant;
}

frontend::OnlineRacer* NFS_THISCALL OnlineManager::ActivateParticipantEntry(
    OnlineManager* self, unsigned index) {
    return self->ActivateParticipant(index);
}

frontend::OnlineRacer* SessionPacketDispatcher::SelectParticipant(BitStreamRecord* stream) {
    volatile unsigned index = 0;
    BitStreamRecord::Read(stream, const_cast<unsigned*>(&index), 32);
    return reinterpret_cast<OnlineManager*>(NFS_AT(onlineManagerStorage))->ActivateParticipant(index);
}

// Keep the reader's output at original E-4. Its count and output pointer are
// already pending when that word is initialized, as in the native packet seat.
// ReadNative handles the provider ABI; the owner entry realigns host calls.
frontend::OnlineRacer* SessionPacketDispatcher::SelectParticipantEntry(BitStreamRecord*) {
    asm volatile(
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov 8(%%esp), %%ecx\n\t"
        "push $32\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 4(%%esp), %%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $0, 8(%%esp)\n\tcall %P[read]\n\t.cfi_adjust_cfa_offset -8\n\t"
        "mov (%%esp), %%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %[owner], %%ecx\n\tcall %P[activate]\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [read] "i"(&BitStreamRecord::ReadNative),
            [owner] "i"(NFS_AT(onlineManagerStorage)),
            [activate] "i"(&OnlineManager::ActivateParticipantEntry)
        : "memory", "cc");
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007921a0, nfs::net::SessionPacketDispatcher::SelectParticipantEntry);
NFS_DIAGNOSTIC_CODE(0x007921a0, nfs::net::SessionPacketDispatcher::SelectParticipantEntry);
NFS_BIND_CODE(0x00736090, nfs::net::OnlineManager::ActivateParticipantEntry);
NFS_DIAGNOSTIC_CODE(0x00736090, nfs::net::OnlineManager::ActivateParticipantEntry);

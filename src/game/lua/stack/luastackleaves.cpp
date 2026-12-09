#include "game/race/status/race_publication.h"
#include "game/race/status/race_status.h"
#include "game/lua/tables/table_resizing.h"
#include "game/message/sequencer/registry_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/lua/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep10 {

// 0x00604E00 -- loads the pointer global at 0x0091E000 into ecx and tail-jumps
// into RaceStatus::ReadRacerCount.
unsigned Game_GetNumRacers() {
    return ::nfs::race::RaceStatus::ReadRacerCount(
        *reinterpret_cast<::nfs::race::RaceStatus**>(static_cast<int>(::nfs::race::PublishedRaceStatus::Address())));
}

// 0x00627BA0 -- a two-argument stdcall callback (ret 8, no ecx touched) handed
// to a list walker elsewhere: writes 1 through its second argument and always
// answers 0. The first argument (presumably the list element) is unread.
int NFS_STDCALL MarkFoundFlag(void*, unsigned char* found) {
    *found = 1;
    return 0;
}

// 0x006274A0 writes the raw clock bits before clearing the registry count.
void SetCurrentPointer9203a8(void* value) {
    const unsigned bits = reinterpret_cast<unsigned>(value);
    __builtin_memcpy(&message::SequencerClock(), &bits, sizeof(bits));
    message::RegisteredSequencerCount() = 0u;
}

// Native EBX/ESI and the original exponent cell remain live across callbacks.
__attribute__((naked, noipa)) void SetNodeVector([[maybe_unused]] int logSize) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[rebuild]\n\taddl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [rebuild] "i"(&::nfs::lua::TableResizing::RebuildNodes) : "memory");
}

}  // namespace nfs::sweep10
NFS_BIND_CODE(0x00604e00, nfs::sweep10::Game_GetNumRacers);
NFS_DIAGNOSTIC_CODE(0x00604e00, nfs::sweep10::Game_GetNumRacers);
NFS_BIND_CODE(0x00627ba0, nfs::sweep10::MarkFoundFlag);
NFS_DIAGNOSTIC_CODE(0x00627ba0, nfs::sweep10::MarkFoundFlag);
NFS_BIND_CODE(0x006274a0, nfs::sweep10::SetCurrentPointer9203a8);
NFS_DIAGNOSTIC_CODE(0x006274a0, nfs::sweep10::SetCurrentPointer9203a8);
NFS_BIND_CODE(0x00607bb0, nfs::sweep10::SetNodeVector);
NFS_DIAGNOSTIC_CODE(0x00607bb0, nfs::sweep10::SetNodeVector);

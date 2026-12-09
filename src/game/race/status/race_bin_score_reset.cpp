#include "game/race/status/race_status.h"
#include "game/race/database/race_bin.h"
#include "game/race/database/race_database.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
namespace {
// These existing providers expose byte/void C++ APIs. Capture their actual
// EAX without converting AL to bool or inventing a full-width provider API.
// Their native TC0 entry does not consume the cdecl argument kept below it.
unsigned __attribute__((naked, noipa)) OverrideOpponentsReply(const RaceParameters*) {
    __asm__ volatile(
        "movl 4(%esp),%ecx\n\t"
        "jmp " NFS_ASM_CODE(6274448)); // 0x005FBD90, RET0
}
unsigned __attribute__((naked, noipa)) EpicPursuitReply(const RaceParameters*) {
    __asm__ volatile(
        "movl 4(%esp),%ecx\n\t"
        "jmp " NFS_ASM_CODE(6276448)); // 0x005FC560, RET0
}
unsigned __attribute__((naked, noipa)) RefreshEngageIconsReply(attrib::GameplayManager*) {
    __asm__ volatile(
        "movl 4(%esp),%ecx\n\t"
        "jmp " NFS_ASM_CODE(6301760)); // 0x00602840, RET0
}
} // namespace

unsigned RaceStatus::ClearBinScoreFlag2Captured(RaceStatus* status, unsigned incoming) {
    auto& fields = *static_cast<volatile RaceStatus*>(status);
    if (fields.mode != 2) return incoming;
    auto* const bin = static_cast<RaceBin*>(fields.binBarriers);
    if (bin == nullptr) return 0;
    auto* const parameters = static_cast<RaceParameters*>(fields.parameters);
    if (parameters == nullptr) return reinterpret_cast<unsigned>(bin);

    const unsigned overridden = OverrideOpponentsReply(parameters);
    if ((overridden & 0xffu) == 0) return overridden;
    // Native ESI retains this parameters pointer across the first callback.
    const unsigned epic = EpicPursuitReply(parameters);
    if ((epic & 0xffu) != 0) return epic;

    auto* const countBin = static_cast<RaceBin*>(fields.binBarriers);
    const unsigned count = attrib::ValueCount<0xd5a174aau>(&countBin->attributes);
    for (unsigned index = 0; index < count; ++index) {
        auto* const currentBin = static_cast<RaceBin*>(fields.binBarriers);
        const unsigned event = currentBin->EventHash(0xd5a174aau, index);
        // Resolving an event can replace the score database.
        RaceDatabase::ClearScoreFlag2(RaceDatabase::Current(), event);
    }
    // The tail is required even for count=0. Keep its late manager ECX and
    // delegate the complete physical reply of the existing refresh entry.
    return RefreshEngageIconsReply(attrib::GameplayManager::Current());
}

unsigned __attribute__((naked, noipa)) NFS_THISCALL
RaceStatus::ClearBinScoreFlag2(RaceStatus*) {
    __asm__ volatile(
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret"
        :: "i"(&RaceStatus::ClearBinScoreFlag2Captured));
}
} // namespace nfs::race

NFS_BIND_CODE(0x00603220, nfs::race::RaceStatus::ClearBinScoreFlag2);
NFS_DIAGNOSTIC_CODE(0x00603220, nfs::race::RaceStatus::ClearBinScoreFlag2);

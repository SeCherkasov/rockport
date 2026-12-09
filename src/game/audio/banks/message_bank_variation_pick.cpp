#include "game/audio/banks/message_bank_run_history.h"
#include "game/audio/banks/message_bank_slot_resolution.h"
#include "game/audio/banks/message_bank_entry_walk.h"
#include "game/audio/device/device_draw_history.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
int DrawIndependent(void* header, MessageBankResolvedSlot* entries) {
    const unsigned count = static_cast<const volatile unsigned char*>(header)[2] >> 2;
    unsigned cursor = reinterpret_cast<unsigned>(entries);
    for (unsigned index = 0; index < count; ++index, cursor += 12u) {
        auto* const current = reinterpret_cast<volatile MessageBankResolvedSlot*>(cursor);
        const unsigned char range = current->made;
        if (range == 0) return 0;
        const short tag = static_cast<short>(current->tableIndex);
        const short draw = DeviceDrawHistory::DrawUnrepeated(range, tag);
        // At this stage source/made are base/range; +A receives the chosen byte.
        const unsigned char base = current->source;
        current->unk_0a = static_cast<unsigned char>(base + static_cast<unsigned char>(draw));
    }
    return 1;
}
} // namespace

int NFS_REGPARM3 MessageBankRunHistory::Pick(
        void* header, int, int, void* probe, MessageBankResolvedSlot* entries, int limit) {
    int answer;
    if (limit > 0 || static_cast<const volatile unsigned char*>(header)[3] != 0) {
        Shuffle(header, entries);
        answer = Settle(header, entries, limit);
    } else {
        answer = DrawIndependent(header, entries);
        if (answer == 0) return 0;
    }
    MessageBankEntryWalk::Scatter(header, probe, entries);
    return answer;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00833c45, nfs::audio::MessageBankRunHistory::Pick);
NFS_DIAGNOSTIC_CODE(0x00833c45, nfs::audio::MessageBankRunHistory::Pick);

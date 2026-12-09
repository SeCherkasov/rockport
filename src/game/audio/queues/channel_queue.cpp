#include "game/audio/banks/message_bank_queue_storage.h"
#include "game/audio/banks/message_bank_layout.h"
#include "game/audio/banks/message_bank_storage.h"
#include "game/audio/banks/message_bank_records.h"
#include "game/audio/banks/message_bank_resident_rows.h"
#include "game/audio/queues/channel_slots.h"
#include "game/audio/queues/channel_queue.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include <cstddef>

namespace nfs::audio {

struct __attribute__((may_alias)) AudioChannelQueue::DrainFrame {
    unsigned candidate[2];
    volatile unsigned head;
    volatile int answer;
};

namespace {
using Filter = int(unsigned* head);

volatile unsigned& ChannelEnabled(unsigned channel) {
    return message_bank_queue::Storage().liveCounts[channel];
}
Filter* CurrentFilter() {
    return *reinterpret_cast<Filter* volatile*>(NFS_AT(bss_009C2BEC));
}
}

int AudioChannelQueue::DrainIncoming(volatile Word* input, DrainFrame* frame) {
    static_assert(offsetof(DrainFrame, head) == 8);
    static_assert(offsetof(DrainFrame, answer) == 12);
    static_assert(sizeof(DrainFrame) == 16);
    const unsigned channel = input[0];
    frame->answer = 0;
    if (channel >= message_bank_queue::kChannelCount || ChannelEnabled(channel) == 0)
        return frame->answer;

    for (;;) {
        // Recompute the native pair address after each callback.
        auto* const pair = ::nfs::Opaque(message_bank_queue::PendingPairs() + channel);
        const bool pending = pair->Key() != 0xffffu;
        input[0] = 0;
        auto* const candidate = reinterpret_cast<volatile Word*>(frame->candidate);
        candidate[0] = 0;
        candidate[1] = 0;
        bool produced = false;
        if (pending) {
            void* const entry = MessageBankRecords::Find(pair);
            if (entry != nullptr) {
                const int result = MessageBankLayout::ReadOptionalSection(
                    entry, reinterpret_cast<MessageBankLayout::OptionalSection*>(frame->candidate));
                produced = result != 0;
                input[0] = static_cast<unsigned>(result);
            }
        }
        int slot = AudioChannelSlots::SelectBest(produced ? frame->candidate : nullptr, channel);
        // The callback can change the original word that holds the produced record.
        if (input[0] != 0 && slot < 0) slot = AudioChannelSlots::SelectBest(nullptr, channel);
        if (slot < 0) return frame->answer;

        const auto& row = message_bank_rows::RowAt(static_cast<unsigned>(slot));
        auto* const message = static_cast<volatile unsigned*>(row.message);
        frame->head = *message;
        Filter* const filter = CurrentFilter();
        if (filter == nullptr || filter(const_cast<unsigned*>(&frame->head)) == 1) {
            MessageBankStorage::ClearChannel(channel);
            const int started = AudioChannelSlots::PickEntry(slot);
            frame->answer = started;
            if (started != 0) {
                AudioChannelSlots::ReleaseBefore(slot);
                AudioChannelSlots::Release(slot);
                return frame->answer;
            }
        }
        AudioChannelSlots::Release(slot);
    }
}

int AudioChannelQueue::DrainDefault() { return Drain(0); }

} // namespace nfs::audio

#include "game/audio/banks/message_bank_queue_storage.h"
#include "game/audio/channels/channel_entry_selection.h"
#include "game/audio/banks/message_bank_cache.h"
#include "game/audio/banks/message_bank_resident_rows.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/queues/channel_slots.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include <cstddef>

namespace nfs::audio {
unsigned Clock_834580();

struct __attribute__((may_alias)) AudioChannelSlots::SelectionFrame {
    volatile unsigned clock;
    volatile int blocked;
    volatile unsigned expired;
    volatile unsigned matched;
    volatile int bestIndex;
    volatile unsigned short bestTag;
    unsigned short unk16;
    volatile int bestPriority;
    volatile unsigned bestAge;
    volatile int index;
};

namespace {
struct __attribute__((may_alias)) RecordHeader {
    volatile unsigned short key;
    volatile unsigned short deadline;
    volatile unsigned short priority;
    unsigned char unk06[4];
    volatile unsigned char flags;
};
using message_bank_rows::ResidentRow;
using message_bank_rows::RowAt;
struct __attribute__((may_alias)) KeyList {
    volatile int count;
    volatile unsigned short* volatile keys;
};
using Refill = int(int attempt, int* table);
static_assert(offsetof(RecordHeader, flags) == 10);
static_assert(offsetof(KeyList, keys) == 4);

volatile unsigned& ProbeEnabled(unsigned channel) {
    return reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009C29F8))[channel];
}
volatile unsigned& ClockOffset() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009C2A18));
}
volatile unsigned& ChannelCount(unsigned channel) {
    return message_bank_queue::Storage().liveCounts[channel];
}
volatile int& ChannelOwner(unsigned channel) {
    return message_bank_queue::Storage().assignedRows[channel];
}
Refill* CurrentRefill() {
    return *reinterpret_cast<Refill* volatile*>(NFS_AT(bss_009C2BF0));
}
bool Matches(KeyList* list, RecordHeader* record) {
    if (list == nullptr) return true;
    const int count = list->count;
    if (count <= 0) return false;
    const unsigned short key = record->key;
    volatile unsigned short* keys = list->keys;
    for (int seen = 0; seen < count; ++seen, ++keys) {
        if (*keys == key) return true;
    }
    return false;
}
}

unsigned AudioChannelSlots::SetClockOffset(unsigned offset) {
    ClockOffset() = offset;
    return offset;
}

int AudioChannelSlots::SelectIncoming(volatile Word* input, SelectionFrame* frame) {
    static_assert(sizeof(SelectionFrame) == 36);
    static_assert(offsetof(SelectionFrame, blocked) == 4);
    static_assert(offsetof(SelectionFrame, matched) == 12);
    static_assert(offsetof(SelectionFrame, bestTag) == 20);
    static_assert(offsetof(SelectionFrame, index) == 32);
    const unsigned ticks = Clock_834580();
    const unsigned now = ticks + ClockOffset();
    frame->bestIndex = -1;
    frame->clock = now;
    frame->bestAge = 0xffffffffu;
    frame->bestPriority = 0;
    // Native initializes the full word, then updates only the lower half.
    *reinterpret_cast<volatile Word*>(&frame->bestTag) = 0;
    frame->index = 0;
    for (unsigned row = 0; row < message_bank_rows::kResidentRowCount; ++row) {
        ResidentRow& slot = RowAt(row);
        const unsigned char occupied = slot.occupied;
        unsigned channel = 0;
        unsigned wanted = 0;
        if (occupied != 0) {
            channel = slot.channel;
            wanted = input[1];
        }
        if (occupied != 0 && channel == wanted) {
            auto* const keys = reinterpret_cast<KeyList*>(input[0]);
            auto* const record = static_cast<RecordHeader*>(slot.record);
            frame->expired = 0;
            frame->blocked = 0;
            frame->matched = 1;
            if (keys != nullptr) {
                frame->matched = 0;
                if (Matches(keys, record)) frame->matched = 1;
                frame->matched = frame->matched;
            }
            const unsigned clock = frame->clock;
            const unsigned short deadline = record->deadline;
            const unsigned age = clock - slot.stamp;
            if (deadline != 0 && age > deadline) frame->expired = 1;
            if (ProbeEnabled(input[1]) == 1 && (record->flags & 2u) != 0) {
                frame->blocked = *static_cast<int*>(slot.message);
                frame->blocked = MessageBankCache::IsBelow(const_cast<int*>(&frame->blocked), record);
            }
            if (frame->expired != 0) {
                Release(frame->index);
            } else if (frame->matched != 0 && frame->blocked == 0) {
                const int priority = record->priority;
                const int bestPriority = frame->bestPriority;
                if (priority > bestPriority) {
                    frame->bestIndex = frame->index;
                    frame->bestTag = slot.tag;
                    frame->bestPriority = priority;
                    frame->bestAge = age;
                } else if (priority == bestPriority) {
                    const unsigned bestAge = frame->bestAge;
                    bool replace = age < bestAge;
                    if (age == bestAge) {
                        const unsigned short bestTag = frame->bestTag;
                        replace = slot.tag > bestTag;
                    }
                    if (replace) {
                        frame->bestIndex = frame->index;
                        frame->bestTag = slot.tag;
                        frame->bestAge = age;
                    }
                }
            }
        }
        frame->index = static_cast<int>(static_cast<unsigned>(frame->index) + 1u);
    }
    return frame->bestIndex;
}

int AudioChannelSlots::AssignedSlot(unsigned channel) {
    return ChannelOwner(channel);
}

int AudioChannelSlots::PickEntry(int slot) {
    auto* const table = static_cast<int*>(RowAt(static_cast<unsigned>(slot)).message);
    if (table == nullptr) return 0;
    int picked = ChannelEntrySelection::Choose(table);
    if (picked == 0 && CurrentRefill() != nullptr) {
        unsigned attempt = 0;
        int refilled;
        do {
            refilled = CurrentRefill()(static_cast<int>(attempt), table);
            if (refilled >= 0) picked = ChannelEntrySelection::Choose(table);
            ++attempt;
        } while (picked == 0 && refilled > 0);
    }
    return picked < 0 ? 0 : picked;
}

void AudioChannelSlots::Release(int index) {
    // Native keeps this value in EBX across the release callback.
    asm volatile("" : "+r"(index) : : "memory");
    if (index < 0 || index >= static_cast<int>(message_bank_rows::kResidentRowCount)) return;
    ResidentRow& slot = RowAt(static_cast<unsigned>(index));
    void* const block = slot.message;
    if (block != nullptr) {
        MessageBankRuntime::Release(block);
        slot.message = nullptr;
    }
    const unsigned channel = slot.channel;
    slot.occupied = 0;
    if (ChannelOwner(channel) == index) ChannelOwner(channel) = -1;
    const unsigned remaining = ChannelCount(channel) - 1u;
    ChannelCount(channel) = remaining;
    if ((remaining & 0x80000000u) != 0) ChannelCount(channel) = 0;
}

void AudioChannelSlots::ReleaseBeforeIncoming(volatile Word* input) {
    ResidentRow& named = RowAt(input[0]);
    const unsigned short bound = named.tag;
    const unsigned stamp = named.stamp;
    const unsigned channel = named.channel;
    for (unsigned row = 0; row < message_bank_rows::kResidentRowCount; ++row) {
        if (row == input[0]) continue;
        ResidentRow& slot = RowAt(row);
        if (slot.occupied == 0 || slot.channel != channel) continue;
        const unsigned otherStamp = slot.stamp;
        if (otherStamp > stamp) continue;
        if (otherStamp == stamp && slot.tag >= bound) continue;
        if ((static_cast<RecordHeader*>(slot.record)->flags & 4u) == 0) Release(static_cast<int>(row));
    }
}

} // namespace nfs::audio

NFS_BIND_CODE(0x00834576, nfs::audio::AudioChannelSlots::SetClockOffset);
NFS_DIAGNOSTIC_CODE(0x00834576, nfs::audio::AudioChannelSlots::SetClockOffset);

#include "game/audio/banks/message_bank_queue_storage.h"
#include "game/audio/device/device_draw_history.h"
#include "game/audio/banks/message_bank_resident_rows.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_records.h"
#include "game/audio/queues/channel_messages.h"
#include "game/audio/queues/channel_slots.h"
#include "game/audio/runtime/audio_runtime_session.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include <cstddef>

namespace nfs::audio {
unsigned Clock_834580();

struct __attribute__((may_alias)) AudioChannelMessages::DeliveryFrame {
    volatile int kindOrSlot;
    volatile int channel;
};

namespace {
typedef unsigned AliasWord __attribute__((may_alias));
struct __attribute__((may_alias)) MessageRecord {
    volatile unsigned short key;
    volatile unsigned short deadline;
    volatile unsigned short priority;
    unsigned char unk06[3];
    volatile signed char admissionFloor;
    volatile unsigned char flags;
};
using message_bank_rows::ResidentRow;
using message_bank_rows::RowAt;
static_assert(offsetof(MessageRecord, admissionFloor) == 9);
static_assert(offsetof(MessageRecord, flags) == 10);
volatile unsigned& Count(unsigned channel) {
    return message_bank_queue::Storage().liveCounts[channel];
}
volatile int& Owner(unsigned channel) {
    return message_bank_queue::Storage().assignedRows[channel];
}
volatile unsigned& Busy() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009C29E8));
}
volatile unsigned& LastStamp() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009C2A1C));
}
volatile unsigned short& SameStampTag() {
    return *reinterpret_cast<volatile unsigned short*>(NFS_AT(bss_009C29F0));
}
volatile AliasWord& WordAt(unsigned address) {
    return *reinterpret_cast<volatile AliasWord*>(address);
}
}

int AudioChannelMessages::ClaimIncoming(volatile Word* input) {
    for (unsigned row = 0; row < message_bank_rows::kResidentRowCount; ++row) {
        if (RowAt(row).occupied == 0) return static_cast<int>(row);
    }
    const unsigned now = Clock_834580();
    for (unsigned row = 0; row < message_bank_rows::kResidentRowCount; ++row) {
        ResidentRow& slot = RowAt(row);
        auto* const record = static_cast<MessageRecord*>(slot.record);
        const unsigned span = record->deadline;
        if (span != 0 && now - slot.stamp > span &&
            reinterpret_cast<unsigned>(&slot) != ::nfs::Opaque(
                reinterpret_cast<unsigned>(&message_bank_queue::Storage().assignedRows[4]))) {
            AudioChannelSlots::Release(static_cast<int>(row));
            return static_cast<int>(row);
        }
    }
    for (unsigned row = 0; row < message_bank_rows::kResidentRowCount; ++row) {
        ResidentRow& slot = RowAt(row);
        auto* const record = static_cast<MessageRecord*>(slot.record);
        const unsigned priority = record->priority;
        const unsigned limit = input[0];
        const unsigned channel = slot.channel;
        if (priority <= limit && channel == input[1]) {
            slot.occupied = 0;
            Count(channel) = Count(channel) - 1u;
            return static_cast<int>(row);
        }
    }
    return -1;
}

int AudioChannelMessages::DeliverIncoming(volatile Word* input, DeliveryFrame* frame) {
    static_assert(sizeof(DeliveryFrame) == 8);
    static_assert(offsetof(DeliveryFrame, channel) == 4);
    int taken = 0;
    if (Busy() == 0) {
        void* const original = reinterpret_cast<void*>(input[0]);
        Busy() = 1;
        if (original != nullptr) {
            frame->kindOrSlot = *reinterpret_cast<volatile int*>(original);
            MessageRecord* const record = static_cast<MessageRecord*>(MessageBankRecords::Find(
                const_cast<int*>(&frame->kindOrSlot)));
            if (record != nullptr) {
                // Native leaves channel untouched until this provider publishes it.
                const int routed = MessageBankRecords::ReadRoute(
                    const_cast<int*>(&frame->kindOrSlot), const_cast<int*>(&frame->channel));
                if (routed != 0) {
                    const int floor = record->admissionFloor;
                    const int asked = static_cast<unsigned short>(DeviceDrawHistory::DrawUnrepeated(100, -1));
                    if (asked <= floor) {
                        const unsigned priority = record->priority;
                        const unsigned channel = frame->channel;
                        const int index = ClaimSlot(priority, channel);
                        frame->kindOrSlot = index;
                        if (index >= 0) {
                            const unsigned stamp = Clock_834580();
                            if (stamp == LastStamp()) {
                                SameStampTag() = static_cast<unsigned short>(SameStampTag() + 1u);
                            } else {
                                SameStampTag() = 0;
                            }
                            unsigned publishedChannel = frame->channel;
                            const unsigned short tag = SameStampTag();
                            ResidentRow& slot = RowAt(static_cast<unsigned>(index));
                            LastStamp() = stamp;
                            slot.stamp = stamp;
                            void* const previous = slot.message;
                            slot.record = record;
                            slot.channel = static_cast<unsigned char>(publishedChannel);
                            slot.tag = tag;
                            if (previous != nullptr) {
                                MessageBankRuntime::Release(previous);
                                publishedChannel = frame->channel;
                            }
                            slot.message = reinterpret_cast<void*>(input[0]);
                            Count(publishedChannel) = Count(publishedChannel) + 1u;
                            const int publishedIndex = frame->kindOrSlot;
                            slot.occupied = 1;
                            Owner(publishedChannel) = publishedIndex;
                            if ((record->flags & 0x20u) != 0) AudioRuntimeSession::ReleaseChannelSlot(publishedChannel);
                            taken = 1;
                        }
                    }
                }
            }
        }
    }
    // A reentrant refusal also clears the latch, exactly like the normal exit.
    Busy() = 0;
    return taken;
}

int AudioChannelMessages::PostIncoming(volatile Word* input) {
    const unsigned countBits = input[1];
    const int count = __builtin_bit_cast(int, countBits);
    auto* const message = static_cast<volatile Word*>(MessageBankRuntime::Allocate(static_cast<unsigned>(count) * 4u + 4u));
    if (message == nullptr) return 0;
    message[0] = input[0];
    int index = 1;
    if (index <= count) {
        do {
            // Forward word copies keep source rereads and raw address/count wrap.
            const unsigned row = static_cast<unsigned>(index);
            const unsigned value = WordAt(reinterpret_cast<unsigned>(input) + (row + 1u) * 4u);
            WordAt(reinterpret_cast<unsigned>(message) + row * 4u) = value;
            index = __builtin_bit_cast(int, row + 1u);
        } while (index <= count);
    }
    const int taken = Deliver(const_cast<Word*>(message));
    if (taken == 0) MessageBankRuntime::Release(const_cast<Word*>(message));
    return taken;
}

} // namespace nfs::audio

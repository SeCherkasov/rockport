#include "game/audio/banks/message_bank_run_history.h"
#include "game/audio/banks/message_bank_storage.h"
#include "game/audio/channels/channel_entry_selection.h"
#include "game/audio/device/device_draw_history.h"
#include "game/audio/banks/message_bank_entry_answers.h"
#include "game/audio/banks/message_bank_layout.h"
#include "game/audio/banks/message_bank_pattern_match.h"
#include "game/audio/banks/message_bank_records.h"
#include "game/audio/banks/message_bank_slot_resolution.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
struct ResolutionScratch {
    unsigned char bytes[0x15c];

    void ClearCompletion() {
        // Keep the other bytes from the preceding attempt, including unknown payload.
        volatile unsigned char* const completion = bytes;
        completion[0x91] = 0;
        completion[0x90] = 0;
        auto* slots = reinterpret_cast<volatile MessageBankResolvedSlot*>(bytes);
        for (unsigned slot = 0; slot < 12; ++slot) {
            slots[slot].ready = 0;
        }
    }
};

class EntryChoice final {
public:
    explicit EntryChoice(int* words)
        : requestWords(words), probe(static_cast<unsigned>(
              *static_cast<volatile int*>(words))) {}

    int Choose() {
        if (!Admit()) return 0;
        PrepareOrder();
        if (count == 0) return -1;

        for (unsigned position = 0; position < count; ++position) {
            const int index = static_cast<signed char>(order[position]);
            if (index < 0 || static_cast<unsigned>(index) >= count) break;
            const int answer = TryEntry(index);
            if (answer != 0) return answer;
        }
        return 0;
    }

private:
    int* const requestWords;
    unsigned probe;
    ChannelSelectionEntry* entry = nullptr;
    unsigned channel = 0;
    unsigned run = 0;
    int mode = 0;
    int wanted = 0;
    int refused = 0;
    unsigned count = 0;
    bool patterned = false;
    unsigned pattern = 0;
    unsigned char order[100];
    ResolutionScratch resolution;

    volatile ChannelSelectionEntry& Fields() { return *entry; }

    bool Admit() {
        entry = static_cast<ChannelSelectionEntry*>(MessageBankRecords::Find(&probe));
        if (entry == nullptr) return false;
        if (MessageBankRecords::ReadRoute(&probe, &channel) == 0) return false;
        if (ChannelEntrySelection::BelowRepeatCeiling(0, entry, channel) == 0) return false;

        mode = static_cast<int>(*reinterpret_cast<const volatile unsigned*>(
            NFS_AT(bss_009C29F8) + channel * 4u));
        if (mode == 1) {
            if ((Fields().flags & 1u) != 0) {
                run = MessageBankRecords::ReadCount(&probe);
            } else {
                mode = 0;
            }
        }
        return true;
    }

    void PrepareOrder() {
        wanted = MessageBankEntryAnswers::Collect(&probe, entry, requestWords, &refused);
        ChannelEntrySelection::BuildOrder(entry, order);
        count = Fields().count;
        if (count == 0) return;
        patterned = (Fields().flags & 8u) != 0;
        if (patterned) pattern = MessageBankPatternMatch::Mask(entry, requestWords);
    }

    int TryEntry(int index) {
        const unsigned address = reinterpret_cast<unsigned>(entry);
        const unsigned offset = *reinterpret_cast<const volatile unsigned short*>(
            address + 0xcu + static_cast<unsigned>(index) * 2u);
        auto* const shape = reinterpret_cast<unsigned char*>(address + offset * 4u);
        const unsigned roll = static_cast<unsigned short>(
            DeviceDrawHistory::DrawUnrepeated(100, -1));
        const unsigned admissionPercent = *static_cast<const volatile unsigned char*>(shape + 1);
        if (roll >= admissionPercent) return 0;
        if (MessageBankPatternMatch::Intersects(
                shape, entry, reinterpret_cast<const unsigned*>(requestWords)) == 0) return 0;
        if (MessageBankPatternMatch::Matches(entry, index,
                static_cast<unsigned>(wanted), static_cast<unsigned>(refused)) == 0) return 0;
        if (patterned && static_cast<unsigned short>(MessageBankLayout::ReadWord(
                entry, static_cast<unsigned>(index))) != static_cast<unsigned short>(pattern)) return 0;

        resolution.ClearCompletion();
        if (MessageBankSlotResolution::Settle(
                resolution.bytes, shape, requestWords, mode) <= 0) return 0;
        const int answer = MessageBankRunHistory::Pick(shape, 0, 0, &probe,
            reinterpret_cast<MessageBankResolvedSlot*>(resolution.bytes), static_cast<int>(run));
        if (answer != 0) {
            MessageBankStorage::BindChannel(channel, 0, entry,
                reinterpret_cast<MessageBankResolvedSlot*>(resolution.bytes), shape,
                static_cast<unsigned char>(index), reinterpret_cast<const unsigned*>(requestWords));
        }
        return answer;
    }
};
} // namespace

int ChannelEntrySelection::Choose(int* requestWords) {
    EntryChoice choice(requestWords);
    return choice.Choose();
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00834314, nfs::audio::ChannelEntrySelection::Choose);
NFS_DIAGNOSTIC_CODE(0x00834314, nfs::audio::ChannelEntrySelection::Choose);

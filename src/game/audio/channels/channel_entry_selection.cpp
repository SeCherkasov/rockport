#include "game/audio/banks/message_bank_queue_storage.h"
#include "game/audio/device/device_draw_history.h"
#include "game/audio/channels/channel_entry_selection.h"
#include <bit>
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
int Signed(unsigned word) { return std::bit_cast<int>(word); }
unsigned Word(int value) { return std::bit_cast<unsigned>(value); }
unsigned char CodeAt(const ChannelSelectionEntry* entry, unsigned index) {
    const unsigned address = reinterpret_cast<unsigned>(entry);
    const unsigned offset = *reinterpret_cast<const volatile unsigned short*>(
        address + 0xcu + index * 2u);
    return *reinterpret_cast<const volatile unsigned char*>(address + offset * 4u);
}

struct WeightedOrder {
    const ChannelSelectionEntry* entry;
    const unsigned count;
    int weights[100]; // Native capacity and unchecked indexing are retained.
    WeightedOrder(const ChannelSelectionEntry* value, unsigned length)
        : entry(value), count(length) {}
    int total = 0;
    unsigned placed = 0;

    void CollectWeights() {
        for (unsigned index = 0; index < count; ++index) {
            const unsigned char code = CodeAt(entry, index);
            weights[index] = Signed(ChannelEntrySelection::Weight(code));
            // The second table read is intentional, not a cached first result.
            total = Signed(Word(total) + ChannelEntrySelection::Weight(code));
        }
    }
    void DrawWeighted(volatile unsigned* outputWord) {
        while (total > 0) {
            int roll = static_cast<unsigned short>(DeviceDrawHistory::DrawUnrepeated(total, -1));
            unsigned selected = 0;
            while (selected < count) {
                roll = Signed(Word(roll) - Word(weights[selected]));
                if (roll < 0) break;
                ++selected;
            }
            // Native reloads its incoming output word after each draw callback.
            auto* output = reinterpret_cast<volatile unsigned char*>(*outputWord);
            output[placed] = static_cast<unsigned char>(selected);
            total = Signed(Word(total) - Word(weights[selected]));
            ++placed;
            weights[selected] = 0;
        }
    }
    void AppendZeroWeights(volatile unsigned* outputWord) {
        if (count == 0) return;
        unsigned cursor = *outputWord + placed;
        for (unsigned index = 0; index < count; ++index) {
            if (ChannelEntrySelection::Weight(CodeAt(entry, index)) == 0) {
                *reinterpret_cast<volatile unsigned char*>(cursor) =
                    static_cast<unsigned char>(index);
                ++cursor;
            }
        }
    }
};

__attribute__((noipa)) void BuildOrderIncoming(
        const ChannelSelectionEntry* entry, volatile unsigned* outputWord) {
    const unsigned count = static_cast<const volatile ChannelSelectionEntry*>(entry)->count;
    WeightedOrder order(entry, count);
    order.CollectWeights();
    order.DrawWeighted(outputWord);
    order.AppendZeroWeights(outputWord);
}
} // namespace

unsigned ChannelEntrySelection::Weight(unsigned char code) {
    const auto* table = reinterpret_cast<const volatile unsigned*>(NFS_AT(data_0090D250));
    return (code & 0x1fu) * table[code >> 5];
}

__attribute__((naked, noipa)) void ChannelEntrySelection::BuildOrder(
        const ChannelSelectionEntry*, unsigned char*) {
    // The typed direct edge also borrows its real output argument cell.
    asm volatile("leal 8(%%esp), %%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl 8(%%esp)\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [run] "i"(&BuildOrderIncoming) : "memory");
}

int NFS_REGPARM3 ChannelEntrySelection::BelowRepeatCeiling(
        int, const ChannelSelectionEntry* entry, unsigned channel) {
    const auto* fields = static_cast<const volatile ChannelSelectionEntry*>(entry);
    const unsigned address = message_bank_queue::PendingAddress(channel);
    if (fields->key != *reinterpret_cast<const volatile message_bank_queue::KeyHalf*>(
            address)) return 1;
    const int ceiling = fields->repeatCeiling & 0xf;
    if (ceiling <= 0) return 1;
    return *reinterpret_cast<const volatile int*>(
        address + offsetof(message_bank_queue::PendingPair, repeats)) < ceiling ? 1 : 0;
}

int NFS_REGPARM3 ChannelEntrySelection::AllowsMode(
        int, int, const ChannelSelectionEntry* entry, int mode) {
    const unsigned kind = static_cast<const volatile ChannelSelectionEntry*>(entry)->mode & 3u;
    if (kind == 1) return mode == 2 ? 1 : 0;
    if (kind == 2) return mode != 2 ? 1 : 0;
    return kind == 0 ? 1 : 0;
}

// Native Scale keeps EDX: the native order loop carries its index through it.
__attribute__((naked, noipa)) unsigned ChannelSelectionWeight(unsigned char) {
    asm volatile("pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[weight]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%edx\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [weight] "i"(&ChannelEntrySelection::Weight) : "memory");
}

__attribute__((naked, noipa)) void NativeChannelSelectionOrder(unsigned char*) {
    // Original entry is in EDI; the only incoming stack word is output.
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%edi\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [run] "i"(&BuildOrderIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x008335d2, nfs::audio::ChannelSelectionWeight);
NFS_DIAGNOSTIC_CODE(0x008335d2, nfs::audio::ChannelSelectionWeight);
NFS_BIND_CODE(0x008335f7, nfs::audio::NativeChannelSelectionOrder);
NFS_DIAGNOSTIC_CODE(0x008335f7, nfs::audio::NativeChannelSelectionOrder);
NFS_BIND_CODE(0x008336b3, nfs::audio::ChannelEntrySelection::BelowRepeatCeiling);
NFS_DIAGNOSTIC_CODE(0x008336b3, nfs::audio::ChannelEntrySelection::BelowRepeatCeiling);
NFS_BIND_CODE(0x008336db, nfs::audio::ChannelEntrySelection::AllowsMode);
NFS_DIAGNOSTIC_CODE(0x008336db, nfs::audio::ChannelEntrySelection::AllowsMode);

#include "game/audio/device/device_draw_history.h"
#include "game/audio/banks/message_bank_run_history.h"
#include <cstddef>

namespace nfs::audio {
// Accepted draw service; this owner consumes its original low AX reply only.
namespace {
struct __attribute__((packed, may_alias)) HistoryPrefix {
    unsigned char unk_00[0x91];
    unsigned char length;
};
struct __attribute__((packed, may_alias)) ShapePrefix {
    unsigned char unk_00[2];
    unsigned char runCountTimesFour;
};
struct __attribute__((packed, may_alias)) RunDescriptor {
    unsigned char offset;
    unsigned char length;
    unsigned char unk_02[10];
};
static_assert(sizeof(HistoryPrefix) == 0x92);
static_assert(offsetof(HistoryPrefix, length) == 0x91);
static_assert(offsetof(ShapePrefix, runCountTimesFour) == 2);
static_assert(sizeof(RunDescriptor) == 12);
static_assert(offsetof(RunDescriptor, length) == 1);
constexpr unsigned RunsOffset = sizeof(HistoryPrefix);
constexpr unsigned Capacity = 200;

volatile unsigned char& Byte(unsigned address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}
volatile HistoryPrefix& History(void* block) {
    return *static_cast<volatile HistoryPrefix*>(block);
}
const volatile RunDescriptor& Descriptor(unsigned address) {
    return *reinterpret_cast<const volatile RunDescriptor*>(address);
}

// The draw can update bank state. Read the two bytes after it, then publish
// the tail before the drawn position, including when both positions coincide.
void ShuffleRun(unsigned run, int remaining) {
    while (remaining > 1) {
        const unsigned pick = static_cast<unsigned short>(
            DeviceDrawHistory::DrawUnrepeated(remaining, -1));
        const unsigned drawnAddress = run + pick;
        const unsigned char drawn = Byte(drawnAddress);
        const unsigned tailAddress = run + static_cast<unsigned>(remaining) - 1u;
        const unsigned char tail = Byte(tailAddress);
        Byte(tailAddress) = drawn;
        Byte(drawnAddress) = tail;
        --remaining;
    }
}
} // namespace

int MessageBankRunHistory::AppendIncoming(void* block, volatile unsigned char* value) {
    volatile HistoryPrefix& history = History(block);
    const unsigned length = history.length;
    if (length >= Capacity) { return 0; }
    // The original reads just the low incoming byte, only after the limit test.
    const unsigned char next = *value;
    Byte(reinterpret_cast<unsigned>(block) + RunsOffset + length) = next;
    history.length = static_cast<unsigned char>(history.length + 1u);
    return 1;
}

void MessageBankRunHistory::ShuffleIncoming(void* header, volatile Word* block) {
    const auto& shape = *static_cast<const volatile ShapePrefix*>(header);
    const unsigned rounds = shape.runCountTimesFour >> 2;
    if (rounds == 0) { return; }
    // Metadata stays on the initial block. The run base is read afresh from
    // the real incoming block word for each descriptor, after prior draws.
    unsigned descriptor = *block + 8u;
    for (unsigned round = 0; round < rounds; ++round, descriptor += sizeof(RunDescriptor)) {
        const unsigned offset = Descriptor(descriptor).offset;
        const unsigned currentBlock = *block;
        const int length = Descriptor(descriptor).length;
        ShuffleRun(currentBlock + RunsOffset + offset, length);
    }
}
} // namespace nfs::audio

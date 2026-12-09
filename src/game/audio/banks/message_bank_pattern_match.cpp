#include "game/audio/banks/message_bank_pattern_match.h"
#include "game/audio/banks/message_bank_layout.h"
namespace nfs::audio {
__attribute__((noipa)) unsigned MessageBankPatternMatch::MaskIncoming(volatile Word* input) {
    const unsigned codes = MessageBankLayout::ReadMask(reinterpret_cast<void*>(input[0]));
    unsigned cursor = input[1] + 4u; // Native loads the values pointer only after ReadMask.
    unsigned bits = 0;
    for (unsigned shift = 0; shift < 32; shift += 2u, cursor += 4u) {
        const unsigned value = *reinterpret_cast<volatile Word*>(cursor);
        const unsigned code = (codes >> shift) & 3u;
        if ((code == 1u && value != 0) || (code == 2u && value != ~0u))
            bits |= 1u << (shift / 2u);
    }
    return (codes & 0xffff0000u) | bits; // Native MOV AX retains the provider's high16.
}
__attribute__((noipa)) int MessageBankPatternMatch::IntersectsIncoming(void* shape, void* record, volatile Word* input) {
    const auto* header = static_cast<volatile RecordHeader*>(record);
    const unsigned count = header->predicateBits >> 4;
    if (count == 0) return 1;
    const unsigned pad = ((static_cast<volatile RecordHeader*>(shape)->groupBits >> 2) + 3u) & ~3u;
    unsigned words = reinterpret_cast<unsigned>(shape) + pad + 8u;
    unsigned cursor = reinterpret_cast<unsigned>(MessageBankLayout::BitmapEnd(record)) + 1u;
    for (unsigned left = count; left != 0; --left, words += 4u, cursor += 3u) {
        const unsigned mask = *reinterpret_cast<volatile Word*>(words);
        if (mask == 0) continue;
        const unsigned index = *reinterpret_cast<volatile unsigned char*>(cursor);
        const unsigned table = input[0];
        if ((*reinterpret_cast<volatile Word*>(table + index * 4u) & mask) == 0) return 0;
    }
    return 1;
}
__attribute__((noipa)) int MessageBankPatternMatch::MatchesIncoming(volatile Word* input) {
    const unsigned record = input[0];
    const auto* header = reinterpret_cast<volatile RecordHeader*>(record);
    const int width = (static_cast<int>(header->bitCount) + 7) / 8;
    unsigned block = reinterpret_cast<unsigned>(MessageBankLayout::PackedData(reinterpret_cast<void*>(record)));
    const unsigned rows = header->rowCount; // Native held record, fresh field after provider.
    block += static_cast<unsigned>(width) * input[1];
    unsigned other = block + rows * static_cast<unsigned>(width);
    unsigned key = 0, value = 0;
    if (width > 0 && width <= 4) {
        input[0] = static_cast<unsigned>(width); // Actual record slot becomes the byte-loop countdown.
        unsigned shift = 24;
        do {
            const unsigned first = *reinterpret_cast<volatile unsigned char*>(block);
            key += first << shift;
            const unsigned second = *reinterpret_cast<volatile unsigned char*>(other);
            value += second << shift;
            shift -= 8u;
            ++block;
            ++other;
            input[0] = input[0] - 1u;
        } while (input[0] != 0);
    }
    const unsigned mask = input[3];
    const unsigned open = value & ~mask;
    const unsigned selected = key & open;
    const unsigned wanted = input[2];
    return (open & wanted) == selected;
}
} // namespace nfs::audio

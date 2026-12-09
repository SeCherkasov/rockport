#include "game/file/archives/huffman_encoder.h"
namespace nfs::file {
void HuffmanEncoder::InitializeClasses(void* context) {
    auto& state = *static_cast<volatile HuffmanEncoderState*>(context);
    volatile unsigned* const bits = state.classBits;
    volatile unsigned* const base = state.classBase;
    bits[0] = 0;
    base[0] = 0;
    bits[1] = 0;
    base[1] = 0;
    bits[2] = 0;
    base[2] = 0;
    bits[3] = 0;
    base[3] = 0;

    unsigned index = 4;
    for (unsigned left = 8; left != 0; --left, ++index) {
        bits[index] = 1;
        base[index] = 4;
    }
    for (unsigned left = 16; left != 0; --left, ++index) {
        bits[index] = 2;
        base[index] = 12;
    }
    if (index < 60u) {
        for (unsigned left = 60u - index; left != 0; --left, ++index) {
            bits[index] = 3;
            base[index] = 28;
        }
    }
    if (index < 124u) {
        for (unsigned left = 124u - index; left != 0; --left, ++index) {
            bits[index] = 4;
            base[index] = 60;
        }
    }
    if (index < 252u) {
        for (unsigned left = 252u - index; left != 0; --left, ++index) {
            bits[index] = 5;
            base[index] = 124;
        }
    }
}

__attribute__((noipa)) void HuffmanEncoder::WriteBits(void* context, void* output,
    unsigned value, unsigned width) {
    WriteBitsIncoming(context, output, value, &width);
}
__attribute__((noipa)) void HuffmanEncoder::WriteBitsIncoming(void* context,
    void* output, unsigned value, volatile unsigned* widthCell) {
    auto& state = *static_cast<volatile HuffmanEncoderState*>(context);
    auto& sink = *static_cast<volatile HuffmanOutput*>(output);
    unsigned width = *widthCell;
    if (width > 16u) {
        WriteBits(context, output, value >> 16, width - 16u);
        width = 16u;
    }
    const unsigned held = state.bufferedBits + width;
    state.bufferedBits = held;
    const unsigned mask = state.masks[width];
    state.bitWindow = state.bitWindow + ((value & mask) << ((24u - held) & 31u));
    unsigned comparison = 7u;
    if (held <= comparison) return;
    do {
        const unsigned cursor = sink.bytes;
        const unsigned base = sink.address;
        *widthCell = comparison;
        const unsigned char byte = reinterpret_cast<volatile unsigned char*>(&state.bitWindow)[2];
        *reinterpret_cast<volatile unsigned char*>(base + cursor) = byte;
        sink.bytes = sink.bytes + 1u;
        const unsigned window = state.bitWindow;
        const unsigned buffered = state.bufferedBits;
        const unsigned emitted = state.emittedBytes;
        state.bufferedBits = buffered - 8u;
        comparison = *widthCell;
        state.bitWindow = window << 8;
        state.emittedBytes = emitted + 1u;
    } while (state.bufferedBits > comparison);
}
}

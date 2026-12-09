#include "game/file/archives/huffman_encoder.h"
#include "core/fill.h"
#include <bit>
#include "core/original.h"
namespace nfs::net {
void NFS_REGPARM3 HUFF_writenum(unsigned, unsigned, unsigned, void*, unsigned);
}
namespace nfs::file {
namespace {
// Address arithmetic is deliberate: the native gap/delta walks may cross
// from counts into differences. No C++ array bound is imposed on that walk.
typedef unsigned __attribute__((may_alias)) HuffmanWord;
class Plane {
public:
    explicit Plane(volatile unsigned* words) : address(reinterpret_cast<unsigned>(words)) {}
    volatile HuffmanWord& operator[](unsigned index) const {
        return *reinterpret_cast<volatile HuffmanWord*>(address + index * 4u);
    }
    operator unsigned*() const { return reinterpret_cast<unsigned*>(address); }
private:
    unsigned address;
};

// 0x0064ECA0 HUFF_writenum: the value in eax, context and sink on the
// stack, caller cleans; the edx and ecx slots are placeholders.
void WriteNumber(unsigned value, void* context, void* sink) {
    ::nfs::net::HUFF_writenum(value, 0u, 0u, context, reinterpret_cast<unsigned>(sink));
}

// The code of symbol `symbol`: its code word, its length.
void WriteCode(void* context, void* sink, unsigned symbol) {
    auto& state = *static_cast<volatile HuffmanEncoderState*>(context);
    const unsigned width = Plane(state.widths)[symbol];
    const unsigned code = Plane(state.codes)[symbol];
    HuffmanEncoder::WriteBits(context, sink, code, width);
}

// One symbol. The escape symbol goes out as its code, then HUFF_writenum
// of zero written inline (the two table words read after the code, the
// single 1 bit in code+1 bits, minus the base in code+2 bits), then the
// symbol itself in nine bits (0x0064FC3C..0x0064FC88 and its copies at
// 0x0064FD45 and 0x0064FE49).
void WriteSymbol(void* context, void* sink, unsigned symbol) {
    auto& state = *static_cast<volatile HuffmanEncoderState*>(context);
    const unsigned escape = state.escapeStart;
    if (symbol != escape) {
        WriteCode(context, sink, symbol);
        return;
    }
    WriteCode(context, sink, escape);
    const unsigned code = Plane(state.classBits)[0];
    const unsigned base = Plane(state.classBase)[0];
    HuffmanEncoder::WriteBits(context, sink, 1u, code + 1);
    HuffmanEncoder::WriteBits(context, sink, 0u - base, code + 2);
    HuffmanEncoder::WriteBits(context, sink, symbol, 9u);
}

// 0x0064FA00, 1358 bytes. HUFF_pack. Writes the escape symbol in eight
// bits and the [+0x2DC0] words from +0xD04 through HUFF_writenum; clears
// the 0x100-byte map at +0 (`rep stosd`, 0x40 words) and writes the
// [+0x2DC4] symbols listed from +0x2DEC as positions in a move-to-front
// walk over that map. Without [+0x2DD4] the escape becomes 0x7D00. Then
// walks the source [+0x2DB0, +0x2DB4): a byte equal to the previous one
// starts a run of up to 0x7530 bytes, costed three ways (the literal
// codes, the escape plus a count, a split over the run codes esc+1 ..
// esc+n-1) and written the cheapest way; every symbol is then written as
// a delta code when [+0x2DD8] allows and that code is shorter, otherwise
// by itself. Ends with the escape, a zero count, 2 in two bits and 0 in
// seven. The local progress word of 0x0064FEB4..0x0064FED8 is written and
// never read. All costs compare unsigned, the delta range signed.
void WriteDescription(void* context, void* sink) {
    auto& state = *static_cast<volatile HuffmanEncoderState*>(context);
    HuffmanEncoder::WriteBits(context, sink, state.escapeStart, 8u);

    // 0x0064FA1D..0x0064FA50: the table from +0xD04.
    for (unsigned i = 1; i <= state.widestCode; ++i) {
        WriteNumber(Plane(state.widthCounts)[(i - 1) + 1u], context,
                       sink);
    }

    // 0x0064FA50..0x0064FAB6: the move-to-front list.
    ::nfs::FillWords(context, 0u, 0x40u);
    volatile unsigned char* const map = state.symbolMap;
    unsigned position = 0xff;
    for (unsigned j = 0; j < state.symbolCount; ++j) {
        const unsigned wanted = Plane(state.symbolsByWidth)[j];
        unsigned free = 0xffffffffu;
        do {
            position = (position + 1) & 0xff;
            if (map[position] == 0) {
                ++free;
            }
        } while (wanted != position);
        map[position] = 1;
        WriteNumber(free, context, sink);
    }

    if (state.escapeLength == 0) {
        state.escapeStart = 0x7d00u;
    }

}

void WriteSource(void* context, void* sink) {
    auto& state = *static_cast<volatile HuffmanEncoderState*>(context);
    const unsigned char* cursor = state.sourceBegin;
    unsigned previous = 0x100;
    unsigned progress = 0;
    if (cursor < state.sourceEnd) {
        do {
            unsigned current = *cursor++;
            if (current == previous) {
                // 0x0064FB04..0x0064FB29: the rest of the run.
                const unsigned char* limit = cursor + 0x7530;
                const unsigned char* const end = state.sourceEnd;
                if (limit > end) {
                    limit = end;
                }
                unsigned count = 0;
                while (cursor < limit) {
                    current = *cursor++;
                    ++count;
                    if (current != previous) {
                        break;
                    }
                }

                // 0x0064FB29..0x0064FC10: the three costs.
                const unsigned codes = state.escapeLength;
                unsigned repeatCost = 0x7d00;
                unsigned splitCost = 0x7d00;
                const unsigned literalCost =
                    Plane(state.widths)[previous] * count;
                if (codes != 0) {
                    const unsigned escape = state.escapeStart;
                    if (Plane(state.counts)[escape] != 0) {
                        if (count >= 0xfc) {
                            repeatCost = 0x14;
                        } else {
                            repeatCost =
                                Plane(state.widths)[escape] +
                                Plane(state.classBits)[count] * 2 +
                                3;
                        }
                    }
                    if (codes > 1) {
                        const unsigned first = state.escapeStart;
                        unsigned rest = count;
                        splitCost = 0;
                        for (unsigned k = codes - 1; k != 0; --k) {
                            if (Plane(state.counts)[first + k] != 0) {
                                const unsigned times = rest / k;
                                splitCost +=
                                    Plane(state.widths)[first + k] *
                                    times;
                                rest -= times * k;
                            }
                        }
                        if (rest != 0) {
                            splitCost = 0x7d00;
                        }
                    }
                }

                if (literalCost <= repeatCost && literalCost <= splitCost) {
                    // 0x0064FC26..0x0064FCB1: the run as literals.
                    for (unsigned n = count; n != 0; --n) {
                        WriteSymbol(context, sink, previous);
                    }
                } else if (repeatCost < splitCost) {
                    // 0x0064FCBC..0x0064FCE5: the escape and the count.
                    WriteCode(context, sink,
                                    state.escapeStart);
                    WriteNumber(count, context, sink);
                } else {
                    // 0x0064FCEA..0x0064FDCB: the run codes, longest first.
                    unsigned rest = count;
                    for (unsigned k = state.escapeLength - 1;
                         k != 0; --k) {
                        if (Plane(state.counts)[state.escapeStart + k] == 0) {
                            continue;
                        }
                        const unsigned times = rest / k;
                        rest -= times * k;
                        for (unsigned n = times; n != 0; --n) {
                            WriteSymbol(context, sink,
                                       state.escapeStart + k);
                        }
                    }
                }
            }

            // 0x0064FDD5..0x0064FE37: a delta code when it is shorter.
            bool delta = false;
            if (state.deltaLength != 0) {
                const int difference = static_cast<int>(current - previous);
                if (difference <= state.deltaHigh &&
                    difference >= state.deltaLow) {
                    const unsigned base = state.deltaStart;
                    unsigned index =
                        base + static_cast<unsigned>(difference) * 2 - 2;
                    if (current < previous) {
                        index = base + (previous - current) * 2 - 1;
                    }
                    const unsigned length =
                        Plane(state.widths)[index];
                    if (length < Plane(state.widths)[current]) {
                        HuffmanEncoder::WriteBits(context, sink,
                                        Plane(state.codes)[index],
                                        length);
                        delta = true;
                    }
                }
            }
            previous = current;
            if (!delta) {
                WriteSymbol(context, sink, current);
            }

            // 0x0064FEB4..0x0064FED8: the progress word, never read.
            const unsigned done = reinterpret_cast<unsigned>(cursor) -
                reinterpret_cast<unsigned>(state.sourceBegin);
            const unsigned step = state.emittedBytes;
            if (std::bit_cast<int>(done) >= std::bit_cast<int>(progress + step)) {
                progress = done - step;
            }
        } while (cursor < state.sourceEnd);
    }

}

void WriteEnd(void* context, void* sink) {
    auto& state = *static_cast<volatile HuffmanEncoderState*>(context);
    // 0x0064FEE8..0x0064FF45: the end mark.
    const unsigned escape = state.escapeStart;
    const unsigned endWidth = Plane(state.widths)[escape];
    const unsigned endCode = Plane(state.codes)[escape];
    HuffmanEncoder::WriteBits(context, sink, endCode, endWidth);
    const unsigned code = Plane(state.classBits)[0];
    const unsigned base = Plane(state.classBase)[0];
    HuffmanEncoder::WriteBits(context, sink, 1u, code + 1);
    HuffmanEncoder::WriteBits(context, sink, 0u - base, code + 2);
    HuffmanEncoder::WriteBits(context, sink, 2u, 2u);
    HuffmanEncoder::WriteBits(context, sink, 0u, 7u);
}

}
void HuffmanEncoder::EncodeBody(void* context, void* output) {
    WriteDescription(context, output);
    WriteSource(context, output);
    WriteEnd(context, output);
}
}

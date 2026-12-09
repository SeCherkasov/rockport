#include "core/fill.h"
#include "game/file/archives/block_decompression.h"
#include <cstdint>
#if !defined(NFSMW_HOST_RESOURCE_TOOL) && !defined(__x86_64__)
#include "core/original.h"
#include "game/file/original_data/objects.h"
#endif

// The decoder is written as the original runs it, register by register:
// `window` is edx (the last 32 bits read, big-endian, two bytes at a
// time), `bits` is esi (the unread bits left-justified), `left` is ebp
// (the bits still in `bits` minus sixteen; a refill is due when it goes
// negative) and `in` is edi. Every refill check stands where the original
// has one, and shift counts are masked to five bits as x86 masks them.

namespace nfs::file {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned ShiftLeft(unsigned value, unsigned count) {
    return value << (count & 31u);
}

unsigned ShiftRight(unsigned value, unsigned count) {
    return value >> (count & 31u);
}

// The original's frame from esp+0x58 to esp+0x418 (after its four
// pushes), kept as one block so the tables overlap exactly where they
// overlap there: a count or base for bit length 16 lands in the next
// table, as it does in the original.
constexpr unsigned kCounts = 0x000u;   // esp+0x058, dword per length
constexpr unsigned kLimits = 0x040u;   // esp+0x098, dword per length
constexpr unsigned kTable = 0x080u;    // esp+0x0D8, 256 bytes
constexpr unsigned kBase = 0x180u;     // esp+0x1D8, dword per length
constexpr unsigned kLengths = 0x1c0u;  // esp+0x218, 256 bytes
constexpr unsigned kSymbols = 0x2c0u;  // esp+0x318, 256 bytes

}  // namespace

// 0x0064DCA0, 3195 bytes. HUFF_decode: unpacks the Huffman-coded payload
// at `source` into `destination` and answers the unpacked length; a null
// source answers 0 before anything is read. The global 0x0092592C is a
// bit count skipped before the first header field (0x0064DCCF) and after
// the unary prefix of every number (0x0064DF60 and its two copies).
//
// Header (0x0064DCE8..0x0064DED3): a 16-bit type; bit 15 set -> 32-bit
// length, else 24-bit; bit 8 set -> a 32- or 24-bit field skipped first,
// and cleared from the type kept at esp+0x4C. Then the clue byte (the
// escape symbol, esp+0x44).
// Code lengths (0x0064DEF0..0x0064E115): per bit length the count of
// codes, the base (code - symbols so far, esp+0x1D8) and the 16-bit left
// justified limit (esp+0x98), until a nonzero count closes the code
// space; that last limit becomes 0xFFFFFFFF.
// Symbols (0x0064E137..0x0064E36F): each one is the (n+1)-th byte value
// not yet used after the previous one, wrapping at 256.
// Fast table (0x0064E377..0x0064E4C7): for lengths up to 8 the symbol and
// its length for every 8-bit prefix; 0x40 marks a longer code, 0x60 the
// clue.
// Decode (0x0064E4D0..0x0064E896): fast table while the bits last, the
// refill with its pending symbol at 0x0064E57C, long codes by the limit
// search at 0x0064E5C5, and the clue: a run of the previous byte, a
// literal byte, or the end.
// Delta (0x0064E89B..): types 0x32FB/0xB2FB add up once, 0x34FB/0xB4FB
// twice, over the whole unpacked length at `destination`.
//
// Shared implementation for the legacy payload and explicit-span interfaces.
template <bool Bounded, class Skip>
static int DecodePayload(const unsigned char* source,
                             unsigned sourceBytes, unsigned char* destination,
                             unsigned destinationBytes, Skip skipValue) {
    constexpr int failure = Bounded ? -1 : 0;
    if (source == nullptr) {
        return failure;
    }
    if constexpr (Bounded) {
        // Sizes come from the owning resource record, not from this payload.
        if (destination == nullptr ||
            sourceBytes > ~reinterpret_cast<std::uintptr_t>(source) ||
            destinationBytes > ~reinterpret_cast<std::uintptr_t>(destination)) {
            return failure;
        }
    }
    unsigned frame[0xf0];
    unsigned char* const bytes = reinterpret_cast<unsigned char*>(frame);
    auto word = [&](unsigned offset, unsigned index) -> unsigned& {
        return frame[(offset >> 2) + index];
    };

    const unsigned char* in = source;
    unsigned window = 0;
    unsigned bits = 0;
    int left = -16;

    unsigned remaining = sourceBytes;
    int available = 0;
    auto consume = [&](unsigned width) -> bool {
        if constexpr (Bounded) {
            if (available < 0 || width > static_cast<unsigned>(available)) {
                return false;
            }
            available -= static_cast<int>(width);
        }
        return true;
    };
    auto readWindow = [&]() -> bool {
        unsigned high;
        unsigned low;
        if constexpr (Bounded) {
            // The producer returns a byte count, often odd. Zero bits are only
            // speculative lookahead; consume() never lets them become data.
            high = remaining != 0 ? *in++ : 0u;
            if (remaining != 0) {
                --remaining;
                available += 8;
            }
            low = remaining != 0 ? *in++ : 0u;
            if (remaining != 0) {
                --remaining;
                available += 8;
            }
        } else {
            high = in[0];
            low = in[1];
            in += 2;
        }
        window = (window << 16) | (high << 8) | low;
        return true;
    };
    auto refill = [&]() -> bool {
        if (!readWindow()) {
            return false;
        }
        bits = ShiftLeft(window, static_cast<unsigned>(-left));
        left += 16;
        return true;
    };
    auto check = [&]() -> bool {
        return left >= 0 || refill();
    };

    // The number coding of 0x0064DEFC, 0x0064E170 and 0x0064E658: a set
    // top bit takes three bits less four; otherwise the zeros up to a one
    // (counted in place while the top half holds a one, 0x0064DF50, else
    // bit by bit with a refill each, 0x0064DFB0) give the width of the
    // number that follows, answered plus 1 << width less four.
    auto number = [&](unsigned& answer) __attribute__((always_inline)) -> bool {
        unsigned value = 0;
        if (static_cast<int>(bits) < 0) {
            value = bits >> 29;
            if (!consume(3)) {
                return false;
            }
            bits <<= 3;
            left -= 3;
            if (!check()) {
                return false;
            }
            answer = value - 4u;
            return true;
        }
        unsigned width = 2;
        if ((bits & 0xffff0000u) != 0) {
            do {
                if constexpr (Bounded) {
                    // The number must fit the original unsigned word.
                    if (width == 32u) {
                        return false;
                    }
                }
                if (!consume(1)) {
                    return false;
                }
                bits <<= 1;
                ++width;
            } while (static_cast<int>(bits) >= 0);
            left += static_cast<int>(1u - width);
            const unsigned skip = skipValue();
            if constexpr (Bounded) {
                if (skip > 31u) {
                    return false;
                }
            }
            if (!consume(1)) {
                return false;
            }
            bits <<= 1;
            if (skip != 0) {
                value = ShiftRight(bits, 32u - skip);
                if (!consume(skip)) {
                    return false;
                }
                bits = ShiftLeft(bits, skip);
                left -= static_cast<int>(skip);
            }
            if (!check()) {
                return false;
            }
        } else {
            unsigned bit;
            do {
                if constexpr (Bounded) {
                    // The number must fit the original unsigned word.
                    if (width == 32u) {
                        return false;
                    }
                }
                bit = bits >> 31;
                ++width;
                if (!consume(1)) {
                    return false;
                }
                bits <<= 1;
                --left;
                if (!check()) {
                    return false;
                }
            } while (bit == 0);
        }
        if (static_cast<int>(width) > 16) {
            // 0x0064DFE7: the part above sixteen bits, then sixteen more.
            if (width - 16u != 0) {
                value = ShiftRight(bits, 48u - width);
                if (!consume(width - 16u)) {
                    return false;
                }
                bits = ShiftLeft(bits, width - 16u);
                left += static_cast<int>(16u - width);
            }
            if (!check()) {
                return false;
            }
            const unsigned low = bits >> 16;
            if (!consume(16)) {
                return false;
            }
            bits <<= 16;
            left -= 16;
            if (!check()) {
                return false;
            }
            value = (value << 16) | low;
        } else {
            if (width != 0) {
                value = ShiftRight(bits, 32u - width);
                if (!consume(width)) {
                    return false;
                }
                bits = ShiftLeft(bits, width);
                left -= static_cast<int>(width);
            }
            if (!check()) {
                return false;
            }
        }
        answer = value + ShiftLeft(1u, width) - 4u;
        return true;
    };

    // 0x0064DCCF: the skipped bits, then the first sixteen.
    const unsigned skip = skipValue();
    if constexpr (Bounded) {
        if (skip > 31u) {
            return failure;
        }
    }
    if (skip != 0) {
        bits = 0;
        left -= static_cast<int>(skip);
        if constexpr (Bounded) {
            available -= static_cast<int>(skip);
        }
    }
    if (skip == 0 || left < 0) {
        if (!refill()) {
            return failure;
        }
    }

    unsigned type = bits >> 16;
    if (!consume(16)) {
        return failure;
    }
    bits <<= 16;
    left -= 16;
    if (!check()) {
        return failure;
    }
    unsigned high;
    if ((type & 0x8000u) != 0) {
        if ((type & 0x100u) != 0) {
            if (!consume(16)) {
                return failure;
            }
            bits <<= 16;
            left -= 16;
            if (!check()) {
                return failure;
            }
            if (!consume(16)) {
                return failure;
            }
            bits <<= 16;
            left -= 16;
            if (!check()) {
                return failure;
            }
        }
        type &= 0xfffffeffu;
        high = bits >> 16;
        if (!consume(16)) {
            return failure;
        }
        bits <<= 16;
        left -= 16;
    } else {
        if ((type & 0x100u) != 0) {
            if (!consume(8)) {
                return failure;
            }
            bits <<= 8;
            left -= 8;
            if (!check()) {
                return failure;
            }
            if (!consume(16)) {
                return failure;
            }
            bits <<= 16;
            left -= 16;
            if (!check()) {
                return failure;
            }
        }
        type &= 0xfffffeffu;
        high = bits >> 24;
        if (!consume(8)) {
            return failure;
        }
        bits <<= 8;
        left -= 8;
    }
    if (!check()) {
        return failure;
    }
    const unsigned low = bits >> 16;
    if (!consume(16)) {
        return failure;
    }
    bits <<= 16;
    left -= 16;
    if (!check()) {
        return failure;
    }
    const unsigned length = (high << 16) | low;
    if constexpr (Bounded) {
        if (length > destinationBytes || length > 0x7fffffffu) {
            return failure;
        }
    }
    const unsigned clue = bits >> 24;
    if (!consume(8)) {
        return failure;
    }
    bits <<= 8;
    left -= 8;
    if (!check()) {
        return failure;
    }

    // 0x0064DEF0: counts, bases and limits per bit length.
    unsigned code = 0;
    unsigned total = 0;
    unsigned size = 1;
    for (;;) {
        if constexpr (Bounded) {
            // Keep the original overlapping tables, including bit length 16.
            if (size >= 0xf0u - (kBase >> 2)) {
                return failure;
            }
        }
        code <<= 1;
        word(kBase, size) = code - total;
        unsigned count;
        if (!number(count)) {
            return failure;
        }
        if constexpr (Bounded) {
            if (count > 256u - total) {
                return failure;
            }
        }
        word(kCounts, size) = count;
        code += count;
        total += count;
        unsigned limit = 0;
        if (count != 0) {
            limit = ShiftLeft(code, 16u - size) & 0xffffu;
        }
        word(kLimits, size) = limit;
        ++size;
        if (count != 0 && limit == 0) {
            break;
        }
    }
    word(kLimits, size - 1u) = 0xffffffffu;
    const int longest = static_cast<int>(size - 1u);

    // 0x0064E137: the symbols, each counted over the byte values not yet
    // used (the table doubles as the used flags here).
    unsigned char* const table = bytes + kTable;
    unsigned char* const symbols = bytes + kSymbols;
    ::nfs::FillWords(table, 0u, 0x40u);
    unsigned char last = 0xff;
    for (int i = 0; i < static_cast<int>(total); ++i) {
        unsigned skipped;
        if (!number(skipped)) {
            return failure;
        }
        if constexpr (Bounded) {
            if (skipped >= 256u - static_cast<unsigned>(i)) {
                return failure;
            }
        }
        ++skipped;
        do {
            ++last;
            if (table[last] == 0) {
                --skipped;
            }
        } while (skipped != 0);
        table[last] = 1;
        symbols[i] = last;
    }

    // 0x0064E377: the 8-bit fast table, 0x40 where no short code fits.
    unsigned char* const lengths = bytes + kLengths;
    ::nfs::FillWords(lengths, 0x40404040u, 0x40u);
    unsigned escape = 0;
    {
        const unsigned char* symbol = symbols;
        unsigned char* fastSymbol = table;
        unsigned char* fastLength = lengths;
        int bitLength = 1;
        int shift = 7;
        unsigned symbolCount = 0;
        unsigned fastCount = 0;
        if (longest >= 1) {
            for (;;) {
                if (shift <= -1) {
                    break;
                }
                const unsigned width =
                    ShiftLeft(1u, static_cast<unsigned>(shift));
                unsigned count = word(kCounts,
                                      static_cast<unsigned>(bitLength));
                if (count != 0) {
                    do {
                        if constexpr (Bounded) {
                            if (symbolCount >= total || width > 256u - fastCount) {
                                return failure;
                            }
                            ++symbolCount;
                            fastCount += width;
                        }
                        const unsigned char current = *symbol++;
                        unsigned mark = static_cast<unsigned>(bitLength);
                        if (current == clue) {
                            escape = static_cast<unsigned>(bitLength);
                            mark = 0x60;
                        }
                        if (static_cast<int>(width) > 0) {
                            ::nfs::FillBlock(fastLength,
                                             (mark & 0xffu) * 0x01010101u,
                                             width);
                            ::nfs::FillBlock(fastSymbol,
                                             current * 0x01010101u, width);
                            fastSymbol += width;
                            fastLength += width;
                        }
                    } while (--count != 0);
                }
                --shift;
                ++bitLength;
                if (bitLength > longest) {
                    break;
                }
            }
        }
    }

    // 0x0064E4D0: the decode loop.
    unsigned char* out = destination;
    unsigned produced = 0;
    auto emit = [&](unsigned char value) -> bool {
        if constexpr (Bounded) {
            if (produced >= length) {
                return false;
            }
            ++produced;
        }
        *out++ = value;
        return true;
    };
    for (;;) {
        unsigned index = bits >> 24;
        unsigned width = lengths[index];
        left -= static_cast<int>(width);
        while (left >= 0) {
            if (!consume(width) || !emit(table[index])) {
                return failure;
            }
            bits = ShiftLeft(bits, width);
            index = bits >> 24;
            width = lengths[index];
            left -= static_cast<int>(width);
        }
        // 0x0064E57C: the code was whole before the refill.
        left += 16;
        if (left >= 0) {
            if (!consume(width) || !emit(table[bits >> 24]) || !readWindow()) {
                return failure;
            }
            bits = ShiftLeft(window, 16u - static_cast<unsigned>(left));
            continue;
        }
        // 0x0064E5BC: a long code (limit search) or the clue's own length.
        left = static_cast<int>(width) + left - 16;
        unsigned codeLength;
        if (width != 0x60) {
            const unsigned top = bits >> 16;
            codeLength = 8;
            unsigned limit;
            do {
                if constexpr (Bounded) {
                    if (codeLength >= static_cast<unsigned>(longest) ||
                        codeLength + 1u >= 0xf0u - (kLimits >> 2)) {
                        return failure;
                    }
                }
                limit = word(kLimits, codeLength + 1u);
                ++codeLength;
            } while (top >= limit);
        } else {
            codeLength = escape;
        }
        if constexpr (Bounded) {
            if (codeLength == 0 || codeLength > static_cast<unsigned>(longest) ||
                codeLength >= 0xf0u - (kBase >> 2)) {
                return failure;
            }
        }
        const unsigned value = ShiftRight(bits, 32u - codeLength);
        if (!consume(codeLength)) {
            return failure;
        }
        bits = ShiftLeft(bits, codeLength);
        const unsigned symbolIndex = value - word(kBase, codeLength);
        if constexpr (Bounded) {
            if (symbolIndex >= total) {
                return failure;
            }
        }
        const unsigned char decoded = symbols[symbolIndex];
        left -= static_cast<int>(codeLength);
        if (!check()) {
            return failure;
        }
        if (decoded != static_cast<unsigned char>(clue)) {
            if (!emit(decoded)) {
                return failure;
            }
            continue;
        }
        // 0x0064E654: after the clue, a run of the byte before...
        unsigned run;
        if (!number(run)) {
            return failure;
        }
        if (run != 0) {
            if constexpr (Bounded) {
                if (produced == 0 || run > length - produced) {
                    return failure;
                }
                produced += run;
            }
            const unsigned char repeated = out[-1];
            const auto start = reinterpret_cast<std::uintptr_t>(out);
            const auto end = start + run;
            const unsigned count = end > start ? run : 1u;
            ::nfs::FillBytes(out, repeated, count);
            out += count;
            continue;
        }
        // 0x0064E832: ... a literal byte, or the end.
        const unsigned flag = bits >> 31;
        if (!consume(1u)) {
            return failure;
        }
        bits <<= 1;
        --left;
        if (!check()) {
            return failure;
        }
        if (flag == 0) {
            const unsigned literal = bits >> 24;
            if (!consume(8u)) {
                return failure;
            }
            bits <<= 8;
            left -= 8;
            if (!check()) {
                return failure;
            }
            if (!emit(static_cast<unsigned char>(literal))) {
                return failure;
            }
            continue;
        }
        break;
    }

    if constexpr (Bounded) {
        // Delta must never read output which the stream has not produced.
        if (produced != length) {
            return failure;
        }
    }

    // 0x0064E89B: the delta passes.
    if (type == 0x32fbu || type == 0xb2fbu) {
        unsigned char* const end = destination + length;
        unsigned sum = 0;
        for (unsigned char* p = destination; p < end; ++p) {
            sum += *p;
            *p = static_cast<unsigned char>(sum);
        }
    } else if (type == 0x34fbu || type == 0xb4fbu) {
        unsigned char* const end = destination + length;
        unsigned sum = 0;
        unsigned second = 0;
        for (unsigned char* p = destination; p < end; ++p) {
            sum += *p;
            second += sum;
            *p = static_cast<unsigned char>(second);
        }
    }
    return static_cast<int>(length);
}

// The original two-argument entry has unknown buffer capacities. Its legacy
// instantiation deliberately makes no physical-bounds claim.
#if !defined(NFSMW_HOST_RESOURCE_TOOL) && !defined(__x86_64__)
int HuffmanDecoder::Decode(const unsigned char* source,
                        unsigned char* destination) {
    return DecodePayload<false>(source, 0u, destination, 0u,
        [] { return Global<unsigned>(NFS_AT(bss_0092592C)); });
}

// Resource owners supply both actual spans. Failure answers -1; output may
// contain an incomplete prefix and must not be published by the caller.
int HuffmanDecoder::DecodeBounded(const unsigned char* source, unsigned sourceBytes,
                      unsigned char* destination, unsigned destinationBytes) {
    return DecodePayload<true>(source, sourceBytes, destination,
        destinationBytes, [] { return Global<unsigned>(NFS_AT(bss_0092592C)); });
}
#endif

int HuffmanDecoder::DecodeBoundedWithSkip(const unsigned char* source, unsigned sourceBytes,
        unsigned char* destination, unsigned destinationBytes, unsigned skip) {
    return DecodePayload<true>(source,sourceBytes,destination,destinationBytes,
        [skip] { return skip; });
}

}  // namespace nfs::file

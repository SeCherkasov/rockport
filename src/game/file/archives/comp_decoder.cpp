#include "game/file/archives/block_decompression.h"
#include "game/file/archives/compressed_block_format.h"
#include <algorithm>

// OldLZDecompress, zMisc.obj.

namespace nfs::file {
namespace {
// A back-reference is allowed to reach less far back than it is long, and the
// bytes it repeats are the ones this very copy is laying down. That only comes
// out right one byte at a time, so every byte of it goes through a volatile
// access: a plain loop at -O3 becomes a block move, and a block move would
// read the source before the overlap was written.
inline unsigned char TakeByte(const unsigned char* from) {
    return *static_cast<const volatile unsigned char*>(from);
}

inline void PutByte(unsigned char* to, unsigned char value) {
    *static_cast<volatile unsigned char*>(to) = value;
}

inline void CopyWords(void* to, const void* from, unsigned words) {
    void* destination = to;
    const void* source = from;
    unsigned count = words;
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(count)
                     :
                     : "memory");
}

inline void CopyTail(void* to, const void* from, unsigned bytes) {
    void* destination = to;
    const void* source = from;
    unsigned count = bytes;
    __asm__ volatile("rep movsb"
                     : "+D"(destination), "+S"(source), "+c"(count)
                     :
                     : "memory");
}

}  // namespace

// 0x006501F0. The "COMP" block unpacked.
//
// The header is sixteen bytes: the tag, a version word at +6 and the whole
// block's length at +0x0C. The payload starts right after it and ends where
// that length says.
//
// A flag word is two bytes and carries sixteen tokens, lowest bit first; the
// seventeenth bit is a one put there when the word is read, and reaching it
// again is what says the word is spent. A token with its bit clear is one
// literal byte. A token with its bit set is two bytes: the top nibble of the
// first and the whole second make the distance back, and the bottom nibble of
// the first says how many bytes past the three that always come.
//
// Sixteen tokens are done without looking at where the payload ends, which is
// safe only while there are at least thirty-two bytes of it left; nearer the
// end than that the run is cut to one.
//
// The answer is how many bytes were written.
unsigned CompDecoder::DecodeBounded(const void* block, unsigned sourceBytes,
                                void* destination, unsigned destinationBytes) {
    if (block == nullptr || destination == nullptr || sourceBytes < CompressedBlockHeader::kSize) {
        return 0u;
    }
    const auto sourceAddress = reinterpret_cast<std::uintptr_t>(block);
    const auto destinationAddress = reinterpret_cast<std::uintptr_t>(destination);
    if (sourceBytes > UINTPTR_MAX - sourceAddress ||
        destinationBytes > UINTPTR_MAX - destinationAddress) {
        return 0u;
    }
    const auto& header = *static_cast<const CompressedBlockHeader*>(block);
    const auto* const blockBytes = static_cast<const unsigned char*>(block);
    if (header.tag != CompressedBlockTag::Comp) {
        return 0u;
    }
    const unsigned length = header.storedLength;
    if (length < CompressedBlockHeader::kSize || length > sourceBytes) return 0u;
    const unsigned char* source = blockBytes + CompressedBlockHeader::kSize;
    const unsigned char* const end = blockBytes + length;
    unsigned char* const start = static_cast<unsigned char*>(destination);
    unsigned produced = 0u;

    if (header.formatWord == CompressedBlockHeader::kCompRawMode) {
        const unsigned plain = length - CompressedBlockHeader::kSize;
        if (plain > destinationBytes) return 0u;
        CopyWords(start, source, plain >> 2);
        CopyTail(start + (plain & ~3u), source + (plain & ~3u), plain & 3u);
        return plain;
    }

    unsigned flags = 1u;
    while (source != end) {
        if (flags == 1u) {
            if (static_cast<unsigned>(end - source) < 2u) return 0u;
            flags = TakeByte(source) | 0x10000u;
            flags |= static_cast<unsigned>(TakeByte(source + 1)) << 8;
            source += 2;
        }
        // Keep the original 16-token batch while at least 32 bytes remain.
        unsigned steps = static_cast<unsigned>(end - source) < 0x20u ? 1u : 16u;
        do {
            if ((flags & 1u) != 0u) {
                if (static_cast<unsigned>(end - source) < 2u) return 0u;
                const unsigned lead = TakeByte(source);
                const unsigned trail = TakeByte(source + 1);
                source += 2;
                const unsigned distance = ((lead & 0xf0u) << 4) | trail;
                const unsigned count = 3u + (lead & 0x0fu);
                if (distance == 0u || distance > produced ||
                    count > destinationBytes - produced) {
                    return 0u;
                }
                unsigned char* out = start + produced;
                const unsigned char* repeat = out - distance;
                for (unsigned i = 0; i < count; ++i) {
                    PutByte(out + i, TakeByte(repeat + i));
                }
                produced += count;
            } else {
                if (source == end || produced == destinationBytes) return 0u;
                PutByte(start + produced, TakeByte(source));
                ++produced;
                ++source;
            }
            flags >>= 1;
            --steps;
        } while (steps != 0u);
    }
    return produced;
}

// The original two-argument entry has no physical buffer sizes. Its header
// declares the input length; only the non-wrapping address span is available
// for the destination. Callers with known allocations use the bounded entry.
unsigned CompDecoder::Decode(const void* block, void* destination) {
    if (block == nullptr || destination == nullptr ||
        reinterpret_cast<std::uintptr_t>(block) > UINTPTR_MAX - CompressedBlockHeader::kSize) {
        return 0u;
    }
    const auto& header = *static_cast<const CompressedBlockHeader*>(block);
    const unsigned length = header.storedLength;
    return DecodeBounded(block, length, destination,
        static_cast<unsigned>(std::min<std::uintptr_t>(UINT32_MAX, UINTPTR_MAX - reinterpret_cast<std::uintptr_t>(destination))));
}

}  // namespace nfs::file

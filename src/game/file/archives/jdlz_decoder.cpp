#include "game/file/archives/block_decompression.h"
#include "game/file/archives/compressed_block_format.h"
#include <cstdint>


namespace nfs::file {

namespace {

inline void CopyBytes(void* destination, const void* source, unsigned count) {
    __asm__ volatile("rep movsb"
                     : "+D"(destination), "+S"(source), "+c"(count)
                     :
                     : "memory", "cc");
}

}  // namespace

// 0x0064DB40, `ret`: the JDLZ unpacker, two arguments and the caller takes
// them off. The answer is the unpacked size the header carries.
//
// Two bit streams run side by side: the first says literal or match, the
// second which of the two match forms follows. Each is a sixteen-bit register
// with a sentinel in bit eight, refilled from the input the moment the
// sentinel reaches bit zero.
//
// The two match forms are not symmetric, and it is the bytes that say so: the
// short one packs a twelve-bit length and a four-bit distance, the long one an
// eleven-bit distance and a five-bit length. The copy is a forward run that is
// allowed to overlap itself, which is why it is written as `rep movsb` and not
// as anything that could become a memcpy.
int JdlzDecoder::Decode(const void* source, void* destination) {
    if (source == nullptr || destination == nullptr ||
        reinterpret_cast<std::uintptr_t>(source) > ~std::uintptr_t{0} - CompressedBlockHeader::kJdlzPrefixBytes) {
        return 0;
    }
    const unsigned char* const head =
        static_cast<const unsigned char*>(source);
    const auto& header = *static_cast<const CompressedBlockHeader*>(source);
    if (header.tag != CompressedBlockTag::Jdlz ||
        header.version != CompressedBlockHeader::kJdlzVersion) {
        return 0;
    }

    const unsigned unpacked_size = header.plainBytes;
    const unsigned packed_size = header.storedLength;
    if (packed_size < CompressedBlockHeader::kJdlzPrefixBytes ||
        packed_size > ~std::uintptr_t{0} - reinterpret_cast<std::uintptr_t>(source) ||
        unpacked_size > ~std::uintptr_t{0} - reinterpret_cast<std::uintptr_t>(destination)) {
        return 0;
    }
    unsigned char* out = static_cast<unsigned char*>(destination);
    const unsigned char* read = head + CompressedBlockHeader::kJdlzPrefixBytes;

    unsigned short kind = static_cast<unsigned short>(head[CompressedBlockHeader::kSize] | 0x100);
    unsigned short form = static_cast<unsigned short>(head[CompressedBlockHeader::kSize + 1u] | 0x100);

    unsigned remaining = packed_size - CompressedBlockHeader::kJdlzPrefixBytes;
    unsigned produced = 0;
    while (produced < unpacked_size) {
        if ((kind & 1u) != 0) {
            if (remaining < 2u) {
                return 0;
            }
            const unsigned first = read[0];
            const unsigned second = read[1];
            unsigned length;
            unsigned distance;
            if ((form & 1u) != 0) {
                length = (((first & 0xf0u) << 4) | second) + 3u;
                distance = (first & 0x0fu) + 1u;
            } else {
                distance = (((first & 0xe0u) << 3) | second) + 17u;
                length = (first & 0x1fu) + 3u;
            }
            if (distance > produced || length > unpacked_size - produced) {
                return 0;
            }
            CopyBytes(out, out - distance, length);
            form = static_cast<unsigned short>(form >> 1);
            read += 2;
            remaining -= 2;
            out += length;
            produced += length;
        } else {
            if (remaining == 0) {
                return 0;
            }
            unsigned literals = 1;
            if ((kind & 3u) == 0 && form != 1) {
                // The sentinel makes kind nonzero and bounds this literal run
                // to the flags already read. Do not cross a form refill.
                literals = static_cast<unsigned>(__builtin_ctz(static_cast<unsigned>(kind)));
                if (literals > remaining) literals = remaining;
                if (literals > unpacked_size - produced) literals = unpacked_size - produced;
            }
            if (literals > 1) {
                // Retain forward byte order even when input and output alias.
                auto* const literalOut = static_cast<volatile unsigned char*>(out);
                const auto* const literalRead = static_cast<const volatile unsigned char*>(read);
                for (unsigned i = 0; i < literals; ++i)
                    literalOut[i] = literalRead[i];
                out += literals;
                read += literals;
                produced += literals;
                remaining -= literals;
                // The common tail consumes the last flag and refills only
                // after the same final literal as the single-byte path.
                kind = static_cast<unsigned short>(kind >> (literals - 1u));
            } else {
                *out++ = *read++;
                ++produced;
                --remaining;
            }
        }
        // The compressor emits one extra literal and reserves flag slots
        // at byte boundaries. Neither belongs to the declared output.
        if (produced == unpacked_size) {
            break;
        }
        kind = static_cast<unsigned short>(kind >> 1);
        if (kind == 1) {
            if (remaining == 0) {
                return 0;
            }
            kind = static_cast<unsigned short>(*read | 0x100);
            ++read;
            --remaining;
        }
        if (form == 1) {
            if (remaining == 0) {
                return 0;
            }
            form = static_cast<unsigned short>(*read | 0x100);
            ++read;
            --remaining;
        }
    }
    return static_cast<int>(unpacked_size);
}

}  // namespace nfs::file

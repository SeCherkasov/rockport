#include "game/file/archives/packed_block.h"
#include "game/file/archives/compressed_block_format.h"
#include <cstddef>
#include <cstdint>

namespace nfs::file {
struct __attribute__((may_alias)) RawBlockArguments {
    const void* source;
    unsigned bytes;
    void* destination;
};
#if defined(__i386__)
// The x86 entry borrows the caller's three stack slots.
static_assert(sizeof(RawBlockArguments) == 12);
static_assert(offsetof(RawBlockArguments, source) == 0);
static_assert(offsetof(RawBlockArguments, bytes) == 4);
static_assert(offsetof(RawBlockArguments, destination) == 8);
#endif

namespace {
struct __attribute__((packed, may_alias)) PayloadWord {
    unsigned value;
};
static_assert(sizeof(PayloadWord) == 4);

void CopyPayload(unsigned char* output, const unsigned char* input, unsigned bytes) {
    // The native forward DWORD/BYTE copy preserves overlap and access widths.
    for (unsigned words = bytes >> 2; words != 0; --words) {
        const unsigned word = reinterpret_cast<const volatile PayloadWord*>(input)->value;
        reinterpret_cast<volatile PayloadWord*>(output)->value = word;
        input += 4u;
        output += 4u;
    }
    for (unsigned tail = bytes & 3u; tail != 0; --tail) {
        const unsigned char byte = *reinterpret_cast<const volatile unsigned char*>(input);
        *reinterpret_cast<volatile unsigned char*>(output) = byte;
        ++input;
        ++output;
    }
}
} // namespace

__attribute__((noipa)) unsigned PackedBlock::WriteRawIncoming(
    volatile RawBlockArguments& incoming) {
    auto* const destination = static_cast<unsigned char*>(incoming.destination);
    const unsigned bytes = incoming.bytes;
    auto& header = *reinterpret_cast<volatile CompressedBlockHeader*>(destination);
    header.plainBytes = bytes;
    header.storedLength = bytes;
    // Native captures original source only after both length publications.
    const auto* const source = static_cast<const unsigned char*>(incoming.source);
    header.tag = CompressedBlockTag::Raw;
    header.version = CompressedBlockHeader::kVersion;
    header.headerBytes = CompressedBlockHeader::kSize;
    header.formatWord = 0;
    CopyPayload(destination + CompressedBlockHeader::kSize, source, bytes);
    return header.storedLength + CompressedBlockHeader::kSize;
}

#if defined(__x86_64__)
unsigned PackedBlock::WriteRaw(const void* source, unsigned bytes, void* destination) {
    RawBlockArguments arguments{source, bytes, destination};
    return WriteRawIncoming(arguments);
}
#endif

int PackedBlock::IsRecognized(const void* block) {
    const auto& header = *static_cast<const volatile CompressedBlockHeader*>(block);
    const CompressedBlockTag tag = header.tag;
    if (tag > CompressedBlockTag::Raw) {
        if (tag != CompressedBlockTag::Jdlz) return 0;
        return header.version == CompressedBlockHeader::kJdlzVersion ? 1 : 0;
    }
    if (tag != CompressedBlockTag::Raw && tag != CompressedBlockTag::Huffman && tag != CompressedBlockTag::Comp) return 0;
    return header.version == CompressedBlockHeader::kVersion ? 1 : 0;
}
} // namespace nfs::file

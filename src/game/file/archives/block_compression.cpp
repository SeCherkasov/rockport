#include "game/file/archives/block_compression.h"
#include "game/file/archives/compressed_block_format.h"
#include "game/file/archives/huffman_block_writer.h"
#include "game/file/archives/jdlz_encoder.h"
#include "core/original.h"
#include <cstddef>
#include <cstdint>

namespace nfs::file {
struct __attribute__((may_alias)) PackedBlockArguments {
    const void* source;
    unsigned size;
    union {
        void* destination;
        unsigned firstPackedBytes;
    };
};
static_assert(sizeof(PackedBlockArguments) == 12);
static_assert(offsetof(PackedBlockArguments, source) == 0);
static_assert(offsetof(PackedBlockArguments, size) == 4);
static_assert(offsetof(PackedBlockArguments, destination) == 8);
static_assert(offsetof(PackedBlockArguments, firstPackedBytes) == 8);

namespace {
static_assert(sizeof(std::uintptr_t) == 4);

// Alignment and transfer width are independent: native REP MOVSD accepts
// unaligned addresses and reads each DWORD before writing the next one.
struct __attribute__((packed, may_alias)) CopyWord { unsigned value; };
void CopyRawPayload(std::uintptr_t destination, std::uintptr_t source, unsigned bytes) {
    for (unsigned words = bytes >> 2; words != 0; --words) {
        const unsigned value = reinterpret_cast<const volatile CopyWord*>(source)->value;
        reinterpret_cast<volatile CopyWord*>(destination)->value = value;
        source += 4;
        destination += 4;
    }
    for (unsigned tail = bytes & 3; tail != 0; --tail) {
        const unsigned char value = *reinterpret_cast<const volatile unsigned char*>(source);
        *reinterpret_cast<volatile unsigned char*>(destination) = value;
        source += 1;
        destination += 1;
    }
}

class BlockEncoding {
public:
    explicit BlockEncoding(volatile PackedBlockArguments& arguments) : input(arguments) {
        // The native registers retain these in source/destination/size order
        // before any header write or publication into the incoming packet.
        source = input.source;
        destination = input.destination;
        size = input.size;
    }
    unsigned Run() {
        Header().tag = CompressedBlockTag::Huffman;
        Header().version = CompressedBlockHeader::kVersion;
        Header().headerBytes = CompressedBlockHeader::kSize;
        Header().formatWord = 0;
        Header().plainBytes = size;
        const unsigned first = EncodeHuffman();
        Header().storedLength = first;
        input.firstPackedBytes = first + CompressedBlockHeader::kSize;
        const unsigned other = JdlzEncoder::Encode(source, size, destination);
        const unsigned firstTotal = input.firstPackedBytes;
        if (firstTotal > other) return other;

        RestoreCommonHeader();
        if (firstTotal > size + CompressedBlockHeader::kSize) return StoreRaw();
        Header().tag = CompressedBlockTag::Huffman;
        const unsigned packed = EncodeHuffman();
        Header().storedLength = packed;
        return packed + CompressedBlockHeader::kSize;
    }
private:
    volatile CompressedBlockHeader& Header() const {
        return *reinterpret_cast<volatile CompressedBlockHeader*>(destination);
    }
    void* Payload() const {
        return reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(destination) + CompressedBlockHeader::kSize);
    }
    unsigned EncodeHuffman() const {
        return HuffmanBlockWriter::PackPayload(Payload(), source, size);
    }
    void RestoreCommonHeader() {
        Header().plainBytes = size;
        Header().formatWord = 0;
        Header().headerBytes = CompressedBlockHeader::kSize;
        Header().version = CompressedBlockHeader::kVersion;
    }
    unsigned StoreRaw() {
        Header().storedLength = size;
        Header().tag = CompressedBlockTag::Raw;
        CopyRawPayload(reinterpret_cast<std::uintptr_t>(Payload()),
            reinterpret_cast<std::uintptr_t>(source), size);
        return Header().storedLength + CompressedBlockHeader::kSize;
    }
    volatile PackedBlockArguments& input;
    const void* source;
    void* destination;
    unsigned size;
};
} // namespace

__attribute__((noipa)) unsigned BlockCompressor::EncodeIncoming(volatile PackedBlockArguments& input) {
    return BlockEncoding(input).Run();
}
} // namespace nfs::file

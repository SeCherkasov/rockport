#include "game/file/archives/resource_block.h"
#include "game/file/archives/block_decompression.h"
#include "game/file/archives/compressed_block_format.h"

#include <cstring>
#include <limits>

namespace nfs::file {
bool DecodeResourceBlock(std::span<const std::uint8_t> stored,
                         std::vector<std::uint8_t>& image) {
    CompressedBlockHeader header;
    if (stored.size() < sizeof(header)) return false;
    std::memcpy(&header, stored.data(), sizeof(header));
    const auto payload = stored.subspan(sizeof(header));
    if (header.headerBytes != sizeof(header)) return false;
    if (header.tag == CompressedBlockTag::Raw) {
        if (header.version != header.kVersion || header.plainBytes != header.storedLength ||
            header.plainBytes > payload.size()) return false;
        std::vector<std::uint8_t> result(payload.begin(), payload.begin() + header.plainBytes);
        image.swap(result);
        return true;
    }
    if (header.plainBytes == 0 || header.plainBytes > std::numeric_limits<int>::max()) return false;
    switch (header.tag) {
    case CompressedBlockTag::Jdlz:
        if (header.version != header.kJdlzVersion || header.storedLength < header.kJdlzPrefixBytes ||
            header.storedLength > stored.size()) return false;
        break;
    case CompressedBlockTag::Comp:
        if (header.version != header.kVersion || header.storedLength < sizeof(header) ||
            header.storedLength > stored.size()) return false;
        break;
    case CompressedBlockTag::Huffman:
        if (header.version != header.kVersion || header.storedLength > payload.size()) return false;
        break;
    default:
        return false;
    }
    std::vector<std::uint8_t> result(header.plainBytes);
    unsigned produced;
    if (header.tag == CompressedBlockTag::Jdlz) {
        produced = JdlzDecoder::Decode(stored.data(), result.data());
    } else if (header.tag == CompressedBlockTag::Comp) {
        produced = CompDecoder::DecodeBounded(stored.data(), header.storedLength,
                                              result.data(), header.plainBytes);
    } else {
        produced = HuffmanDecoder::DecodeBoundedWithSkip(payload.data(), header.storedLength,
                                                         result.data(), header.plainBytes, 0);
    }
    if (produced != header.plainBytes) return false;
    image.swap(result);
    return true;
}
}

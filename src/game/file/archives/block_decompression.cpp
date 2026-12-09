#include "game/file/archives/block_decompression.h"
#include "game/file/archives/compressed_block_format.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"

namespace nfs::file {

int BlockDecompressor::Decode(const void* source, void* destination) {
    if (source == nullptr || destination == nullptr) return 0;
    switch (static_cast<const CompressedBlockHeader*>(source)->tag) {
        case CompressedBlockTag::Comp: return static_cast<int>(CompDecoder::Decode(source, destination));
        case CompressedBlockTag::Huffman: return DecodeHuffman(source, destination);
        case CompressedBlockTag::Raw: return static_cast<int>(DecodeRaw(source, destination));
        case CompressedBlockTag::Jdlz: return JdlzDecoder::Decode(source, destination);
        default: return 0;
    }
}

unsigned BlockDecompressor::DecodeRaw(const void* block, void* destination) {
    const auto* const header = static_cast<const CompressedBlockHeader*>(block);
    if (header->tag != CompressedBlockTag::Raw) return 0;
    if (header->version != CompressedBlockHeader::kVersion) return 0;
    CopyBlock(destination, static_cast<const unsigned char*>(block) + CompressedBlockHeader::kSize,
              header->plainBytes);
    // The output may alias the header: read the size again after copying.
    return header->plainBytes;
}

int BlockDecompressor::DecodeHuffman(const void* block, void* destination) {
    const auto* const header = static_cast<const CompressedBlockHeader*>(block);
    if (header->tag != CompressedBlockTag::Huffman ||
        header->version != CompressedBlockHeader::kVersion) return 0;
    HuffmanDecoder::Decode(static_cast<const unsigned char*>(block) + CompressedBlockHeader::kSize,
                          static_cast<unsigned char*>(destination));
    return static_cast<int>(header->plainBytes);
}

unsigned char* BlockDecompressor::CopyForward(unsigned char* destination,
                                               const unsigned char* source,
                                               int count) {
    unsigned char* out = destination;
    const unsigned char* in = source;
    int copied = 0;
    do {
        out = ::nfs::Opaque(out);
        in = ::nfs::Opaque(in);
        *out = *in;
        ++in;
        ++copied;
        ++out;
    } while (copied < count);
    return out;
}

}  // namespace nfs::file

NFS_BIND_CODE(0x00650350, nfs::file::BlockDecompressor::Decode);
NFS_DIAGNOSTIC_CODE(0x00650350, nfs::file::BlockDecompressor::Decode);

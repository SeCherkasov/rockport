#include "game/file/archives/resource_decompression.h"
#include "game/file/archives/compressed_block_format.h"
#include "game/file/archives/block_decompression.h"
#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include <cstddef>

namespace nfs::file {
namespace {
struct ResourceChunk {
    unsigned unk_00;
    int outputBytes;
    unsigned storedBytes;
    unsigned outputOffset;
    unsigned unk_10;
    ResourceChunk* previous;
};
static_assert(sizeof(ResourceChunk) == 0x18);
static_assert(offsetof(ResourceChunk, storedBytes) == 8);
static_assert(offsetof(ResourceChunk, outputOffset) == 0xc);
static_assert(offsetof(ResourceChunk, previous) == 0x14);
unsigned char* Payload(ResourceChunk* chunk) {
    return reinterpret_cast<unsigned char*>(chunk) + sizeof(ResourceChunk);
}
}

void ResourceDecompressor::Decode(unsigned char* resource, int decodedLimit) {
    if (decodedLimit == 0) return;
    int decodedBytes = 0;
    unsigned offset = 0;
    ResourceChunk* previous = nullptr;
    ResourceChunk* chunk = nullptr;
    if (decodedLimit >= 0) {
        for (;;) {
            chunk = reinterpret_cast<ResourceChunk*>(resource + offset);
            const unsigned storedBytes = chunk->storedBytes;
            chunk->previous = previous;
            decodedBytes = static_cast<int>(static_cast<unsigned>(decodedBytes) +
                                           static_cast<unsigned>(chunk->outputBytes));
            offset += storedBytes;
            if (chunk->outputOffset == 0) break;
            previous = chunk;
            if (decodedBytes > decodedLimit) break;
        }
    }
    // Keep the last compressed block safe while earlier output overwrites
    // the resource image. The legacy negative-limit fault is not a new API.
    chunk = Opaque(chunk);
    auto* const tail = static_cast<ResourceChunk*>(memory::runtime::Allocate(0x8000));
    CopyBlock(tail, chunk, chunk->storedBytes);
    for (ResourceChunk* link = chunk->previous; link != nullptr; link = link->previous) {
        auto* const destination = resource + link->outputOffset;
        if (destination == nullptr) continue;
        const unsigned char* const payload = Payload(link);
        const auto* const block = reinterpret_cast<const CompressedBlockHeader*>(payload);
        // Unlike the final block, inner blocks do not return their size.
        // Avoid rereading a header that decoding may already have overwritten.
        switch (block->tag) {
            case CompressedBlockTag::Raw:
                if (block->version == CompressedBlockHeader::kVersion)
                    CopyBlock(destination, payload + CompressedBlockHeader::kSize, block->plainBytes);
                break;
            case CompressedBlockTag::Jdlz:
                JdlzDecoder::Decode(payload, destination);
                break;
            case CompressedBlockTag::Huffman:
                if (block->version == CompressedBlockHeader::kVersion)
                    HuffmanDecoder::Decode(payload + CompressedBlockHeader::kSize, destination);
                break;
            case CompressedBlockTag::Comp:
                CompDecoder::Decode(payload, destination);
                break;
        }
    }
    BlockDecompressor::Decode(Payload(tail), resource + tail->outputOffset);
    memory::runtime::Release(tail);
}
}

namespace nfs::camera {
// Retained only as the address entry for existing resource callbacks.
void Unpack_65b5c0(unsigned char* resource, int decodedLimit) {
    file::ResourceDecompressor::Decode(resource, decodedLimit);
}
}
NFS_BIND_CODE(0x0065b5c0, nfs::camera::Unpack_65b5c0);
NFS_DIAGNOSTIC_CODE(0x0065b5c0, nfs::camera::Unpack_65b5c0);

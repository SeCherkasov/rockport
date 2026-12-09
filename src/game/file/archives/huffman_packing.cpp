#include "game/file/archives/huffman_block_writer.h"
#include "game/file/archives/compressed_block_format.h"
#include "game/file/archives/huffman_encoder.h"
#include "game/memory/heap/general_heap.h"
#include <cstddef>
#include <cstdint>

namespace nfs::file {
struct __attribute__((may_alias)) HuffmanPackingArguments {
    void* destination;
    const void* source;
    unsigned bytes;
};
struct __attribute__((may_alias)) HuffmanTaggedArguments {
    const void* source;
    unsigned bytes;
    void* destination;
};
static_assert(sizeof(HuffmanPackingArguments) == 12);
static_assert(offsetof(HuffmanPackingArguments, destination) == 0);
static_assert(offsetof(HuffmanPackingArguments, source) == 4);
static_assert(offsetof(HuffmanPackingArguments, bytes) == 8);
static_assert(sizeof(HuffmanTaggedArguments) == 12);
static_assert(offsetof(HuffmanTaggedArguments, source) == 0);
static_assert(offsetof(HuffmanTaggedArguments, bytes) == 4);
static_assert(offsetof(HuffmanTaggedArguments, destination) == 8);

namespace {
struct OutputBuffer {
    void* data;
    unsigned bytes;
};
struct InputBuffer {
    const void* data;
    unsigned bytes;
};
static_assert(sizeof(OutputBuffer) == 8);
static_assert(offsetof(OutputBuffer, bytes) == 4);
static_assert(sizeof(InputBuffer) == 8);
static_assert(offsetof(InputBuffer, bytes) == 4);
static_assert(sizeof(HuffmanEncoderState) == 0x31ec);
static_assert(sizeof(std::uintptr_t) == 4);

} // namespace

__attribute__((noipa)) unsigned HuffmanBlockWriter::PackIncoming(
    volatile HuffmanPackingArguments& incoming) {
    void* const context = memory::GeneralHeap::Allocate(sizeof(HuffmanEncoderState), 0);
    if (context == nullptr) return 0;
    // Native reads source, destination and length after allocation.
    const void* const source = incoming.source;
    void* const destination = incoming.destination;
    const unsigned bytes = incoming.bytes;
    InputBuffer input{source, bytes};
    OutputBuffer output{destination, bytes};
    const unsigned packed = static_cast<unsigned>(Write(bytes, &output, context, &input));
    // Normal completion owns release; there is no new unwind cleanup policy.
    memory::GeneralHeap::Free(context);
    return packed;
}

__attribute__((noipa)) unsigned HuffmanBlockWriter::WriteTaggedIncoming(
    volatile HuffmanTaggedArguments& incoming) {
    const unsigned bytes = incoming.bytes;
    const std::uintptr_t destination = reinterpret_cast<std::uintptr_t>(incoming.destination);
    auto& header = *reinterpret_cast<volatile CompressedBlockHeader*>(destination);
    header.plainBytes = bytes;
    // Actual incoming source is read after the first header store.
    const void* const source = incoming.source;
    void* const payload = reinterpret_cast<void*>(destination + CompressedBlockHeader::kSize);
    header.tag = CompressedBlockTag::Huffman;
    header.version = CompressedBlockHeader::kVersion;
    header.headerBytes = CompressedBlockHeader::kSize;
    header.formatWord = 0;
    const unsigned packed = PackPayload(payload, source, bytes);
    header.storedLength = packed;
    return packed + CompressedBlockHeader::kSize;
}
} // namespace nfs::file

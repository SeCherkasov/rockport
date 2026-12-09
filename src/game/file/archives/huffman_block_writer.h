#pragma once

namespace nfs::file {
struct HuffmanPackingArguments;
struct HuffmanTaggedArguments;
// State is the existing Huffman encoder context; sink/source are two-word
// buffer records. The declared extent is retained separately from source length.
class HuffmanBlockWriter {
public:
    // Owns the encoder context for one payload, or writes its tagged block.
    static unsigned PackPayload(void* destination, const void* source, unsigned bytes);
    static unsigned PackIncoming(volatile HuffmanPackingArguments& arguments);
    static unsigned WriteTaggedBlock(const void* source, unsigned bytes, void* destination);
    static unsigned WriteTaggedIncoming(volatile HuffmanTaggedArguments& arguments);
    static int Write(unsigned extent, void* sink, void* state, const void* source);
    static int WriteIncoming(void* sink, void* state, const void* source,
        const volatile unsigned* extent);
};
}

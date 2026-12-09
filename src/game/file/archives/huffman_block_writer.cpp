#include "game/file/archives/huffman_block_writer.h"
#include "game/file/archives/huffman_encoder.h"
#include <bit>
#include <cstddef>
#include <cstdint>


namespace nfs::file {
namespace {

struct __attribute__((may_alias)) SourceBuffer { unsigned address; unsigned length; };
struct __attribute__((may_alias)) OutputBuffer { unsigned address; int bytes; };
static_assert(sizeof(SourceBuffer) == 8 && offsetof(SourceBuffer, length) == 4);
static_assert(sizeof(OutputBuffer) == 8 && offsetof(OutputBuffer, bytes) == 4);

class HuffmanBlockEncoding {
public:
    HuffmanBlockEncoding(void* output, void* context, const void* input,
        const volatile unsigned* declaredExtent)
        : sink(output), context(context), state(*static_cast<volatile HuffmanEncoderState*>(context)),
          source(*static_cast<const volatile SourceBuffer*>(input)),
          output(*static_cast<volatile OutputBuffer*>(output)), extent(declaredExtent) {}
    int Run() {
        Initialize();
        HuffmanEncoder::Analyze(context, 0x39, 0xf);
        WriteHeader();
        HuffmanEncoder::EncodeBody(context, sink);
        return output.bytes;
    }
private:
    void Initialize() {
        state.bufferedBits = 0;
        state.bitWindow = 0;
        state.masks[0] = 0;
        for (unsigned i = 1; i != 17; ++i)
            state.masks[i] = state.masks[i - 1] * 2u + 1u;
        HuffmanEncoder::InitializeClasses(context);
        state.sourceBegin = reinterpret_cast<const unsigned char*>(source.address);
        const unsigned length = source.length;
        state.sourceLength = length;
        state.remainingBytes = length;
        state.sourceEnd = reinterpret_cast<const unsigned char*>(length + reinterpret_cast<unsigned>(state.sourceBegin));
        output.bytes = 0;
        state.bufferedBits = 0;
        state.bitWindow = 0;
        state.emittedBytes = 0;
    }
    void Emit(unsigned value, unsigned width) {
        HuffmanEncoder::WriteBits(context, sink, value, width);
    }
    void WriteHeader() {
        // Both values are first read after analysis. Only declared extent is
        // held across emission; the source length is fresh after callbacks.
        const unsigned declared = *extent;
        const unsigned length = source.length;
        const unsigned width = std::bit_cast<int>(declared) > 0xffffff ? 32u : 24u;
        const bool separateExtent = declared != length;
        Emit((width == 32 ? 0xb0fbu : 0x30fbu) + (separateExtent ? 0x100u : 0u), 16);
        if (separateExtent) Emit(declared, width);
        Emit(source.length, width);
    }
    void* sink;
    void* context;
    volatile HuffmanEncoderState& state;
    const volatile SourceBuffer& source;
    volatile OutputBuffer& output;
    const volatile unsigned* extent;
};
}

__attribute__((noipa)) int HuffmanBlockWriter::WriteIncoming(void* sink, void* state,
    const void* source, const volatile unsigned* extent) {
    return HuffmanBlockEncoding(sink, state, source, extent).Run();
}
__attribute__((noipa)) int HuffmanBlockWriter::Write(unsigned extent, void* sink,
    void* state, const void* source) {
    return WriteIncoming(sink, state, source, &extent);
}
}

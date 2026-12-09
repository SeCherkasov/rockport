#if defined(__i386__)
#include "game/audio/codec/word_block_decoder.h"
#include "game/audio/streams/looping_word_stream_handler.h"
#include "core/hook.h"

namespace nfs::audio {
template<unsigned Door> void* CodecAlloc(unsigned size);
template<unsigned Door> void* CodecFree(void* block);
}

namespace nfs::audio {
namespace {
template<class T> volatile T& At(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
unsigned Word(int value) { return __builtin_bit_cast(unsigned, value); }
unsigned** Cursor(volatile unsigned* cell) {
    return reinterpret_cast<unsigned**>(const_cast<unsigned*>(cell));
}
}

__attribute__((noipa)) unsigned LoopingWordStreamHandler::SetupIncoming(
    volatile unsigned* incoming) {
    auto& node = *reinterpret_cast<volatile LoopingWordStreamState*>(incoming[0]);
    node.pullEntry = reinterpret_cast<unsigned>(&Pull);
    node.releaseEntry = reinterpret_cast<unsigned>(&Release);
    // The description formal is first read after publishing both handlers.
    const unsigned description = incoming[1];
    const unsigned multiData = At<unsigned>(description + 4u);
    node.position = 0;
    node.multiData = multiData;
    node.channels = At<int>(description + 0x24u);
    node.loopStart = At<unsigned>(description + 0x10u);
    node.loopEnd = At<unsigned>(description + 0x14u);
    void* const block = CodecAlloc<0x00828af7u>(0xa8u);
    void* const decoder = block == nullptr ? nullptr : WordBlockDecoder::Reset(block);
    node.decoder = decoder;
    At<unsigned>(description + 0x28u) = reinterpret_cast<unsigned>(&Position);
    if (node.channels > 1) {
        const unsigned count = node.loopStart;
        void* const attachDecoder = node.decoder;
        const unsigned data = At<unsigned>(description);
        return Word(WordBlockDecoder::Attach(attachDecoder, reinterpret_cast<void*>(data), count << 2, count));
    }
    node.encodedData = At<unsigned>(description);
    const unsigned samples = At<unsigned>(description + 0x0cu);
    node.savedState = 0;
    node.preludeAttached = 0;
    node.samples = samples;
    node.encodedLoopStart = At<unsigned>(description + 0x10u);
    const unsigned end = At<unsigned>(description + 0x14u);
    node.encodedLoopEnd = end;
    return end;
}

void LoopingWordStreamHandler::AttachPrelude(LoopingWordStreamState* state) {
    auto& node = *static_cast<volatile LoopingWordStreamState*>(state);
    if (node.preludeAttached != 0) return;
    const unsigned whole = Word(Signed(node.encodedLoopStart) / 28) * 28u;
    void* const decoder = node.decoder;
    const unsigned data = node.encodedData;
    WordBlockDecoder::Attach(decoder, reinterpret_cast<void*>(data), whole << 2, whole);
    node.preludeAttached = 1;
}

int LoopingWordStreamHandler::RestartLoop(LoopingWordStreamState* state) {
    auto& node = *static_cast<volatile LoopingWordStreamState*>(state);
    const unsigned start = node.encodedLoopStart;
    const int skip = Signed(start) % 28;
    const unsigned count = node.encodedLoopEnd - start + Word(skip) + 1u;
    const unsigned frameStart = start - Word(skip);
    node.position = frameStart;
    void* const decoder = node.decoder;
    const unsigned data = node.encodedData + Word(Signed(frameStart) / 28) * 15u;
    WordBlockDecoder::Attach(decoder, reinterpret_cast<void*>(data), count << 2, count);
    return skip;
}

int LoopingWordStreamHandler::PullChannels(LoopingWordStreamState* state,
                                          volatile unsigned* incoming) {
    auto& node = *static_cast<volatile LoopingWordStreamState*>(state);
    unsigned remaining = incoming[1];
    unsigned total = 0;
    while (Signed(remaining) > 0) {
        void* const decoder = node.decoder;
        const int got = WordBlockDecoder::Pull(decoder, Cursor(incoming + 3), Signed(remaining));
        const unsigned cursor = incoming[3];
        total += Word(got);
        node.position = node.position + Word(got);
        remaining -= Word(got);
        // Native compares with the reduced remainder, not the request just made.
        const bool satisfied = got >= Signed(remaining);
        incoming[3] = cursor + (Word(got) << 2);
        if (satisfied) continue;
        const unsigned start = node.loopStart;
        const unsigned span = node.loopEnd - start;
        node.position = start;
        void* const attachDecoder = node.decoder;
        const unsigned data = node.multiData;
        WordBlockDecoder::Attach(attachDecoder, reinterpret_cast<void*>(data), (span << 2) + 4u, span + 1u);
    }
    return Signed(total);
}

int LoopingWordStreamHandler::PullLoop(LoopingWordStreamState* state,
                                      volatile unsigned* incoming) {
    auto& node = *static_cast<volatile LoopingWordStreamState*>(state);
    unsigned total = 0;
    unsigned scratch[28];
    AttachPrelude(state);
    // This branch tests nonzero, including negative counts, on every pass.
    while (incoming[1] != 0) {
        const int wanted = Signed(incoming[1]);
        void* const decoder = node.decoder;
        const int got = WordBlockDecoder::Pull(decoder, Cursor(incoming + 3), wanted);
        const unsigned cursor = incoming[3];
        total += Word(got);
        node.position = node.position + Word(got);
        const bool satisfied = got >= Signed(incoming[1]);
        incoming[3] = cursor + (Word(got) << 2);
        incoming[1] = incoming[1] - Word(got);
        if (satisfied) continue;

        const int skip = RestartLoop(state);
        const unsigned saved = node.savedState;
        void* const loopDecoder = node.decoder;
        unsigned pair[2];
        if (saved == 0) {
            unsigned snapshot[2];
            const unsigned result = reinterpret_cast<unsigned>(WordBlockDecoder::Snapshot(loopDecoder, snapshot));
            pair[0] = At<unsigned>(result);
            const int nextWanted = Signed(incoming[1]);
            pair[1] = At<unsigned>(result + 4u);
            void* const nextDecoder = node.decoder;
            node.savedPair[0] = pair[0];
            node.savedPair[1] = pair[1];
            const int again = WordBlockDecoder::Pull(nextDecoder, Cursor(incoming + 3), nextWanted);
            const unsigned nextCursor = incoming[3];
            total += Word(again);
            node.position = node.position + Word(again);
            incoming[3] = nextCursor + (Word(again) << 2);
            node.savedState = 1;
            incoming[1] = incoming[1] - Word(again);
        } else {
            pair[0] = node.savedPair[0];
            pair[1] = node.savedPair[1];
            WordBlockDecoder::Restore(loopDecoder, pair);
            void* const skipDecoder = node.decoder;
            // The first original formal becomes a scratch cursor; `state`
            // remains independently held throughout the native loop.
            incoming[0] = reinterpret_cast<unsigned>(scratch);
            const int skipped = WordBlockDecoder::Pull(skipDecoder, Cursor(incoming), skip);
            node.position = node.position + Word(skipped);
        }
    }
    return Signed(total);
}

__attribute__((noipa)) int LoopingWordStreamHandler::PullIncoming(volatile unsigned* incoming) {
    const unsigned output = incoming[3];
    auto* const state = reinterpret_cast<LoopingWordStreamState*>(incoming[0]);
    const bool multipleChannels = static_cast<volatile LoopingWordStreamState*>(state)->channels > 1;
    incoming[3] = output;
    return multipleChannels ? PullChannels(state, incoming) : PullLoop(state, incoming);
}

unsigned LoopingWordStreamHandler::Position(LoopingWordStreamState* state) {
    return static_cast<volatile LoopingWordStreamState*>(state)->position;
}

void* LoopingWordStreamHandler::Release(LoopingWordStreamState* state) {
    void* const decoder = static_cast<volatile LoopingWordStreamState*>(state)->decoder;
    return decoder == nullptr ? nullptr : CodecFree<0x00828afdu>(decoder);
}

unsigned __attribute__((naked)) LoopingWordStreamHandler::Setup(LoopingWordStreamState*, unsigned char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&SetupIncoming) : "memory");
}

int __attribute__((naked)) LoopingWordStreamHandler::Pull(LoopingWordStreamState*, int, unsigned, unsigned*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PullIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00826e6d, nfs::audio::LoopingWordStreamHandler::Pull);
NFS_DIAGNOSTIC_CODE(0x00826e6d, nfs::audio::LoopingWordStreamHandler::Pull);
NFS_BIND_CODE(0x00827002, nfs::audio::LoopingWordStreamHandler::Position);
NFS_DIAGNOSTIC_CODE(0x00827002, nfs::audio::LoopingWordStreamHandler::Position);
NFS_BIND_CODE(0x0082700a, nfs::audio::LoopingWordStreamHandler::Release);
NFS_DIAGNOSTIC_CODE(0x0082700a, nfs::audio::LoopingWordStreamHandler::Release);
NFS_BIND_CODE(0x0082701d, nfs::audio::LoopingWordStreamHandler::Setup);
NFS_DIAGNOSTIC_CODE(0x0082701d, nfs::audio::LoopingWordStreamHandler::Setup);

#endif

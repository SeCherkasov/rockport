#if defined(__x86_64__)
#include "game/audio/streams/word_stream_native.h"
#include "game/audio/streams/word_run_stream_handler.h"
#include "game/audio/streams/queued_word_stream_handler.h"
#include "game/audio/streams/looping_word_stream_handler.h"
#include "game/audio/codec/word_block_decoder.h"
#include <bit>
namespace nfs::audio {
namespace {
WordStreamServices services{};
using Address = std::uintptr_t;
int Signed(unsigned value) { return std::bit_cast<int>(value); }
unsigned Word(int value) { return std::bit_cast<unsigned>(value); }
Address Bits(const void* pointer) { return reinterpret_cast<Address>(pointer); }
const void* Pointer(Address value) { return reinterpret_cast<const void*>(value); }
void* AllocateDecoder() {
    auto* block = services.allocate(services.context, sizeof(WordBlockDecoder));
    return block ? WordBlockDecoder::Reset(block) : nullptr;
}
void* ReleaseDecoder(void* decoder) { return decoder ? services.release(services.context, decoder) : nullptr; }
}
void SetWordStreamServices(const WordStreamServices& value) { services = value; }
unsigned WordRunStreamHandler::Setup(WordRunStreamState* state, unsigned char* parameters) {
    auto& node = *static_cast<volatile WordRunStreamState*>(state);
    auto& description = *reinterpret_cast<volatile WordStreamDescription*>(parameters);
    node.pullEntry = Bits(reinterpret_cast<void*>(&Pull));
    node.releaseEntry = Bits(reinterpret_cast<void*>(&Release));
    node.data = Bits(description.data);
    node.position = 0;
    node.limit = description.samples;
    node.decoder = AllocateDecoder();
    description.positionEntry = Bits(reinterpret_cast<void*>(&Position));
    const unsigned samples = node.limit;
    return Word(WordBlockDecoder::Attach(node.decoder, const_cast<void*>(Pointer(node.data)), samples << 2, samples));
}
int WordRunStreamHandler::Pull(WordRunStreamState* state, int wanted, unsigned, unsigned* output) {
    auto& node = *static_cast<volatile WordRunStreamState*>(state);
    const unsigned position = node.position, limit = node.limit;
    if (Signed(position) >= Signed(limit)) return -1;
    unsigned* cursor = output;
    const int taken = WordBlockDecoder::Pull(node.decoder, &cursor, wanted);
    node.position = node.position + Word(taken);
    cursor += taken;
    if (taken >= wanted) return taken;
    const unsigned missing = Word(wanted) - Word(taken);
    services.zero(services.context, cursor, Signed(missing << 2));
    return Signed(Word(taken) + missing);
}
unsigned WordRunStreamHandler::Position(WordRunStreamState* state) { return static_cast<volatile WordRunStreamState*>(state)->position; }
void* WordRunStreamHandler::Release(WordRunStreamState* state) { return ReleaseDecoder(static_cast<volatile WordRunStreamState*>(state)->decoder); }
void* QueuedWordStreamHandler::Setup(QueuedWordStreamState* state, unsigned char* parameters) {
    auto& node = *static_cast<volatile QueuedWordStreamState*>(state);
    auto& description = *reinterpret_cast<volatile WordStreamDescription*>(parameters);
    node.pullEntry = Bits(reinterpret_cast<void*>(&Pull));
    node.releaseEntry = Bits(reinterpret_cast<void*>(&Release));
    const int linked = services.linkedOrSelf(services.context, description.identifier);
    node.channel = services.findChannel(services.context, linked);
    node.entry = static_cast<unsigned char>(services.positionInParent(services.context, description.identifier));
    const int mode = description.mode;
    node.buffer = 0; node.headerMode = mode;
    const unsigned samples = description.samples;
    node.position = 0; node.samplesOwed = 0; node.entrySamples = samples;
    node.decoder = AllocateDecoder();
    return node.decoder;
}
int QueuedWordStreamHandler::Pull(QueuedWordStreamState* state, int wanted, unsigned, unsigned* output) {
    auto& node = *static_cast<volatile QueuedWordStreamState*>(state);
    unsigned total = 0; bool hasHeader = false;
    const unsigned owed = node.samplesOwed;
    if (owed) {
        const int entry = node.entry, channel = node.channel;
        services.refund(services.context, channel, entry, Signed(owed));
        node.samplesOwed = 0;
    }
    unsigned remaining = Word(wanted);
    unsigned* cursor = output;
    while (Signed(remaining) > 0) {
        const int taken = WordBlockDecoder::Pull(node.decoder, &cursor, Signed(remaining));
        node.position = node.position + Word(taken); node.samplesOwed = node.samplesOwed + Word(taken);
        total += Word(taken); const bool satisfied = taken >= Signed(remaining);
        cursor += taken; remaining -= Word(taken);
        if (satisfied) continue;
        int extra;
        auto* length = reinterpret_cast<int*>(const_cast<unsigned*>(&node.entrySamples));
        const int entry = node.entry, channel = node.channel;
        const void* packet = services.take(services.context, channel, entry, length, &extra);
        node.buffer = Bits(packet);
        if (!packet) {
            if (Signed(remaining) > 0 && node.samplesOwed)
                services.zero(services.context, cursor, Signed(remaining << 2));
            remaining = 0; continue;
        }
        if (node.headerMode <= 1) hasHeader = true;
        if (hasHeader) {
            const auto* header = static_cast<const volatile short*>(packet);
            unsigned pair[2]; pair[0] = std::bit_cast<unsigned>(float(header[0]));
            void* const decoder = node.decoder;
            pair[1] = std::bit_cast<unsigned>(float(header[1]));
            WordBlockDecoder::Restore(decoder, pair);
            node.buffer = node.buffer + 4;
        }
        const unsigned samples = *reinterpret_cast<volatile unsigned*>(length);
        void* const decoder = node.decoder;
        node.position = 0;
        const Address data = node.buffer;
        WordBlockDecoder::Attach(decoder, const_cast<void*>(Pointer(data)), samples << 2, samples);
    }
    return Signed(total);
}
void* QueuedWordStreamHandler::Release(QueuedWordStreamState* state) { return ReleaseDecoder(static_cast<volatile QueuedWordStreamState*>(state)->decoder); }
unsigned LoopingWordStreamHandler::Setup(LoopingWordStreamState* state, unsigned char* parameters) {
    auto& node = *static_cast<volatile LoopingWordStreamState*>(state);
    node.pullEntry = Bits(reinterpret_cast<void*>(&Pull)); node.releaseEntry = Bits(reinterpret_cast<void*>(&Release));
    auto& description = *reinterpret_cast<volatile WordStreamDescription*>(parameters);
    node.position = 0; node.multiData = Bits(description.multiData); node.channels = description.mode;
    node.loopStart = description.loopStart; node.loopEnd = description.loopEnd;
    node.decoder = AllocateDecoder();
    description.positionEntry = Bits(reinterpret_cast<void*>(&Position));
    if (node.channels > 1) {
        const unsigned count = node.loopStart;
        void* const decoder = node.decoder;
        const void* const data = description.data;
        return Word(WordBlockDecoder::Attach(decoder, const_cast<void*>(data), count << 2, count));
    }
    node.encodedData = Bits(description.data);
    const unsigned samples = description.samples;
    node.savedState = 0; node.preludeAttached = 0; node.samples = samples;
    node.encodedLoopStart = description.loopStart;
    const unsigned end = description.loopEnd; node.encodedLoopEnd = end;
    return end;
}
void LoopingWordStreamHandler::AttachPrelude(LoopingWordStreamState* state) {
    auto& node = *static_cast<volatile LoopingWordStreamState*>(state);
    if (node.preludeAttached) return;
    const unsigned whole = Word(Signed(node.encodedLoopStart) / 28) * 28;
    void* const decoder = node.decoder; const Address data = node.encodedData;
    WordBlockDecoder::Attach(decoder, const_cast<void*>(Pointer(data)), whole << 2, whole);
    node.preludeAttached = 1;
}
int LoopingWordStreamHandler::RestartLoop(LoopingWordStreamState* state) {
    auto& node = *static_cast<volatile LoopingWordStreamState*>(state);
    const unsigned start = node.encodedLoopStart; const int skip = Signed(start) % 28;
    const unsigned count = node.encodedLoopEnd - start + Word(skip) + 1;
    const unsigned frameStart = start - Word(skip); node.position = frameStart;
    void* const decoder = node.decoder;
    const Address data = node.encodedData + Word(Signed(frameStart) / 28) * 15;
    WordBlockDecoder::Attach(decoder, const_cast<void*>(Pointer(data)), count << 2, count);
    return skip;
}
int LoopingWordStreamHandler::Pull(LoopingWordStreamState* state, int wanted, unsigned, unsigned* output) {
    auto& node = *static_cast<volatile LoopingWordStreamState*>(state);
    unsigned remaining = Word(wanted), total = 0;
    unsigned* cursor = output;
    if (node.channels > 1) {
        while (Signed(remaining) > 0) {
            const int got = WordBlockDecoder::Pull(node.decoder, &cursor, Signed(remaining));
            total += Word(got); node.position = node.position + Word(got); remaining -= Word(got);
            const bool satisfied = got >= Signed(remaining);
            cursor += got;
            if (satisfied) continue;
            const unsigned start = node.loopStart, span = node.loopEnd - start;
            node.position = start;
            void* const decoder = node.decoder; const Address data = node.multiData;
            WordBlockDecoder::Attach(decoder, const_cast<void*>(Pointer(data)), (span << 2) + 4, span + 1);
        }
        return Signed(total);
    }
    unsigned scratch[28];
    AttachPrelude(state);
    while (remaining) {
        const int got = WordBlockDecoder::Pull(node.decoder, &cursor, Signed(remaining));
        total += Word(got); node.position = node.position + Word(got);
        const bool satisfied = got >= Signed(remaining); cursor += got; remaining -= Word(got);
        if (satisfied) continue;
        const int skip = RestartLoop(state); const unsigned saved = node.savedState;
        void* const decoder = node.decoder;
        unsigned pair[2];
        if (!saved) {
            unsigned snapshot[2]; WordBlockDecoder::Snapshot(decoder, snapshot);
            pair[0] = snapshot[0]; const int nextWanted = Signed(remaining); pair[1] = snapshot[1];
            void* const nextDecoder = node.decoder;
            node.savedPair[0] = pair[0]; node.savedPair[1] = pair[1];
            const int again = WordBlockDecoder::Pull(nextDecoder, &cursor, nextWanted);
            total += Word(again); node.position = node.position + Word(again); cursor += again;
            node.savedState = 1; remaining -= Word(again);
        } else {
            pair[0] = node.savedPair[0]; pair[1] = node.savedPair[1];
            WordBlockDecoder::Restore(decoder, pair);
            void* const skipDecoder = node.decoder; unsigned* scratchCursor = scratch;
            const int skipped = WordBlockDecoder::Pull(skipDecoder, &scratchCursor, skip);
            node.position = node.position + Word(skipped);
        }
    }
    return Signed(total);
}
unsigned LoopingWordStreamHandler::Position(LoopingWordStreamState* state) { return static_cast<volatile LoopingWordStreamState*>(state)->position; }
void* LoopingWordStreamHandler::Release(LoopingWordStreamState* state) { return ReleaseDecoder(static_cast<volatile LoopingWordStreamState*>(state)->decoder); }
}
#endif

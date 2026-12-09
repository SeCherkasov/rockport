#if defined(__i386__)
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/codec/word_block_decoder.h"
#include "game/audio/streams/queued_word_stream_handler.h"
#include "core/hook.h"

namespace nfs::audio {
template<unsigned Door> void* CodecAlloc(unsigned size);
template<unsigned Door> void* CodecFree(void* block);
void ZeroFill_822050(void* output, int bytes);
} // namespace nfs::audio
namespace nfs::video { int FindSlotByIdentifier_826838(int identifier); }

namespace nfs::audio {
namespace {
template<class T> volatile T& At(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
unsigned Word(int value) { return __builtin_bit_cast(unsigned, value); }
}

void* QueuedWordStreamHandler::Setup(QueuedWordStreamState* state,
                                     unsigned char* parameters) {
    // Hold the description pointer before writing either handler entry.
    asm volatile("" : "+r"(parameters) : : "memory");
    auto& node = *static_cast<volatile QueuedWordStreamState*>(state);
    const unsigned description = reinterpret_cast<unsigned>(parameters);
    node.pullEntry = reinterpret_cast<unsigned>(&Pull);
    node.releaseEntry = reinterpret_cast<unsigned>(&Release);
    const int linked = VoiceDescriptionTable::LinkedOrSelf(At<int>(description + 0x1c));
    node.channel = video::FindSlotByIdentifier_826838(linked);
    const int entry = VoiceDescriptionTable::PositionInParent(At<int>(description + 0x1c));
    node.entry = static_cast<unsigned char>(entry);
    const int mode = At<int>(description + 0x24);
    node.buffer = 0;
    node.headerMode = mode;
    const unsigned samples = At<unsigned>(description + 0x0c);
    node.position = 0;
    node.samplesOwed = 0;
    node.entrySamples = samples;
    void* const block = CodecAlloc<0x00828af7u>(0xa8u);
    void* const decoder = block == nullptr ? nullptr : WordBlockDecoder::Reset(block);
    node.decoder = decoder;
    return decoder;
}

void QueuedWordStreamHandler::ReadHeader(QueuedWordStreamState* state,
                                        unsigned packet, volatile unsigned* incoming) {
    // Native reuses the original handler formal for each signed conversion.
    // Keep the independently held state and decoder while publishing it.
    incoming[0] = Word(At<short>(packet));
    void* const decoder = static_cast<volatile QueuedWordStreamState*>(state)->decoder;
    unsigned pair[2];
    pair[0] = __builtin_bit_cast(unsigned, static_cast<float>(Signed(incoming[0])));
    incoming[0] = Word(At<short>(packet + 2u));
    pair[1] = __builtin_bit_cast(unsigned, static_cast<float>(Signed(incoming[0])));
    WordBlockDecoder::Restore(decoder, pair);
    auto& node = *static_cast<volatile QueuedWordStreamState*>(state);
    node.buffer = node.buffer + 4u;
}

__attribute__((noipa)) int QueuedWordStreamHandler::PullIncoming(volatile unsigned* incoming) {
    const unsigned output = incoming[3];
    auto* const state = reinterpret_cast<QueuedWordStreamState*>(incoming[0]);
    incoming[3] = output;
    auto& node = *static_cast<volatile QueuedWordStreamState*>(state);
    unsigned total = 0;
    bool hasHeader = false;
    const unsigned owed = node.samplesOwed;
    if (owed != 0) {
        const int entry = node.entry;
        const int channel = node.channel;
        ::nfs::audio::StreamCallbackRegistry::Refund(channel, entry, Signed(owed));
        node.samplesOwed = 0;
    }
    // Unlike the sibling queued decoder, native holds this remaining count
    // through every callback; it never publishes it into the count formal.
    unsigned remaining = incoming[1];
    while (Signed(remaining) > 0) {
        void* const decoder = node.decoder;
        const int taken = WordBlockDecoder::Pull(decoder,
            reinterpret_cast<unsigned**>(const_cast<unsigned*>(incoming + 3)), Signed(remaining));
        const unsigned cursor = incoming[3];
        node.position = node.position + Word(taken);
        node.samplesOwed = node.samplesOwed + Word(taken);
        total += Word(taken);
        const bool satisfied = taken >= Signed(remaining);
        incoming[3] = cursor + (Word(taken) << 2);
        remaining -= Word(taken);
        if (satisfied) continue;

        int extra;
        auto* const lengthCell = reinterpret_cast<int*>(const_cast<unsigned*>(&node.entrySamples));
        const int entry = node.entry;
        const int channel = node.channel;
        const unsigned packet = Word(::nfs::audio::StreamCallbackRegistry::Take(channel, entry, lengthCell, &extra));
        node.buffer = packet;
        if (packet == 0) {
            if (Signed(remaining) > 0 && node.samplesOwed != 0) {
                const unsigned destination = incoming[3];
                ZeroFill_822050(reinterpret_cast<void*>(destination), Signed(remaining << 2));
            }
            remaining = 0;
            continue;
        }
        // Once enabled, the two-short header applies to every later packet
        // in this call even if a callback changes the state mode again.
        if (node.headerMode <= 1) hasHeader = true;
        if (hasHeader) ReadHeader(state, packet, incoming);
        const unsigned samples = *reinterpret_cast<volatile unsigned*>(lengthCell);
        void* const attachDecoder = node.decoder;
        node.position = 0;
        const unsigned data = node.buffer;
        WordBlockDecoder::Attach(attachDecoder, reinterpret_cast<void*>(data), samples << 2, samples);
    }
    return Signed(total);
}

void* QueuedWordStreamHandler::Release(QueuedWordStreamState* state) {
    void* const decoder = static_cast<volatile QueuedWordStreamState*>(state)->decoder;
    return decoder == nullptr ? nullptr : CodecFree<0x00828afdu>(decoder);
}

int __attribute__((naked)) QueuedWordStreamHandler::Pull(
    QueuedWordStreamState*, int, unsigned, unsigned*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PullIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00826ccc, nfs::audio::QueuedWordStreamHandler::Pull);
NFS_DIAGNOSTIC_CODE(0x00826ccc, nfs::audio::QueuedWordStreamHandler::Pull);
NFS_BIND_CODE(0x00826ded, nfs::audio::QueuedWordStreamHandler::Release);
NFS_DIAGNOSTIC_CODE(0x00826ded, nfs::audio::QueuedWordStreamHandler::Release);
NFS_BIND_CODE(0x00826e00, nfs::audio::QueuedWordStreamHandler::Setup);
NFS_DIAGNOSTIC_CODE(0x00826e00, nfs::audio::QueuedWordStreamHandler::Setup);

#endif

#include "game/audio/voices/voice_description_table.h"
#include "game/audio/streams/stream_callback_registry.h"
#include "game/audio/streams/queued_decoded_sample_stream_handler.h"
#include "core/hook.h"

namespace nfs::audio {
template<unsigned Door> void* CodecAlloc(unsigned size);
template<unsigned Door> void* CodecFree(void* block);
void ZeroFill_822050(void* output, int bytes);
} // namespace nfs::audio
namespace nfs::video { int FindSlotByIdentifier_826838(int identifier); }

namespace nfs::audio {
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
}

CodecDecoder* QueuedDecodedSampleStreamHandler::Setup(
    QueuedDecodedSampleStreamState* state, unsigned char* parameters) {
    // Native holds the parameter pointer before publishing the pull entry.
    asm volatile("" : "+r"(parameters) : : "memory");
    auto& node = *static_cast<volatile QueuedDecodedSampleStreamState*>(state);
    node.pullEntry = reinterpret_cast<unsigned>(&Pull);
    const int linked = VoiceDescriptionTable::LinkedOrSelf(At<int>(parameters, 0x1c));
    node.channel = video::FindSlotByIdentifier_826838(linked);
    const int place = VoiceDescriptionTable::PositionInParent(At<int>(parameters, 0x1c));
    node.buffer = nullptr;
    node.frameOffset = 0;
    node.entry = static_cast<unsigned char>(place);
    node.tagMode = At<int>(parameters, 0x24);
    node.entrySamples = At<unsigned>(parameters, 0x0c);
    node.releaseEntry = reinterpret_cast<unsigned>(&Release);
    void* const block = CodecAlloc<0x00827ac3u>(0xd68u);
    CodecDecoder* const decoder = block == nullptr ? nullptr :
        CodecDecoder::Reset(static_cast<CodecDecoder*>(block));
    node.samplesOwed = 0;
    node.decoder = decoder;
    return decoder;
}

void QueuedDecodedSampleStreamHandler::BindEntry(
    QueuedDecodedSampleStreamState* state, bool tagged,
    CodecDecoder* snapshotDecoder, bool continued) {
    auto& node = *static_cast<volatile QueuedDecodedSampleStreamState*>(state);
    unsigned snapshot[3];
    const auto* const saved = static_cast<const unsigned*>(
        CodecDecoder::Snapshot(snapshotDecoder, snapshot));
    unsigned detail[3];
    for (unsigned i = 0; i != 3; ++i)
        At<unsigned>(detail, i * 4) = At<unsigned>(const_cast<unsigned*>(saved), i * 4);
    if (tagged && !continued) At<unsigned>(detail, 4) = 0;
    At<unsigned>(detail, 8) = continued ? 0u : 1u;
    CodecDecoder* const restoreDecoder = node.decoder;
    CodecDecoder::Restore(restoreDecoder, detail, 0);
    CodecDecoder* const tagDecoder = node.decoder;
    CodecDecoder::SetTagged(tagDecoder, tagged ? 1 : 0);
    const unsigned count = node.entrySamples;
    CodecDecoder* const beginDecoder = node.decoder;
    const unsigned data = reinterpret_cast<unsigned>(node.buffer) + 1u;
    CodecDecoder::Begin(beginDecoder, reinterpret_cast<const unsigned char*>(data), count << 2, count);
}

__attribute__((noipa)) int QueuedDecodedSampleStreamHandler::PullIncoming(volatile unsigned* incoming) {
    const unsigned output = incoming[3];
    auto* const state = reinterpret_cast<QueuedDecodedSampleStreamState*>(incoming[0]);
    incoming[3] = output;
    auto& node = *static_cast<volatile QueuedDecodedSampleStreamState*>(state);
    const unsigned owed = node.samplesOwed;
    unsigned total = 0;
    if (owed != 0) {
        const int entry = node.entry;
        const int channel = node.channel;
        ::nfs::audio::StreamCallbackRegistry::Refund(channel, entry, Signed(owed));
        node.samplesOwed = 0;
    }
    while (Signed(incoming[1]) > 0) {
        const int wanted = Signed(incoming[1]);
        CodecDecoder* const decoder = node.decoder;
        const int taken = CodecDecoder::TakeSamples(decoder,
            reinterpret_cast<unsigned**>(const_cast<unsigned*>(incoming + 3)), wanted);
        const unsigned cursor = incoming[3];
        node.frameOffset = static_cast<unsigned short>(node.frameOffset + static_cast<unsigned>(taken));
        node.samplesOwed = node.samplesOwed + static_cast<unsigned>(taken);
        total += static_cast<unsigned>(taken);
        const bool satisfied = taken >= Signed(incoming[1]);
        incoming[3] = cursor + (static_cast<unsigned>(taken) << 2);
        incoming[1] = incoming[1] - static_cast<unsigned>(taken);
        if (satisfied) continue;

        // Take writes the continuation flag over the original handler formal.
        // The held state and the length cell survive that publication.
        auto* const lengthCell = reinterpret_cast<int*>(
            const_cast<unsigned*>(&node.entrySamples));
        const int entry = node.entry;
        const int channel = node.channel;
        auto* const buffer = reinterpret_cast<const unsigned char*>(::nfs::audio::StreamCallbackRegistry::Take(
            channel, entry, lengthCell,
            reinterpret_cast<int*>(const_cast<unsigned*>(incoming))));
        node.buffer = buffer;
        if (buffer != nullptr) {
            const bool tagged = node.tagMode > 1;
            CodecDecoder* const snapshotDecoder = node.decoder;
            node.frameOffset = 0;
            const bool continued = incoming[0] != 0;
            BindEntry(state, tagged, snapshotDecoder, continued);
        } else {
            const int remaining = Signed(incoming[1]);
            if (remaining > 0 && node.samplesOwed != 0) {
                const unsigned bytes = static_cast<unsigned>(remaining) << 2;
                const unsigned destination = incoming[3];
                ZeroFill_822050(reinterpret_cast<void*>(destination), Signed(bytes));
            }
            *static_cast<volatile int*>(lengthCell) = 0;
            incoming[1] = 0;
        }
    }
    return Signed(total);
}

void* QueuedDecodedSampleStreamHandler::Release(QueuedDecodedSampleStreamState* state) {
    void* const decoder = static_cast<volatile QueuedDecodedSampleStreamState*>(state)->decoder;
    return decoder == nullptr ? nullptr : CodecFree<0x00827ac9u>(decoder);
}

int __attribute__((naked)) QueuedDecodedSampleStreamHandler::Pull(
    QueuedDecodedSampleStreamState*, int, void*, unsigned*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PullIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x008269bf, nfs::audio::QueuedDecodedSampleStreamHandler::Pull);
NFS_DIAGNOSTIC_CODE(0x008269bf, nfs::audio::QueuedDecodedSampleStreamHandler::Pull);
NFS_BIND_CODE(0x00826b3c, nfs::audio::QueuedDecodedSampleStreamHandler::Release);
NFS_DIAGNOSTIC_CODE(0x00826b3c, nfs::audio::QueuedDecodedSampleStreamHandler::Release);
NFS_BIND_CODE(0x00826b4f, nfs::audio::QueuedDecodedSampleStreamHandler::Setup);
NFS_DIAGNOSTIC_CODE(0x00826b4f, nfs::audio::QueuedDecodedSampleStreamHandler::Setup);

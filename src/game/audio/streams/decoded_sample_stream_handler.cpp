#include "game/audio/streams/decoded_sample_stream_handler.h"
#include "game/audio/codec/codec_decoder.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
template <unsigned Door> void* CodecAlloc(unsigned size);
template <unsigned Door> void* CodecFree(void* block);
void ZeroFill_822050(void*, int);

namespace {
template <class T>
volatile T& Word(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}

} // namespace

int DecodedSampleStreamHandler::SetupIncoming(volatile unsigned* incoming) {
    auto* const parameters = reinterpret_cast<unsigned char*>(incoming[1]);
    auto* const state = reinterpret_cast<DecodedSampleStreamState*>(incoming[0]);
    auto& node = *static_cast<volatile DecodedSampleStreamState*>(state);
    node.pullEntry = reinterpret_cast<unsigned>(&Pull);
    const unsigned limit = Word<unsigned>(parameters, 0x0c);
    node.samplesTaken = 0;
    node.sampleLimit = limit;
    node.tagMode = Word<int>(parameters, 0x24);
    Word<unsigned>(parameters, 0x28) = reinterpret_cast<unsigned>(&Count);

    node.releaseEntry = reinterpret_cast<unsigned>(&Release);
    void* const block = CodecAlloc<0x00827ac3u>(0xd68u);
    void* const decoder = block == nullptr ? nullptr :
        CodecDecoder::Reset(static_cast<CodecDecoder*>(block));
    unsigned snapshot[3];
    node.decoder = static_cast<unsigned char*>(decoder);
    const auto* const saved = static_cast<const unsigned*>(
        CodecDecoder::Snapshot(static_cast<CodecDecoder*>(decoder), snapshot));
    void* const restoreDecoder = node.decoder;
    // Copy all three words before replacing the detail flag, including when
    // the returned source overlaps either local block.
    unsigned detail[3];
    for (unsigned i = 0; i != 3; ++i) {
        Word<unsigned>(detail, i * 4) = Word<unsigned>(const_cast<unsigned*>(saved), i * 4);
    }
    Word<unsigned>(detail, 8) = 1;
    CodecDecoder::Restore(static_cast<CodecDecoder*>(restoreDecoder), detail, 0);
    const bool tagged = node.tagMode > 1;
    void* const tagDecoder = node.decoder;
    CodecDecoder::SetTagged(static_cast<CodecDecoder*>(tagDecoder), tagged ? 1 : 0);
    const unsigned count = node.sampleLimit;
    void* const beginDecoder = node.decoder;
    auto* const beginParameters = reinterpret_cast<unsigned char*>(incoming[1]);
    const auto* const data = Word<const unsigned char*>(beginParameters, 0);
    return CodecDecoder::Begin(
        static_cast<CodecDecoder*>(beginDecoder), data, count << 2, count);
}

int DecodedSampleStreamHandler::PullIncoming(volatile unsigned* incoming) {
    const unsigned output = incoming[3];
    auto* const state = reinterpret_cast<DecodedSampleStreamState*>(incoming[0]);
    incoming[3] = output;
    auto& node = *static_cast<volatile DecodedSampleStreamState*>(state);
    const unsigned position = node.samplesTaken;
    if (position >= node.sampleLimit) return -1;

    auto* const decoder = node.decoder;
    const int wanted = __builtin_bit_cast(int, incoming[1]);
    const int taken = CodecDecoder::TakeSamples(
        reinterpret_cast<CodecDecoder*>(decoder),
        reinterpret_cast<unsigned**>(const_cast<unsigned*>(incoming + 3)), wanted);
    const unsigned cursor = incoming[3];
    node.samplesTaken = node.samplesTaken + static_cast<unsigned>(taken);
    const unsigned next = cursor + (static_cast<unsigned>(taken) << 2);
    incoming[3] = next;
    if (taken < wanted) {
        const unsigned bytes = (static_cast<unsigned>(wanted) - static_cast<unsigned>(taken)) << 2;
        ZeroFill_822050(reinterpret_cast<void*>(next), __builtin_bit_cast(int, bytes));
    }
    return 1;
}

void* DecodedSampleStreamHandler::Release(DecodedSampleStreamState* state) {
    void* const decoder = static_cast<volatile DecodedSampleStreamState*>(state)->decoder;
    return decoder == nullptr ? nullptr : CodecFree<0x00827ac9u>(decoder);
}

unsigned DecodedSampleStreamHandler::Count(DecodedSampleStreamState* state) {
    return static_cast<volatile DecodedSampleStreamState*>(state)->samplesTaken;
}

int __attribute__((naked)) DecodedSampleStreamHandler::Setup(DecodedSampleStreamState*, unsigned char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&SetupIncoming));
}
int __attribute__((naked)) DecodedSampleStreamHandler::Pull(DecodedSampleStreamState*, int, void*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PullIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00826bbd, nfs::audio::DecodedSampleStreamHandler::Count);
NFS_DIAGNOSTIC_CODE(0x00826bbd, nfs::audio::DecodedSampleStreamHandler::Count);
NFS_BIND_CODE(0x00826bc5, nfs::audio::DecodedSampleStreamHandler::Pull);
NFS_DIAGNOSTIC_CODE(0x00826bc5, nfs::audio::DecodedSampleStreamHandler::Pull);
NFS_BIND_CODE(0x00826c15, nfs::audio::DecodedSampleStreamHandler::Release);
NFS_DIAGNOSTIC_CODE(0x00826c15, nfs::audio::DecodedSampleStreamHandler::Release);
NFS_BIND_CODE(0x00826c28, nfs::audio::DecodedSampleStreamHandler::Setup);
NFS_DIAGNOSTIC_CODE(0x00826c28, nfs::audio::DecodedSampleStreamHandler::Setup);

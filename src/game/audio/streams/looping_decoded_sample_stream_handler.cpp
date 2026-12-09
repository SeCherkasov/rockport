#include "game/audio/streams/looping_decoded_sample_stream_handler.h"
#include "game/audio/codec/codec_decoder.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
template <unsigned Door> void* CodecAlloc(unsigned);
template <unsigned Door> void* CodecFree(void*);

namespace {
template <class T>
volatile T& Word(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}

} // namespace

int LoopingDecodedSampleStreamHandler::SetupIncoming(volatile unsigned* incoming) {
    auto* const parameters = reinterpret_cast<unsigned char*>(incoming[1]);
    auto* const state = reinterpret_cast<LoopingDecodedSampleStreamState*>(incoming[0]);
    auto& node = *static_cast<volatile LoopingDecodedSampleStreamState*>(state);
    node.pullEntry = reinterpret_cast<unsigned>(&Pull);
    node.releaseEntry = reinterpret_cast<unsigned>(&Release);
    const auto* const loopData = Word<const unsigned char*>(parameters, 4);
    node.position = 0;
    node.loopData = loopData;
    node.loopStart = Word<unsigned>(parameters, 0x10);
    const unsigned end = Word<unsigned>(parameters, 0x14);
    node.loopEnd = end;
    void* const block = CodecAlloc<0x00827ac3u>(0xd68u);
    void* const decoder = block == nullptr ? nullptr :
        CodecDecoder::Reset(static_cast<CodecDecoder*>(block));
    unsigned snapshot[3];
    node.decoder = static_cast<unsigned char*>(decoder);
    const auto* const saved = static_cast<const unsigned*>(
        CodecDecoder::Snapshot(static_cast<CodecDecoder*>(decoder), snapshot));
    void* const restoreDecoder = node.decoder;
    unsigned detail[3];
    for (unsigned i = 0; i != 3; ++i) {
        Word<unsigned>(detail, i * 4) = Word<unsigned>(const_cast<unsigned*>(saved), i * 4);
    }
    Word<unsigned>(detail, 8) = 1;
    CodecDecoder::Restore(static_cast<CodecDecoder*>(restoreDecoder), detail, 0);

    // Parameters is read late and held through Begin for the subsequent
    // count callback publication, even if Begin changes its incoming cell.
    const unsigned count = node.loopStart;
    auto* const beginParameters = reinterpret_cast<unsigned char*>(incoming[1]);
    void* const beginDecoder = node.decoder;
    const auto* const data = Word<const unsigned char*>(beginParameters, 0);
    const int answer = CodecDecoder::Begin(
        static_cast<CodecDecoder*>(beginDecoder), data, count << 2, count);
    Word<unsigned>(beginParameters, 0x28) = reinterpret_cast<unsigned>(&Count);
    return answer;
}

int LoopingDecodedSampleStreamHandler::PullIncoming(volatile unsigned* incoming) {
    const unsigned output = incoming[3];
    int remaining = __builtin_bit_cast(int, incoming[1]);
    incoming[3] = output;
    if (remaining <= 0) return 1;
    auto* const state = reinterpret_cast<LoopingDecodedSampleStreamState*>(incoming[0]);
    auto& node = *static_cast<volatile LoopingDecodedSampleStreamState*>(state);
    do {
        auto* const decoder = node.decoder;
        const int taken = CodecDecoder::TakeSamples(
            reinterpret_cast<CodecDecoder*>(decoder),
            reinterpret_cast<unsigned**>(const_cast<unsigned*>(incoming + 3)), remaining);
        const unsigned cursor = incoming[3];
        node.position = node.position + static_cast<unsigned>(taken);
        remaining = __builtin_bit_cast(int, static_cast<unsigned>(remaining) - static_cast<unsigned>(taken));
        incoming[3] = cursor + (static_cast<unsigned>(taken) << 2);
        if (taken < remaining) {
            const unsigned mark = node.loopStart;
            void* const restartDecoder = node.decoder;
            unsigned detail[3];
            Word<unsigned>(detail, 4) = 0;
            Word<unsigned>(detail, 0) = 0;
            node.position = mark;
            Word<unsigned>(detail, 8) = 1;
            CodecDecoder::Restore(static_cast<CodecDecoder*>(restartDecoder), detail, 0);

            const unsigned end = node.loopEnd;
            const unsigned start = node.loopStart;
            const unsigned span = end - start;
            const unsigned loopCount = span + 1u;
            void* const loopDecoder = node.decoder;
            const auto* const data = node.loopData;
            CodecDecoder::Begin(static_cast<CodecDecoder*>(loopDecoder), data,
                                (span << 2) + 4u, loopCount);
        }
    } while (remaining > 0);
    return 1;
}

void* LoopingDecodedSampleStreamHandler::Release(LoopingDecodedSampleStreamState* state) {
    void* const decoder = static_cast<volatile LoopingDecodedSampleStreamState*>(state)->decoder;
    return decoder == nullptr ? nullptr : CodecFree<0x00827ac9u>(decoder);
}

unsigned LoopingDecodedSampleStreamHandler::Count(LoopingDecodedSampleStreamState* state) {
    return static_cast<volatile LoopingDecodedSampleStreamState*>(state)->position;
}

int __attribute__((naked)) LoopingDecodedSampleStreamHandler::Setup(LoopingDecodedSampleStreamState*, unsigned char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&SetupIncoming));
}
int __attribute__((naked)) LoopingDecodedSampleStreamHandler::Pull(LoopingDecodedSampleStreamState*, int, void*, unsigned*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PullIncoming));
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00826873, nfs::audio::LoopingDecodedSampleStreamHandler::Count);
NFS_DIAGNOSTIC_CODE(0x00826873, nfs::audio::LoopingDecodedSampleStreamHandler::Count);
NFS_BIND_CODE(0x0082687b, nfs::audio::LoopingDecodedSampleStreamHandler::Pull);
NFS_DIAGNOSTIC_CODE(0x0082687b, nfs::audio::LoopingDecodedSampleStreamHandler::Pull);
NFS_BIND_CODE(0x00826914, nfs::audio::LoopingDecodedSampleStreamHandler::Release);
NFS_DIAGNOSTIC_CODE(0x00826914, nfs::audio::LoopingDecodedSampleStreamHandler::Release);
NFS_BIND_CODE(0x00826927, nfs::audio::LoopingDecodedSampleStreamHandler::Setup);
NFS_DIAGNOSTIC_CODE(0x00826927, nfs::audio::LoopingDecodedSampleStreamHandler::Setup);

#include "game/audio/formats/signed_byte_pcm.h"
#include "game/audio/streams/sample_buffer_stream_handler.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
void ZeroFill_822050(void* output, int bytes);
namespace {
template<class T> volatile T& At(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
using WidenSamples = void(int, const void*, float*);
}

void* SampleBufferStreamHandler::SetupLooped(LoopedSampleBufferStreamState* state,
                                            void* parameters) {
    // Both original pointer words precede the first state publication.
    asm volatile("" : "+r"(state), "+r"(parameters) : : "memory");
    auto& node = *static_cast<volatile LoopedSampleBufferStreamState*>(state);
    const unsigned source = reinterpret_cast<unsigned>(parameters);
    node.pullEntry = reinterpret_cast<unsigned>(&PullLooped);
    const unsigned samples = At<unsigned>(source);
    node.position = 0;
    node.samples = samples;
    node.loopStart = At<unsigned>(source + 0x10u);
    node.loopEnd = At<unsigned>(source + 0x14u);
    node.wide = At<unsigned>(source + 0x18u);
    At<unsigned>(source + 0x28u) = reinterpret_cast<unsigned>(&LoopedPosition);
    return state;
}

void* SampleBufferStreamHandler::SetupOnce(SampleBufferStreamState* state, void* parameters) {
    asm volatile("" : "+r"(state), "+r"(parameters) : : "memory");
    auto& node = *static_cast<volatile SampleBufferStreamState*>(state);
    const unsigned source = reinterpret_cast<unsigned>(parameters);
    node.pullEntry = reinterpret_cast<unsigned>(&PullOnce);
    const unsigned samples = At<unsigned>(source);
    node.position = 0;
    node.samples = samples;
    node.end = At<unsigned>(source + 0xcu);
    node.wide = At<unsigned>(source + 0x18u);
    At<unsigned>(source + 0x28u) = reinterpret_cast<unsigned>(&Position);
    node.unk_04[0] = 0;
    return state;
}

__attribute__((noipa)) unsigned SampleBufferStreamHandler::LoopedPosition(void* state) {
    return At<unsigned>(reinterpret_cast<unsigned>(state) + 0x20u);
}

__attribute__((noipa)) unsigned SampleBufferStreamHandler::Position(void* state) {
    return At<unsigned>(reinterpret_cast<unsigned>(state) + 0x20u);
}

void SampleBufferStreamHandler::Widen(unsigned wide, unsigned samples, unsigned position,
                                     unsigned count, unsigned output) {
    if (wide != 0) {
        auto* const convert = At<WidenSamples*>(NFS_AT(bss_009C2528));
        convert(Signed(count), reinterpret_cast<const void*>(samples + position * 2u),
                reinterpret_cast<float*>(output));
    } else {
        SignedBytePcm::Expand(Signed(count),
            reinterpret_cast<const unsigned char*>(samples + position),
            reinterpret_cast<unsigned*>(output));
    }
}

__attribute__((noipa)) int SampleBufferStreamHandler::PullLoopedIncoming(volatile unsigned* input) {
    const int initialWanted = Signed(input[1]);
    unsigned output = input[3];
    if (initialWanted > 0) {
        auto& node = *reinterpret_cast<volatile LoopedSampleBufferStreamState*>(input[0]);
        do {
            const unsigned position = node.position;
            const unsigned end = node.loopEnd;
            unsigned count = end - position + 1u;
            const unsigned wanted = input[1];
            if (Signed(wanted) < Signed(count)) count = wanted;
            const unsigned wide = node.wide;
            const unsigned samples = node.samples;
            Widen(wide, samples, position, count, output);
            node.position = node.position + count;
            const unsigned advanced = node.position;
            input[1] = input[1] - count;
            const unsigned freshEnd = node.loopEnd;
            output += count << 2;
            if (advanced > freshEnd) node.position = node.loopStart;
        } while (Signed(input[1]) > 0);
    }
    return 1;
}

__attribute__((noipa)) int SampleBufferStreamHandler::PullOnceIncoming(volatile unsigned* input) {
    auto& node = *reinterpret_cast<volatile SampleBufferStreamState*>(input[0]);
    const unsigned position = node.position;
    const unsigned end = node.end;
    if (position >= end) return -1;
    const unsigned wanted = input[1];
    const unsigned output = input[3];
    const unsigned moved = position + wanted;
    node.position = moved;
    const bool reachesEnd = moved >= end;
    const unsigned count = reachesEnd ? end - position : wanted;
    const unsigned wide = node.wide;
    const unsigned samples = node.samples;
    Widen(wide, samples, position, count, output);
    if (reachesEnd) {
        // The converter may write an alias of the original output formal.
        const unsigned freshOutput = input[3];
        ZeroFill_822050(reinterpret_cast<void*>(freshOutput + (count << 2)),
                       Signed((wanted - count) << 2));
    }
    return 1;
}

__attribute__((naked, noipa)) int SampleBufferStreamHandler::PullLooped(LoopedSampleBufferStreamState*, int, unsigned, float*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(&PullLoopedIncoming));
}
__attribute__((naked, noipa)) int SampleBufferStreamHandler::PullOnce(SampleBufferStreamState*, int, unsigned, float*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : "i"(&PullOnceIncoming));
}
} // namespace nfs::audio
NFS_BIND_CODE(0x0082728c, nfs::audio::SampleBufferStreamHandler::LoopedPosition);
NFS_DIAGNOSTIC_CODE(0x0082728c, nfs::audio::SampleBufferStreamHandler::LoopedPosition);
NFS_BIND_CODE(0x00827294, nfs::audio::SampleBufferStreamHandler::PullLooped);
NFS_DIAGNOSTIC_CODE(0x00827294, nfs::audio::SampleBufferStreamHandler::PullLooped);
NFS_BIND_CODE(0x008272ff, nfs::audio::SampleBufferStreamHandler::SetupLooped);
NFS_DIAGNOSTIC_CODE(0x008272ff, nfs::audio::SampleBufferStreamHandler::SetupLooped);
NFS_BIND_CODE(0x00827330, nfs::audio::SampleBufferStreamHandler::Position);
NFS_DIAGNOSTIC_CODE(0x00827330, nfs::audio::SampleBufferStreamHandler::Position);
NFS_BIND_CODE(0x00827338, nfs::audio::SampleBufferStreamHandler::PullOnce);
NFS_DIAGNOSTIC_CODE(0x00827338, nfs::audio::SampleBufferStreamHandler::PullOnce);
NFS_BIND_CODE(0x008273c4, nfs::audio::SampleBufferStreamHandler::SetupOnce);
NFS_DIAGNOSTIC_CODE(0x008273c4, nfs::audio::SampleBufferStreamHandler::SetupOnce);
